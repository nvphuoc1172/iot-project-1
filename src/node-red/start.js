const path = require('node:path');

// Resolve the SQLite file per checkout while retaining Node-RED's default userDir.
process.env.IOT_USERS_DB = path.resolve(__dirname, '../database/users.db');
process.argv.push('--settings', path.join(__dirname, 'settings.js'));
require('node-red/red.js');
