# TDD 279: the passes' budget held alike on every machine

GAME_SPEC §12.3 (The pass's digest); the roadmap's T-REN-LEAN-0 (Stage 259's gate, mended). No behaviour: a test's
rule and its record.

ctest `shader_compiles` (Stage 259, `tools/pass_compile.py`) failed on this Mac on main's own tree, so every
session's `make gate` failed here whatever its branch held (reported by Stage 274's session, 2026-12-07).

## 1. What was found

- The entry holds two counts a pass to `tools/pass_budget.json`. Stage 259 held them **to the instruction where the
  tools are the record's** (Homebrew's glslang 16.7.0 and spirv-opt v2026.4, this Mac's) and **within 2 % where they
  are others** (the runners': apt's), since another version writes a little more or less for the same source.
- Stage 255 changed the host's wrapper (a pass's size its own, not the screen's): six instructions more in seven
  passes. Its pre-land and its land ran on the runners, within the 2 %; nothing there could see six instructions.
  On this Mac the same tree is over its record. Stage 253 added two or three more:

| Pass | Instructions: the record | main at 04bc9a1ef | | Written out: the record | main at 04bc9a1ef | |
|---|---|---|---|---|---|---|
| SCREEN | 43,602 | 43,611 | +9 | 466,994 | 467,002 | +8 |
| BEAMS | 43,762 | 43,771 | +9 | 1,563,088 | 1,563,096 | +8 |
| RESAMPLE | 5,385 | 5,393 | +8 | 9,733 | 9,749 | +16 |
| METER | 1,144 | 1,150 | +6 | 1,686 | 1,692 | +6 |
| BEAMS_GROUPS | 49,224 | 49,233 | +9 | 2,030,149 | 2,030,157 | +8 |
| BEAMS_LEAN | 43,532 | 43,541 | +9 | 265,593 | 265,601 | +8 |
| BEAMS_GROUPS_LEAN | 48,994 | 49,003 | +9 | 265,596 | 265,604 | +8 |
| the other six | | | 0 | | | 0 |

  (At 9690ecbd, Stage 259's land, every pass is its record's; at 98c64bc3a, after Stage 255, the seven are six over.)
- So the rule had a hole and a trap together: **what decides a land (the runners) allowed what the one machine with
  the record's tools refused**. A change under 2 % lands unsaid, and then stops every other session's commit gate.

## 2. What changed

- **One allowance, on every machine**: a pass may be up to 2 % over its record (`SLACK`), whatever the tools. The
  rule a land is held to is the rule a commit is held to.
- **The entry says when the counts are no longer the record's** (with the record's own tools): how many passes, and
  the most by which one moved, with the command that records them. A stage that adds to a pass still re-records in
  the open (`python3 -I tools/pass_compile.py --write`); one that adds over 2 % must.
- **The record made again at main's tip** (the table's right-hand counts).
- What the budget is for is kept: a pass cannot grow by more than 2 % over its record unsaid, however many stages
  add to it, since the record moves only by `--write`. Growth of a few instructions is no longer a failure anywhere.

Not done: a record a tools' version (each machine exact to its own). The runners' counts would have to be read back
from a run and written here by hand at every shader stage; the 2 % does the same work with nothing to keep.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 279.1 | The allowance alike on every machine; the entry's line where the counts moved; the record at main's tip | done |
| 279.2 | The user's sign-off | signed off 2026-12-07 ("Sign off and land 279"), after the pre-land: the local fast tier and CI's full gate on the merge with 04bc9a1ef (run 47784747571, 10.8 min) |

## 4. Tests

| Test | Result |
|---|---|
| `pass_compile.py --self-test` (ctest `pass_compile_self_test`): the same, 2 % over, over it, under, a pass more, a pass less | ok |
| ctest `shader_compiles` on main's tree before the record was made again | ok: "7 no longer at the record's counts, the most +0.36 %" |
| the same after | ok: 13 passes, each its record's |
| `make gate` | ok |
