const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const createAuth = require('./auth');

const userDir = process.env.IOT_NODE_RED_DIR || path.join(os.homedir(), '.node-red');
const local = path.join(userDir, 'settings.js');
const settings = fs.existsSync(local) ? require(local) : { flowFile: 'flows.json', functionExternalModules: true };
const auth = createAuth(userDir);
const dashboard = settings.dashboard || settings.ui || {};
const chain = (...handlers) => handlers.flat().filter(Boolean);
module.exports = {
    ...settings, userDir,
    functionGlobalContext: {
        ...settings.functionGlobalContext,
        notifications: require('./notifications')(process.env)
    },
    // The editor is for the local developer, not for LAN access.
    uiHost: '127.0.0.1',
    httpNodeAuth: chain(auth.router, settings.httpNodeAuth),
    dashboard: {
        ...dashboard,
        middleware: chain(auth.guard, dashboard.middleware),
        ioMiddleware: chain(auth.socketGuard, dashboard.ioMiddleware)
    }
};
