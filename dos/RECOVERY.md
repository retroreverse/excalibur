# Excalibur! 1.9.2: the three recoveries

The source of the Excalibur! module for The Major BBS 6.x, version 1.9.2, and of its two DOS utilities
was recovered from the released programs. Built with the original toolchain, **each program is
byte-identical to the original**: same size, same SHA-256 hash. This file is the report: the result,
the code base, the method, the result for each program, the registration and demonstration code, which
parts of the EXEs are library code, which compiler built them, the defects of the originals that the
source keeps, and what is not known.

## Result

| | `XCLIBUR.DLL` | `XCLPLEDT.EXE` | `XCLRDMSG.EXE` |
|---|---|---|---|
| What it is | The game module | The player editor | The message reader |
| Original, bytes | 261,788 | 20,406 | 13,960 |
| Format | New-style (NE) DLL for the Phar Lap 286 DOS extender, 10 segments (4 code, 5 data, the stack) | DOS executable (MZ), small model | MZ, small model |
| Exports, imports | 1 export; 91 imported functions from four modules | none | none |
| Relocations | 11,736 | 1 | 1 |
| EXE header, load image (bytes) | not applicable | 512; 19,894 | 512; 13,448 |
| Language | C | C | C |
| Objects in the source | 3 | 2 (1 own, 1 shared) | 2 (1 own, 1 shared) |
| Functions | 83 | 5 (1 + 4) | 2 (1 + 1) |
| Code | Identical, all 83 | Identical, all 5 | Identical, both |
| Data | Identical (variables, initial values, string literals in the original order) | Identical, including the layout of the uninitialised data | Identical, including the layout of the uninitialised data |
| Linked program | Byte-identical | Byte-identical | Byte-identical |
| Compiler | Borland C++ 3.1 (`MAKDLL.CFG`) | Borland C++ 3.1 (`-ms`) | Borland C++ 3.1 (`-ms`) |
| Registration, activation or demonstration code | Yes (below) | None; it handles the demonstration's stand-in record (below) | None |
| Not in the source | The Phar Lap start-up object, 4 modules of Borland's math library `MATHH` and 2 of the Phar Lap library `BCH286` (the date routine and a 2-byte data module) | Borland's start-up object `C0S` and 57 modules of its run-time library `CS.LIB` (51.0% of the load image) | `C0S` and 55 modules of `CS.LIB` (74.3% of the load image) |

(Functions are counted as function definitions in the program's own code; "1 + 4" is the shared
`BTRV` and the program's own functions. The three programs are C, so the compiler makes no functions of
its own. An EXE header size is the size of the executable header in the file; the load image is the
rest.)

The sizes and SHA-256 hashes are in the table in `README.md`. They are the same whether the programs are
built together (`BUILD`) or one at a time (`BUILD XCLPLEDT`, for example).

The three programs together have **90 functions** when the shared `BTRV` is counted once for each
program that links it. The code base has **89 different functions**: its `.C` files define 83 in the game
module's three files, 4 in `XCLPLEDT.C`, 1 in `XCLRDMSG.C` and 1, `BTRV`, in the shared `BTRV.C`, which
compiles to its own object in each utility. Every function compiles to the original's code in every
program that links it.

## One code base

The three programs were first recovered one at a time, each into a package of its own. The suite holds
them as one tree, `SOURCE`:

* **The Btrieve interface is written once.** The two utilities' copies of `BTRV.C` were the same file,
  byte for byte, and the code of `BTRV` is the same 405 bytes at the same place (0000:02C2) in both EXEs,
  apart from the displacements of its calls into the run-time library. `SHARED\BTRV.C` includes
  `SHARED\BTRV.H` in place of the player editor's header, which the message reader's package had carried
  for this one file; the reader's copy of that header is gone.
* **The stat buffer is declared once.** Both utilities ask Btrieve for the file's statistics (operation
  15) and had declared the 680-byte answer, `struct stat_buf`, alike in their `.C` files. `BTRV.H` holds
  it, next to the prototype of `BTRV`.
* **The records are declared once.** The player record (the game module and the player editor) and the
  message record (the game module and the message reader) were declared member for member alike in the
  three program headers: names, types and array sizes, compared with the comments removed.
  `SHARED\XCLRECS.H` holds them, and `EXCALIBR.H`, `XCLPLEDT.H` and `XCLRDMSG.H` include it. No member
  changed type. The game module is compiled with `-K` (unsigned characters) and the utilities without,
  which changes no member's place.
* **The game module's files stay its own.** The game module reaches its files through the BBS kernel's
  Btrieve routines, not through `BTRV`, so only the records are common (`README.md`, "What stays per
  program, and why").
* **One name for one thing.** The three recoveries had given the shared things the same names already;
  the merge compared every function of each program with every function of the others (as C code with
  the comments removed and the names masked) and found no function under two names. Nothing was renamed.
* **Every shared declaration speaks for all its readers.** `BTRV.C`'s comments name both programs, the
  operations each of them uses, and the address of `BTRV` in each program (`Original address: XCLPLEDT
  0000:02C2, XCLRDMSG 0000:02C2.`). The record notes of `XCLRECS.H` say what each program does with the
  record; the game module's code addresses, which its own header had given there, are left out of the
  shared declarations, which name the routines instead. One remark of the game module's header was not
  carried over, because the code does not bear it out: it said that the warlock's riddle reads the high
  byte of the scratch word `unk_0x103`. The riddle reads `typed_text[i - 1]` for `i` from 1; the
  instruction's displacement is that byte's offset (0x104), and the index is added to it.
* **Each step was proved by the builds.** The merge was made in nine steps, each on a copy of the tree before
  it: the three trees side by side (with the generated link files equal to the delivered ones, byte for byte,
  before the first build), the shared Btrieve interface, the shared record header, the stat buffer in
  `BTRV.H`, comment layout, the wording of the game module's comments about its players (a pronoun for a
  player became "they", "them" or "their", or the noun it stood for), corrections of comments (record members
  named with their offsets after them, numbers written as the code writes them, the registration and
  demonstration code described by purpose, inputs and effect), and the way the code of the game module writes
  some numbers (the input states of `XCLTRAVL.C` in decimal, as the other two files write them, and two
  letters as character constants), and a last round (counts in two header notes recounted, the notes of the
  demonstration check reduced to what it does, and more characters written as character constants: a blank,
  `'A'`, `'0'` and `'2'`). After each step all three programs were built and were identical to their
  originals; steps five to seven changed comments only, and their C code, compared token by token without
  comments, equals the step before each; the eighth changed only how numbers are written, which compiles to
  the same bytes; the ninth did both, each part proved apart (the comments as in steps five to seven, the
  characters by the build and by a control build with one character wrong, which differs).

