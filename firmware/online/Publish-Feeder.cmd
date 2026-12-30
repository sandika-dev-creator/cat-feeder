@echo off
setlocal
cd /d "%~dp0"
set "WRANGLER_HIDE_BANNER=true"
set "W=npx.cmd --yes wrangler@4.177.0"
node test.mjs || goto failed
call %W% deploy --dry-run || goto failed
if /i "%~1"=="check" exit /b 0
echo Sign in to Cloudflare to publish rezukhie-feeder.
call %W% login --scopes account:read user:read workers_scripts:write || goto failed
call %W% deploy || goto failed
echo Keep the workers.dev URL printed above.
echo First setup only. Replacing keys disconnects previously paired devices.
choice /c YN /m "Generate and install a new private pair of feeder keys"
if errorlevel 2 goto done
node provision.mjs || goto failed
:done
pause
exit /b 0
:failed
echo Setup stopped. Check the message above.
pause
exit /b 1
