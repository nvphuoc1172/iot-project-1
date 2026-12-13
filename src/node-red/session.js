// Loaded only in the dashboard, outside the Node-RED editor.
(() => {
    const form = document.createElement('form');
    form.action = '/account/logout';
    form.method = 'post';
    form.style.cssText = 'position:fixed;right:12px;top:10px;z-index:2000';
    const button = document.createElement('button');
    button.type = 'submit';
    button.textContent = 'Đăng xuất';
    button.style.cssText = 'background:white;color:#14527a;border:1px solid #a7bfcd;border-radius:8px;padding:7px 14px;font:600 14px system-ui;cursor:pointer';
    form.append(button);
    document.body.append(form);

    const channel = new BroadcastChannel('iot-account');
    const leave = () => location.replace('/account');
    channel.onmessage = leave;
    form.addEventListener('submit', async event => {
        event.preventDefault();
        button.disabled = true;
        try {
            const res = await fetch(form.action, { method: 'POST', redirect: 'manual' });
            if (res.type !== 'opaqueredirect') throw Error('Logout failed');
            channel.postMessage('logout');
            leave();
        } catch {
            button.disabled = false;
            button.textContent = 'Thử đăng xuất lại';
        }
    });
    let expiry;
    async function check() {
        try {
            const res = await fetch('/account/session', { cache: 'no-store' });
            if (!res.ok) return leave();
            const { until } = await res.json();
            clearTimeout(expiry);
            expiry = setTimeout(leave, Math.max(0, until - Date.now() + 100));
        } catch {
            // Re-check after reconnecting to the local server.
        }
    }
    window.addEventListener('pageshow', check);
    window.addEventListener('focus', check);
    setInterval(check, 30000);
})();
