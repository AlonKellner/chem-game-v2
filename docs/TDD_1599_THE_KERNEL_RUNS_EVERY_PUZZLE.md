# Stage 1599: a kernel stage's ask names its run of every puzzle and experiment

Watch, 2026-12-26, at the inbox's word. Tooling: no game code, no record.

**Why.** Stage 1393 gave each species its own slope in the solver, and puzzle 40's solution then failed P1 on main
(`lab_tests.puzzles_1301.2`; mended by Stage 1577). A branch's gate leaves out the entries over 10 s. The user's rule since
(2026-12-26): a stage that changes `native/core` runs every puzzle's and every experiment's test on the runners before its ask.

**The run.** `make kernel-check`: a remote check of the entries `^lab_tests\.[a-z_]*(puzzle|experiment)` (312 on 813c9e7f5), the long
ones too, at every sample, with no result kept from before. It asks for a clean tree, as the run counts for a commit.

**The ask.** `make ask` looks for it (`tools/kernel_run.py`), among the remote runs asked on this Mac, and writes into the request what
it finds: the run and that it passed, what it failed, that it still runs, or that there is none. The inbox's `decide` looks again and
warns where none passed at the commit asked. Neither refuses: the inbox judges, a failure of main's own among the rest.

Beside it, the review gate's refusal of a request that names no author (asked with a branch's tools from before Stage 1591) says
what to do: merge main and ask again.

A run counts where it asked for just these entries, of a tree as committed, on the commit asked or on one that differs from it by a
clean merge of main and generated files alone (`tools/follow.py`).

| Test (`kernel_run.py --self-test`, a scratch repository) | Holds |
| --- | --- |
| the kernel left alone | nothing said |
| no run; fewer entries; at fewer samples; an uncommitted change in it | none counts |
| passed, failed (its entries named), still running, GitHub not answering | each said; only the first is ok |
| the kernel changed since the run; main merged cleanly since | not counted, and the older named; counted |
| `inbox.py --self-test` | the words are shown in the request; `decide` signs, warns, and keeps what is found then |

## The boiling layers too (Stage 1657; Watch, 2026-12-27, at the inbox's word)

Stage 890 landed with `lab_tests.layers_boil.1` broken: a train leaves it out by its time limit, and this run asked for puzzles and
experiments alone, so main's full run found it. The run now asks for `lab_tests.layers_boil*` as well: 9.2 runner-minutes by the
median of main's runs (3.5, 3.5, 1.2, 1.0). An earlier kernel-check, without them, no longer counts.

Left out still, by the same measure: 49 entries of over 200 s, 341 runner-minutes, more than the 10 the inbox set. A kernel stage can still break one of
these unseen until main's full run. In minutes (a name with no prefix is of `lab_tests`):

verify_keys.demo 14.0, next_body.8.2 12.1, drop_body.2 11.6, recorder.1.4 11.5, flame_colours.3 11.5, next_body.8.0 11.5,
drop_body.3 11.2, next_body.8.1 10.8, glare_drawn.4 10.6, balloon.8 10.5, walls.5 10.0, carry_record_over 9.2,
stir_near_brim.5 8.7, drop_body.1 8.6, stir_near_brim.6 8.3, recorder.1.2 7.5, glare_drawn.5 7.5, controller.4 7.3,
resting_lab.6 7.2, flocs_lab.7 6.9, recorder.1.5 6.8, tutorial.2 6.8, recorder.1.7 6.5, recorder.1.6 6.4,
verify_golden.copper_ore 6.4, ui_candle.7 6.1, drop_body.4 6.0, recorder.1.0 6.0, metal_copper_ore.1 5.7, balloon.9 5.6,
metal_copper_ore.2 5.4, carry_record 5.3, alum_lab.6 5.3, metal_copper_ore.3 5.1, glare_drawn.3 4.9, a11y.3 4.8,
verify_golden.triiodide 4.6, work.5 4.3, verify.11 4.3, verify_golden.ammine 4.3, alum_lab.11 4.2, verify_keys.extraction
4.1, flame_revision.5 3.9, verify_keys.ammine 3.8, shares.6 3.7, verify_golden.hydrogen_volume 3.6, smooth_screen.18 3.6,
plume_lab.1 3.6, flame_colours.4 3.5.