## How the source was recovered and checked

Each program was recovered on its own, in the same way:

1. **Compiler and options.** Functions of the program were compiled with the candidate compilers and
   options and compared with the original ("Which compiler built them").
2. **Object boundaries and link order.** The game module's segments and their relocations, and the
   utilities' load images, show how each program was put together: which code and data belong to which
   object, in which order the objects were linked, and which pieces come from the start-up objects and
   libraries ("How the library code was identified"). A link of the original's own objects, or of the
   original's bytes cut into objects, with the libraries gave the original file before any source was
   written.
3. **Per-function comparison.** Each function was written as C, compiled and compared with the corresponding
   part of the original, together with every relocation target or call, the data image and the order of the
   string literals; then each whole object was checked again. The largest function, the game module's input
   routine (`xclibur_input`, 25,777 bytes: one `switch` over the state of the user with 79 values in 74 arms,
   and 12 other `switch` statements: one more on `usrptr->substt`, the exit for the typed letter `X` (4
   values), which runs before the state switch, ten over the command letter and one over the kind of county; 7
   of the 13 compile to jump tables, 3 of them a table of values searched in a loop and 4 indexed by the
   value), was written in nine pieces, each checked arm by arm, and then as one function.
4. **Whole-program comparison.** Each program built from its source was compared with the original:
   for the DLL its header, all tables, every segment and the relocation sets in their order; for the EXEs
   the header fields, the linker's signature, the relocation, the header padding and every byte of the load
   image; and finally the whole file.
5. **Names and comments.** Every function, variable, record member and parameter was named from what the
   code does ("Names"), and the comments were completed. These edits touch names and comments only, and
   after them every build was repeated with the same result.
6. **The merge.** The three trees were merged into this one ("One code base"), with all three programs
   built and compared after each step.
7. **The suite package.** The suite package (`XCLIBUR-1.9.2-suite.zip`) was unzipped into an empty folder and built
   with `BUILD`, and again in a fresh copy for each program alone (`BUILD XCLIBUR`, `BUILD XCLPLEDT`,
   `BUILD XCLRDMSG`): each build gave the original's file, and a program not asked for was not built. The
   recipes in its documents (`CD \XCLRDMSG` then `BUILD`, the hand compiles of its `DOCS\BUILDKIT.md`, a
   name in small letters, the build without a window) were run the same way, with the same result.
8. **Not run.** None of the built programs was run: the DLL needs a Major BBS 6.x system, and the
   utilities need the Btrieve record manager. What the programs do is read from the code, which the builds
   reproduce byte for byte.

## The game module, `XCLIBUR.DLL`

All 3 files were compared whole, code and data, with the original. "Code" is the range of the original's
code segment that the file's functions occupy.

| File | Code (segment:offsets) | Code bytes | Functions | Data segment | Result |
|---|---|---|---|---|---|
| `XCLIBUR.C` | 2:0000-F555 | 62,805 | 31 | 5 (25,319 bytes) | code and data identical |
| `XCLTRAVL.C` | 3:0000-A5F7 | 42,487 | 46 | 6 (17,410 bytes) | code and data identical |
| `XCLTAXES.C` | 4:0000-282F | 10,287 | 6 | 7 (4,001 bytes) | code and data identical |

The module's own code is 115,579 bytes in code segments 2 to 4, and its data 46,730 bytes in data segments
5 to 7. Each of the three code segments is exactly one object. Of the 83 functions, 48 are public (declared
in `EXCALIBR.H`: they are called from another file or exported) and 35 are `static`. Two functions are never
called (`send_prfbuf_to_other_user` and `print_file_not_ready`); the source keeps them. The module's
variables all stand in the first object, `XCLIBUR` (data segment 5: the module block first, then the 30
zero-filled variables, then the literals); the other two objects have only literal pools.

The remaining parts of the DLL come from the toolchain and are linked in, not recreated: code segment 1 (1,720
bytes: the Phar Lap start-up object `C0PHDLL`, 424 bytes; the four `MATHH.LIB` modules for floating-point
conversion and the power-of-ten tables, 466, 531, 213 and 18 bytes; and the `BCH286.LIB` module `DOSGDATE`
with `_dos_getdate`, 68 bytes), the math library's data segment 8 (128 bytes), the DGROUP (segment 9, 156
bytes, which also holds the 2-byte data module `STKLEN` of `BCH286.LIB`, the stack length that the start-up
object asks for by the name `__stklen`) and the stack (segment 10). The link takes four modules from
`MATHH.LIB` and two from `BCH286.LIB`; five of the six have code. The module has no floating-point code of its
own: the floating-point stub `FPDMY.OBJ`, which the Developer's Guide's link line for a 6.x module names,
refers to a conversion routine, and that pulls the four `MATHH.LIB` modules in.

The DLL exports one name, `_INIT__XCLIBUR`, the module's start-up routine `init__xclibur`, the only
function declared with the SDK's `EXPORT` keyword; `XCLIBUR.DEF` lists it. It imports 91 functions from four
modules: 85 from `MAJORBBS` and 4 from `GALGSBL` (the BBS kernel and its companion library), 1 from `PHAPI`
and 1 from `DOSCALLS`. The three import libraries are made at build time by Borland C++ 3.1's own `IMPLIB`
from DEF files that list the kernel's exports with their ordinals, as the Developer's Guide has the
programmer make `GALIMP.LIB`; nothing is imported from `GALMSG`, whose library the link line only names. The
headers are the Worldgroup 2 SDK's (`GCOMM.H`, `MAJORBBS.H` and those they include), which stand in for the
6.x kit's; every function compiled with them to the original's code. One declaration differs: the SDK header
declares the system editor call (`bgnedt`) as a pointer to a function, where the module calls it as a
function; `XCLIBUR.C` renames the SDK's declaration around the include and declares the function itself,
which links to the kernel's entry.

