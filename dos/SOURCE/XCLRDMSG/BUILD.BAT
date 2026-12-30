@echo off
rem BUILD.BAT  build XCLRDMSG.EXE (the message reader 1.9.2) from the source of this folder and of
rem ..\SHARED (the files the programs of the suite share).
rem Needs Borland C++ 3.1 (BCC.EXE and TLINK.EXE of BORLANDC\BIN on the PATH, with TURBOC.CFG
rem naming its include and library directories, and its small-model start-up object C0S.OBJ and
rem library CS.LIB).
rem Run it in this folder, or let ..\BUILD.BAT run it.  Output: XCLRDMSG.EXE here,
rem the objects and libraries in OBJ\.
if not exist OBJ\NUL md OBJ
rem every file is compiled with the options -ms -c; -n puts the objects in OBJ
rem BTRV.C is shared: one copy in ..\SHARED
bcc -ms -c -I.;..\SHARED -nOBJ ..\SHARED\BTRV.C
if errorlevel 1 goto failed
bcc -ms -c -I.;..\SHARED -nOBJ XCLRDMSG.C
if errorlevel 1 goto failed
rem the link file names the objects in the original program's segment order
cd OBJ
tlink @..\BUILD.LNK
if errorlevel 1 goto failedlink
cd ..
echo XCLRDMSG.EXE built.
goto end
:failedlink
cd ..
:failed
echo BUILD FAILED.
:end
