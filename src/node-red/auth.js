const express = require('express');
const crypto = require('node:crypto');
const fs = require('node:fs');
const path = require('node:path');
const cookie = 'iot_sid';
const dashboardHome = '/dashboard/overview';

module.exports = function createAuth(userDir, lifetime = 2 * 60 * 60 * 1000) {
    const sessions = new Map();
    const router = express.Router();
    const html = fs.readFileSync(path.join(__dirname, 'account.html'), 'utf8');
    const base = require.resolve('@flowfuse/node-red-dashboard/package.json', { paths: [userDir, __dirname] });
    // Keep FlowFuse's original asset URLs and add the logout control without editing exported flows.
    const index = fs.readFileSync(path.join(path.dirname(base), 'dist/index.html'), 'utf8')
        .replace('</body>', '<script src="/account/session.js"></script></body>');

    function lookup(req) {
        const sid = req.headers.cookie?.match(/(?:^|;\s*)iot_sid=([a-f0-9]{64})(?:;|$)/)?.[1];
        const session = sessions.get(sid);
        if (session && Date.now() < session.until) return session;
    }

    function revoke(session) {
        if (!session) return;
        sessions.delete(session.id);
        clearTimeout(session.timer);
        for (const socket of session.sockets) socket.disconnect(true);
    }

    function sameOrigin(req) {
        return req.headers.origin === 'http://' + req.headers.host;
    }

    function socketGuard(socket, next) {
        const session = lookup(socket.request);
        if (!session || (socket.request.headers.origin && !sameOrigin(socket.request))) {
            return next(new Error('Unauthorized'));
        }
        session.sockets.add(socket);
        socket.once('disconnect', () => session.sockets.delete(socket));
        next();
    }

    function guard(req, res, next) {
        res.set('Cache-Control', 'no-store');
        if (lookup(req)) return next();
        if (req.accepts('html') && !req.originalUrl.includes('/_')) return res.redirect(303, '/account');
        res.sendStatus(401);
    }

    router.use(['/account', '/api/login', '/api/register'], (req, res, next) => {
        res.set('Cache-Control', 'no-store');
        res.set('X-Frame-Options', 'DENY');
        res.set('Content-Security-Policy', "default-src 'none'; style-src 'unsafe-inline'; form-action 'self'; frame-ancestors 'none'");
        if (req.method === 'POST' && !sameOrigin(req)) return res.sendStatus(403);
        next();
    });
    router.get('/account/session.js', (req, res) => res.sendFile(path.join(__dirname, 'session.js')));
    router.get('/account/session', (req, res) => {
        const session = lookup(req);
        if (!session) return res.sendStatus(401);
        res.json({ until: session.until });
    });
    function page(res, register, message = '', status = 200) {
        const title = register ? 'Đăng ký' : 'Đăng nhập';
        res.status(status).type('html').send(html
            .replaceAll('@title', title)
            .replace('@action', register ? 'register' : 'login')
            .replace('@autocomplete', register ? 'new-password' : 'current-password')
            .replace('@confirm', register ? '<label>Xác nhận mật khẩu<input type="password" name="confirmPassword" autocomplete="new-password" required></label>' : '')
            .replace('@message', () => message.replaceAll('&', '&amp;').replaceAll('<', '&lt;').replaceAll('>', '&gt;'))
            .replace('@switch', register ? '<a href="/account">Quay lại đăng nhập</a>' : '<a href="/account/register">Tạo tài khoản</a>'));
    }
    router.get(['/account', '/account/register'], (req, res) => {
        if (lookup(req)) return res.redirect(303, dashboardHome);
        page(res, req.path.endsWith('register'));
    });
    router.post('/account/logout', (req, res) => {
        revoke(lookup(req));
        res.clearCookie(cookie, { path: '/', httpOnly: true, sameSite: 'strict' });
        res.redirect(303, '/account');
    });

    // Bound concurrent scrypt work on the demo machine.
    let pending = 0;
    const attempts = [];

    router.post(['/api/login', '/api/register'], (req, res, next) => {
        const register = /^\/api\/register\/?$/i.test(req.path);
        const browser = req.accepts(['json', 'html']) === 'html';
        function fail(message, status) {
            if (browser) return page(res, register, message, status);
            return res.status(status).json({ success: false, message });
        }
        if (!req.is(['application/x-www-form-urlencoded', 'application/json'])) {
            return fail('Định dạng dữ liệu không hợp lệ.', 415);
        }
        if (Number(req.headers['content-length']) > 8192 || req.headers['transfer-encoding']) {
            return fail('Dữ liệu quá dài.', 413);
        }
        while (attempts.length && attempts[0] < Date.now() - 60000) attempts.shift();
        if (pending >= 2 || attempts.length >= 20) return fail('Vui lòng thử lại sau ít phút.', 429);
        attempts.push(Date.now());
        pending++;
        const timeout = setTimeout(() => {
            if (!res.headersSent) fail('Node-RED chưa trả kết quả.', 504);
        }, 15000);
        res.once('close', () => { pending--; clearTimeout(timeout); });

        // Node-RED 5 HTTP Response calls res.jsonp for object payloads.
        // Only intercept that server response, never infer success from req.body.
        res.jsonp = result => {
            if (res.headersSent || res.destroyed) return res;
            if (result?.success !== true || res.statusCode !== (register ? 201 : 200)) {
                const code = [400, 401, 409, 500].includes(res.statusCode) ? res.statusCode : 500;
                return fail(typeof result?.message === 'string' ? result.message : 'Lỗi xác thực.', code);
            }
            if (register) {
                if (browser) return page(res, false, 'Đã tạo tài khoản. Mời bạn đăng nhập.');
                return res.json(result);
            }
            const userId = result.user?.id;
            if (!Number.isSafeInteger(userId) || userId < 1) return fail('Thiếu thông tin tài khoản.', 500);
            revoke(lookup(req));
            const id = crypto.randomBytes(32).toString('hex');
            const session = { id, userId, until: Date.now() + lifetime, sockets: new Set() };
            sessions.set(id, session);
            session.timer = setTimeout(() => revoke(session), lifetime).unref();
            res.cookie(cookie, id, { maxAge: lifetime, httpOnly: true, sameSite: 'strict', path: '/' });
            if (browser) return res.redirect(303, dashboardHome);
            return res.json(result);
        };
        next();
    });

    router.use('/dashboard', guard);
    router.get('/dashboard', (req, res) => res.redirect(303, dashboardHome));
    router.get(/^\/dashboard\/(?:index\.html|(?!_)[^/.]+)\/?$/, (req, res, next) => {
        if (!req.accepts('html')) return next();
        res.type('html').send(index);
    });
    return { router, guard, socketGuard };
};
