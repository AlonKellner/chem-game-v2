# Stage 896: main builds on Windows and on the web again

Watch, 2026-12-23 (ledger reported:1797998519 and reported:1797998520): main's verification of 720eafcc8 (run
51216756440) found two builds broken. They went unseen while main's long tests were red, because these checks were
skipped then.

- **Windows** (`smoke / windows`, `smoke / windows-godot`): `native/hosts/chemsim/chemsim.cpp` included `unistd.h`
  (Stage 711), which Windows does not have. Its one use is the interrupt handler's `write(2, ...)`. On Windows the same
  call is `io.h`'s `_write`, as Stage 809 already does in the reworked chemsim.
- **Web** (`determinism / wasm`): `native/game/src/walls.cpp`'s memo `Hash` (Stage 591) returned a 64-bit mix as
  `size_t`, which has 32 bits on wasm (`-Wshorten-64-to-32` is an error). The mix is now done in `uint64_t` and cast
  to `size_t` explicitly. Wall agreed (walls.cpp is Wall's).

- **Web, behind it** (found by the whole wasm build, run 51244369789): `chem_tool`'s link, `wasm-ld: error: initial
  memory too small, 25325856 bytes needed`. Its static data and main's 8 MB stack had passed Emscripten's 16 MB
  default. `-sINITIAL_MEMORY=64MB`; it grows from there as before (`ALLOW_MEMORY_GROWTH`, at most 4 GB).

**Since:** Stages 717, 734 and 739 landed (chemsim's split into its shell, lab, folder and line editor), and their
chemsim.cpp no longer writes from the interrupt handler, so main's merge took it whole and this stage's chemsim change
is gone. Their new files include `unistd.h` and `termios.h` unguarded; Stage 809 (built, its Windows build on
GitHub) guards them for Windows. Main's Windows build stands on 809, not on this stage.

No behaviour moves and no digest moves. The hash only places a memo's entries in their buckets (found by `Key ==`), and
on 64-bit builds its value is the same bits as before. The wasm build stopped at its first error, so the whole wasm and
Windows builds were run on GitHub before the ask, not the one file.

## Checks

- `smoke.yml` with `os=windows` on the branch (run 51244374540): windows and windows-godot green.
- `determinism.yml` (wasm) on the branch: run 51244369789 compiled and failed at the link (above); run 51248620219 on
  the fix.
- The branch's own gate (release, the digests).

## Phases

| Phase | What | State |
|---|---|---|
| 1 | chemsim's write by platform; walls' hash cast | done |
| 2 | Windows and wasm builds on GitHub | running |
| 3 | Sign-off (the inbox), land PRIORITY=1; ledger fixed | |
