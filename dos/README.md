# Excalibur! 1.9.2: recovered source of the game module and its two DOS utilities, in one code base

This package holds the C source code of the Excalibur! module for The Major BBS 6.x, version 1.9.2:
the game module `XCLIBUR.DLL` and the two DOS programs that come with it, the player editor
`XCLPLEDT.EXE` and the message reader `XCLRDMSG.EXE`. The source was recovered from the released
programs and is kept as **one code base**: the code and the record layouts that more than one
program uses are written once, and one command builds all three programs with the period toolchain.
Each program built from this source is identical to the original, byte for byte.

| Program | Size (bytes) | SHA-256 |
|---|---:|---|
| `XCLIBUR.DLL` | 261,788 | `7f447ebc4ac5086863cf093cdb7316ea6a7484263791fe618cd4b00925f8e5c7` |
| `XCLPLEDT.EXE` | 20,406 | `19d39a0c8a8be15da7f4575cfc9243a86db2943765a044ecf1d4e5954ff8aff0` |
| `XCLRDMSG.EXE` | 13,960 | `8e792d0b7d77b5635aa86b6a8d77580b138e99c343440cd5b683e64dd4a837d2` |

Every one of those files has the size and SHA-256 hash of the original program. This package holds the
source and its documents only: no tools and no built files. The suite package, `XCLIBUR-1.9.2-suite.zip`, holds the
same source with the build kit, a DOSBox-X configuration and the three programs as built.

## The three programs

| Program | What it is | Language | Compiler | Source folder |
|---|---|---|---|---|
| `XCLIBUR.DLL` | The game module: a multi-player medieval role-playing game of knights, cities, counties and a King's court that runs inside the BBS (a 286 DLL for the Phar Lap DOS extender), with the module's registration keyword and demonstration code | C | Borland C++ 3.1, huge model | `SOURCE\XCLIBUR` |
| `XCLPLEDT.EXE` | The player editor: the sysop's offline editor of the game's player file | C | Borland C++ 3.1, small model | `SOURCE\XCLPLEDT` |
| `XCLRDMSG.EXE` | The message reader: the sysop's offline reader of the messages that the game's characters send each other, with a delete | C | Borland C++ 3.1, small model | `SOURCE\XCLRDMSG` |

The label 1.9.2 is the release's: the game module's message file reads "Version 1.9.2  July 18,
1995", and none of the three program files carries a version number of its own.

### How the programs belong together

The game module runs the game inside the BBS and keeps the game's state in seven Btrieve files. The
two utilities are run by the sysop on the BBS machine, outside the BBS, while the Btrieve record
manager is loaded; each works on one of the game's files. They read and write the same records as the
module, so the code base declares those records once (`SOURCE\SHARED\XCLRECS.H`, below).

```text
XCLIBUR.DLL    the game, inside the BBS: the players (XCLPLYRS.DAT), the cities (XCLCITYS.DAT), the
               counties (XCLCNTYS.DAT), the messages (XCLMSGS.DAT), the King's court book
               (XCLBOOK.DAT), the penalties (XCLPNLTY.DAT) and the news (XCLNEWS.DAT)
XCLPLEDT.EXE   the player editor: shows every record of XCLPLYRS.DAT as 18 numbered fields and lets
               the sysop change a field, delete the record or go on to the next one
XCLRDMSG.EXE   the message reader: shows every record of XCLMSGS.DAT (addressee, date, text,
               sender) and lets the sysop delete it or go on to the next one
```

`RECOVERY.md` describes what each program does and how its source was checked.

## Contents

