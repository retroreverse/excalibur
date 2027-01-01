# Release Notes — Excalibur! v1.9.2 — Worldgroup 3.x NT Port (`XCLIBUR.DLL`)

## What's Fixed / New in This Release

- **New Worldgroup 3.x NT Port:** Added a native 32-bit Worldgroup 3.x NT build of `XCLIBUR.DLL` (167,936 bytes, exporting `_init__xclibur`) using Borland C++ 5.0 (`BCC32` + `TLINK32`) along with `nt/build.py`, `nt/BUILD.BAT`, `nt/XCLIBUR.DEF`, and `nt/wg3_compat.c`.
- **Freshly Compiled Message Catalogs:** Built `XCLIBUR.MCV` (63,791 bytes) from `XCLIBUR.MSG` and `XCLIBRSA.MCV` (590 bytes) from `XCLIBRSA.MSG` using `WGSMSX.EXE`.
- **Unified Single-Source Tree:** Minimal `#ifdef GCWINNT` guards in `dos/SOURCE/SHARED/XCLRECS.H`, `dos/SOURCE/XCLIBUR/EXCALIBR.H`, `dos/SOURCE/XCLIBUR/XCLIBUR.C`, and `dos/SOURCE/XCLIBUR/XCLTRAVL.C` preserve 100% source compatibility with the MajorBBS 6.x DOS build.

## DOS vs NT Behavioral & Compatibility Choices

- **256-Line Safety:** Per-user state lives in the dynamic volatile data area (`dclvda(sizeof(struct vdarec))`), all live account lookups use `uacoff()`, and the remaining legacy `user[othusn]` reference in `send_prfbuf_to_other_user()` is guarded to use `usroff(othusn)` on NT.
- **Btrieve / DFA Compatibility:** `nt/wg3_compat.c` maps all 20 legacy DOS Btrieve calls (`opnbtv`, `setbtv`, `rstbtv`, `absbtv`, `gabbtv`, `insbtv`, `dinsbtv`, `updbtv`, `dupdbtv`, `delbtv`, `clsbtv`, `qrybtv`, `qnpbtv`, `qeqbtv`, `qgtbtv`, `qltbtv`, `qlobtv`, `getbtv`, `obtbtv`, `anpbtv`) to Worldgroup 3.x DFA APIs (`dfaOpen`, `dfaSetBlk`, `dfaRstBlk`, `dfaAbs`, `dfaGetAbs`, `dfaInsert`, `dfaInsertDup`, `dfaUpdate`, `dfaUpdateDup`, `dfaDelete`, `dfaClose`, `dfaQuery`, `dfaQueryNP`, `dfaQueryEQ`, `dfaQueryGT`, `dfaQueryLT`, `dfaQueryLO`, `dfaGetLock`, `dfaAcqLock`, `dfaAcqNPLock`), including NULL-safe `clsbtv()` and scratch-buffer handling when `NULL` is passed as a destination buffer.
- **Exact On-Disk Record Layouts:** All 7 Btrieve record structs (`struct player`, `struct xmsg`, `struct city`, `struct county`, `struct court`, `struct penalty`, `struct news`) use `#pragma pack(push, 1)` with 16-bit `xcl_i16`/`xcl_u16` (`short`/`unsigned short`) fields on NT, verified at compile time in `nt/wg3_compat.c` (`272`, `479`, `38`, `30`, `1367`, `42`, and `165` bytes respectively), preserving binary compatibility with the original `.DAT` files without database conversion.
- **Editor & Module Callbacks:** Uses the Worldgroup 3.x NT `bgnedt` function pointer from `majorbbs.h` with `SHORT (*)(SHORT)` completion callbacks (`finish_court_deposition`, `finish_mail_message`), `HMCVFILE` handles for `game_msgs` and `option_msgs`, and a `VOID (*)(VOID)` status wrapper (`xclibur_status`).
- **Registration Check Preserved:** The original registration-keyword check (`check_registration_key` in `dos/SOURCE/XCLIBUR/XCLTAXES.C`) is preserved verbatim from v1.9.2.

## Built-vs-Copied Asset Manifest (`excalibur-nt-port-nt.zip`)

### Built from Source
| File | Size (bytes) | Origin |
|---|---:|---|
| `XCLIBUR.DLL` | 167,936 | Freshly compiled from `dos/SOURCE/XCLIBUR/{XCLIBUR,XCLTRAVL,XCLTAXES}.C` + `nt/wg3_compat.c` (Borland C++ 5.0 `BCC32` + `TLINK32`) |
| `XCLIBUR.MCV` | 63,791 | Freshly compiled from `XCLIBUR.MSG` via `WGSMSX.EXE` |
| `XCLIBRSA.MCV` | 590 | Freshly compiled from `XCLIBRSA.MSG` via `WGSMSX.EXE` |

### Copied Unaltered from Original v1.9.2 Distribution
| File | Size (bytes) | Purpose |
|---|---:|---|
| `XCLIBUR.MDF` | 423 | Worldgroup / MajorBBS module definition file |
| `XCLIBUR.MSG` | 84,730 | Game text catalog source |
| `XCLIBRSA.MSG` | 6,091 | Configuration & options catalog source |
| `XCLPLYRS.DAT` | 8,192 | Virgin Btrieve player database (272-byte records, includes stand-in King) |
| `XCLCITYS.DAT` | 5,632 | Btrieve cities database (38-byte records) |
| `XCLCNTYS.DAT` | 26,112 | Btrieve counties/map database (30-byte records) |
| `XCLMSGS.DAT` | 5,120 | Virgin Btrieve player mail database (479-byte records) |
| `XCLBOOK.DAT` | 10,752 | Virgin Btrieve King's Court book database (1367-byte records) |
| `XCLPNLTY.DAT` | 2,048 | Virgin Btrieve penalties database (42-byte records) |
| `XCLNEWS.DAT` | 2,048 | Virgin Btrieve town crier news database (165-byte records) |
| `XCLCITY.NAM` | 642 | City name list |
| `XCLDSRT.NAM` | 1,009 | Desert county name list |
| `XCLFRST.NAM` | 1,015 | Forest county name list |
| `XCLMNTN.NAM` | 1,036 | Mountain county name list |
| `XCLPLAIN.NAM` | 1,000 | Plains county name list |
| `XCLSWMP.NAM` | 888 | Swamp county name list |
| `XCLIBUR.TXT` | 87,452 | Original documentation / user manual |
| `README.TXT` | 4,080 | Original v1.9.2 readme |
| `REVHIST.XCL` | 14,046 | Original revision history |

### Documentation
| File | Purpose |
|---|---|
| `RELEASE_NOTES.md` | This changelog, compatibility notes, manifest, and install guide |

## Sysop Installation

1. Back up any existing `XCLIBUR.*`, `XCLIBRSA.*`, and `XCL*.DAT` files in your Worldgroup 3.x NT server directory.
2. Unzip `excalibur-nt-port-nt.zip` into your Worldgroup 3.x NT server directory (skip overwriting `XCL*.DAT` if you are upgrading an existing installation with saved players/world state).
3. Run Worldgroup Configuration (`WGSETUP` / `CNF`) to verify module options (`XCLIBRSA.MSG`), add Excalibur! (`XCLIBUR`) to your menu tree, and restart the BBS.
4. To reproduce the original unmodified MajorBBS 6.x DOS binary, build from `dos/SOURCE/XCLIBUR/` with Borland C++ 3.1.
