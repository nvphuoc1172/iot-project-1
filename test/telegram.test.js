const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const flow = require('../src/node-red/json/flows.json');
const alert = flow.find(n => n.name === 'Telegram Alert');
const buttons = flow.filter(n => n.type === 'inject' && n.name?.startsWith('TG '));

test('Telegram export matches source and routes sensor messages', () => {
    const source = fs.readFileSync(path.join(__dirname, '../src/node-red/telegram-alert.js'), 'utf8');
    assert.equal(alert.func, source.replace(/\r/g, ''));
    const http = flow.find(n => n.id === alert.wires[0][0]);
    assert.equal(http.url, '${TELEGRAM_URL}');
    assert.equal(http.method, 'POST');
    assert.equal(buttons.length, 8);
    for (const button of buttons) assert.deepEqual(button.wires, [[alert.id]]);
    for (const topic of ['fire/mq2', 'fire/ir', 'fire/dht']) {
        assert.ok(flow.some(n => n.type === 'mqtt in' && n.topic === topic && n.wires[0].includes(alert.id)));
    }
});

test('Telegram simulation suppresses repeats and clears only after recovery', () => {
    const run = new Function('msg', 'context', 'env', 'node', alert.func);
    const ctx = new Map();
    const config = new Map([['TELEGRAM_CHAT_ID', '123'], ['TELEGRAM_URL', 'https://example.invalid']]);
    function press(name, env = config, retain = false) {
        const n = buttons.find(b => b.name === 'TG ' + name);
        const msg = {topic: n.topic, payload: JSON.parse(n.payload), retain};
        return run(msg, ctx, env, {status() {}})?.payload.text;
    }
    assert.equal(press('MQ-2 alert', new Map()), undefined);
    assert.equal(press('MQ-2 alert', config, true), undefined);
    assert.match(press('MQ-2 alert'), /khói/);
    assert.equal(press('MQ-2 alert'), undefined);
    assert.match(press('Flame alert'), /ngọn lửa.*\n.*khói/);
    assert.doesNotMatch(press('MQ-2 reset'), /✅/);
    assert.match(press('Flame reset'), /✅/);
    for (const [name, label] of [['High temperature', /Nhiệt độ cao/], ['Low humidity', /Độ ẩm thấp/], ['High humidity', /Độ ẩm cao/]]) {
        assert.match(press(name), label);
        assert.match(press('DHT reset'), /✅/);
    }
});

test('Telegram alert follows dynamic thresholds from Settings', () => {
    const run = new Function('msg', 'context', 'env', 'node', 'global', alert.func);
    const ctx = new Map();
    const env = new Map([['TELEGRAM_CHAT_ID', '123'], ['TELEGRAM_URL', 'https://example.invalid']]);
    const globalStore = new Map([['pccc_settings', {thresholds: {mq2_alarm: 1200, temp_alarm: 40}}]]);
    const send = (topic, payload) => run({topic, payload}, ctx, env, {status() {}}, globalStore)?.payload.text;

    assert.equal(send('fire/mq2', {mq2: 1150}), undefined);
    assert.match(send('fire/mq2', {mq2: 1250}), /khói/);
    assert.equal(send('fire/mq2', {mq2: 1000}), undefined);
    assert.match(send('fire/mq2', {mq2: 950}), /✅/);

    assert.equal(send('fire/dht', {temperature_c: 39, humidity_pct: 60}), undefined);
    assert.match(send('fire/dht', {temperature_c: 40, humidity_pct: 60}), /Nhiệt độ cao/);
    assert.equal(send('fire/dht', {temperature_c: 38, humidity_pct: 60}), undefined);
    assert.match(send('fire/dht', {temperature_c: 37, humidity_pct: 60}), /✅/);
});
