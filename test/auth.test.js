const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { spawn } = require('node:child_process');
const { once } = require('node:events');
const { io } = require('socket.io-client');
const sqlite3 = require('sqlite3');
const { promisify } = require('node:util');

test('One export contains the four project tabs with unique IDs and complete wiring', () => {
    const nodes = require('../src/node-red/json/flows.json');
    assert.deepEqual(nodes.filter(n => n.type === 'tab').map(n => n.label).sort(),
        ['Authentication Flow', 'History Flow', 'Overview Flow', 'Settings Flow']);
    assert.deepEqual(nodes.filter(n => n.type === 'http in').map(n => n.url).sort(),
        ['/api/login', '/api/register']);
    const ids = new Set(nodes.map(node => node.id));
    assert.equal(ids.size, nodes.length);
    for (const node of nodes) {
        const links = [...(node.wires || []).flat(), ...(node.scope || []), node.z, node.mydb,
            node.ui, node.group, node.page, node.theme, typeof node.tls === 'string' && node.tls,
            node.type === 'mqtt in' && node.broker];
        for (const target of links.filter(Boolean)) assert.ok(ids.has(target), node.id + ' -> ' + target);
    }
});

test('Node-RED login, HTTP and Socket.IO isolation and logout', { timeout: 60000 }, async t => {
    const root = path.resolve(__dirname, '..');
    const tmp = path.join(root, '.node-red-local');
    fs.mkdirSync(tmp, { recursive: true });
    const dir = fs.mkdtempSync(path.join(tmp, 'test-'));
    const file = path.join(dir, 'test.db');
    const db = new sqlite3.Database(file);
    await promisify(db.exec.bind(db))(fs.readFileSync(path.join(root, 'src/database/init.sql'), 'utf8'));
    await promisify(db.close.bind(db))();
    // Load the entire export, keeping external network traffic off during tests.
    const flow = structuredClone(require('../src/node-red/json/flows.json'));
    for (const node of flow) {
        if (node.type === 'mqtt-broker') node.autoConnect = false;
        if (node.type === 'inject') { node.once = false; node.repeat = ''; }
    }
    fs.writeFileSync(path.join(dir, 'flows.json'), JSON.stringify(flow));
    const settings = path.join(root, 'src/node-red/settings.js');
    const child = spawn(process.execPath, [require.resolve('node-red/red.js'), '--port', '0', '--settings', settings],
        { cwd: root, windowsHide: true, env: { ...process.env, IOT_NODE_RED_DIR: dir, IOT_USERS_DB: file,
            IOT_SETTINGS_FILE: path.join(dir, 'settings.json'), GMAIL_USER: '', GMAIL_APP_PASSWORD: '' } });
    let log = '';
    child.stdout.on('data', d => log += d);
    child.stderr.on('data', d => log += d);
    const sockets = [];
    t.after(async () => {
        sockets.forEach(s => s.close());
        if (child.exitCode === null && child.signalCode === null) {
            const done = once(child, 'exit');
            child.kill();
            await done;
        }
        fs.rmSync(dir, { recursive: true, force: true, maxRetries: 3 });
    });
    for (let i = 0; i < 200 && !log.includes('Started flows') && child.exitCode === null; i++) {
        await new Promise(r => setTimeout(r, 100));
    }
    const origin = log.match(/http:\/\/127\.0\.0\.1:\d+/)?.[0];
    assert.ok(origin && log.includes('Started flows'), log);
    const request = (route, cookie = '', form, from = origin) => fetch(origin + route, {
        method: form ? 'POST' : 'GET', redirect: 'manual',
        headers: { cookie, origin: from }, body: form && new URLSearchParams(form)
    });
    const account = { email: 'demo@example.test', password: 'demo-test-123', confirmPassword: 'demo-test-123' };
    for (const page of ['overview','history','accounts','alerts','settings']) {
        const res = await request('/dashboard/' + page);
        assert.equal(res.headers.get('location'), '/account', log);
    }
    assert.equal((await request('/dashboard/_setup')).status, 401);
    assert.equal((await request('/api/register', '', { ...account, confirmPassword: 'bad' })).status, 400);
    assert.equal((await request('/api/login', '', account, 'https://other.example')).status, 403);
    assert.equal((await request('/api/register', '', account)).status, 201);
    assert.equal((await request('/api/register', '', account)).status, 409);
    assert.equal((await request('/api/login', '', {...account, password: 'incorrect'})).status, 401);
    const login = await request('/api/login', '', account);
    assert.equal(login.status, 200);
    const cookie = login.headers.get('set-cookie').split(';')[0];
    assert.match(login.headers.get('set-cookie'), /HttpOnly/);
    assert.equal((await request('/dashboard/_setup', cookie)).status, 200);
    assert.equal((await request('/dashboard/overview', cookie)).status, 200);
    assert.equal((await request('/account/logout', cookie, {}, 'https://other.example')).status, 403);
    function connect(cookie, event) {
        const socket = io(origin, { path: '/dashboard/socket.io', extraHeaders: { cookie, origin },
            reconnection: false, transports: ['websocket'], timeout: 5000 });
        sockets.push(socket);
        return Promise.race([once(socket, event), once(socket, event === 'connect' ? 'connect_error' : 'connect')
            .then(() => { throw Error('Unexpected socket status'); })]);
    }
    await connect('', 'connect_error');
    await connect(cookie, 'connect');
    const panel = flow.find(n => n.name === 'Settings Panel');
    const settingsFile = path.join(dir, 'settings.json');
    sockets[1].emit('widget-send', panel.id, { topic:'save_settings', payload:{
        colors:{}, thresholds:{}, email:{enabled:false, recipients:['demo@example.test']}
    }});
    for (let i = 0; i < 50 && !fs.existsSync(settingsFile); i++) {
        await new Promise(r => setTimeout(r, 100));
    }
    assert.ok(fs.existsSync(settingsFile), log);
    assert.deepEqual(JSON.parse(fs.readFileSync(settingsFile)).email.recipients,['demo@example.test']);
    const disconnected = once(sockets[1], 'disconnect');
    if (process.env.IOT_CHROME_TEST === '1') await require('./browser-check')(origin, account);
    assert.equal((await request('/account/logout', cookie, {})).status, 303);
    await disconnected;
    assert.equal((await request('/account/session', cookie)).status, 401);
    assert.equal((await request('/dashboard/history', cookie)).status, 303);
    await connect(cookie, 'connect_error');
    // Exercise the actual Catch node on a disposable database with a missing table.
    const tempDb = new sqlite3.Database(file);
    await promisify(tempDb.exec.bind(tempDb))('ALTER TABLE users RENAME TO users_unavailable');
    await promisify(tempDb.close.bind(tempDb))();
    for (const route of ['/api/login', '/api/register']) {
        const failure = await request(route, '', account);
        assert.equal(failure.status, 500);
        assert.equal(failure.headers.get('set-cookie'), null);
        assert.equal((await failure.json()).success, false);
    }
});

test('expired session disconnects its socket and rejects its cookie', async t => {
    const app = require('express')();
    const auth = require('../src/node-red/auth')(__dirname, 500);
    app.use(auth.router);
    // Stub a verified HTTP Response only for this short lifetime test.
    app.post('/api/login', (req, res) => res.jsonp({ success: true, user: { id: 1 } }));
    const server = app.listen(0, '127.0.0.1');
    await once(server, 'listening');
    t.after(() => server.close());
    const origin = 'http://127.0.0.1:' + server.address().port;
    const send = (route) => fetch(origin + '/api/' + route, {
        method: 'POST', headers: { origin }, redirect: 'manual',
        body: new URLSearchParams({ email: 'a@example.test', password: 'test-test', confirmPassword: 'test-test' })
    });
    const res = await send('login');
    const cookie = res.headers.get('set-cookie').split(';')[0];
    let offline = false;
    auth.socketGuard({ request: { headers: { cookie } }, once() {}, disconnect() { offline = true; } },
        err => assert.ifError(err));
    await new Promise(resolve => setTimeout(resolve, 650));
    assert.ok(offline);
    assert.equal((await fetch(origin + '/account/session', { headers: { cookie } })).status, 401);
});