### What the game module does

Excalibur! is a multi-player game of a medieval kingdom. A player is a lord or lady with a retinue of knights,
potions, a purse and a vault, who travels a map of 26 columns and 10 rows of places (every place has a code
of a letter and a digit; "M5" is Camelot, the King's place). A player can win the throne and become the King
or Queen. The game keeps its state in seven Btrieve files, which start-up opens: the players, the cities, the
counties, the player messages, the King's court book, the penalties and the news.

* **Start-up and the kernel's entry points (`XCLIBUR.C`).** `init__xclibur` reads the options of the message
  file, opens the Btrieve files, counts the players and looks up the King, and registers the module with
  the kernel. The module's routines for logon, logoff, hangup, midnight clean-up and shut-down are here,
  with the input state machine (`xclibur_input`: the states of the user, from the first screen and the
  demonstration check through the Camelot menu, the King's court, the Royal Mailroom, the mapmaker, the
  alley, the tiltyard and the questing menu to the battles, scouts, shops and the trip by potion).
* **The Camelot side (`XCLIBUR.C`).** The Camelot menu commands, the status screen and the payment of wages,
  the hiring and selling of knights, the sorceress' potions, the royal vaults, the King's court and its
  cases, the mail prompts, the jousts at the tiltyard, the map of the kingdom, the pecking order and the
  Questing menu.
* **The journey and the cities (`XCLTRAVL.C`).** Moving on the map, the encounters on the road (the
  highwayman, the beggar, the old man, the cutpurse, the warlock's riddle), the arrival in a city, the
  battles for cities, duels for stakes, the scouts, the dragon, the mail routines, the creation of a new
  player, the black market and the records of penalties, cities and counties.
* **Taxes and maintenance (`XCLTAXES.C`).** The Taxman who collects the taxes when a player leaves Camelot,
  the King's sitting in court, the question to the King about the tax rate, the daily maintenance at
  midnight (inactive players, false kings, contracts, the cities, the dragon's move), the registration
  keyword check and the player record save routine.

## The player editor, `XCLPLEDT.EXE`

| File | Code (frame:offsets) | Code bytes | Functions | Data (data segment) | BSS | Result |
|---|---|---|---|---|---|---|
| `SHARED\BTRV.C` | 0000:02C2-0457 | 405 | 1 | 00AA-00AE (4 bytes) | none | identical (code, data) |
| `XCLPLEDT\XCLPLEDT.C` | 0000:0457-134C | 3,829 | 4 | 00AE-162E (5,504 bytes, 178 string literals) | 19D8-1E56 (1,150 bytes) | identical (code, data, BSS) |

(Ranges end before the last number.) The functions, in the order of the source and of the code:

| Function | Original address | Bytes | What it does |
|---|---|---|---|
| `BTRV` | 0000:02C2 | 405 | makes one Btrieve call through the single-user or the multi-user record manager |
| `main` | 0000:0457 | 375 | draws the title screen, waits for a key, runs the record loop and says how it ended |
| `edit_player_file` | 0000:05CE | 711 | asks for the path, opens the player file, shows its statistics and goes through the records |
| `show_player_record` | 0000:0895 | 312 | shows the record as 18 fields and asks what next |
| `edit_player_record` | 0000:09CD | 2,431 | asks for an item, changes a field, deletes the record or writes the change back |

### What the player editor does

The program is run by the sysop on the BBS machine; it works on the player file `XCLPLYRS.DAT` of the game
through the Btrieve record manager.

* **Start.** It draws a title logo and a box of text in ANSI colours, and waits for a key. `Q` ends the
  program; any other key goes on.
* **The record loop.** It asks for the path of the player file (an empty answer takes
  `\bbsv6\xclibr!\xclplyrs.dat`), opens it, asks Btrieve for the file's statistics and shows the number of
  records, the page size and the record length, then waits for a key. If the file cannot be opened it shows
  "Error n opening file!", then "Cannot open XCLPLYRS.DAT!" and exits. Otherwise it reads the first record
  and goes on to the next one until there are no more.
* **The display.** Each record is shown as 18 numbered fields: user ID, game name, wealth, location, title,
  purse, vault, moves today, date, retinue, potions, good deeds, flags, jousts today, defeats, thugs, the
  sender of the thugs and their taunt (`XCLRECS.H` names the member behind each field). It then asks "End of
  record.  Any changes? (Y/n/q)": `Q` ends the loop, `N` goes on to the next record and any other key opens
  the editor. When the editor reports a non-zero answer the loop also ends. At the end the file is closed
  ("Cannot close XCLPLYRS.DAT!" if that fails), and the program says "End of program."
* **The editor.** It keeps a copy of the record and asks "Update which item? (1-18, or D to delete record)".
  An empty answer returns to the loop (next record). `D` deletes the record from the file at once, with no
  further question. A number from 1 to 18 asks for the new value (text for the user ID, game name,
  location, title, date, sender and taunt; a number for the others), shows the old and the new value and
  asks "Okay? (Y/n)"; `N` puts the old value back, anything else keeps it. A kept change is written back to
  the file. The record is then shown again, and its answer decides: `N` returns to the loop, `Q` returns
  and stops the loop, anything else asks for the next item. A number above 18 asks again; an answer that is
  neither a number nor `D` first asks "Abandon changes? (Y/n)" ("Defects of the originals that the source
  keeps").
* **The stand-in King.** A record whose user ID is the stand-in King's (the record that the release ships in
  its player file) is treated specially: its good deeds and its thugs are shown as 0, and the editor refuses
  to change nine of its fields (user ID, game name, location, title, good deeds, flags, thugs, thug sender and
  thug taunt) with a message and a key press. The other fields can be changed.
* **The Btrieve calls.** The editor uses seven operations: open, close, update, delete, get first, get next
  and stat. Every call passes key number 0.

## The message reader, `XCLRDMSG.EXE`

| File | Code (frame:offsets) | Code bytes | Functions | Data (data segment) | BSS | Result |
|---|---|---|---|---|---|---|
| `SHARED\BTRV.C` | 0000:02C2-0457 | 405 | 1 | 00AA-00AE (4 bytes) | none | identical (code, data) |
| `XCLRDMSG\XCLRDMSG.C` | 0000:0457-0807 | 944 | 1 | 00AE-08DF (2,097 bytes, 46 string literals) | 0C8A-1115 (1,163 bytes) | identical (code, data, BSS) |

| Function | Original address | Bytes | What it does |
|---|---|---|---|
| `BTRV` | 0000:02C2 | 405 | makes one Btrieve call through the single-user or the multi-user record manager |
| `main` | 0000:0457 | 944 | draws the title screen, asks for the path, opens the message file, shows each message and asks whether to delete it, closes the file and says it is done |

Parts of the reader's `main` equal parts of the player editor in code: the title screen, the box of text
and the key check of the editor's `main` (the box has two lines of this program's own text), the "cannot
close" screen of the editor's record loop (with this program's file name) and the closing lines. Of the
reader's 46 string literals, 33 also occur in the editor's EXE and 13 are text only this program has.
Their source was written from the editor's, and the build is identical (with the editor's two box lines
kept instead, it differs in 62 bytes). They stay two functions in two programs ("What stays per program,
and why" in `README.md`).

### What the message reader does

The program is run by the sysop on the BBS machine; it works on the game's message file `XCLMSGS.DAT`
through the Btrieve record manager. The file holds the messages that one character of the game sent to
another.

* **Start.** It clears the screen, draws a title logo in ANSI colours and a box of text that says what the
  program does, and waits for a key. `Q` ends the program; any other key goes on.
* **The file.** It asks for the path of the message file (an empty answer takes
  `\bbsv6\xclibr!\xclmsgs.dat`) and opens it. If the open fails it shows "Error n opening file!" and exits.
  It then asks Btrieve for the file's statistics; if that fails it shows "Error retrieving stats: stat=n"
  and exits. Otherwise it shows the number of records, the page size and the record length, and waits for a
  key.
* **The message loop.** It clears the screen, prints "Message Contents", and reads the first record, then
  the next ones until there are no more. Each message is shown as "To:" (the addressee, cut to 30
  characters) and "Date:", the message text, and "From:" (the sender's title and name), followed by "Press
  Q to quit, D to delete, or any other key to continue...". `Q` leaves the loop, `D` deletes the message,
  and any other key goes on to the next one. The release ships the message file without records, so on a
  fresh installation the loop does not run (read from the loop's condition; the program was not run).
* **Delete.** `D` asks Btrieve for the current record's position, deletes the record, prints "Message
  deleted." and then asks for the record at the saved position again (a direct get into a buffer that
  holds the position and, right above it, the message record), before going on to the next message. No
  confirmation is asked. The statuses of these three calls are not looked at.
* **The end.** After the loop (`Q` or the end of the file) the file is closed. If the close fails the
  program clears the screen and shows "Cannot close XCLMSGS.DAT!" in blinking light red and "Press any
  key to exit the program." in yellow, and waits for a key. It then prints "End of program." and sets the
  console back to white on black.
* **The Btrieve calls.** The reader uses open, close, delete, get first, get next and stat, and for the
  delete get position (22) and get direct (23). Every call passes key number 0.

### The Btrieve interface of both utilities

`BTRV` finds the record manager on its first call: on DOS 3 and later it asks the multi-user record manager
first (interrupt 2Fh, function AB00h); when that does not answer (and on older DOS) it requires the
single-user manager's interrupt 7Bh to be set, and it answers status 20 when no record manager is loaded.
The call itself is made through a parameter block on the stack. The multi-user path repeats the request,
with a pause through interrupt 7Fh, until the record manager accepts it, and keeps the process id that the
first call hands out.

## What the two EXEs are made of

A Borland C++ program does not consist only of its author's source. The linker adds the start-up code and
the library routines the program calls. Before any source could be recreated, each program's own code had
to be separated from the code that the libraries contributed. Result, in bytes of the load image:

| Part | `XCLPLEDT.EXE` | `XCLRDMSG.EXE` | Where it comes from |
|---|---:|---:|---|
| Start-up object `C0S` | 876 | 876 | Borland C++ 3.1, small model: 1 module |
| Run-time library `CS.LIB` | 9,267 | 9,115 | Borland C++ 3.1: 57 and 55 modules |
| **The program's own code** | **4,234** | **1,349** | `BTRV.C` (405 in each) and the program's own file (3,829 and 944) |
| **The program's own data** | **5,508** | **2,101** | `BTRV.C` (4 in each) and the program's own file (5,504 and 2,097): variables and string literals |
| Alignment fill (zero bytes) | 9 | 7 | The linker |
| **Load image** | **19,894** | **13,448** | |

Uninitialised data (BSS) is not stored in the file: it takes 1,150 bytes for the editor and 1,163 for the
reader, 66 for the library in each, and the start-up object adds the 128-byte stack. The library part is
51.0% of the editor's load image and 74.3% of the reader's. `DOCS\LIBRARY_MODULES_XCLPLEDT.md` and
`DOCS\LIBRARY_MODULES_XCLRDMSG.md` list every library module with its place in the EXE.

Where the pieces lie in the load image (the file offset is the image offset plus 0x200, the size of the
EXE header):

| Image offsets | `XCLPLEDT.EXE` | `XCLRDMSG.EXE` |
|---|---|---|
| from 00000 | `C0S`, the start-up code, to 002C2 | the same |
| from 002C2 | **the program's own code** (frame `0000`, the EXE's one code segment): `BTRV` 002C2-00457, then `XCLPLEDT` 00457-0134C | **the program's own code**: `BTRV` 002C2-00457, then `XCLRDMSG` 00457-00807 |
| then | `CS` modules, the run-time library's code (51 modules), 0134C-033DC | `CS` code (49 modules), 00807-027FF |
| the data segment (`DGROUP`) | 033E0-04DB6: `C0S` (033E0-0348A), **the program (0348A-04A0E, `DGROUP:00AA-162E`)**, `CS` (04A0E-04DB6) | 02800-03488: `C0S` (02800-028AA), **the program (028AA-030DF, `DGROUP:00AA-08DF`)**, `CS` (030E0-03488) |

The programs are small-model programs, so their code has no relocations of their own: the one relocation of
each EXE belongs to the start-up code.

## How the library code was identified

1. **Method.** Every code and data piece of every module of the candidate start-up objects and libraries was
   searched for in each EXE with the fields that the linker changes (addresses and segment values) masked out.
   A module counts as found only when the bytes outside those fields are equal, the relocations and the
   references the module has to its other pieces land where those pieces were found, and no module that was
   found refers to a place where another module was found. At the end every external name of every module
   resolves to where the module defining it was placed, with no conflicts. The two 2-byte data modules
   `HEAPLEN` and `STKLEN` have too few bytes to search and were placed by the start-up object's references to
   them; a third, `WSCROLL`, was found because library code that was found first (`CPRINTF`) refers to the
   name it defines. An independent second check of each EXE, with its own reader of the object files,
   evaluated every fixup of every module from the claimed placement and found no difference, and a closure of
   the external names starting at the start-up object and the run-time routines the program calls (18 in the
   editor, 15 in the reader) pulls in exactly the modules found.
2. **Start-up and memory model.** Of the start-up objects of Borland C++ 3.1 only `C0S` matches (`C0FS` is
   the same file), and the small-model library `CS.LIB` places the library part of both images; the
   libraries of the other memory models cover far less of them.
3. **Compiler release.** The libraries of Borland C++ 3.1 account for the whole library part of both
   images. Ten of the linked `CS` modules (`IOERROR`, `VPRINTER`, `CRTINIT`, `GETCH`, `GPTEXT`, `SCREEN`,
   `FSEEK`, `PUTC`, `SETVBUF`, `WRITE`; both programs link all ten) and the start-up object differ in Borland
   C++ 3.0 and Turbo C++ 3.0, and both EXEs have 3.1's bytes in all of them. The linker's signature is that
   of TLINK 5.x or 6.00 (the three versions tried write the same file).
4. **No floating point and no other library.** The code contains no floating-point instruction or
   floating-point interrupt call, the start-up records belong to the modules that a program without floating
   point links, and the programs' code and data match nothing in any other library or object file that was
   available for comparison, among them a set of Galacticomm libraries.
5. **The programs' boundaries.** A relink gives a further check: each program's own bytes (code, data and
   BSS) were made into objects, with its calls to run-time routines as external names, and linked with `C0S`,
   `CS.LIB` and `/n`. Each result equals its original EXE: size, header, relocation and every byte of the load
   image. Everything else in the files therefore comes from Borland's files.
6. **Code that looks like library code but is not.** The first 405 bytes of each program's code (`BTRV`) have
   the shape of Btrieve's own C interface, but they are in no Borland library. They are the program's own
   object, linked in front of the program's main object, and the same in both EXEs apart from the
   displacements of the seven calls into the run-time library (14 bytes), which is why the interface is a
   file of its own and shared.

## Registration, keyword and demonstration code

The registration and demonstration code is part of the source and is recreated as the original has it: no
check is bypassed or altered. It is described here by purpose, inputs, location and effect; the steps
themselves are in the readable C. The checks are proved by the byte-identical rebuild: every function of
this code compiles to the original's bytes. No keyword was run for this report, and none is supplied with
this package.

**The game module** has these checks:

| Check | Purpose | Inputs | Where | Effect |
|---|---|---|---|---|
| Registration keyword | Tells a registered system from a demonstration copy | The BBS's registration number (`bturno`) and the keyword the sysop enters in the `VALIDATN` option of `XCLIBRSA.MSG` | `XCLTAXES.C`: `check_registration_key`, called from `xclibur_input` (first state, `XCLIBUR.C`) and from `xclibur_midnight_cleanup` (`XCLTAXES.C`) | It answers yes when the keyword is the right one for this system and no otherwise; a small set of registration numbers is refused whatever the keyword. The caller sets the demo flag from the answer |
| Demo flag | Switches the game between the full version and the demonstration | The answer of the keyword check | Set in `xclibur_input` and `xclibur_midnight_cleanup`; read in `xclibur_input`, `camelot_menu_command` (`XCLIBUR.C`), `show_questing_menu` (`XCLIBUR.C`) and `xclibur_midnight_cleanup` | A demonstration copy shows a demonstration banner at the start and a notice with the days left on the Camelot and Questing menus; the daily maintenance deletes inactive players only on a registered system |
| Demonstration period | Limits a demonstration copy in time | The keyword, today's date and the stand-in King's record | `XCLIBUR.C`: the first state of `xclibur_input`, with `date_text_to_day_number` | A demonstration copy may be played for a limited number of days: the days left are shown, with a reminder near the end of the period urging the sysop to register. When the period has elapsed the player is told that the time allowed for the demonstration is over and is sent away |
| Demonstration record integrity | Stops a demonstration copy from being restarted by changing its data | The stand-in King's record, the players file and today's date | `XCLIBUR.C`: the first state of `xclibur_input` | When they are not as the check expects, the player gets a data-integrity message and is sent away |
| Demonstration access | Lets the sysop limit who may play the demonstration | The option `KEYREQRD` (the security key a player needs) | `XCLIBUR.C`: the first state of `xclibur_input` | A player without the required key is told that the access is not sufficient, in place of the integrity message |

The module also tests the master security key once, to leave the sysop's own commands out of the audit
trail (`xclibur_input`); that is access control, not registration.

**The player editor** has no registration, activation or key check. It reads no registration number and no
configuration file, compares no code, has no add-on code and no date or count limit, and none of its text
mentions registration. The only code connected with the game's demonstration copy is the handling of the
stand-in King's record, a record the game's demonstration check uses:

| Routine (original address) | Purpose | Input | Effect |
|---|---|---|---|
| `show_player_record` (0000:0895) and the record loop in `edit_player_file` (0000:05CE) | show the stand-in King's record | the user ID of the record on the screen | shows 0 in place of two of its values; other records are shown as they are |
| `edit_player_record` (0000:09CD) | keep the stand-in King's record, which the game's demonstration check uses, from being edited | the user ID of the record being edited and the item the sysop chose | refuses a change of nine of its fields with a message and waits for a key; changes nothing in the file for that item |

These routines are recreated exactly as the original has them: their behaviour is unchanged and no check was
added, removed or bypassed.

**The message reader** has no registration, activation, key or demo check, and no code that touches the
stand-in King's record that the game's demonstration check uses: the only records it touches are the
message record and the statistics buffer.

## Which compiler built them

**The game module** was built with Borland C++ 3.1 (`BCC` 3.1) and the options file of the 6.x SDK for
module DLLs (`MAKDLL.CFG`: the Worldgroup 2 SDK's switches plus `-O` and the five global optimiser switches
`-Ob -Oe -Os -Ol -Op`, with `-k-` and `-K`). This was shown by compiling five functions of the DLL in four
test files, one or more from each of its three objects (the routine that prints a centred line, the module's
log-on and log-off routines, the screen that asks the King for the tax rate and the registration keyword
check), with the candidate compilers and comparing them with the original:

| Compiler, options | Result for the four test files |
|---|---|
| Borland C++ 3.1 | all four identical; the whole DLL identical |
| Borland C++ 3.0 | two of four: the centred line printer differs (the far pointer below) and so does the keyword check. Built whole with the 3.0 compiler, the same source gives a DLL of the same file size in which the code of all three program segments differs |
| Borland C++ 4.0, 4.5, 4.52 | none of the four files identical |
| Borland C++ 3.1 without `-O` | the log-on and log-off routines and the keyword check differ |
| Borland C++ 3.1 without `-K` | the keyword check differs (it reads an unsigned character) |
| Borland C++ 3.1 without `-Ob -Oe -Os -Ol -Op` | the keyword check differs |
| Turbo C++ 3.0 (no global optimiser) | the centred line printer, the log-on and log-off routines and the keyword check differ |

Four things in the original show the release. **The register-indexed far pointer**: in the routine that
prints a centred line (`print_centred_line`, code segment 3, offset 15AB) the original writes a far pointer
indexed by a register variable as `les bx,[bp-4]` ; `add bx,si` ; `mov byte ptr es:[bx],0`, as Borland C++
3.1 does; Borland C++ 3.0 writes `mov byte ptr es:[bx+si],0`. **The signed division by 2**: the code halves
a signed number in 7 places (the kingdom map and the daily maintenance) as `cwd` ; `sub ax,dx` ; `sar ax,1`,
Borland C++ 3.1's form; Borland C++ 3.0 writes it with `idiv`. **The math library**: its conversion module
`XCVT`, as it stands in code segment 1 at offset 037A, is 531 bytes long, the size of the Borland C++ 3.1
library's module (the 3.0 library's is 527). **The linker**: the executable header's linker version bytes
are `05 0A`, TLINK 5.0 or 5.1, the linkers of Borland C++ 3.0 and 3.1. Nothing in the DLL was made by an
assembler: every function is C. The DLL is linked with TLINK 5.1 (`/Twd /s /n`).

**The two utilities** were built with Borland C++ 3.1 for DOS in the small memory model, as C programs, with
no option other than `-ms` ("Compiler options of the utilities"). No byte of their own code tells Borland
C++ 3.1, 3.0 and Turbo C++ 3.0 apart: replacing only `BCC.EXE` by Borland C++ 3.0's compiler (3.1's start-up
object, library and linker kept) gives the original EXEs, and the test objects of Borland C++ 3.0 and Turbo
C++ 3.0 are equal to 3.1's in code, data and relocations. Borland C++ 3.1 is the release because the
start-up object and the library modules inside the EXEs are 3.1's ("How the library code was identified").
Borland C++ 2.0 and Turbo C++ 1.01 give different code, and Borland C++ 4.0, 4.5 and 4.52 give different
code even with their 8086 switch. The utilities are linked with TLINK (5.0, 5.1 and 6.00 write the same
file from the same objects; the build uses 5.1, the linker of Borland C++ 3.1) and `/n`.

