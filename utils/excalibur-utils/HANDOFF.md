# Excalibur! offline utilities: byte-exact rebuild

**All 15 distinct utilities are identical to the released files** (`cmp -s` exit 0, same SHA-256), built from
C and C++ source. Last clean run of `./build.py`: 2026-12-24, "15 of 15 identical", exit status 0.

    ./build.py                 removes build/, out/ and ref/, builds everything, compares, exit 0 only if all match
    ./build.py --keep QMAP94   one target; leaves the compiler's work files in build/QMAP94

Needs Python 3.12+ and `dosbox-staging` on the PATH (run without a display). The compilers are in `toolchain/`.
References are extracted anew from the archives on each run and checked against the SHA-256 below;
`EXCALIBUR_ARCHIVES` overrides the folder of the archives. Nothing writes to the archives.

## Targets

Archives, in `/home/retroreverse/Claude/ibw/bbs/software/MAJORBBS-WORLDGROUP/2 Modules/Games/Excalibur/`:
A = `Excalibur 2.11 DOS [2b1e9f].zip`, B = `Excalibur 2.11 DOS [542a23].zip`, C = `Excalibur 6.2x DOS.zip`
(game version 1.9.2, July 1995). The result is `out/<target>/<file>`, the reference `ref/<target>/<file>`.

| target | from | file | size | SHA-256 (rebuilt = reference) | `cmp -s` | main source |
|---|---|---|---|---|---|---|
| XCLUPD21 | A | `XCLUPD21.EXE` | 56356 | `6d9fa76247385bdea021b30ce7e8c6437ee5cde01fee41852838d1fc1282da9c` | 0 | `src/WGSERV/XCLUPD21.C` |
| RDMS1 | A | `XCLRDMSG.EXE` | 56191 | `7ef1917202687579f2cfca86c3b1a35ea441e9268288a8ee194dfb196b516dae` | 0 | `src/WGSERV/XCLRDMSG.C` |
| RDMS2 | B | `XCLRDMSG.EXE` | 56189 | `a33fe1a26b24595df7a39b85e009ff743d31407ff27f213efdad1e0885d350b3` | 0 | `src/BBSV6/XCLRDMSG.C` |
| XCLEDCTY | B | `XCLEDCTY.EXE` | 55973 | `437a9f3df6bff3ed41b694b43de77d2303480dd204e30750b2984150163ddc33` | 0 | `src/BBSV6/EDITCITY.C` |
| XCLEFIEF | B | `XCLEFIEF.EXE` | 56237 | `7aefadca9e3e5cc9c9463a54eb0834670e9baadf4d38123840c095bc4f4f6088` | 0 | `src/BBSV6/EDITFIEF.C` |
| FIEF96 | A | `EDITFIEF.EXE` | 38160 | `dcb37d9889359f3a33e3906b65151fff1a22c6578e5bbd934814790f3c15ddfe` | 0 | `src/WGSERV/EDITFIEF.C` |
| NEWFIEF | A | `NEWFIEF.EXE` | 53759 | `1a12af2a871fec39270830bc701654699914d9ca459b758e48dcc1a18967a84f` | 0 | `src/WGSERV/NEWFIEF.CPP` |
| QMAP96 | A | `QUICKMAP.EXE` | 92453 | `4226cf4320843aab2225f9a47eae13a71b3ea6c467f43fbddbea9e76c1fc232c` | 0 | `src/WGSERV/QUICKMAP.C` |
| PLED1 | A | `XCLPLEDT.EXE` | 76352 | `793cf77e15297a7b1562191e38a36dfdf4507c623df8bb311d63a4765415e82d` | 0 | `src/WGSERV/XCLPLEDT.C` |
| PLED2 | B | `XCLPLEDT.EXE` | 76351 | `a95ebfc8f1f4f48eec218d49c77fca36883f3311073cbd6adbb3e8b2a039a301` | 0 | `src/BBSV6/XCLPLEDT.C` |
| EDITCITY | A | `EDITCITY.EXE` | 23216 | `75eb4ba901bc4fcba9c484a028f02d7885a77b293374cc8cd71180398a873d04` | 0 | `src/1995/EDITCITY.C` |
| FIEF95 | C | `EDITFIEF.EXE` | 23363 | `283127bfe90488b3516f5fb6b7353f691acf1438afe98d53ca879de9e7fdb5e3` | 0 | `src/1995/EDITFIEF.C` |
| QMAP94 | C | `QUICKMAP.EXE` | 58665 | `f9afcf687bb1def012d0b673d13a454c3583c75d693edda3f384f00f8af3c7e8` | 0 | `src/1994/MANMAP.C` |
| PLED95 | C | `XCLPLEDT.EXE` | 20406 | `19d39a0c8a8be15da7f4575cfc9243a86db2943765a044ecf1d4e5954ff8aff0` | 0 | `src/1995/XCLPLEDT.C` |
| RDMS95 | C | `XCLRDMSG.EXE` | 13960 | `8e792d0b7d77b5635aa86b6a8d77580b138e99c343440cd5b683e64dd4a837d2` | 0 | `src/1995/XCLRDMSG.C` |

