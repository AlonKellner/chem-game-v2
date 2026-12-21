# TDD 655: main's Windows smoke runs again: Godot's zip unpacked without unzip, the builds' caches kept, the flame fields taken (Stage 655)

**In short:** main's full verification on 977d2c04d (run 50706966471, 2026-12-21 05:16) failed in `smoke /
windows-godot`: `unzip: command not found` (exit 127), in the step that unpacks Godot's Windows zip. The workflow had
not changed; windows-latest's Git bash no longer has `unzip`. Both Windows steps that unpack Godot (smoke.yml's
`windows-godot`, release.yml's Windows package) now use Python's `zipfile` (`python -I -m zipfile -e`), which every
runner image has. The macOS and Linux steps keep `unzip`, which their images have.

A second fault behind it: `smoke / windows` (the engine-free build) was cut at its job's 120 minutes on 12-20 and
12-21 (it passed on 12-19 in 89). A job cut at its limit runs no further step, so its compiler cache, though saved
`if: always()`, was never kept: every next run started cold and was cut again. On this branch both Windows jobs ran
cold and were cut at 120 minutes too. Each build step now has a limit of its own, 100 minutes, under the job's 150:
cut there, what compiled is saved and the next run goes on from it, until a build ends within its limit and the
smoke runs.

That was not enough, and its runs (50787798747, 50805125831, 50825250779) showed two more:
- **No ccache was installed on the Windows runners,** so what the cache kept was the generators' outputs alone (22 MB),
  and every run compiled everything. Both jobs now install it. The cache's key was the commit, which a second run of one
  commit cannot save under: it is the run's now.
- **The flame fields were solved there, every time.** The lab waits on `chem_flamegen`; the other runners take its rungs
  from the store (`tools/flame_fields.py pull`, Stage 505, in `setup-linux` and `setup-mac`), and the Windows jobs, which
  use neither, did not. In run 50825250779 the engine-free build reached 175 of 601 steps, `chem_tests` linked and
  nothing of the lab begun. Both jobs now pull them, and so does the Windows package in release.yml (with ccache).

No behaviour of the lab changes, and no record does.

## 1. Verification

| Phase | What | Result |
|---|---|---|
| 1 | main's run 50706966471, `smoke / windows-godot` | fails: `unzip: command not found` |
| 2 | smoke.yml dispatched on this branch, `os: windows` (run 50765318328) | Godot unpacked by zipfile (its step passed); both jobs then cut at 120 min, building cold |
| 3 | main's history of the two jobs | windows: passed 12-19 (89 min), cut 12-20 and 12-21; windows-godot: failed at unzip since 12-19 at least |
| 4 | the build steps limited at 100 min, the jobs at 150; dispatched again (runs 50787798747, 50805125831) | both builds cut at 100 min; the cache kept was 22 MB: no ccache on the runner |
| 4b | ccache installed, its cache keyed by the run (run 50825250779) | both cut at 100 min; `chem_tests` linked, the lab waiting on `chem_flamegen`; the caches kept 49 and 250 MB |
| 4c | the flame fields' rungs pulled from the store (run 50846392660, on those caches) | **both jobs pass:** the engine-free build 10 min and its smoke, the extension 11 min and the GUT suite |
| 5 | `make gate SKIP_GODOT=1` | ok (136 entries run) |

**Not run:** release.yml's Windows package has the same changes (zipfile, ccache, the rungs) and was not dispatched: it
builds a release, which only the user asks for. It is to be checked, with Stage 674's packaging step, at the next one
(the inbox, request 126).