So one compiler built all three programs, with two option sets: the 6.x module options for the DLL and the
compiler's defaults in the small model for the utilities.

## Compiler options

**The game module.** All files are compiled with `MAKDLL.CFG` as it is. One `#pragma option -O-e -O-b`
stands in `XCLIBUR.C` after the input routine; it states what the compiler does by itself once a function is
as large as the input routine (it drops dead-code elimination, `-Ob`, and global register allocation, `-Oe`,
for the rest of the file), and the build is the same with or without it. A few source shapes are written as
they are only because the original's code or data needs them, and each is marked with a short comment where
it stands: a statement repeated in every arm of a few branches, or a `goto` to a shared tail, where the
compiler would merge equal tails in a different place otherwise; some tests written as separate steps (an
assignment followed by a test); a few local variables declared in an order or with a type (`volatile`,
`register`) that the frame layout and register use of the original need; and a few assignments the program
never reads (for example `found=0;` at the start of a function), because the original's code has the store.

### Compiler options of the utilities

Both utilities compile both their files with `-ms` and nothing else, as C programs, with no `#pragma option`
lines in their source: the small model, and otherwise the compiler's defaults (8086 code, standard stack
frames, signed `char`, register variables, no stack check, no optimisation switch). Each option below was
tried on the whole program with the build kit of the suite package (`XCLIBUR-1.9.2-suite.zip`), by adding it to the
compile lines of the
program's `BUILD.BAT` (`bcc -ms <option> -c`), and the EXE compared with the original (the originals are
20,406 and 13,960 bytes):

