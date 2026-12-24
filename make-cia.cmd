@echo off
rem make-cia DISC_IMAGE [EUROPEAN_DISC_IMAGE] [--server HOST[:PORT]] [--single]: your own disc of Skies of Arcadia
rem Legends (USA; ISO, RVZ, GCM, CISO...) made into the installable program and data for the New 3DS in build\cia; with
rem your European disc too, also its languages (French, German, Spanish), in soal-lang.cia. --server is the harbour
rem where captains meet for a naval battle over the internet (README.md, "Your own harbour"); without one the game
rem shows its harbour room closed. Windows; on Linux and macOS, make-cia.sh.
rem
rem Needs Docker Desktop (docker.com) running, and nothing else: the tools are an image of their own
rem (tools\docker\Dockerfile), built at the first run, and the program is built in a volume of its own
rem (soal-3ds-work), kept for later runs, which make again only what changed. tools\3ds\make_cia.sh does the work;
rem README.md says more.
setlocal
set "repo=%~dp0"
set "repo=%repo:~0,-1%"
set "single=0"
set "image="
set "europe="
set "server="
:next
if "%~1"=="" goto arguments
if /i "%~1"=="--single" goto single
if /i "%~1"=="--server" goto server
set "bad=%~1"
if "%bad:~0,2%"=="--" goto option
if not defined image goto image
if defined europe goto spaces
set "europe=%~f1"
set "europe_kind=%~x1"
shift /1
goto next
:image
set "image=%~f1"
set "image_kind=%~x1"
shift /1
goto next
:single
set "single=1"
shift /1
goto next
:server
if "%~2"=="" goto address
set "server=%~2"
shift /1
shift /1
goto next
:arguments
if not defined image goto usage
if not defined europe goto first
if not exist "%europe%" goto europe_missing
set "bad=%europe%"
if exist "%europe%\*" goto folder
if /i "%europe_kind%"==".zip" goto archive
if /i "%europe_kind%"==".7z" goto archive
if /i "%europe_kind%"==".rar" goto archive
:first
set "bad=%image%"
if exist "%image%\*" goto folder
if not exist "%image%" goto missing
if /i "%image_kind%"==".zip" goto archive
if /i "%image_kind%"==".7z" goto archive
if /i "%image_kind%"==".rar" goto archive
set "engine=docker"
where docker >nul 2>nul || set "engine=podman"
where %engine% >nul 2>nul || (echo make-cia needs Docker Desktop, docker.com & exit /b 1)
%engine% build --platform linux/amd64 -t soal-3ds-tools "%repo%\tools\docker" || exit /b 1
if defined europe goto languages
%engine% run --rm --platform linux/amd64 -e SOAL_SINGLE=%single% -e "SOAL_SERVER=%server%" -v "%repo%:/repo" -v "%image%:/disc/image:ro" -v soal-3ds-work:/work soal-3ds-tools
exit /b %errorlevel%
:languages
%engine% run --rm --platform linux/amd64 -e SOAL_SINGLE=%single% -e "SOAL_SERVER=%server%" -v "%repo%:/repo" -v "%image%:/disc/image:ro" -v "%europe%:/disc/europe:ro" -v soal-3ds-work:/work soal-3ds-tools
exit /b %errorlevel%
:option
echo make-cia: there is no option %bad%
goto usage
:address
echo make-cia: --server needs an address: HOST or HOST:PORT
goto usage
:spaces
echo make-cia: put each disc image's path in double quotes: without them a path with spaces is cut at the first one.
goto usage
:europe_missing
echo make-cia: there is no file "%europe%".
echo If it is part of the first image's path, put that path in double quotes.
goto usage
:folder
echo make-cia: "%bad%" is a folder: give the disc image in it.
goto usage
:missing
echo make-cia: there is no file "%image%".
echo Check the name: Windows hides the extension (.rvz, .iso...), and an image in a ZIP must be unpacked first.
goto usage
:archive
echo make-cia: "%bad%" is an archive: unpack it first and give the disc image in it (.rvz, .iso...).
goto usage
:usage
echo usage: make-cia DISC_IMAGE [EUROPEAN_DISC_IMAGE] [--server HOST[:PORT]] [--single]
echo for example: .\make-cia.cmd "C:\Users\you\Downloads\Skies of Arcadia Legends (USA).rvz"
echo With your European disc too, for its languages:
echo .\make-cia.cmd "C:\...\Skies of Arcadia Legends (USA).rvz" "C:\...\Skies of Arcadia Legends (Europe).rvz"
echo In File Explorer, right-click the image and choose "Copy as path", then paste it after the command.
exit /b 1