Duplicates, by SHA-256: EDITCITY.EXE is the same file in A and C; the 92453-byte QUICKMAP.EXE is the same in A
and B. `XCL212.ZIP` and `XCLM211.ZIP` elsewhere in the collection hold no utility that is not in this table.

## Compilers and flags

Include paths are left out here; `build.py` has them. 4.52 = Borland C++ 4.52 (BCC, TLINK), 3.1 = Borland C++ 3.1.

| target | compiler | commands |
|---|---|---|
| XCLUPD21 | 4.52 | `bcc -c -ml -2 -v -R ..\..\XCLIBUR\XCLUPD21.C` ; `tlink /v /c /x C0l.OBJ XCLUPD21.OBJ,OUT.EXE,,EMU.LIB MATHL.LIB CL.LIB` |
| RDMS1 | 4.52 | `bcc -c -ml -2 -v -R XCLRDMSG.C` ; `tlink /v /c /x C0l.OBJ XCLRDMSG.OBJ,OUT.EXE,,EMU.LIB MATHL.LIB CL.LIB` |
| RDMS2 | 4.52 | `bcc -c -ml -2 -v -R XCLRDMSG.C` ; `tlink /v /c /x C0l.OBJ XCLRDMSG.OBJ,OUT.EXE,,EMU.LIB MATHL.LIB CL.LIB` |
| XCLEDCTY | 4.52 | `bcc -c -ml -2 -v -R EDITCITY.C` ; `tlink /v /c /x C0l.OBJ EDITCITY.OBJ,OUT.EXE,,EMU.LIB MATHL.LIB CL.LIB` |
| XCLEFIEF | 4.52 | `bcc -c -ml -2 -v -R EDITFIEF.C` ; `tlink /v /c /x C0l.OBJ EDITFIEF.OBJ,OUT.EXE,,EMU.LIB MATHL.LIB CL.LIB` |
| FIEF96 | 4.52 | `bcc -c -ms -2  EDITFIEF.C` ; `tlink /c /x C0s.OBJ EDITFIEF.OBJ,OUT.EXE,,EMU.LIB MATHS.LIB CS.LIB` |
| NEWFIEF | 4.52 | `bcc -c -ml -2 -v -R NEWFIEF.CPP` ; `tlink /v /c /x C0l.OBJ NEWFIEF.OBJ,OUT.EXE,,EMU.LIB MATHL.LIB CL.LIB` |
| QMAP96 | 4.52 | `bcc -c -ml -2 -v -R QUICKMAP.C` ; `tlink /v /c /x C0l.OBJ QUICKMAP.OBJ,OUT.EXE,,GRAPHICS.LIB EMU.LIB MATHL.LIB CL.LIB` |
| PLED1 | 4.52 | `bcc -c -ml -2 -v -R XCLPLEDT.C` ; `tlink /v /c /x C0l.OBJ XCLPLEDT.OBJ,OUT.EXE,,EMU.LIB MATHL.LIB CL.LIB` |
| PLED2 | 4.52 | `bcc -c -ml -2 -v -R XCLPLEDT.C` ; `tlink /v /c /x C0l.OBJ XCLPLEDT.OBJ,OUT.EXE,,EMU.LIB MATHL.LIB CL.LIB` |
| EDITCITY | 3.1 IDE | `BC /b EDITCITY.PRJ`, options `-ml -v -ID:\BORLANDC\INCLUDE -LT:\LIB` |
| FIEF95 | 3.1 IDE | `BC /b EDITFIEF.PRJ`, options `-ml -v -ID:\BORLANDC\INCLUDE -LT:\LIB` |
| QMAP94 | 3.1 IDE | `BC /b QUICKMAP.PRJ`, options `-mh -v -ID:\BORLANDC\INCLUDE -LC:\LIB`, library modules FILES and FILES2 rebuilt |
| PLED95 | 3.1 | `bcc -c -ms BTRV.C XCLPLEDT.C` ; `tlink /c /x /n C0S.OBJ BTRV.OBJ XCLPLEDT.OBJ,OUT.EXE,,CS.LIB` |
| RDMS95 | 3.1 | `bcc -c -ms BTRV.C XCLRDMSG.C` ; `tlink /c /x /n C0S.OBJ BTRV.OBJ XCLRDMSG.OBJ,OUT.EXE,,CS.LIB` |