| Option | Player editor | Message reader |
|---|---|---|
| none added | 20,406, **identical** | 13,960, **identical** |
| `-K` (unsigned `char`) | 20,422, differs | 13,976, differs |
| `-d` (merge identical string literals) | 18,774, differs | 13,866, differs |
| `-a` (word alignment) | 20,406, differs | 13,960, identical |
| `-O` (jump optimisation) | 20,246, differs | 13,960, differs |
| `-G` (optimise for speed) | 20,918, differs | 14,088, differs |
| `-Z` (register optimisation) | 20,278, differs | 13,944, differs |
| `-Oe` (global register allocation) | 20,390, differs | 13,960, differs |
| `-Ol`, `-Op`, `-Og`, `-Ov` (each alone) | 20,310, differs | 13,976, differs |
| `-r-` or `-rd` (no register variables) | 20,422, differs | 13,960, differs |
| `-N` (stack check) | 20,486, differs | 14,024, differs |
| `-p` (Pascal calls) | 20,374, differs | 13,928, differs |
| `-1` or `-2` (80186 or 80286 code) | 20,134, differs | 13,848, differs |
| `-k-`, `-y`, `-v`, `-f-`, `-Os`, `-Ob` (each alone) | 20,406, identical | 13,960, identical |

* **`-K`, `-d` and `-a` off.** The code of both programs widens `char` values (the status of each call, among
  others) with a sign extension; the originals keep duplicate literals separately (the editor's record
  screen texts, two colour codes of the reader's title screen); and the editor's data layout differs with
  word alignment. `-a` gives the reader's original EXE all the same: it pads the 479-byte message record to
  an even size, and the extra byte falls on the alignment fill before the library's data, so the reader
  alone cannot decide `-a`.
* **Options that change nothing.** `-k-`, `-y`, `-v`, `-f-`, `-Os` and `-Ob` give the original EXEs, so
  whether the original builds used any of them cannot be told from their bytes.
* **Declaration order.** The three variables of `BTRV.C` are initialised with `0` and so stand in the
  initialised data, in definition order. The uninitialised variables of `XCLPLEDT.C` (six) and `XCLRDMSG.C`
  (three) are laid out in the reverse of the order in which they are defined, so they are defined from the
  highest address down. In the reader the long directly below the message record is also needed for the
  program to work: the get-direct call after a delete writes the position into it and the record above it.
* **Branches and frames.** The editor's display tests the user ID twice (for the good deeds and for the
  thugs) and has a separate `printf` call in each branch, one with the stored value and one with `0`, as the
  original's code has. The reader's `main` has a 214-byte stack frame: the 128-byte position block, the
  38-byte path, the 32-byte key buffer and its small locals.

