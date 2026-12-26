# TDD 1508: tests that could not fail, made able to

QA (ledger Q-16), read on main of 2026-12-25 23:45. Each test below passed whatever its subject did, or checked less than
its name or comment says. Each is tightened to its own words; no limit is loosened and none chosen from a reading.

| Test | What let it pass | Now |
|---|---|---|
| `plume: its heat flux through every height is its source's heat, ...; and the check fires on one that is not (Stage 319)` | `check_heat` read its slices from `at` itself, so no plume could make it fire; the "self-test" checked `flux_w`'s arithmetic, never the check | `check_heat` over slices given at their heights (`plume.hpp`); the self-test hands it one slice a tenth too deep at 0.3 m among good ones and it names 0.3 m |
| `surface: H1, a vessel's liquid adds up with its surface's shape, ...` | `{ "test_tube", 20 }`: data/glassware.json's tube is 18 mL, `find` gave none and the loop `continue`d without a word | 18 mL, and `REQUIRE` in place of the skip |
| `experiment quota: followed with its own gestures, ...` | "a hand's within 10 %" as `Approx(1.90).epsilon(0.12)`, which is relative to the larger: -12 % to +13.6 % | 1.71 < malachite < 2.09 |
| `deposits: with no iodine no iodine deposits: what its walls take is the room's water (Stage 441)` | its one CHECK inside a loop over deposits: with none at all, no check ran, and water was never looked for | the same, and a water deposit counted (> 0) |
| `puzzle labels: every puzzle bench opens, and each of its vessels that holds anything wears a label (Stage 1247, Stage 1508)` | one label anywhere on the bench passed it (a goal's own) | each vessel that holds liquid or solid wears a `label:<id>:` of its own, each bench and vessel without one named; an empty vessel (a cup, a funnel with paper, a flask) is told by its name (Puzzle's rule, ledger Q-23: held of every vessel it failed six empty ones in `wait_pour`, `cloud`, `wrong_kept`); it fires on `cloud` with its cloudy water's labels taken off |
| `shares: ...` (the trust pages of beer and calorimeter) | a loop that skips every other experiment: one renamed takes its checks away | both pages read (`pages == 2`) |
| `flat: every bench painted flat is what a host can draw, ... (Stage 261)` | benches the screen does not open alone are skipped; a part where none opens passed empty | more than 10 benches painted in each part |

Left, said: the two converge tests whose names describe their setting ("give up their excess at once", "grows alone")
check the convergence their names end in; `CHECK(true)` in two threaded tests is the "closes clean" a crash would fail.
