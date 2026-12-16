const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const notifications = require('../src/node-red/notifications');
const nodes = require('../src/node-red/json/flows.json');
const run = (name, msg, global, flow, node) => {
    const AsyncFunction = (async () => {}).constructor;
    return new AsyncFunction('msg','global','flow','node',nodes.find(n => n.name === name).func)(msg,global,flow,node);
};

test('Dashboard saves recipients across restart, reports errors and respects disabled email', async t => {
    const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'iot-mail-'));
    const env = { IOT_SETTINGS_FILE: path.join(dir, 'settings.json') };
    t.after(() => { fs.unlinkSync(env.IOT_SETTINGS_FILE); fs.rmdirSync(dir); });
    const global = new Map([['notifications', notifications(env)]]);
    const flow = new Map();
    const node = { status() {}, error: assert.fail };
    const cfg = (await run('Load Settings', {}, global, flow, node)).payload;
    cfg.email.recipients = ['Test@example.test'];
    cfg.email.enabled = false;
    const save = () => run('Save Settings', { topic:'save_settings',payload:cfg }, global, flow, node);
    assert.equal((await save()).topic, 'settings_saved');
    cfg.email.recipients = ['bad address'];
    assert.equal((await save()).topic, 'settings_error');
    global.clear();
    global.set('notifications', notifications(env));
    await run('Load Settings', {}, global, flow, node);
    assert.deepEqual(global.get('pccc_settings').email.recipients, ['test@example.test']);
    assert.equal(await run('Build Email Alert', {payload:'alarm'},global,flow,node), null);
});

test('Gmail reports SMTP acceptance, partial rejection and failure without exposing credentials', async () => {
    let result;
    const service = notifications({GMAIL_USER:'sender@example.test',GMAIL_APP_PASSWORD:'fake'}, () => ({
        async sendMail(mail) {
            assert.equal(mail.bcc.length, 2);
            if (!result) throw Object.assign(Error('fake'), {responseCode:535});
            return result;
        }
    }));
    const global = new Map([['notifications',service],['pccc_settings',{email:{
        enabled:true,recipients:['one@example.test','two@example.test']
    }}]]);
    const flow = new Map();
    let status;
    const node = {status(s) { status=s; }, error(s) { assert.equal(s,'Lỗi Gmail: 535'); }};
    const build = level => run('Build Email Alert',{payload:level},global,flow,node);
    const send = msg => run('Send Gmail Alert',msg,global,flow,node);
    const msg = await build('warning');
    assert.equal(status.fill,'blue');
    assert.equal(await build('warning'),null);
    result = {accepted:msg.recipients};
    await send(msg);
    assert.equal(status.fill,'green');
    result = {accepted:['one@example.test']};
    await send(await build('alarm'));
    assert.equal(status.fill,'yellow');
    result = null;
    await send(await build('safe'));
    assert.equal(status.fill,'red');
    assert.match((await notifications({}).send()).error,/GMAIL_USER/);
});