* `toolchain/SHA256SUMS` lists every compiler file. All were copied from kits already in this workspace
  (`wg-cs-client/toolchain`, `loc-swenson-build/I/BORLANDC` for the huge model, `solar-realms-elite-0994b` for BC.EXE).
* The three 3.1 programs with debug tables are built in the IDE, and two of them match only that way. Its linker leaves FFFF in one unused word of an enum's type
  record where TLINK.EXE writes 0000; FIEF95 and QMAP94 have FFFF.
* QMAP94 was linked with a changed CH.LIB: `FILES` and `FILES2` compiled for 128 open files instead of 20. `src/1994`
  has these two from Borland C++ 3.0's own library source (its 1991-11-11 03:00 stamps are in the EXE's debug table)
  with `_NFILE_` set to 128. The build recompiles them and replaces the modules with TLIB.

## What to know before relying on this

* **One step edits a file between compiler and linker.** For the nine 4.52 targets with debug tables,
  `upper_name()` puts the source file's *name* in the object module's first record in capitals (`editcity.c` ->
  `EDITCITY.C`). BCC 4.52 always writes it in lower case and the released files have capitals. No code or data
  is touched, and nothing is changed after the link. The 3.1 IDE writes capitals by itself, so the 4.52 IDE
  probably does too; that was not tried (it is a Windows program).
* The source is a reconstruction, not the vendor's text. Names of functions, variables, types and members, line
  numbers and time stamps come from the debug tables where a program has them; comments are ours. FIEF96, PLED95
  and RDMS95 have no debug tables, so names there are partly by analogy and the source time stamps in `build.py` are
  placeholders that do not reach the EXE.
* PLED95 and RDMS95 (`XCLPLEDT`, `XCLRDMSG`, `BTRV`, `XCLRECS` in `src/1995`) were not redone here: they are copies of the
  source in `reconstructions/forgejo-byte-exact/Excalibur/SOURCE`, built and compared again by this `build.py`.
* `TURCBTRV.C` is Btrieve's Turbo C interface of 1990, reconstructed; `FILES.C`, `FILES2.C`, `_NFILE.H` are Borland's.
* The programs were compared, not run.
* No registration code or activation constant is in the source. Nothing was committed or pushed.
