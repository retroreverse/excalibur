# Library modules inside XCLPLEDT.EXE

Every module that the linker copied into the program from Borland's start-up object and run-time
library, in link order, with where its code lies in the EXE's load image (the file offset is the
image offset plus 0x200) and how many bytes of initialised data and of uninitialised data (BSS,
which is not stored in the file) it contributes. All of these were identified by comparing the
library's own bytes with the EXE ("How the library code was identified" in `RECOVERY.md`).
Status: *exact* = the module's bytes, relocations and references all agree with the EXE at the
place where the search of the EXE found it (by its bytes, or, for a module of two bytes, by the
address at which library code that was already found refers to a name that the module defines);
*by layout* = the search did not place the module: it has no bytes to compare (empty, or only
uninitialised data) or only two, too few to search (`HEAPLEN` and `STKLEN`, which only the
start-up object refers to). Its place is where the start-up object's references to its name and
the linker's layout rules put it, and where it has bytes they equal the library's. `WSCROLL`
also holds two bytes and counts as exact because `CPRINTF`, found by its code, refers to
`__wscroll`, which fixed its address. `CRTINIT`'s 6-byte start-up record stands at the end of
the load image, which holds its first 4 bytes; they are equal too, so the module counts as
exact.

The program's own code and data are not listed here: they are the program's source files,
`SOURCE\SHARED\BTRV.C` and `SOURCE\XCLPLEDT\XCLPLEDT.C` (code at 002C2-0134C, 4,234 bytes;
initialised data 5,508 bytes).

## Borland C++ 3.1 start-up object (C0S.OBJ)

1 module(s): 706 bytes of code, 170 bytes of initialised data, 128 bytes of uninitialised data and stack.

The 128 bytes in the BSS column are the start-up object's stack, which the EXE header sets up (it is not stored in the file).

| Module | Code in the load image | Code bytes | Data | BSS | Status |
|---|---|---|---|---|---|
| `c0.ASM` | 00000-002C2 | 706 | 170 | 128 | exact |

## Borland C++ 3.1 small-model run-time library (CS.LIB)

57 module(s): 8,336 bytes of code, 931 bytes of initialised data, 66 bytes of BSS.

| Module | Code in the load image | Code bytes | Data | BSS | Status |
|---|---|---|---|---|---|
| `ATEXIT` | 0134C-01370 | 36 | 2 | 64 | exact |
| `CTYPE` |  | 0 | 257 | 0 | exact |
| `EXIT` | 01370-013F9 | 137 | 6 | 0 | exact |
| `FILES` |  | 0 | 320 | 0 | exact |
| `FILES2` |  | 0 | 42 | 0 | exact |
| `HEAPLEN` |  | 0 | 2 | 0 | by layout |
| `IOERROR` | 013F9-01444 | 75 | 91 | 0 | exact |
| `ISATTY` | 01444-01455 | 17 | 0 | 0 | exact |
| `LONGTOA` | 01455-014EF | 154 | 0 | 0 | exact |
| `LSEEK` | 014EF-01518 | 41 | 0 | 0 | exact |
| `N_SCOPY` | 01518-01534 | 28 | 0 | 0 | exact |
| `READA` | 01534-01561 | 45 | 0 | 0 | exact |
| `SEGREAD` | 01561-01576 | 21 | 0 | 0 | exact |
| `SETUPIO` | 01576-01613 | 157 | 6 | 0 | exact |
| `STKLEN` |  | 0 | 2 | 0 | by layout |
| `TOUPPER` | 01613-0163F | 44 | 0 | 0 | exact |
| `VPRINTER` | 0163F-01B0A | 1,227 | 103 | 0 | exact |
| `VRAM` | 01B0A-01BA9 | 159 | 0 | 0 | exact |
| `WSCROLL` |  | 0 | 2 | 0 | exact |
| `BRK` | 01BA9-01C18 | 111 | 0 | 0 | exact |
| `CLRSCR` | 01C18-01C41 | 41 | 0 | 0 | exact |
| `COLOR` | 01C41-01C8D | 76 | 0 | 0 | exact |
| `CPRINTF` | 01C8D-01DD6 | 329 | 0 | 0 | exact |
| `CPUTS` | 01DD6-01DEB | 21 | 0 | 0 | exact |
| `CRTINIT` | 01DEB-01F8C | 417 | 28 | 0 | exact |
| `CVTFAK` | 01F8C-01FAB | 31 | 57 | 0 | exact |
| `GETCH` | 01FAB-01FFF | 84 | 0 | 0 | exact |
| `GOTOXY` | 01FFF-02048 | 73 | 0 | 0 | exact |
| `GPTEXT` | 02048-020F0 | 168 | 0 | 0 | exact |
| `INT86` | 020F0-021B1 | 193 | 0 | 0 | exact |
| `KBHIT` | 021B1-021C3 | 18 | 2 | 0 | exact |
| `MOVETEXT` | 021C3-02260 | 157 | 0 | 0 | exact |
| `NEARHEAP` | 02260-024D7 | 631 | 6 | 0 | exact |
| `PUTCH` | 024D7-024EA | 19 | 0 | 0 | exact |
| `REALCVT` | 024EA-024EE | 4 | 0 | 0 | exact |
| `SCREEN` | 024EE-026AB | 445 | 0 | 0 | exact |
| `SCROLL` | 026AB-02829 | 382 | 0 | 0 | exact |
| `WHEREXY` | 02829-02855 | 44 | 0 | 0 | exact |
| `ATOL` | 02855-028D1 | 124 | 0 | 0 | exact |
| `EOF` | 028D1-02948 | 119 | 0 | 0 | exact |
| `FFLUSH` | 02948-029C5 | 125 | 0 | 0 | exact |
| `FLUSHALL` | 029C5-029FD | 56 | 0 | 0 | exact |
| `FSEEK` | 029FD-02B7F | 386 | 0 | 0 | exact |
| `GETC` | 02B7F-02CC2 | 323 | 0 | 1 | exact |
| `GETS` | 02CC2-02D1B | 89 | 0 | 0 | exact |
| `MEMCPY` | 02D1B-02D3A | 31 | 0 | 0 | exact |
| `PRINTF` | 02D3A-02D51 | 23 | 0 | 0 | exact |
| `PUTC` | 02D51-03035 | 740 | 1 | 1 | exact |
| `PUTS` | 03035-0307C | 71 | 0 | 0 | exact |
| `READ` | 0307C-03144 | 200 | 0 | 0 | exact |
| `SETVBUF` | 03144-03210 | 204 | 4 | 0 | exact |
| `STRCMP` | 03210-0323F | 47 | 0 | 0 | exact |
| `STRCPY` | 0323F-03261 | 34 | 0 | 0 | exact |
| `STRLEN` | 03261-0327B | 26 | 0 | 0 | exact |
| `WRITE` | 0327B-03381 | 262 | 0 | 0 | exact |
| `WRITEA` | 03381-033BB | 58 | 0 | 0 | exact |
| `XFFLUSH` | 033BB-033DC | 33 | 0 | 0 | exact |
