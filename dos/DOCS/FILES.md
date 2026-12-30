# Source files

Every file of the source tree, grouped by folder.  Within a program's folder the sources follow
the link order (the order of the code segments in the program), then the headers, the compiler
options, the definition file and the build files.  Code that more than one program links is
in `SOURCE\SHARED`.  Where a file has a box comment at its head, the text below is its
description.

## SOURCE

### BUILD.BAT

Builds all three programs in order (XCLIBUR, XCLPLEDT, XCLRDMSG), or the one named on its command line (`BUILD XCLRDMSG`, in capital or small letters). It sets `MBBS` to `C:\WGSERV` and `PHARLAP` to `C:\RUN286` when they are empty. For each program it changes into the program's folder, deletes the old program (and the game module's map), runs that folder's BUILD.BAT, and stops at the first error with `BUILD STOPPED`. No program needs another one built first. Run it in this folder with the environment that README.md describes.

## SOURCE\SHARED (shared)

### BTRV.C

The C interface to the Btrieve record manager, the one function BTRV that every Btrieve call of the two utilities goes through: the player editor XCLPLEDT (open, stat, get, update, delete and close of the player file XCLPLYRS.DAT) and the message reader XCLRDMSG (open, stat, get, delete and close of the message file XCLMSGS.DAT) link this one text.  It talks to the single-user record manager through DOS interrupt 7Bh, or to the multi-user one through interrupt 2Fh, whichever is loaded.  The game module does not use it: it calls the Btrieve routines of the BBS. The original's file name is not known; BTRV.C is a chosen name.

### BTRV.H

The Btrieve record manager's C interface of the two utilities (the function BTRV of BTRV.C, which the player editor XCLPLEDT and the message reader XCLRDMSG link): its prototype, and the layout of the stat buffer that both programs ask for with operation 15. XCLPLEDT.H and XCLRDMSG.H include it.

### XCLRECS.H

The records of the game files that more than one program of Excalibur! reads: the player record of XCLPLYRS.DAT (the game module and the player editor XCLPLEDT) and the message record of XCLMSGS.DAT (the game module and the message reader XCLRDMSG).  EXCALIBR.H, XCLPLEDT.H and XCLRDMSG.H include it.  Each member is named for what the code does with it; its offset in the record follows in parentheses.

## SOURCE\XCLIBUR (XCLIBUR.DLL, the game module 1.9.2)

### XCLIBUR.C

Excalibur!, the main file of the module: the start-up routine, which reads the options of the message file, opens the Btrieve files of the game and registers the module, then the module's routines for logon, logoff, hangup and shut-down and the input state machine of the game, with the demo-version and registration-keyword checks at its start. The file holds the Camelot side of the game (the menus, the King's court, the Royal Mailroom, the shops, the tiltyard, the map of the kingdom and the pecking order) and the variables that the other two files of the module share.

### XCLTRAVL.C

Excalibur!, the second file of the module: the journey (the moves on the map, the trip by potion and the encounters on the road with the highwayman, the beggar, the old man, the cutpurse and the warlock), the arrival in a city and the battles for it, duels and jousts, the hiring and selling of knights, the scouts, the dragon, the reading and storing of mail, the creation of a new player, the court's penalty records, and the small helpers the whole game shares (the centred line printer and the error screen).

### XCLTAXES.C

Excalibur!, the third file of the module: the Taxman who collects the taxes when a player leaves Camelot, the daily maintenance (the routine the module block calls at midnight), the King's throne room, the registration keyword check, and the player record save routine.

### EXCALIBR.H

