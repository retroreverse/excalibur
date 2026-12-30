@echo off
rem BUILD.BAT  build XCLIBUR.DLL (the game module 1.9.2) from the source of this folder and of
rem ..\SHARED (the files the programs of the suite share).
rem Needs Borland C++ 3.1 (BCC.EXE, TLINK.EXE 5.1 and IMPLIB.EXE 1.0 of BORLANDC\BIN on the PATH, with
rem TURBOC.CFG naming its include and library directories, and MATHH.LIB of BORLANDC\LIB), the Phar Lap
rem 286 DOS-Extender SDK (RUN286: C0PHDLL.OBJ, FPDMY.OBJ, PHAPI.LIB, BCH286.LIB, the headers) and the
rem SDK headers of WGSERV (GCOMM.H, MAJORBBS.H) with its XLTENV.EXE, as the Developer's Guide Rev 6.2
rem sets them up.
rem Run it in this folder, or let ..\BUILD.BAT run it.  Output: XCLIBUR.DLL and XCLIBUR.MAP here,
rem objects and import libraries in OBJ\.
if "%MBBS%"=="" set MBBS=C:\WGSERV
if "%PHARLAP%"=="" set PHARLAP=C:\RUN286
if not exist OBJ\NUL md OBJ
rem every file is compiled with the options of MAKDLL.CFG (this folder); -n puts the objects in OBJ
bcc @MAKDLL.CFG -I.;..\SHARED;%PHARLAP%\INC;%MBBS%\SRC;%MBBS% -nOBJ XCLIBUR.C
if errorlevel 1 goto failed
bcc @MAKDLL.CFG -I.;..\SHARED;%PHARLAP%\INC;%MBBS%\SRC;%MBBS% -nOBJ XCLTRAVL.C
if errorlevel 1 goto failed
bcc @MAKDLL.CFG -I.;..\SHARED;%PHARLAP%\INC;%MBBS%\SRC;%MBBS% -nOBJ XCLTAXES.C
if errorlevel 1 goto failed
rem the import library of a kernel DLL, made from its DEF
implib OBJ\GALIMP.LIB MAJORBBS.DEF
if errorlevel 1 goto failed
rem the import library of a kernel DLL, made from its DEF
implib OBJ\MSGIMP.LIB GALMSG.DEF
if errorlevel 1 goto failed
rem the import library of a kernel DLL, made from its DEF
implib OBJ\GSBLIMP.LIB GALGSBL.DEF
if errorlevel 1 goto failed
rem the link file names the objects in the original DLL's segment order
%MBBS%\SRC\XLTENV BUILD.LNK OBJ\TMPFIL.LNK
if errorlevel 1 goto failed
cd OBJ
tlink @TMPFIL.LNK
if errorlevel 1 goto failedlink
cd ..
echo XCLIBUR.DLL built.
goto end
:failedlink
cd ..
:failed
echo BUILD FAILED.
:end
