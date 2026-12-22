// Dán vào On Message của Function "Telegram Alert".
const chatId = env.get("TELEGRAM_CHAT_ID");
const topic = msg.topic;
if (!["fire/dht", "fire/mq2", "fire/ir"].includes(topic) || msg.retain === true) return null;
if (!chatId || !env.get("TELEGRAM_URL")) {
    node.status({fill: "red", shape: "ring", text: !chatId ? "Thiếu TELEGRAM_CHAT_ID" : "Thiếu TELEGRAM_URL"});
    return null;
}

let data = msg.payload;
if (Buffer.isBuffer(data)) data = data.toString();
if (typeof data === "string") {
    try { data = JSON.parse(data); } catch { return null; }
}
function numeric(value) {
    if (typeof value === "string" && value.trim()) value = Number(value);
    return Number.isFinite(value) ? value : NaN;
}

// Đọc ngưỡng từ Settings (fallback về giá trị mặc định nếu chưa có).
const tCfg = (typeof global !== "undefined" && typeof global.get === "function"
    ? global.get("pccc_settings")?.thresholds
    : null) || {};
const mq2Trigger = Number.isFinite(Number(tCfg.mq2_alarm)) ? Number(tCfg.mq2_alarm) : 1650;
const mq2Reset = Math.max(0, mq2Trigger - 250);
const tempTrigger = Number.isFinite(Number(tCfg.temp_alarm)) ? Number(tCfg.temp_alarm) : 45;
const tempReset = tempTrigger - 3;

// Mỗi cảnh báo có ngưỡng phục hồi riêng để tránh báo lặp.
const active = context.get("alertsV2") || {};
const started = [], cleared = [];
function update(key, trigger, reset, label, recovery) {
    if (trigger && !active[key]) started.push(key);
    if (trigger || (active[key] && !reset)) {
        active[key] = label;
    } else if (active[key]) {
        delete active[key];
        cleared.push(recovery);
    }
}

if (topic === "fire/mq2") {
    const value = numeric(data?.mq2 ?? data?.value ?? data);
    if (!(value >= 0)) return null;
    update("smoke", value >= mq2Trigger, value <= mq2Reset,
        "💨 Có dấu hiệu khói hoặc khí gas", "Tín hiệu khói hoặc khí gas đã giảm dưới mức cảnh báo.");
}
if (topic === "fire/ir") {
    const value = numeric(data?.ir_state ?? data);
    if (value !== 0 && value !== 1) return null;
    update("flame", value === 1, value === 0,
        "🔥 Phát hiện dấu hiệu ngọn lửa", "Cảm biến không còn ghi nhận dấu hiệu ngọn lửa.");
}
if (topic === "fire/dht") {
    const t = numeric(data?.temperature_c ?? data);
    const h = numeric(data?.humidity_pct);
    if (Number.isFinite(t)) {
        update("heat", t >= tempTrigger, t <= tempReset,
            "🌡️ Nhiệt độ cao: " + t + "°C", "Nhiệt độ đã giảm còn " + t + "°C.");
    }
    if (h >= 0 && h <= 100) {
        update("wet", h >= 80, h <= 75,
            "💧 Độ ẩm cao: " + h + "%", "Độ ẩm đã giảm còn " + h + "%.");
        update("dry", h <= 30, h >= 35,
            "☀️ Độ ẩm thấp: " + h + "%", "Độ ẩm đã tăng lên " + h + "%.");
    }
}
context.set("alertsV2", active);
if (!started.length && !cleared.length) return null;

// Ưu tiên tín hiệu lửa và khói trên màn hình khóa. Gộp các thay đổi cùng một mẫu.
const keys = ["flame", "smoke", "heat", "wet", "dry"].filter(key => active[key]);
const lines = keys.map(key => active[key]);
node.status(keys.length
    ? {fill: "red", shape: "dot", text: lines.join(" · ")}
    : {fill: "green", shape: "dot", text: "Đã hết cảnh báo"});
if (!keys.length) lines.push("✅ Đã hết các cảnh báo đang ghi nhận");
lines.push(...cleared);
lines.push(new Date().toLocaleString("vi-VN", {timeZone: "Asia/Ho_Chi_Minh"}));
return {payload: {chat_id: String(chatId), text: lines.join("\n")}};