## Names

The names follow one scheme in all three programs.

* **Functions.** The names that the programs themselves give are the original's. The game module's DLL
  exports `_INIT__XCLIBUR`, the start-up routine `init__xclibur` (the export table keeps only capitals with a
  leading underscore, so the lower-case spelling is ours); the EXEs export nothing, so `main` is their only
  original name. `BTRV` keeps the name by which Btrieve's C interface is known. The other functions, 82 in the
  game module and 3 in the player editor, are named for what they do (`taxman_collects_tax`,
  `kings_court_session`, `fight_the_dragon`, `check_registration_key`, `edit_player_file`,
  `show_player_record`, `edit_player_record`). The routines the game module's module block names keep the
  module's name as a prefix (`xclibur_input`, `xclibur_logon`, `xclibur_logoff`, `xclibur_hangup`,
  `xclibur_midnight_cleanup`, `xclibur_shutdown`). Every function's description ends with its address in the
  original ("Style" in `README.md`), and each address is the entry of the function in the original's code.
* **Variables.** All are named from how the code uses them: the 31 data objects of the game module's
  `XCLIBUR.C` (the module block, 20 variables the other files share and 10 private ones), the three of
  `BTRV.C` (`proc_id`, the process id the multi-user record manager hands out; `multi_user`, set when the
  multi-user record manager answered; `checks_done`, set once the first-call tests have run), the six of
  `XCLPLEDT.C` and the three of `XCLRDMSG.C`. No variable keeps a placeholder name.