| Path | What it is |
|---|---|
| `README.md` | This file |
| `RECOVERY.md` | Method and result for each program, the code base, the registration and demonstration code, which parts of the EXEs are library code, the defects of the originals that the source keeps, and what is not known |
| `DOCS\FILES.md` | Every source file, grouped by folder, one paragraph each |
| `DOCS\LIBRARY_MODULES_XCLPLEDT.md`, `DOCS\LIBRARY_MODULES_XCLRDMSG.md` | Every library module the linker copied into each of the two EXEs, where its code lies in the program and how much data it brings |
| `SOURCE\BUILD.BAT` | Builds all three programs in order, or the one you name |
| `SOURCE\SHARED` | The 3 files that more than one program uses ("The code base") |
| `SOURCE\XCLIBUR`, `SOURCE\XCLPLEDT`, `SOURCE\XCLRDMSG` | One folder per program: its own sources and headers, its `BUILD.BAT` and `BUILD.LNK` (and, for the game module, its definition files, message headers and options file) |
| `SHA256.TXT` | SHA-256 hashes of every file in the package and of the three original programs |

All names inside `SOURCE` fit the DOS 8.3 form. The source files use DOS line ends
(CR LF), as the Worldgroup SDK's own files do.

The source tree has 25 files: 13 sources and headers (6 `.C`, 7 `.H`; 15,515 lines, counted as line
ends in those files, comments and blank lines included) and the build files. By folder:

| Folder | Files | Sources and headers | Lines in them |
|---|---:|---:|---:|
| `SOURCE\SHARED` | 3 | 3 | 302 |
| `SOURCE\XCLIBUR` | 13 | 6 | 14,115 |
| `SOURCE\XCLPLEDT` | 4 | 2 | 822 |
| `SOURCE\XCLRDMSG` | 4 | 2 | 276 |
| `SOURCE` (top) | 1 | 0 | 0 |
| **Total** | **25** | **13** | **15,515** |

## The code base

The three programs were released as three separate programs, and the source of each was recovered on
its own. They were then merged into one tree. The binaries show which code is the same source compiled
more than once; they cannot show how the module developer's folders were laid out, so the folder names
here are our choice. Every step of the merge was proved by building all three programs again and
comparing them with the originals (`RECOVERY.md`, "One code base").

### Shared by the programs (`SOURCE\SHARED`)

| Shared file | Used by | What it is |
|---|---|---|
| `SHARED\BTRV.C` | XCLPLEDT, XCLRDMSG | The Btrieve interface of the two utilities: the one function `BTRV`, which makes one call to the Btrieve record manager through its DOS interrupt (7Bh for the single-user record manager, 2Fh for the multi-user one). The two programs had the same file; one text compiles to the first object of each program |
| `SHARED\BTRV.H` | XCLPLEDT, XCLRDMSG | The prototype of `BTRV` and the layout of the 680-byte stat buffer (`struct stat_buf`) that both programs ask for with Btrieve's operation 15; the two programs had declared the buffer alike |
| `SHARED\XCLRECS.H` | all three | The two records of the game's files that a utility reads too: the player record `struct player` (`XCLPLYRS.DAT`; the game module and the player editor) and the message record `struct xmsg` (`XCLMSGS.DAT`; the game module and the message reader). The game module reads it through `EXCALIBR.H`, the editor through `XCLPLEDT.H`, the reader through `XCLRDMSG.H` |

The game module compiles with unsigned characters (`-K`) and the utilities without; that changes how
the code reads a `char`, not where a member lies, and every member of the shared records has the same
offset in all three programs (272 bytes for the player record, 479 for the message record).

### What stays per program, and why

* **The game module's Btrieve access is not the utilities' interface.** The game module reaches its
  files through the BBS kernel's Btrieve routines (`opnbtv`, `setbtv`, `qrybtv`, `obtbtv`, `gabbtv`,
  `anpbtv` and the others, which it imports from `MAJORBBS`). A DOS program has no kernel to call, so
  each utility links `BTRV.C`, which calls the record manager itself. What the three have in common is
  the layout of the records, and that is shared (`XCLRECS.H`).
* **The two `main` functions.** Both utilities' `main` functions draw the same title logo and the same
  frame of a text box in ANSI colours and wait for a key the same way. The reader's `main` then does by
  itself what the editor's record loop `edit_player_file` does (prompt, open, statistics, first record,
  next record, close), and it ends with the editor's "cannot close" screen, with its own file name, and
  the editor's closing lines. The box's text, the file each opens and everything between differ, and the
  two are the start routines of two programs, each compiled into its own object, so each stays in its
  program's own file (`XCLPLEDT.C`, `XCLRDMSG.C`).
