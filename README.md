# Excalibur! (`XCLIBUR.DLL (+ 2 DOS EXEs)`)

Unified MajorBBS / Worldgroup source repository (DOS + NT + support utilities).

## Status Summary

| Field | Value |
|---|---|
| **Module / Game** | Excalibur! |
| **DLL / Binary ID(s)** | `XCLIBUR.DLL (+ 2 DOS EXEs)` |
| **Version(s)** | 1.9.2 |
| **DOS Platform** | Yes (BC++ 3.1 NE16) |
| **NT Platform** | No |
| **DOS Byte-Exact** | Whole-DLL Exact |
| **NT Byte-Exact** | N/A |
| **Humanization** | Full |
| **Source Unification** | DOS-only + all 15 offline utilities attached |
| **Support Utilities** | 15 offline utilities in `utils/excalibur-utils/` (all byte-exact) |

## Build & Verification

```bash
python3 build.py                 # build & verify all targets (DOS, NT, utils)
python3 build.py --target dos    # DOS only (or BUILD_TARGET=dos)
python3 build.py --target nt     # NT only  (or BUILD_TARGET=nt)
python3 build.py --target utils  # support utilities only
```

Original per-target handoff and recovery notes are preserved in `dos/`, `nt/`, `utils/`, or `docs/`.

## Known Original Bugs & DOS/NT Divergences (For Future Light-Patch Pass)

> Kept verbatim in this repository to preserve byte-exactness (`cmp -s` exit 0). Planned for cleanup in a future light-patch branch.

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
