# Calculators the player builds (the user's puzzle 53, third round)

Asked as inbox question 1479 (pre-checked by Puzzle). The user, 2026-12-25: all seven recommendations approved. Build
stages A to F, sequencing C and D with Screen. The questions below are kept with their approved answers (the first of
each).

The user's words, as Puzzle relayed them:
- Puzzles and players define calculators with named variables, e.g. "chalk per mL (g)" × "vinegar (mL)" = "chalk (g)".
- A puzzle provides a calculator when it first teaches a calculation; later the player makes their own.
- A variable is typed by hand, taken from an instrument, or read from a property the puzzle shows freely.
- Later, a calculator can be a signal for controllers, monitors and sensors, e.g. a threshold calculated as it goes.

What exists today:
- `lab/calculator.hpp` (Stage 58): fixed sums. Molar mass, grams and moles, making a solution, dilution, the limiting
  reagent, yield.
- Stages 1391 and 1404: the prediction (what two substances do), and the calculator tab that shows it.
- `lab/signals.hpp`: parts on the bench (monitor, controller, timer...). A monitor compares a Quantity to a fixed value.
- Instruments read the truth plus a seeded offset, rounded to their resolution (`lab/instruments.hpp`).

## The design (recommended answers; each may be changed)

**1. What a calculator is.**
- A calculator has a name, its variables and its results. Each variable has a name, a unit and a source. Each result has
  a name, a unit and a formula over the variables, and over results above it.
- Example: puzzle 53's first given calculator, in the user's words:
  - inputs: "chalk dissolved per 1 mL of vinegar (g)" and "vinegar volume (mL)";
  - result: "chalk amount (g)" = the first × the second.
- It is data, in one JSON form. A puzzle's file holds the ones it gives, and the player's progress file holds the ones
  the player makes. The same engine-free code evaluates both (`lab/calculators.hpp`).

**2. Formulas are typed, with names completed as you type.** Allowed:
- `+ − × ÷`, powers, brackets, and `log10 ln exp sqrt`;
- the sourced constants (R, F, N_A, from the citations registry);
- `M(CaCO3)`: a molar mass by `lab::calc::molar_mass`.
- Each variable is one token, however many words its name has.
- Alternative: building formulas from blocks, which is slower to use and to build.

**3. Units are checked and converted.**
- Adding g to mL is refused, with the reason said. mL × g/mL gives g, and mL with L is converted.
- The result's stated unit must be the formula's, or one it converts to.
- This is the first-year skill the calculator teaches: no number is shown without its unit.

**4. Where a variable comes from:**
- (a) **Typed**: a number and its unit.
- (b) **An instrument reading the player has taken**: one picked from the notebook's readings, e.g. "the balance on
  beaker A, 14:02". It is the instrument's reading as shown (its offset and resolution), never the truth. It holds that
  value until the player takes a new reading and picks it. A notebook calculator is never live; live inputs belong to
  point 8.
- (c) **A property the puzzle shows freely**:
  - a number on a given label ("0.10 M HCl");
  - a fact on a met substance's compendium page (density, molar mass: sourced, as 1295 shows them);
  - a value the puzzle states in its text.
- A secret vessel gives only what its details' own lines show: since Stage 1424 (q1472), its weight ("N g in it") and
  its temperature, never what is in it.
- Never the simulation's hidden state. An invariant holds this (CL2, below): a calculator reads only what the screen
  shows.

**5. Uncertainty.** A result shows ± from its inputs' stated errors: each instrument's accuracy, and a typed value's
last digit. It is first-order propagation, shown in sensible figures ("2.47 ± 0.03 g").
- Alternative: no ± at first, added in a later stage.

**6. Who makes them.**
- A puzzle that teaches a calculation gives its calculator, filled in. Its inputs are said and its formula can be read.
  The player fills the sources.
- Later puzzles give none: the player makes their own in the calculator tab (new, copy, edit, delete). The player's own
  are kept across puzzles in the progress file.
- A puzzle may say `"calculators": "none"` where the skill itself is being tested, or `"given only"`.
- The fixed sums of Stage 58 (molar mass, solution, dilution, limiting reagent, yield) become the first given
  calculators, in the same form. One system, no special path.
- The prediction (1391) stays its own view.

**7. On screen.**
- The calculator tab lists the given calculators, then the player's own.
- A calculator opens as rows. Each input has its name, unit and source: a field, a picker of readings, a picker of shown
  properties. Each result has its formula and its value.
- A result eases to its new value (SM1). A refusal (units, a missing input) says why on its row.
- Person-paced tests are written first. Screen reviews a mock-up before it is built.

**8. Later: a calculator as a signal.**
- A new part kind, "calculator", on the bench (signals §13.3). Its inputs are wired from sensed quantities, read through
  their instruments (with lag and resolution, as a monitor reads), and from other parts.
- Its result feeds a monitor's threshold or a controller's target, live each step, deterministic and digested.
- Example: "stop when the acid added reaches 1.00 × the moles of base weighed".
- It comes after the notebook calculator has landed, and is designed again then with Puzzle and Screen.

**Invariants (GAME_SPEC §18):**
- CA1: a result equals its formula over its inputs, and its unit is the formula's.
- CL2: no input reads what the screen has not shown the player (the truth behind a reading, a secret bench's contents).
- Each has a self-test that fires on a corrupted calculator.

## The stages (each landed before the next starts)

A and B are engine-free. C and D touch ui*.cpp, so they are sequenced with Screen.

| | What |
|---|---|
| A | `lab/calculators.hpp`: the JSON form; formulas parsed, units checked and converted; CA1; `chem_tool calc`; Stage 58's sums as given calculators. **Built** (Stage 1432, `docs/TDD_1432_CALCULATORS_FORM.md`, GAME_SPEC §13.34); the limiting reagent stays a view (a reaction is no input's quantity, a least-of no formula's) |
| B | The inputs' sources: typed, readings taken, shown properties; CL2; uncertainty. **Built** (Stage 1485, `docs/TDD_1485_CALCULATOR_SOURCES.md`, GAME_SPEC §13.34, CA2); the screen's pickers and the notebook's "+" for a details line are C's |
| C | Screen: a given calculator used in the tab (mock-up to Screen first; person-paced tests first) |
| D | Screen: the player's own (new, copy, edit), kept in progress; the puzzle's `calculators` switch |
| E | Puzzle (its own stage): given calculators written into the walk-throughs where puzzles first teach a calculation: 53 first, then 34, 46/47, and 18 (density = mass ÷ volume) |
| F | Later: the calculator part on the bench (point 8), designed again first |

## Questions for the user (recommended first)

1. Typed formulas with names completed as you type (recommended), or built from blocks?
2. Units checked and converted, refusing nonsense (recommended), or plain numbers?
3. An instrument input is a reading the player took, kept until they pick a new one (recommended), or live?
4. "Shown freely" means given labels' numbers, met substances' sourced page facts, and the puzzle's stated values, never
   hidden state (recommended). Anything to add or remove?
5. Results carry ± from the instruments' stated errors (recommended), or no uncertainty at first?
6. The player's own calculators are kept across puzzles, and a puzzle may turn them off (recommended)?
7. The bench part (a calculator as a signal) comes after the notebook calculator, and is designed again then
   (recommended)?