* **Each program's own code.** Apart from `BTRV`, no function of one program is the code of another
  program's function: compared as C code without comments and with every name masked, no pair from two
  programs has more than about half of its code in common (the closest pair is the reader's `main` and
  the editor's `edit_player_file`). Each program also keeps its own header (`EXCALIBR.H` with the
  message headers `XCLIBRSA.H` and `XCLIBUR.H`, `XCLPLEDT.H`, `XCLRDMSG.H`), its compiler options and its
  link line (`BUILD.LNK`), because the options and the order of the objects and libraries fix the layout
  of the finished program.

### One name for one thing

The separate recoveries had already given the shared things one name: the function `BTRV` and its
three variables, the members of the stat buffer, the variables of the two utilities that hold the
same things (`stat_buffer`, `pos_block`, `file_path`, `key_buffer`, `data_length`), and the members of
the two records, for which the utilities used the game module's names. The merge found no function
under two names, so nothing was renamed. The one name defined in two programs, `main`, belongs to two
different functions.

## Building

This package holds no tools. There are two ways to build it:

1. With the suite package, `XCLIBUR-1.9.2-suite.zip`. Its build kit and `DOSBOX.CONF` hold exactly the files the
   three builds read, and its `SOURCE` folder is the same as this one, file for file. Build as its
   `README.md` says.
2. With the period tools installed as their own installations leave them: Borland C++ 3.1, the Phar
   Lap 286|DOS-Extender SDK, and the Worldgroup 2 SDK's headers and `XLTENV.EXE`. Set the environment
   as "The build environment" below says and run `BUILD` in the `SOURCE` folder (it changes into the
   program folders below it and back) in a DOS session. The builds were tested in DOSBox-X only
   (version 2024.03.01, on Linux).

`BUILD` builds, in this order, `XCLIBUR.DLL`, `XCLPLEDT.EXE` and `XCLRDMSG.EXE`. `BUILD XCLPLEDT` (or
`BUILD XCLIBUR`, `BUILD XCLRDMSG`) builds one program; the name may be in capital or in small letters.

`BUILD` stops at the first error and prints `BUILD STOPPED`. After each program it prints `built:` and
the file. A program counts as built when its output file exists after its `BUILD.BAT` has run; `BUILD`
deletes the old output first. A program is built by the `BUILD.BAT` in its own folder, which can also be
run alone (`CD \XCLRDMSG`, then `BUILD`). No program needs another one built first.

The results are written next to the source of each program: `SOURCE\XCLIBUR\XCLIBUR.DLL` with its map
`XCLIBUR.MAP`, `SOURCE\XCLPLEDT\XCLPLEDT.EXE` and `SOURCE\XCLRDMSG\XCLRDMSG.EXE`; the linker of each
utility also writes the utility's segment map next to it (`XCLPLEDT.MAP`, `XCLRDMSG.MAP`; the map field
of their `BUILD.LNK` is empty), which nothing needs. The objects and the game module's import
libraries go to an `OBJ` folder in each program's folder. A full build takes about 10 seconds in
DOSBox-X.

What each `BUILD.BAT` does, in order:

* **`XCLIBUR`** compiles the 3 C files in link order with `MAKDLL.CFG`, makes the three import
  libraries with `IMPLIB` from the definition files, expands the link file with the SDK's `XLTENV`, and
  links with `TLINK`.
* **`XCLPLEDT`** compiles `..\SHARED\BTRV.C` and `XCLPLEDT.C` with `bcc -ms -c` and links them with
  `TLINK` in that order.
* **`XCLRDMSG`** compiles `..\SHARED\BTRV.C` and `XCLRDMSG.C` with `bcc -ms -c` and links them with
  `TLINK` in that order.

## Checking a build

