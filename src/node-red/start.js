const fs = require('node:fs');
const path = require('node:path');

// Load local .env at repo root (ignored by Git) so Node-RED can read API keys and SMTP credentials via env.get().
const envPath = path.resolve(__dirname, '../../.env');
if (fs.existsSync(envPath) && typeof process.loadEnvFile === 'function') {
  process.loadEnvFile(envPath);
}

// Resolve per-checkout SQLite and settings files while retaining Node-RED's default userDir.
process.env.IOT_USERS_DB = path.resolve(__dirname, '../database/users.db');
process.env.IOT_SETTINGS_FILE = path.resolve(__dirname, '../database/settings.json');
process.argv.push('--settings', path.join(__dirname, 'settings.js'));
require('node-red/red.js');
