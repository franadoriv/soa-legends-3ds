@echo off
rem make-cia DISC_IMAGE: your own disc of Skies of Arcadia Legends (USA; ISO, RVZ, GCM, CISO...) made into the
rem installable title for the New 3DS, build\cia\soal.cia. Windows; on Linux and macOS, make-cia.sh.
rem
rem Needs Docker Desktop (docker.com) running, and nothing else: the tools are an image of their own
rem (tools\docker\Dockerfile), built at the first run, and the program is built in a volume of its own
rem (soal-3ds-work), kept for later runs, which make again only what changed. tools\3ds\make_cia.sh does the work;
rem README.md says more.
setlocal
set "repo=%~dp0"
set "repo=%repo:~0,-1%"
if "%~1"=="" goto usage
if not exist "%~f1" goto usage
set "engine=docker"
where docker >nul 2>nul || set "engine=podman"
where %engine% >nul 2>nul || (echo make-cia needs Docker Desktop, docker.com & exit /b 1)
%engine% build --platform linux/amd64 -t soal-3ds-tools "%repo%\tools\docker" || exit /b 1
%engine% run --rm --platform linux/amd64 -v "%repo%:/repo" -v "%~f1:/disc/image:ro" -v soal-3ds-work:/work soal-3ds-tools
exit /b %errorlevel%
:usage
echo usage: make-cia DISC_IMAGE
exit /b 1
