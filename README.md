# Excalibur! (`XCLIBUR.DLL (+ 2 DOS EXEs)`)

Unified MajorBBS / Worldgroup source repository (DOS + NT + support utilities).

## Status Summary

| Field | Value |
|---|---|
| **Module / Game** | Excalibur! |
| **DLL / Binary ID(s)** | `XCLIBUR.DLL (+ 2 DOS EXEs)` |
| **Version(s)** | 1.9.2 |
| **DOS Platform** | Yes (BC++ 3.1 NE16) |
| **NT Platform** | Yes (BC++ 5.0 PE32, Worldgroup 3.x NT port in `nt/`) |
| **DOS Byte-Exact** | Whole-DLL Exact |
| **NT Byte-Exact** | Port (no original NT binary; see [RELEASE_NOTES.md](RELEASE_NOTES.md)) |
| **Humanization** | Full |
| **Source Unification** | Unified DOS + NT single-source tree + all 15 offline utilities attached |
| **Support Utilities** | 15 offline utilities in `utils/excalibur-utils/` (all byte-exact) |

## Build & Verification

```bash
python3 build.py                 # build & verify all targets (DOS, NT, utils)
python3 build.py --target dos    # DOS only (or BUILD_TARGET=dos)
python3 build.py --target nt     # NT only  (or BUILD_TARGET=nt)
python3 build.py --target utils  # support utilities only
```

Original per-target handoff and recovery notes are preserved in `dos/`, `nt/`, `utils/`, or `docs/`.

## Known Original Bugs & DOS/NT Notes

> Preserved verbatim to maintain byte-exactness (`cmp -s` exit 0) against the original binary.

- **Preserved original bugs / `(sic)` quirks:**
  - `XCLPLEDT.C`: /* (sic) gets() has no length limit; the path holds 37 characters */
  - `XCLPLEDT.C`: /* (sic) the file stays open: this return does not close it */
  - `XCLPLEDT.C`: /* read the answer as text; (sic) gets() has no length limit, the */
  - `XCLPLEDT.C`: /* not a number and not D: offer to abandon. (sic) Whatever the */
  - `XCLPLEDT.C`: /* (sic) both lines say "user id" for the name */
  - `XCLPLEDT.C`: /* (sic) the status of the delete is not looked at */
- **Documented match-only forms, quirks & divergences (from original handoff/recovery docs):**
  - *Result:*
    - The origin of the Btrieve interface.** The same 405 bytes of code stand in a utility program of the
    - The meaning of the three `BTRV` variables** is read from how the code uses them; nothing else in the
    - The utilities' linker options.** The original TLINK command lines are not known beyond what the EXEs show:
  - *Targets:*
    - PLED95 and RDMS95 (`XCLPLEDT`, `XCLRDMSG`, `BTRV`, `XCLRECS` in `src/1995`) were not redone here: they are copies of the
    - `TURCBTRV.C` is Btrieve's Turbo C interface of 1990, reconstructed; `FILES.C`, `FILES2.C`, `_NFILE.H` are Borland's.
    - The programs were compared, not run.
- **256-Line DOS Testing (`node-cap-retest`):** Scales cleanly to 256/256 concurrent live gameplay (`M5/Camelot`) with zero GPFs.

## Preservation & Rights Disclaimer

I claim **no ownership, copyright, or rights of any kind** over this software or this reconstructed source code. All rights remain with the original author(s) and rights holder(s).

This full decompilation is shared solely for historical preservation, education, bug fixing, and keeping decades-old software running on modern systems where the original source code is no longer publicly available. With modern LLMs, anyone can already decompile legacy binaries like this on their own—by sharing the finished reconstruction, I hope to save others from repeating the exact same compute-heavy experiments, wasting time, money, and electricity, and driving up power and GPU prices for everyone else.

- **If you are the original rights holder and lost your source code:** You are completely free to take this reconstruction and make it your own.
- **If you are the original rights holder and do not want this code hosted here:** Please contact me and I will gladly remove the reconstructed source code right away. If removed, I will replace it with a deterministic decompiler and script pipeline so that anyone who already owns an original binary can regenerate the code locally without needing an LLM—avoiding the wasted power, money, time, and hardware/energy cost of repeating the work.