* **Record members.** The record fields are named for what the code does with them: what a message prints,
  what a test compares, how a value is counted or reset, the texts of the options in the message file and the
  strings that the game prints. The game's files have eight record layouts with 67 members: the player record
  `struct player` and the message record `struct xmsg` in `SHARED\XCLRECS.H`, and in `EXCALIBR.H` the city
  record `struct city`, the county record `struct county`, the court book record `struct court`, the penalty
  record `struct penalty`, the news record `struct news` and the user's data area `struct vdarec`. The
  utilities use the game module's member names for the two records they read, so the three programs read
  alike. Where the shipped Btrieve files and the code disagree about a type, the code decides.
* **What keeps a name for its offset, and why.** 6 of the 67 members, because the code shows no single meaning
  for them; each says why in its declaration comment. Two are in the player record (`unk_0xFF`, `unk_0x103`):
  scratch words that many input states of the game use for unrelated things in turn (a count of knights taken,
  the steps in a maze, the number of mail messages read, a fine, a guilty percentage; a loop counter, the moves
  of a maze, a state to return to, a bit per joust result). Neither utility reads or writes them. Four are in
  the user's data area: two words that hold battle and duel counters or a page and a saved state in different
  states, a word that is only cleared together with another field and never read, and two bytes of padding
  that nothing uses. The stat buffer `struct stat_buf` of `BTRV.H` (5 members) and the parameter block that
  `BTRV` fills in on its stack (15 members) have every member named.
* **Parameters.** None is named by its position: every parameter of every function has a name.

## Defects of the originals that the source keeps

The source reproduces the originals' behaviour, including mistakes. A comment marked `(sic)` points each one
out: 38 lines in the game module's files carry the marker (35 as `(sic)`, 3 as `(sic:`), 7 in `XCLPLEDT.C` and
7 in `XCLRDMSG.C`.

**The game module** (the kinds):

* **Tests that can never change.** Two tests in the battle states of the input routine test the address of a
  record word instead of its value, so they have a fixed result; two tests written `!flags & 2` are never
  true; in the buying and selling of potions several tests of one count are redundant (always true or never
  false).
* **Wrong values kept.** The Taxman's percentage of defended cities reads the flag word of the Camelot city
  record instead of the record of each city, so it is 0 or 100; a test in the court-book check reads the
  offset of the file's key pointer instead of a record field; a wrong answer in one duel menu is printed as a
  character code with `%s`.