Compare each result with the table at the top of this file: the size and the SHA-256 hash. Compare on
the host, outside DOSBox-X: the DOSBox-X session has no file-compare or hash command. Any SHA-256 tool will do; on Linux, in the folder that
holds `SOURCE`:
`sha256sum SOURCE/XCLIBUR/XCLIBUR.DLL SOURCE/XCLPLEDT/XCLPLEDT.EXE SOURCE/XCLRDMSG/XCLRDMSG.EXE`.
No byte differs. If a hash differs, check the compiler version first (exactly Borland C++ 3.1; other
releases give other code or other library modules), then the options (`MAKDLL.CFG` for the game module,
`-ms` and nothing else for the utilities), then that the tools are the ones named above and that no
source file was changed.

The game module's compiler prints 33 warnings: 24 conversions that may lose significant digits, 2
pieces of unreachable code, 2 variables assigned and never used, 2 functions declared but never used, one
parameter never used, one suspicious pointer conversion and one call of a function that has no
declaration at that point (counted as the lines that begin with `Warning` in the compiler's output).
The message reader's compile prints one: `'p' is assigned a value that is never used in function main`.
They come from constructs of the original code that the source reproduces as they are, and none stops a
build. The player editor's compile prints none, and no linker prints one. The last line of each
program's build is `<NAME> built.`, for example `XCLRDMSG.EXE built.`

## The build environment

The three builds need one environment: Borland C++ 3.1 at `I:\BORLANDC`, with its `BIN` folder on the
`PATH` and a `TURBOC.CFG` there that names its `INCLUDE` and `LIB` folders; `PHARLAP` set to the
DOS-Extender SDK's folder (the one that holds `INC` and `BC3\LIB`); and `MBBS` set to the Worldgroup 2
SDK's folder (the one that holds `SRC`, with the headers and `XLTENV.EXE`). If Borland C++ 3.1 stands
elsewhere, change the drive and folder in the `BUILD.LNK` files that name it. The top `BUILD.BAT` refers
to this section for its environment.
One compiler builds all three programs: Borland C++ 3.1, taken from the `PATH`, with the `TURBOC.CFG` in
its `BIN` folder (which names `I:\BORLANDC\INCLUDE` and `I:\BORLANDC\LIB`). Every compile line of the game
module has the include path `-I.;..\SHARED;%PHARLAP%\INC;%MBBS%\SRC;%MBBS%` and every compile line of a
utility `-I.;..\SHARED`, after which the compiler adds the include directory of its `TURBOC.CFG`. The link
files name the start-up objects and the libraries of the compiler and of the DOS-Extender SDK with full
paths (`%PHARLAP%\BC3\LIB`, `I:\BORLANDC\LIB`), so the linker's own configuration file is not read.

## Working on the code

* **Style.** The source follows the SDK's own coding format. Every function has a plain-English
  description, and every logical step has a comment. A description ends with the function's address
  in the original program: `Original address: 4:23D5.` in the game module (code segment, offset),
  `Original address: 0000:0457.` in a utility (the code frame and the offset in the EXE's load image),
  and `Original address: XCLPLEDT 0000:02C2, XCLRDMSG 0000:02C2.` in `BTRV.C`, which both utilities link
  (one address per program). A comment marked *(sic)* points out a mistake of the original that the
  source keeps.
* **Order.** Keep the order of the functions in a file and of the variables at its top, and the object
  order in each `BUILD.LNK`. Borland C++ 3.1 lays out the initialised variables in source order, the
  uninitialised ones in the reverse order of their first appearance, and the string literals in the
  order of first use, so the variables are written from the highest address down where the layout needs
  it. In the game module a call to a function defined earlier in the same file is a near call and a call
  to a later one a far call, so moving a function changes the code; in the small-model utilities every
  call is near, and moving a function moves the code that follows it.
* **Shared files.** A change in a file of `SHARED` changes every program that reads it: `BTRV.C` and
  `BTRV.H` the two utilities, `XCLRECS.H` all three. Rebuild all three and compare them again. A
  program no longer matches its original after any change; it is still a valid program. Keep the
  compiler release: a different one changes the code even for unchanged source.
* **Compiler options.** The game module's options are in `MAKDLL.CFG`; one `#pragma option -O-e -O-b`
  stands in `XCLIBUR.C` after the large input routine and changes no byte (`RECOVERY.md`, "Compiler
  options"). The utilities' options stand on the compile lines of their `BUILD.BAT`: `-ms -c`, and
  nothing else. Keep `-K` on for the game module and off for the utilities, and leave `-d`, `-a`, `-O`,
  `-G`, `-Z`, `-r-` and the CPU switches off for the utilities (`RECOVERY.md`, "Compiler options of the
  utilities").
* **Exports and imports (game module).** Only `init__xclibur` carries the SDK's `EXPORT` keyword, and
  `XCLIBUR.DEF` lists it (as `_INIT__XCLIBUR`) as the module's one export. The order of the names in the
  three kernel definition files and the order of the libraries in `BUILD.LNK` fix the DLL's import
  table. Keep them.
* **Message files.** If you change the layout of the module's `XCLIBRSA.MSG` or `XCLIBUR.MSG` (add, remove
  or reorder options or messages), regenerate `XCLIBRSA.H` and `XCLIBUR.H` with a message compiler. The
  package has no message compiler.
* **Adding a source file.** Add a compile line to the program's `BUILD.BAT` and the object's name to its
  `BUILD.LNK`.

**Program text.** The texts that the programs show or write (screens, messages, prompts, the error
screens, the title logo of the utilities) are string literals in the source, and the description text of
the DLL is a line in `XCLIBUR.DEF`. They are part of the programs' bytes, so the source keeps them exactly
as the originals have them, spelling mistakes included. The game module's demonstration notices name the
system the demonstration copy was distributed from and give its telephone number; those string literals
are program data and are kept byte for byte (`XCLIBUR\XCLIBUR.C`, `xclibur_input`, its first input state).
The long texts the players read in the BBS come from the module's message files, which are not part of
this package.

## Using the programs

Use each built program as the original: copy the DLL to the BBS directory and the utilities to the BBS
machine (each asks for the path of the file it works on), together with the module's other files from the 1.9.2 distribution (`XCLIBUR.MDF`,
`XCLIBUR.MSG`, `XCLIBRSA.MSG`, the Btrieve data files, the manual and the rest). The built programs were
compared with the originals byte by byte; they have not been run: the DLL needs a Major BBS 6.x system,
and the two utilities need the Btrieve record manager and the game's data files.

* **`XCLIBUR.DLL`**: the sysop registers the copy by entering the keyword in the module's `VALIDATN`
  option (`XCLIBRSA.MSG`); without the keyword that belongs to the system the module runs as a
  demonstration (`RECOVERY.md`).
* **`XCLPLEDT.EXE`** takes no options. Run it on the BBS machine with the Btrieve record manager loaded.
  It draws its title screen in ANSI colours (the console must understand ANSI escape sequences), asks for
  the path of the player file (Enter takes `\bbsv6\xclibr!\xclplyrs.dat`), shows the file's record count,
  page size and record length, and then each record as 18 numbered fields, asking "End of record.  Any
  changes? (Y/n/q)". The editor asks "Update which item? (1-18, or D to delete record)", shows the old
  and the new value of a field and asks "Okay? (Y/n)" before the record is written back; `D` deletes the
  record at once.
* **`XCLRDMSG.EXE`** takes no options. Run it the same way. It asks for the path of the message file
  (Enter takes `\bbsv6\xclibr!\xclmsgs.dat`), shows the file's statistics and then each message with its
  addressee, date, text and sender, asking "Press Q to quit, D to delete, or any other key to
  continue..."; `D` deletes the message at once.

## Where to read next

* `RECOVERY.md`: the method, the result for each program, the code base, the registration and
  demonstration code, which parts of the EXEs are library code, the defects of the originals that the
  source keeps and the open questions.
* `DOCS\FILES.md`: what each file does.
* `DOCS\LIBRARY_MODULES_XCLPLEDT.md`, `DOCS\LIBRARY_MODULES_XCLRDMSG.md`: the library modules inside the
  two EXEs.
