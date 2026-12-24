@echo off
rem harbour [--port N]: a harbour of your own for the naval battles, on this computer, open while this window is. Two
rem captains whose games know its address meet in it over the internet (README.md, "Your own harbour").
rem harbour --cloud: the same harbour on your own free Cloudflare account instead, always open, nothing to keep running.
rem
rem The first needs Python 3.8 or later, or else Docker Desktop running; the second Node.js. Windows may ask once
rem whether Python or Docker may take connections: allow it. Windows; on Linux and macOS, harbour.sh.
setlocal
set "repo=%~dp0"
set "repo=%repo:~0,-1%"
set "port=7465"
if "%~1"=="" goto here
if /i "%~1"=="--cloud" goto cloud
if /i not "%~1"=="--port" goto usage
if "%~2"=="" goto usage
set "port=%~2"
for /f "delims=0123456789" %%c in ("%port%") do goto usage
:here
set "python="
for %%p in ("py -3" "python" "python3") do if not defined python %%~p -c "import sys; sys.exit(sys.version_info < (3, 8))" >nul 2>nul && set "python=%%~p"
if not defined python goto docker
%python% "%repo%\tools\naval\relay.py" --port %port% --stun-port 0 --where
exit /b %errorlevel%
:docker
where docker >nul 2>nul || (echo harbour needs Python 3.8 or later, python.org, or Docker Desktop & exit /b 1)
set "lan="
for /f %%a in ('powershell -NoProfile -Command "(Get-NetIPConfiguration | Where-Object IPv4DefaultGateway | Select-Object -First 1).IPv4Address.IPAddress"') do set "lan=%%a"
docker run --rm --init -it -p %port%:%port% -v "%repo%\tools\naval:/harbour:ro" python:3-alpine python -u /harbour/relay.py --port %port% --stun-port 0 --where --lan "%lan%"
exit /b %errorlevel%
:cloud
where npx >nul 2>nul || (echo harbour --cloud needs Node.js, nodejs.org & exit /b 1)
echo Your browser may open, to sign in to Cloudflare. The free plan is enough and asks for no card.
set "WRANGLER_SEND_METRICS=false"
pushd "%repo%\tools\naval\worker"
call npx --yes wrangler@4 deploy
set "result=%errorlevel%"
popd
if not "%result%"=="0" exit /b %result%
echo.
echo That https://...workers.dev address is your harbour: give it to make-cia with --server (README.md).
exit /b 0
:usage
echo usage: harbour [--port N]      a harbour on this computer
echo        harbour --cloud         a harbour on your free Cloudflare account
exit /b 1
