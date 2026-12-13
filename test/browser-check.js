const { chromium } = require('playwright');
const assert = require('node:assert/strict');

module.exports = async function checkBrowser(origin, account) {
    const browser = await chromium.launch({ channel: 'chrome', headless: true });
    try {
        const context = await browser.newContext();
        const page = await context.newPage();
        const otherTab = await context.newPage();
        const guest = await browser.newPage();
        for (const p of [page, otherTab, guest]) p.setDefaultTimeout(8000);
        await page.goto(origin + '/dashboard/overview');
        assert.equal(page.url(), origin + '/account');
        await page.click('a[href="/account/register"]');
        const email = 'chrome@example.test';
        await page.fill('[name=email]', email);
        await page.fill('[name=password]', account.password);
        await page.fill('[name=confirmPassword]', account.password);
        await page.click('button');
        await page.getByText('Đã tạo tài khoản.', { exact: false }).waitFor();
        await page.fill('[name=email]', email);
        await page.fill('[name=password]', account.password);
        await page.click('button');
        await page.waitForURL('**/dashboard/overview');
        await page.getByText('Overview', { exact: true }).first().waitFor();
        await page.reload();
        await page.getByText('Overview', { exact: true }).first().waitFor();
        await guest.goto(origin + '/dashboard/history');
        assert.equal(guest.url(), origin + '/account');
        await otherTab.goto(origin + '/dashboard/history');
        await otherTab.getByText('Đăng xuất', { exact: true }).waitFor();
        await page.getByText('Đăng xuất', { exact: true }).click();
        await page.waitForURL('**/account');
        await otherTab.waitForURL('**/account');
        await page.goto(origin + '/dashboard/overview');
        assert.equal(page.url(), origin + '/account');
    } finally {
        await browser.close();
    }
};
