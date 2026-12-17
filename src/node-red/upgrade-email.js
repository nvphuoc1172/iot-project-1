// Upgrade only the unmodified email/settings nodes from the original team flow.
const fs = require('node:fs');
const crypto = require('node:crypto');
const target = process.argv[2];
const current = JSON.parse(fs.readFileSync(target, 'utf8'));
const source = require('./json/flows.json');
const ids = ['191db196d544ba87','57d514d14ef90813','b6c62287088f2ef5',
    '346b1683e9b8ab1c','4109c36b3f790c29','10554b430e3b7753'];
const previous = ids.map(id => current.find(n => n.id === id));
const hash = crypto.createHash('sha256').update(JSON.stringify(previous)).digest('hex');
if (hash === '37b7167a067e91a24c5d4a5130821d29e815a4d64d86c53092f4750425ed7523') {
    const next = current.map(n => {
        if (!ids.includes(n.id)) return n;
        const replacement = source.find(item => item.id === n.id);
        if (!replacement) throw Error('Missing email node ' + n.id);
        return replacement;
    });
    fs.copyFileSync(target, target + '.before-email-' + Date.now());
    fs.writeFileSync(target + '.tmp', JSON.stringify(next, null, 4) + '\n');
    fs.renameSync(target + '.tmp', target);
    console.log('Updated Gmail and Settings nodes. Original flow backed up.');
} else if (previous[1]?.type === 'e-mail') {
    console.warn('Custom email flow detected. Skipping automatic Gmail upgrade.');
}