Excalibur!, a module for The Major BBS.  The module is built from three source files: XCLIBUR (the start-up, the input routine and the Camelot menus, courts and map; it owns the shared variables), XCLTRAVL (travel, battles, cities, scouts and the dragon) and XCLTAXES (the Taxman, the daily maintenance and the registration keyword check).  This header holds what they share: the record layouts of the Btrieve files, the variables that more than one file uses and the prototypes of every function that is called from another file.  The player and the message record, which the player editor and the message reader read too, are in ..\SHARED\XCLRECS.H, which this header includes. The record layouts name every member for what the code does with it. Six members keep a name made from their offset (unk_0xNN): scratch words that many input states use for unrelated things (two of them in the player record of XCLRECS.H), a word that is only ever cleared, and two bytes of padding; the comment of each says what is known.  The size of a table or buffer is the span up to the next shared variable, an upper bound.  The prototypes take their argument counts and types from the way the functions are called. The one function the module exports, init__xclibur, is declared EXPORT. Include order for the C files: "gcomm.h", "majorbbs.h", "excalibr.h", "xclibrsa.h", "xclibur.h" (the last two are the message headers). XCLIBUR.C defines XCLIBUR_OWNER before this include and defines the shared variables itself.

### XCLIBRSA.H

Option numbers of the game module's option file `XCLIBRSA.MSG` (33 names), as the Worldgroup 2 SDK's message compiler writes them from the release's `XCLIBRSA.MSG`, from which the DLL was compiled. The `XCLIBRSA.H` that the release itself carries is an older one: it lacks the options `TELLUSRF` and `TELLUSRC`, so its later numbers differ from the ones the DLL uses, and it is not used. Only the game module includes it.

### XCLIBUR.H

Message numbers of the game module's text file `XCLIBUR.MSG` (267 names), as the Worldgroup 2 SDK's message compiler writes them from the release's `XCLIBUR.MSG`. Only the game module includes it. Regenerate the two message headers only when the layout of a message file changes (README.md, "Working on the code"); the package has no message compiler.

### MAKDLL.CFG

The compiler options the game module was built with (Borland C++ 3.1), the option set of a module DLL of the Major BBS 6.x Developer's C Source Kit: 286 instructions (`-2`), the language follows the file extension (`-P-c`: a `.C` file is compiled as C), merged duplicate strings (`-d`), the huge model (`-mh!` and `-h`), `-Tt` (an option for the assembler, which this module does not use), `-DTSC_C -DPHARLAP` (the C compiler's definitions in Galacticomm's headers and the Phar Lap build), unsigned characters (`-K`), compile only (`-c`), the optimiser and the global optimiser switches (`-O -Ob -Oe -Os -Ol -Op`), no standard stack frame (`-k-`), the warning switches and `-g255`. Each compile line of BUILD.BAT passes the file to BCC as a response file. Do not change the optimiser or code-generation switches if you want to keep the original's code: without `-O`, without `-Ob -Oe -Os -Ol -Op` or without `-K`, functions of the module compile to other code (RECOVERY.md, "Which compiler built them").

### GALGSBL.DEF

The functions of the Galacticomm Software Breakthrough Library (GALGSBL) that the game module may call (100 exports), each with its ordinal; the module imports 4 of them. The build turns the file into the import library GSBLIMP.LIB with IMPLIB. Keep the order of the names: it fixes the order of the import table.

### GALMSG.DEF

The functions of the kernel's companion library GALMSG (64 exports), each with its ordinal. The build turns the file into the import library MSGIMP.LIB with IMPLIB, and the link line names it, as the Developer's Guide's link line for a module does; the game module imports no function from GALMSG.

### MAJORBBS.DEF

The functions of the BBS kernel's MAJORBBS library that the game module may call (994 exports), each with its ordinal; the module imports 85 of them, among them the kernel's Btrieve routines (`opnbtv`, `setbtv`, `qrybtv` and the others). The build turns the file into the import library GALIMP.LIB with IMPLIB; the linker takes the module's import table from it. The order of the names fixes the order of the import table: do not reorder them. It is not part of the finished DLL, and the BBS itself is not needed to build.

### XCLIBUR.DEF

