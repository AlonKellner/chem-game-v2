# Stage 1032: the end cards show the pupil's own figures

A playtest of main 33f545248: the card shown when a tutorial completes gave figures that were not the pupil's and not the
report's.

## The faults

| Card | Repro | It showed | The pupil had |
|---|---|---|---|
| titration | follow the tutorial's own gestures (journal `play/r-titr`) | "the burette's reading (the truth): start 57.36 mL" | recorded 7.83 mL, then 33.82 mL |
| calorimeter | the same (journal `play/s-calor`) | "the water the reaction made ... now 0.02402 mol" | the report's truth, 0.04804 mol |
| henry (found here) | the same | "the CO2 syringe's pressure: start 790.6 kPa, most 790.6 kPa" | recorded 101.7 kPa, last 145.8 kPa |

## The causes

A card's line was one of two things: a quantity of an item (start, least, most, now) or a species' figures.

- `start` is the quantity as the tutorial first followed the lab: the empty burette, and the carbon dioxide's syringe
  before its plunger had moved out. Neither is a reading the pupil took.
- The calorimeter's line could give only the sodium sulfate's moles, half the water. Its label said so, but its figure
  stood beside the words "the water the reaction made".

## The fix (GAME_SPEC §13.2; no kernel, C API or host change)

- A quantity's line may show `recorded`: the first reading of it in the notebook, and the last where there are more.
- A line may be `{"label", "report": <a report row's label>}`: that row's own truth, worked out as the run ends and
  printed as its check prints it. A label that names no row with a truth is refused.

## The end cards checked

Every catalogue tutorial with `results` was followed to its end, and its card set beside its notebook and its report's
truths: demo, vacuum, solution_heat, rate, dilution, neutralisation, precipitate, fizz, boiling, hydrate, carbonate,
standard, titration, calorimeter, seed, freezing_point, boiling_point, heating_curve, syringes, siphon, boyle, charles,
henry, molar_volume, divider, hydrogen_volume, partial_molar_volume, settle_or_spin, density_column, spin_a_solution,
ethanol_rises, isopycnic, sedimentation_velocity, sedimentation_equilibrium.

Mended: titration, calorimeter, henry.

Left as they are: the other `start` lines are the bench as it stood, which agrees with the pupil's first reading where one
is taken (solution_heat, neutralisation, heating_curve, boyle). Boyle's "most 184.7 kPa" is the pressure's true peak
during the push (the pupil's reading at 60 mL is 168.4): a true figure, labelled as the most.

## Verify

`chem_tool verify ID --modes strict,person,free` and `--check bench/verify` for titration, calorimeter and henry, on the
branch (run 51415056390) and on main a651ce6078 (run 51420928664): the same on both.

- calorimeter and henry pass every mode.
- titration passes strict and person; free fails as on main (the notebook's answer 2.775 mmol against the truth 2.593):
  not this stage's, and open.
- All three golden records say a digest moved with every reading within its resolution, on main too: no digest or reading
  moves by this stage, and no record is made again.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The two line forms, the schema, GAME_SPEC §13.2 | done |
| 2 | The three cards, their tests | done |
| 3 | Verify on the runners | done |
| 4 | Sign-off | |
