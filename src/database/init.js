const fs = require('node:fs');
const path = require('node:path');
const sqlite3 = require('sqlite3');

const schema = fs.readFileSync(path.join(__dirname, 'init.sql'), 'utf8');
const db = new sqlite3.Database(path.join(__dirname, 'users.db'));
db.exec(schema, error => {
    db.close(closeError => {
        if (error || closeError) throw error || closeError;
        console.log('SQLite ready: src/database/users.db');
    });
});
