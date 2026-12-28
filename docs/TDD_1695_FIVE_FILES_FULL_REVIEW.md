# Stage 1695: five data files go to the full review; the passes' budget recorded once

Tooling. No behaviour of the game changes; no golden moves.

## The five files

The review audit of 2026-12-28 (inbox q1857) found that science reviews were 47 % of what reviews cost, and that
`data/*.json` sends every data file not named elsewhere there. The user's word, 2026-12-28T07:44Z, on q1857:

> "Five files: Recommendations approves"

`tools/review/routing.json` names them on the full route: `data/gestures.json`, `data/about.json`, `data/knobs.json`,
`data/palette.json`, `data/structure_pictures.json`. Each was opened first:

| file | what it holds |
|---|---|
| gestures | the screen's gestures and their scripts |
| about | text for a reader; "no number here is data" |
| knobs | the knobs' names, kinds and words; "no number here is data" |
| palette | the author mode's items, design values "as the game's benches give them" |
| structure_pictures | laid out at build by `chem_tool structures --write`, held by ctest `structures_drift` |

`data/glass_modes.json` and every other data file stay on science; a change that also touches one of those still takes the
strongest route. `tools/review/required.json` is not touched. `review_gate_self_test` holds the five, glass_modes, and a mix.

## The passes' budget

`tools/pass_budget.json` was last written by Stage 1429. Counted again at each landing since that touched the shader, with
the record's own tools: Stage 1616 added 470 instructions to each of the 11 passes that trace; 1681 and 1690 moved them by
16 at most. All within the 2 % slack, so no gate failed, but three later stages wrote the record again beside their own work and
were blocked in review for it. It is recorded here once, at main after Stage 1690.

`make ask` now says so where a branch changes the record and neither the shader (`native/game/shader/`), the host's part of
it (`native/hosts/godot/optics_compute.*`) nor the counter (`tools/pass_compile.py`): put main's back, or INCOMPLETE with the
reason (as this stage must). `pass_compile.py` already writes only with `--write`. The self-tests' clock was mended by Stage 1686.
