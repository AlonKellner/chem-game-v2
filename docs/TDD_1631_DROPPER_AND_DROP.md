# TDD 1631: a dropper and its `drop` (dropper, stage B: the lab half)

The Inbox's design (2026-12-27): one law on the outlet's tip (stage A, 1625), then a dropper and a hand's action that lets one drop go.

## What changes

- `data/glassware.json` "dropper": a glass Pasteur dropper, a design row (`data/sources.json`: sized as suppliers list a 150 mm
  Pasteur pipette, not a standard's): 150 mm tall, 7 mm outside, 5 mm inside, 1 mL up its first 51 mm, 5 s to empty. Built as the
  micropipette's straight capillary (`glassware.cpp`), its tip's bore what that delivery time gives (0.89 mm), so its drop is the law's at
  that tip: 45.9 mg of water, in the range of a medicine dropper (45 to 55 mg, `docs/DATA_SOURCES.md`) though its tip is finer.
  `default_size`: one square wide, six tall; the author's palette offers it (`data/palette.json`).
- `drop` (`Lab::Impl::cmd_drop`, `lab_commands.cpp`): from a vessel with a delivery outlet (`outlet`, `delivery_s`): one drop, the
  drop of `lip_drop_m3` (Stage 1625), or all it holds if less (`all`), by the pour that the lab already runs (`cmd_pour`), told nothing.
  An empty press is a warning, "is empty: nothing to drop", and nothing moves (the user's rule: warn, don't refuse). A vessel with no
  outlet: refused. Schema (`schema_tables.cpp`; `data/schema/*`) and the written procedure (`procedure.cpp`: "let a drop go from ...").
- Tests (`native/tests/game/test_dropper.cpp`): five presses, each the law's 46 mg within 3 %, the tube gaining what the dropper loses,
  nothing told; the last press of less than a drop gives all of it, leaves the glass's film (3.5 mg, a tenth of a drop at most),
  the next press warns and moves nothing; a tube is no dropper.

## Left to the next stage

The hand's press of a held dropper over a vessel (`ui*.cpp`, with Screen), its row in `data/gestures.json` and script
`data/gestures/drop.txt` (Stage 1438), and a person-paced test.