Module definition of the game module: the DLL name (`XCLIBUR`), `PROTMODE`, the description (the DLL's file name) and the module's one export, `_INIT__XCLIBUR`, the start-up routine (`init__xclibur` in the source) which the BBS finds by that name. `init__xclibur` is the only function of the source declared with the SDK's `EXPORT` keyword; this list and the source must agree.

### BUILD.BAT, BUILD.LNK

`BUILD.BAT` builds XCLIBUR.DLL with Borland C++ 3.1: it compiles the 3 C files in link order with `MAKDLL.CFG` (the include path names `..\SHARED` for the record header `XCLRECS.H`; the game module compiles no shared C file), makes the import libraries GALIMP, MSGIMP and GSBLIMP with `IMPLIB` from the three kernel DEF files, expands `%PHARLAP%` in the link file with the SDK's `XLTENV` and links with `TLINK`. The objects and import libraries go to `OBJ`; `XCLIBUR.DLL` and its map `XCLIBUR.MAP` are written next to the source. `BUILD.LNK` is the link file: the Phar Lap start-up object `C0PHDLL` and the floating-point stub `FPDMY`, the 3 objects in the order of the original's code segments, the DLL and the map (`/m`), the libraries `PHAPI`, Borland's `MATHH`, `GALIMP`, `MSGIMP`, `GSBLIMP` and the Phar Lap `BCH286` in this order with the options `/Twd /s /n`, and the definition file `XCLIBUR.DEF`.

## SOURCE\XCLPLEDT (XCLPLEDT.EXE, the player editor 1.9.2)

### XCLPLEDT.C

Excalibur! player editor.  The program reads the records of the game's player file XCLPLYRS.DAT one after the other through the Btrieve record manager, shows each one on the screen as 18 numbered fields and lets the sysop change a field, delete the record or go on to the next one, until the end of the file is reached. The original's file names are not known; XCLPLEDT.C is a chosen name.

### XCLPLEDT.H

Excalibur! player editor: what XCLPLEDT.C needs.  XCLPLEDT.C is the editor, which reads every record of the player file XCLPLYRS.DAT, shows it and lets the sysop change, delete or keep it.  The Btrieve record manager's C interface BTRV is ..\SHARED\BTRV.C, which the message reader XCLRDMSG links too; this header includes its prototype, ..\SHARED\BTRV.H.  The player record (struct player) is the game module's own layout, kept once for both programs in ..\SHARED\XCLRECS.H, which this header includes too.

### BUILD.BAT, BUILD.LNK

`BUILD.BAT` builds XCLPLEDT.EXE with Borland C++ 3.1: it compiles the two objects in link order, the shared `..\SHARED\BTRV.C` and `XCLPLEDT.C`, with the options of the original program on each compile line (`bcc -ms -c`: the small model, compile only, nothing else; the include path `-I.;..\SHARED`), and links in `OBJ` with `TLINK`. `BUILD.LNK` is the link file: the small-model start-up object `C0S`, the objects `BTRV` and `XCLPLEDT`, the program `..\XCLPLEDT` (the EXE next to the source), an empty map field and the run-time library `CS`, with the option `/n` (no default libraries).

## SOURCE\XCLRDMSG (XCLRDMSG.EXE, the message reader 1.9.2)

### XCLRDMSG.C

Excalibur! message reader.  The program opens the game's message file XCLMSGS.DAT through the Btrieve record manager, shows each message (addressee, date, text, sender) one after the other, and lets the sysop delete the message or keep it and go on to the next one, until the end of the file is reached. The original's file names are not known; XCLRDMSG.C is a chosen name.

### XCLRDMSG.H

Excalibur! message reader: what the program's source file needs. XCLRDMSG.C is the reader, which shows every record of the game's message file XCLMSGS.DAT and lets the sysop delete it or keep it. The Btrieve record manager's C interface BTRV is ..\SHARED\BTRV.C, which the player editor XCLPLEDT links too; this header includes its prototype, ..\SHARED\BTRV.H.  The message record (struct xmsg) is the game module's own layout, kept once for both programs in ..\SHARED\XCLRECS.H, which this header includes too.

### BUILD.BAT, BUILD.LNK

`BUILD.BAT` builds XCLRDMSG.EXE with Borland C++ 3.1: it compiles the two objects in link order, the shared `..\SHARED\BTRV.C` and `XCLRDMSG.C`, with the options of the original program on each compile line (`bcc -ms -c`, as for the player editor; the include path `-I.;..\SHARED`), and links in `OBJ` with `TLINK`. `BUILD.LNK` is the link file: the small-model start-up object `C0S`, the objects `BTRV` and `XCLRDMSG`, the program `..\XCLRDMSG`, an empty map field and the run-time library `CS`, with the option `/n`.
