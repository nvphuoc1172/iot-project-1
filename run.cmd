@echo off
setlocal
cd /d "%~dp0" || exit /b 1
where npm.cmd >nul 2>&1 || goto :neednode
node -e "const [major,minor]=process.versions.node.split('.').map(Number);process.exit(major>22 || (major===22 && minor>=9) ? 0 : 1)" || goto :neednode

rem Check the port before touching dependencies of a running instance.
node -e "const s=require('net').createServer();s.on('error',e=>{console.error(e.code,'localhost:1880 - Check the running Node-RED instance.');process.exitCode=1});s.listen(1880,'127.0.0.1',()=>s.close())" || exit /b 1

set "IOT_NODE_RED_DIR=%CD%\.node-red-local\team"
if not exist "%IOT_NODE_RED_DIR%\" mkdir "%IOT_NODE_RED_DIR%"
if not exist "%IOT_NODE_RED_DIR%\" exit /b 1
set "SOURCE=src\node-red\json\flows.json"
set "TARGET=%IOT_NODE_RED_DIR%\flows.json"
node -e "JSON.parse(require('fs').readFileSync(process.env.SOURCE,'utf8'))" || exit /b 1

rem Reinstall on a fresh checkout or when Node or the dependency files change.
set "STAMP=node_modules\.iot-install"
set "HASH="
for /f %%H in ('node -e "const fs=require('fs');const h=require('crypto').createHash('sha256');for(const f of ['package.json','package-lock.json']) h.update(fs.readFileSync(f));console.log(h.update(process.version+process.arch).digest('hex'))"') do set "HASH=%%H"
if not defined HASH exit /b 1
if not exist "%STAMP%" goto :install
findstr /x "%HASH%" "%STAMP%" >nul || goto :install
call npm.cmd ls --depth=0 >nul 2>&1 || goto :install
node -e "require('sqlite3')" >nul 2>&1 && goto :flows

:install
echo Installing project dependencies...
call npm.cmd ci --no-audit --no-fund || exit /b 1
node -e "require('sqlite3')" || exit /b 1
>"%STAMP%" echo %HASH%

:flows
rem Keep local deployments and encrypted credentials across restarts.
if not exist "%TARGET%" (
    copy /b "%SOURCE%" "%TARGET%" >nul || exit /b 1
) else (
    node src\node-red\upgrade-email.js "%TARGET%" || exit /b 1
    fc /b "%SOURCE%" "%TARGET%" >nul || echo Local flows differ from the repo. Keeping "%TARGET%".
)
if not exist ".env" echo No .env file. Configure external services separately.
echo Editor: http://localhost:1880/
echo Login:  http://localhost:1880/account
echo Stop with Ctrl+C.
call npm.cmd start
exit /b %errorlevel%

:neednode
echo Install Node.js 24 LTS with npm, then reopen the terminal and run this script again.
exit /b 1
