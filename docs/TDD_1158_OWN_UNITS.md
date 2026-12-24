# TDD 1158: each quantity a check row shows in its own unit (Stage 1158)

Playtest's third report (inbox q1073, main 0ee99898c, journal f4): flames step 6's check row read "now 2.00 mL" of a
flame's load (`flame_umol`). `lab::shown` gave a quantity the lab reads itself (`fixed`) with no format of its own
"%.2f mL", the fault Stage 1033 mended for the tap alone. No behaviour of the kernel or the lab changes.

| Phase | What | Done |
|---|---|---|
| 1 | The test, failing on main ("2.00 mL" where "2.00 umol") | yes |
| 2 | `shown`'s last branch for `fixed` quantities: `%.2f` and `lab::unit(q)` | yes |
| 3 | Sign-off | |

## What changes

- `shown` (native/game/src/conditions.cpp): a `fixed` quantity reaching the last branch is shown as `%.2f` and its
  unit (`lab::unit`). Three were shown in mL against their own unit: `flame_umol` (umol), `head_mm` (mm),
  `suspended` (%). The rest that reach it (`gas_ml`, `condensed_ml`, `liquid_ml`, `solid_ml`, `cloud_ml`,
  `boundary_ml`, `plunger_ml`) are named in mL and are shown as before.
- The qualitative rows (Playtest: "the qualitative rows use it too") are the same `shown`.

## Tests

`test_card_verbs.cpp`, "each quantity a check row shows is in its own unit" (Stage 1158): a flame's load whole and by
one element in umol; and every `fixed` quantity with a unit of its own ends with that unit. On main: 2 checks and 2
quantities fail ("2.00 mL"); on the branch it passes.

## Records

The screen's words only: verify's readings are the lab's. The eight experiments showing those quantities (flames,
qualitative, manometer, rates, batch_settling, settle_or_spin, size_by_settling, spin_law) verified on the branch.
