# TDD 263: macOS on CI is the smoke in main's verification, and nothing more

The user, 2026-12-06: almost every session was waiting for CI jobs. "Let's try to keep macOS runs to a bare
minimum, smoke on the full verification on main, and nothing else. Anything more extensive than that should be
handled manually, without automation."

## 1. What was found

- GitHub gives the repository 5 macOS runners at once against Linux's 20. Every gate put a macOS job in that queue:
  `gate.yml`'s `macos` job (the Mac's share, 109 entries, at `full` and for the sanitizers' tree at every level) in each
  pre-land, each land's `main (full)` and `main (asan)`, and each `verify-main`. `smoke.yml`'s macOS job ran after every
  land, and `impact.yml` ran nightly on macOS in 4 shards.
- Remote runs added full suites: `make remote-check OS=macos` (two of Stage 257's, one of Stage 256's) each held the
  5 runners for most of an hour, and every pre-land's `gate (full)` waited behind them for its one macOS job.
- Linux runs every entry but the Mac's share. That share exists because the Mac's records pin Apple's libm's last bits
  (Stage 254's probe). Stage 257 takes the lab off libm, and after it lands the share can move to Linux.

## 2. The change

- `gate.yml`: no `macos` job; the verdict merges Linux's shards alone. Both trees and every level are Linux's.
- `remote.yml`: no macOS build or shards. `tools/remote.py` refuses `--os macos` and any command that writes a record
  (the Mac's to write, here); a check leaves `tools/ci/mac_only.txt`'s closure to this machine and says how many
  entries (`left_to_the_mac`). `tools/converge_survey.py --remote` is `linux` alone.
- `smoke.yml`: an `os` input (`windows-linux` after a land, the default; `macos`; `all`); its macOS job runs only when
  asked. `verify-main.yml` asks for it (`macos smoke`, `os: macos`): CI's one automated macOS run, once main is quiet.
  `gh workflow run smoke.yml -f os=macos` by hand.
- `impact.yml`: no nightly schedule; dispatched by hand (`make impact-map` makes the map here).
- `release.yml` is unchanged: dispatched by hand, or a push to `package/**`.
- Docs: `docs/WORKFLOW.md` ("Local runs and remote runs", "CI"), `CLAUDE.md`'s Testing lines, the Makefile's hints
  (the records: `LOCAL=only REASON='records'`), `mac_only.txt`'s header.
- Nothing of the game's: tooling alone. No digest, record or session is read or moved.

## 3. What is left to this machine

| What | Where it runs now |
|---|---|
| The Mac's share (`mac_only.txt`'s closure: the records' digests) in the release tree | `make gate` (its fast tier) before each commit; `make check` / `make sessions-check` by hand |
| The Mac's share under the sanitizers | `make gates` here when a stage wants it (no automated run) |
| Records (sessions, golden records, pace's floors, times) | here, `LOCAL=only REASON='records'` past `LOCAL_MOST_S` |
| The impact map | `make impact-map`, or `impact.yml` by hand |

## 4. What was measured

| Check | Result |
|---|---|
| `remote.py --self-test` (ctest `remote_self_test`) | ok: `--os macos` and a record's command refused; a check's Mac entries counted |
| The workflows' YAML | parses; `gate.yml`'s verdict needs no `macos` |
| CI's full gate on the pre-land's merge (19ad7535b) | ok, 25.2 min: Linux's build, 6 shards, the Godot suite; no macOS job |

## Open

- Once Stage 257 lands (the lab off libm, the Mac, Linux and wasm bit for bit), empty `mac_only.txt` so the Mac's share
  runs on Linux again, in every gate.
- `impact.yml` could run on Linux (its tracer needs `LD_PRELOAD` instead of `DYLD_INSERT_LIBRARIES`), then nightly again.

## What was done

| Phase | Work | State |
|-------|------|-------|
| 263.1 | The workflows, `remote.py`, the survey, docs | done |
| 263.2 | The commit gate; the pre-land; the land; the peers told | done: signed off by the user, 2026-12-06 |
