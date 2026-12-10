# Stage 403: a solve's rounds counted from its phases' last change

GAME_SPEC §10 (the fast equilibrium as one solve). This stage closes TDD 387's Open item "the solver's two openings of a
very supersaturated solution". debug.2's flask, 0.3 mol of copper sulfate in 50 g of water, opened either with
Cu(OH)₂ in an acidic solution or with its pentahydrate, and a change of 1e-14 in an activity chose between them. The
user chose to hold debug.2 at 0.2 mol in Stage 387 and to fix the solver in a stage of its own (2026-12-10).

## 1. The cause

The cause was not the order in which solids join. It was the solve's budget of 64 rounds in all.

At 6 mol/kg (ionic strength 24) the solution is past the activity model's range (20, Stage 256), and the opening is the
dry solve's: brought to the range's edge by the solids it takes in. That solve takes them in one at a time, each from
rest:

1. Brochantite joins at about round 7 and comes to rest by about round 36.
2. The pentahydrate joins at about round 42.
3. The solve comes to rest at exactly round 64.

With Stage 387's table of J, the last round landed on 64 and the solve rested: pentahydrate 258455958767 quanta and
brochantite 9340197. With Harvie's series (main before 387), it took round 65. That was "no rest in 64 rounds", and the
main solve failed with it. The cell then fell to the step's own settling, which made Cu(OH)₂.

A sweep of the flask's amount (0.25 to 0.4 mol, with the temporary prints of the stage's first commit, since removed)
showed that 0.3 was no special case. These solves rest in 56 to 102 rounds: 0.25 in 56, 0.27 in 95, 0.29 in 75, 0.3 in
65, 0.31 in 98, 0.33 in 77, 0.35 in 86 and 0.4 in 102. Every one over 64 fell to Cu(OH)₂ until now, so that path was
the cap's, not the chemistry's.

## 2. The rule

A change of a solve's phases starts the solve again from where it stands, and it is given its rounds again. Such a
change is any of these:

- a solid joins, goes, or is used up;
- a liquid forms;
- a gas forms;
- the range's bound holds or lets go.

`equilibrium.cpp` keeps `phases_from`, the round of the last change, and goes on while the rounds since it are no more
than `ROUNDS` (64) and the rounds in all no more than `ROUNDS_MOST` (256). Sixteen crawling rounds in a row still end
it (`CRAWL`). The reasons it gives now say which limit ran out: "no rest in 64 rounds of the same phases", or "no rest
in 256 rounds".

A solve that rests within 64 rounds in all is untouched, bit for bit, and so is every solve of the corpus.

## 3. What moved

- **The corpus** (`equilibrium.3` and the rest of `test_equilibrium.cpp`): as it was. There are 1411 open cells, 9 not
  solved (all crawls, none from the cap) and 918 within 2 quanta. The most rounds a solve takes is 30.
- **The sessions** (`make sessions-check`): digest for digest.
- **The golden records** (`verify_golden.*`, on the runners): see §5.
- **Cost**: none measured. Only a solve that used to fail takes more rounds, and none of the corpus's does.

## 4. Tests

`test_debug.cpp`, "past the range: copper sulfate over 20 in ionic strength opens with its pentahydrate, whatever its
amount (Stage 403)". For 0.25, 0.27, 0.29, 0.3, 0.31, 0.33, 0.35 and 0.4 mol in 50 g, it requires:

- the pentahydrate present;
- no Cu(OH)₂;
- the copper ion at the range's edge or under it (1.47 to 1.75 mol/kg).

Before this stage, the solves for 0.27, 0.29, 0.31, 0.33, 0.35 and 0.4 took over 64 rounds, so they would fall to
Cu(OH)₂ and fail it. With the series in place of the table (Stage 387's temporary switch), 0.3 would fail it too. Now
the table and the series give the same rounds and the same opening at every amount.

debug.2's own subcase stays at 0.2 mol (ionic strength 16, within range): there the premise "supersaturated, no
crystals yet" holds. At 0.3 the opening now always has crystals, which is the new subcase's case.

## 5. Phases

| Phase | What | State |
|---|---|---|
| P1 | The cause: the dry solve's rounds; a sweep of amounts on table and series | done |
| P2 | `phases_from`, `ROUNDS_MOST`; the reasons' text | done |
| P3 | The test across amounts; corpus, sessions | done |
| P4 | Every ctest entry on the runners (2526, verify_golden included); core under ASan on the runners (618) | done |
| P6 | The user's look; signed off 2026-12-10 | done |
| P5 | GAME_SPEC §10's sentence, 387's Open, CHANGELOG, ARCHITECTURE | done |

## Open

- None of this stage's own.
