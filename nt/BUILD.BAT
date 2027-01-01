@echo off
rem Native Windows Borland C++ 5.0 (BCC32 + TLINK32) build for XCLIBUR.DLL (Worldgroup 3.x NT)
if "%BC5%"=="" set BC5=C:\BC5
if "%WGDEV%"=="" set WGDEV=C:\WGDEV
if not exist obj mkdir obj
if not exist out mkdir out
set CFLAGS=-c -3 -Od -k- -a4 -WM -D_RTLDLL -K -w- -DGCWINNT -DSTATIC=static -Dbtvblk=dfablk -DBTVFILE=DFAFILE -DMSGFILE=HMCVFILE -Dfar= -D_far= -D__far= -Dnear= -Dhuge=
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\dos\SOURCE\XCLIBUR -I..\dos\SOURCE\SHARED -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\XCLIBUR.obj ..\dos\SOURCE\XCLIBUR\XCLIBUR.C
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\dos\SOURCE\XCLIBUR -I..\dos\SOURCE\SHARED -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\XCLTRAVL.obj ..\dos\SOURCE\XCLIBUR\XCLTRAVL.C
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\dos\SOURCE\XCLIBUR -I..\dos\SOURCE\SHARED -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\XCLTAXES.obj ..\dos\SOURCE\XCLIBUR\XCLTAXES.C
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\dos\SOURCE\XCLIBUR -I..\dos\SOURCE\SHARED -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\wg3_compat.obj wg3_compat.c
if errorlevel 1 exit /b 1
%BC5%\BIN\TLINK32 -V3.10 -Tpd -ap -m -s -L%BC5%\LIB %BC5%\LIB\C0D32.OBJ obj\XCLIBUR.obj+obj\XCLTRAVL.obj+obj\XCLTAXES.obj+obj\wg3_compat.obj,out\XCLIBUR.DLL,out\XCLIBUR.MAP,%BC5%\LIB\CW32MTI.LIB+%BC5%\LIB\IMPORT32.LIB+%WGDEV%\LIB\wgserver.lib+%WGDEV%\LIB\galgsbl.lib+%WGDEV%\LIB\galme.lib,XCLIBUR.DEF
if errorlevel 1 exit /b 1
if exist XCLIBUR.MSG %WGDEV%\BIN\WGSMSX.EXE XCLIBUR.MSG
if exist XCLIBRSA.MSG %WGDEV%\BIN\WGSMSX.EXE XCLIBRSA.MSG
echo Built out\XCLIBUR.DLL
