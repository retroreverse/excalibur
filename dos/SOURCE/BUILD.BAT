@echo off
rem BUILD.BAT  build the programs of Excalibur! 1.9.2 from the one source tree.
rem   BUILD            builds every program, in this order: XCLIBUR, XCLPLEDT, XCLRDMSG
rem   BUILD name       builds one program; name is the name of its folder
rem Each program's own BUILD.BAT (in its folder) does the work and needs nothing that the
rem build of another program makes, so a program can be built alone.  Stops at the first
rem error.  Needs the environment that the package's README.md describes.  Run it in the
rem folder that holds it.
if "%MBBS%"=="" set MBBS=C:\WGSERV
if "%PHARLAP%"=="" set PHARLAP=C:\RUN286
if "%1"=="XCLIBUR" goto xclibur
if "%1"=="xclibur" goto xclibur
if "%1"=="XCLPLEDT" goto xclpledt
if "%1"=="xclpledt" goto xclpledt
if "%1"=="XCLRDMSG" goto xclrdmsg
if "%1"=="xclrdmsg" goto xclrdmsg
if not "%1"=="" goto usage
:xclibur
echo == XCLIBUR: XCLIBUR.DLL (the game module 1.9.2)
cd XCLIBUR
if exist XCLIBUR.DLL del XCLIBUR.DLL
if exist XCLIBUR.MAP del XCLIBUR.MAP
call BUILD.BAT
cd ..
if not exist XCLIBUR\XCLIBUR.DLL goto failed
echo built: XCLIBUR\XCLIBUR.DLL
if not "%1"=="" goto done
:xclpledt
echo == XCLPLEDT: XCLPLEDT.EXE (the player editor 1.9.2)
cd XCLPLEDT
if exist XCLPLEDT.EXE del XCLPLEDT.EXE
call BUILD.BAT
cd ..
if not exist XCLPLEDT\XCLPLEDT.EXE goto failed
echo built: XCLPLEDT\XCLPLEDT.EXE
if not "%1"=="" goto done
:xclrdmsg
echo == XCLRDMSG: XCLRDMSG.EXE (the message reader 1.9.2)
cd XCLRDMSG
if exist XCLRDMSG.EXE del XCLRDMSG.EXE
call BUILD.BAT
cd ..
if not exist XCLRDMSG\XCLRDMSG.EXE goto failed
echo built: XCLRDMSG\XCLRDMSG.EXE
if not "%1"=="" goto done
:done
echo.
if "%1"=="" echo All programs built: XCLIBUR.DLL, XCLPLEDT.EXE, XCLRDMSG.EXE
if not "%1"=="" echo Built: %1
goto end
:usage
echo Unknown program "%1".  Use BUILD, or BUILD with one of: XCLIBUR XCLPLEDT XCLRDMSG
goto end
:failed
echo.
echo BUILD STOPPED: the program above was not built.
:end
