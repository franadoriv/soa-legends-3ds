@echo off
rem make-cia DISC_IMAGE: your own disc of Skies of Arcadia Legends (USA; ISO, RVZ, GCM, CISO...) made into the
rem installable program and data for the New 3DS in build\cia. Windows; on Linux and macOS, make-cia.sh.
rem
rem Needs Docker Desktop (docker.com) running, and nothing else: the tools are an image of their own
rem (tools\docker\Dockerfile), built at the first run, and the program is built in a volume of its own
rem (soal-3ds-work), kept for later runs, which make again only what changed. tools\3ds\make_cia.sh does the work;
rem README.md says more.
setlocal
set "repo=%~dp0"
set "repo=%repo:~0,-1%"
if "%~1"=="" goto usage
set "single=0"
if /i "%~2"=="--single" set "single=1"
if not "%~2"=="" if "%single%"=="0" goto spaces
if not "%~3"=="" goto usage
set "image=%~f1"
if exist "%image%\*" goto folder
if not exist "%image%" goto missing
if /i "%~x1"==".zip" goto archive
if /i "%~x1"==".7z" goto archive
if /i "%~x1"==".rar" goto archive
set "engine=docker"
where docker >nul 2>nul || set "engine=podman"
where %engine% >nul 2>nul || (echo make-cia needs Docker Desktop, docker.com & exit /b 1)
%engine% build --platform linux/amd64 -t soal-3ds-tools "%repo%\tools\docker" || exit /b 1
%engine% run --rm --platform linux/amd64 -e SOAL_SINGLE=%single% -v "%repo%:/repo" -v "%image%:/disc/image:ro" -v soal-3ds-work:/work soal-3ds-tools
exit /b %errorlevel%
:spaces
echo make-cia: put the disc image's path in double quotes: without them a path with spaces is cut at the first one.
goto usage
:folder
echo make-cia: "%image%" is a folder: give the disc image in it.
goto usage
:missing
echo make-cia: there is no file "%image%".
echo Check the name: Windows hides the extension (.rvz, .iso...), and an image in a ZIP must be unpacked first.
goto usage
:archive
echo make-cia: "%image%" is an archive: unpack it first and give the disc image in it (.rvz, .iso...).
goto usage
:usage
echo usage: make-cia DISC_IMAGE [--single]
echo for example: .\make-cia.cmd "C:\Users\you\Downloads\Skies of Arcadia Legends (USA).rvz"
echo In File Explorer, right-click the image and choose "Copy as path", then paste it after the command.
exit /b 1
