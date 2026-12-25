const fs = require('node:fs');
const nodemailer = require('nodemailer');

const defaults = {
    colors: { safe: '#00ff00', warning: '#ff5500', alarm: '#ff0000' },
    thresholds: { temp_warning: 35, temp_alarm: 45, temp_dry_warning: 33,
        hum_dry_warning: 45, mq2_warning: 900, mq2_alarm: 1650, alarm_hold_sec: 5 },
    email: { enabled: true, cooldown_sec: 60, recipients: [] }
};

function normalize(input) {
    const cfg = structuredClone(defaults);
    for (const group of ['colors', 'thresholds', 'email']) {
        for (const key of Object.keys(cfg[group])) {
            const value = input[group]?.[key];
            if (value === undefined) continue;
            const original = cfg[group][key];
            if (typeof original !== typeof value ||
                (typeof original === 'number' && !Number.isFinite(value)) ||
                (group === 'colors' && !/^#[a-f\d]{6}$/i.test(value))) {
                throw new Error('Invalid setting');
            }
            cfg[group][key] = value;
        }
    }
    const list = cfg.email.recipients;
    if (!Array.isArray(list) || list.some(s => typeof s !== 'string' ||
        !/^[^\s@,;<>"]+@[^\s@,;<>"]+\.[^\s@,;<>"]+$/.test(s))) {
        throw new Error('Invalid recipient');
    }
    cfg.email.recipients = [...new Set(list.map(s => s.toLowerCase()))];
    if (cfg.thresholds.temp_alarm < cfg.thresholds.temp_warning) {
        throw new Error('Ngưỡng nhiệt độ Báo động phải ≥ ngưỡng Chú ý.');
    }
    if (cfg.thresholds.mq2_alarm < cfg.thresholds.mq2_warning) {
        throw new Error('Ngưỡng MQ-2 Báo động phải ≥ ngưỡng Chú ý.');
    }
    return cfg;
}

module.exports = function notifications(env, createTransport = nodemailer.createTransport) {
    const file = env.IOT_SETTINGS_FILE;
    const user = env.GMAIL_USER?.trim();
    const pass = env.GMAIL_APP_PASSWORD?.replace(/\s/g, '');
    const smtp = user && pass && createTransport({
        host: 'smtp.gmail.com', port: 465, secure: true, auth: { user, pass },
        connectionTimeout: 15000, greetingTimeout: 15000, socketTimeout: 30000
    });
    return {
        load() {
            if (!file || !fs.existsSync(file)) return normalize({});
            return normalize(JSON.parse(fs.readFileSync(file, 'utf8')));
        },
        save(input) {
            if (!file || !input?.email || !input.colors || !input.thresholds) {
                throw new Error('Missing settings');
            }
            const cfg = normalize(input);
            fs.writeFileSync(file + '.tmp', JSON.stringify(cfg, null, 2), { mode: 0o600 });
            fs.renameSync(file + '.tmp', file);
            return cfg;
        },
        async send(recipients, subject, html) {
            if (!smtp) return { error: 'Thiếu GMAIL_USER hoặc GMAIL_APP_PASSWORD' };
            try {
                const result = await smtp.sendMail({ from: user, bcc: recipients, subject, html });
                return { accepted: result.accepted.length, total: recipients.length };
            } catch (err) {
                const code = err.responseCode || err.code || 'SMTP';
                return { error: 'Lỗi Gmail: ' + code };
            }
        }
    };
};