* **Format strings without their arguments.** Several `prf` calls have a `%d` or `%s` for which the original
  gives no argument.
* **Texts.** A few messages lack a closing quotation mark or a newline at the end, and one text is built with
  `sprintf` over a string just copied with `strcpy`.
* **Answers not checked.** An answer that is neither N nor Y in the alley skips the check that the player has
  enough gold, so the purse can go below zero; a counter of tries is not set to 0 in two places.

**The two utilities.** They are offline tools that the sysop runs at the console on the board's own files;
every input below is typed at the keyboard or comes from those files. For each: the input that reaches it,
the effect, an estimate of severity and the mitigation.

* **Line input without a length limit.** Every answer is read with `gets`, which has no limit: in the editor
  the file path (a 38-byte buffer), the item answer (4 bytes), the numbers (8 bytes) and the text fields of
  the record (30 bytes for the user ID, game name and sender, 3 for the location, 9 for the title and the date,
  76 for the taunt); in the reader the file path (38 bytes). Input: an answer longer than its buffer. Effect:
  the extra characters overwrite the variables that follow the buffer, or the program's stack, and the program
  can fail or the editor write a damaged record; a user ID or game name of the full 30 characters that the
  editor's prompt allows already writes one byte (the end mark) past its field. Severity: low (the tools are
  local, the typist is the sysop, and no outside data reaches them). Mitigation: read with a length limit,
  which would change the EXEs.
* **Numbers are not checked (editor).** A number is read with `atol` and stored into the field whatever its
  size; text that is not a number becomes 0, and a value too large for the field is cut to the field's width.
  Severity: low. Mitigation: check the range before storing.
* **"Abandon changes?" (editor).** An answer that is neither a number nor `D` asks "Abandon changes? (Y/n)",
  but the program asks for the item again whatever the answer, so nothing is abandoned. Harmless.
* **Failed calls go unnoticed.** The editor does not look at the status of the update and of the delete, and
  the reader stores the status of get position, delete and get direct and never reads it, printing "Message
  deleted." whatever the delete returned; a failure of the record manager is not shown. Severity: low.
  Mitigation: test the status and report it.
* **Delete without confirmation.** `D` deletes the record or the message at once. This is the originals'
  behaviour; the prompts say so.
* **Statistics failure.** If the statistics call fails, neither program closes the file before it ends.
  Harmless.
* **An unset length in the reader's first call.** The open call passes the data length before the program
  has set it, so it is whatever the stack held. The buffer passed with it is the message record, which is
  empty at that point; the record manager reads it only as the owner name of a protected file, and the
  release's file is not one, so no effect is expected (not tested). Severity: low. Mitigation: set the length
  first.
* **Message text printed as a string (reader).** The text, the title and the names are printed with `%s`; the
  record layout leaves room for each end mark, but the program does not check that the mark is there, so a
  damaged message file could run the output on into the next field. Severity: low.
* **Wrong wording (editor).** The prompt for the game name prints "Old user id is" and "NEW user id is": the
  texts are kept as they are.

## Parts of the programs that are never used

* **Game module.** Two functions are never called (`send_prfbuf_to_other_user` and `print_file_not_ready`,
  which also has a parameter nothing passes); two variables of the duel routine are assigned and never read;
  the moves left that the Questing menu works out are not used. One call (`camelot_menu_command`) is made
  before the function is declared.
* **Player editor.** The members `unk_0xFF` and `unk_0x103` of the player record are neither read nor
  written, and the editor never touches `map_seen`, `voters` and `typed_text`, though the whole record is
  read, copied and written back.
* **Message reader.** The local `p` is set twice and never read; the compiler warns about it.
* **Both utilities.** The member `unused_nkeys` of the stat buffer (the number of keys) and the rest of that
  buffer after the record count are not read.

## Limits and open questions

* **File and folder names.** The programs carry no source file names. The names of the files are ours,
  chosen from what each holds (`XCLIBUR` after the module and its start-up routine, `XCLTRAVL` after the
  journey, `XCLTAXES` after the Taxman; `BTRV.C` after the function; the utilities' files after the
  programs), and so are the folders of the code base. Where in the original source the variables were
  declared (inside the functions or at file level) the bytes cannot tell, except where the data layout needs
  one form.
* **Meanings.** The 6 members above keep their offset names; the remaining names are our reading of the code.
  The types are what the code shows (sizes, signs, pointers) and may differ from the developer's where the code
  does not tell.
* **Version.** None of the programs carries a version number of its own; the label 1.9.2 is the version line
  of the game module's message file.
* **Headers of the game module.** The 6.x kit's own headers were not available. The Worldgroup 2 SDK headers
  reproduce every function, so any difference between the two sets does not touch this module's code. The
  message headers `XCLIBRSA.H` and `XCLIBUR.H` come from the Worldgroup 2 SDK's message compiler and the
  release's message files; the `XCLIBRSA.H` of the release is an older one (it lacks the options `TELLUSRF`
  and `TELLUSRC`) and is not used.
* **The utilities' compiler release.** Borland C++ 3.1, 3.0 or Turbo C++ 3.0: the utilities' own code is the
  same in all three. 3.1 is chosen from the start-up object and the library modules in the EXEs.
* **The origin of the Btrieve interface.** The same 405 bytes of code stand in a utility program of the
  Galacticomm BBS software (`BBSRMB.EXE`) too, so the interface may be code that the module developer took
  from there or that both took from a common source. Which it is, is not known; it does not change the builds.
* **The meaning of the three `BTRV` variables** is read from how the code uses them; nothing else in the
  programs names them.
* **The utilities' linker options.** The original TLINK command lines are not known beyond what the EXEs show:
  the library order (`CS` after the program) and `/n`. A map file or other options leave the EXEs unchanged.
* **Options that change nothing** cannot be decided from the bytes (table above).
* **After a delete in the reader.** What the get-direct call after a delete does, and so which message comes
  next, is decided by the record manager and was not tested.
* **Not run.** See "How the source was recovered and checked", point 8.
