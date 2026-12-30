# Library modules inside XCLRDMSG.EXE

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
`SOURCE\SHARED\BTRV.C` and `SOURCE\XCLRDMSG\XCLRDMSG.C` (code at 002C2-00807, 1,349 bytes;
initialised data 2,101 bytes).

## Borland C++ 3.1 start-up object (C0S.OBJ)

1 module(s): 706 bytes of code, 170 bytes of initialised data, 128 bytes of uninitialised data and stack.

The 128 bytes in the BSS column are the start-up object's stack, which the EXE header sets up (it is not stored in the file).

| Module | Code in the load image | Code bytes | Data | BSS | Status |
|---|---|---|---|---|---|
| `c0.ASM` | 00000-002C2 | 706 | 170 | 128 | exact |

## Borland C++ 3.1 small-model run-time library (CS.LIB)

55 module(s): 8,184 bytes of code, 931 bytes of initialised data, 66 bytes of BSS.

| Module | Code in the load image | Code bytes | Data | BSS | Status |
|---|---|---|---|---|---|
| `ATEXIT` | 00807-0082B | 36 | 2 | 64 | exact |
| `CTYPE` |  | 0 | 257 | 0 | exact |
| `EXIT` | 0082B-008B4 | 137 | 6 | 0 | exact |
| `FILES` |  | 0 | 320 | 0 | exact |
| `FILES2` |  | 0 | 42 | 0 | exact |
| `HEAPLEN` |  | 0 | 2 | 0 | by layout |
| `IOERROR` | 008B4-008FF | 75 | 91 | 0 | exact |
| `ISATTY` | 008FF-00910 | 17 | 0 | 0 | exact |
| `LONGTOA` | 00910-009AA | 154 | 0 | 0 | exact |
| `LSEEK` | 009AA-009D3 | 41 | 0 | 0 | exact |
| `READA` | 009D3-00A00 | 45 | 0 | 0 | exact |
| `SEGREAD` | 00A00-00A15 | 21 | 0 | 0 | exact |
| `SETUPIO` | 00A15-00AB2 | 157 | 6 | 0 | exact |
| `STKLEN` |  | 0 | 2 | 0 | by layout |
| `TOUPPER` | 00AB2-00ADE | 44 | 0 | 0 | exact |
| `VPRINTER` | 00ADE-00FA9 | 1,227 | 103 | 0 | exact |
| `VRAM` | 00FA9-01048 | 159 | 0 | 0 | exact |
| `WSCROLL` |  | 0 | 2 | 0 | exact |
| `BRK` | 01048-010B7 | 111 | 0 | 0 | exact |
| `CLRSCR` | 010B7-010E0 | 41 | 0 | 0 | exact |
| `COLOR` | 010E0-0112C | 76 | 0 | 0 | exact |
| `CPRINTF` | 0112C-01275 | 329 | 0 | 0 | exact |
| `CPUTS` | 01275-0128A | 21 | 0 | 0 | exact |
| `CRTINIT` | 0128A-0142B | 417 | 28 | 0 | exact |
| `CVTFAK` | 0142B-0144A | 31 | 57 | 0 | exact |
| `GETCH` | 0144A-0149E | 84 | 0 | 0 | exact |
| `GOTOXY` | 0149E-014E7 | 73 | 0 | 0 | exact |
| `GPTEXT` | 014E7-0158F | 168 | 0 | 0 | exact |
| `INT86` | 0158F-01650 | 193 | 0 | 0 | exact |
| `KBHIT` | 01650-01662 | 18 | 2 | 0 | exact |
| `MOVETEXT` | 01662-016FF | 157 | 0 | 0 | exact |
| `NEARHEAP` | 016FF-01976 | 631 | 6 | 0 | exact |
| `PUTCH` | 01976-01989 | 19 | 0 | 0 | exact |
| `REALCVT` | 01989-0198D | 4 | 0 | 0 | exact |
| `SCREEN` | 0198D-01B4A | 445 | 0 | 0 | exact |
| `SCROLL` | 01B4A-01CC8 | 382 | 0 | 0 | exact |
| `WHEREXY` | 01CC8-01CF4 | 44 | 0 | 0 | exact |
| `EOF` | 01CF4-01D6B | 119 | 0 | 0 | exact |
| `FFLUSH` | 01D6B-01DE8 | 125 | 0 | 0 | exact |
| `FLUSHALL` | 01DE8-01E20 | 56 | 0 | 0 | exact |
| `FSEEK` | 01E20-01FA2 | 386 | 0 | 0 | exact |
| `GETC` | 01FA2-020E5 | 323 | 0 | 1 | exact |
| `GETS` | 020E5-0213E | 89 | 0 | 0 | exact |
| `MEMCPY` | 0213E-0215D | 31 | 0 | 0 | exact |
| `PRINTF` | 0215D-02174 | 23 | 0 | 0 | exact |
| `PUTC` | 02174-02458 | 740 | 1 | 1 | exact |
| `PUTS` | 02458-0249F | 71 | 0 | 0 | exact |
| `READ` | 0249F-02567 | 200 | 0 | 0 | exact |
| `SETVBUF` | 02567-02633 | 204 | 4 | 0 | exact |
| `STRCMP` | 02633-02662 | 47 | 0 | 0 | exact |
| `STRCPY` | 02662-02684 | 34 | 0 | 0 | exact |
| `STRLEN` | 02684-0269E | 26 | 0 | 0 | exact |
| `WRITE` | 0269E-027A4 | 262 | 0 | 0 | exact |
| `WRITEA` | 027A4-027DE | 58 | 0 | 0 | exact |
| `XFFLUSH` | 027DE-027FF | 33 | 0 | 0 | exact |
