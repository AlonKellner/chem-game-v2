# TDD 1432: the calculators' form: typed formulas, units checked and converted, CA1

GAME_SPEC §13.34, §18 CA1. Stage A of the calculators the player builds (`docs/roadmap/CALCULATORS.md`; the user's
puzzle 53, third round; q1479, the seven recommendations approved on 2026-12-25). Engine-free and pure: nothing on the
screen (stages C and D, with Screen), and an input's source declared alone (stage B fills it, with CL2 and the ±).

| Phase | What | Test |
|---|---|---|
| 1 | `lab/calculators.hpp`: the JSON form (`read`, `write`), names (`valid_name`), `problems` | `test_calculators.cpp` (lab_tests) |
| 2 | Units: `parse_unit`, `convert`, `words`, `si`; formulas parsed and their dimensions checked; `evaluate`, `evaluate_formula` | `test_calculators.cpp` |
| 3 | `complete`; the constants and `M(formula)`; CA1 and its self-test | `test_calculators.cpp` |
| 4 | `data/calculators.json`: CODATA 2018's R, F, N_A; Stage 58's sums as the given calculators, equal to `lab::calc` | `test_calculators.cpp`; ctest `data_sources` |
| 5 | `chem_tool calc` | ctest `chem_tool_calc` |

## The form

`{"name", "inputs": [{"name", "unit", "source"?}], "results": [{"name", "unit", "formula"}]}`, one for a puzzle's file
and a player's progress file alike (point 1 of the design). `source` is `typed` (as given, and left out when written),
`reading` or `shown`; this stage only keeps it. Read strictly, as `lab/schema.hpp`'s formats are: an unknown key, a key
of the wrong type or a missing one is refused, naming where. The format is not yet declared in `lab/schema.hpp`: no
authored file holds a calculator until stage D (progress) and stage E (puzzles), and a new checked-in JSON Schema is a
golden for the user's approval; it is declared with the first file that carries one.

## Names: one token whatever their words

The rule chosen, and why:

- **A name is words; its unit is apart.** The user's labels carry their units in brackets ("chalk amount (g)"). A name
  that held its unit would make a unit's change a name's change, and a formula's bracket ambiguous. So the form keeps
  `name` and `unit` apart, and a name holds no `+ - * / ^ = ( )` nor `× ÷ − ·`. It starts with a letter (a number at a
  token's start is always a number), its words one space apart. Digits and words like "per" are free: "chalk dissolved
  per 1 mL of vinegar" is a name.
- **Longest match, at a word's end.** At each place the lexer tries every name the result may read (the inputs, the
  results above), the constants and the functions, and takes the longest that ends at a word's end: "molar mass" before
  "mass", "R" never inside "Rate". Any run of spaces matches a name's single space. Case is exact (completion offers the
  right case; a near miss in another case is named: "did you mean 'mass'?").
- **Its unit after it is read past.** `chalk dissolved per 1 mL of vinegar (g) × vinegar volume (mL)`, as the user wrote
  it, evaluates; a different unit there is refused ("volume is in mL, not L"), since implicit products are not taken
  and the bracket can mean nothing else.
- **x is ×** where it stands alone and no name begins there.

## Units

A unit is a dimension over the SI's six base units (kg, m, s, mol, K, A) and a size; formulas are worked in SI and a
result converted to its stated unit at the end. The lab's units are a fixed list of exact definitions (no prefixes in
general, so `min` is never milli-inch and `Pa` never peta-a). Compound units: products (space, `*`, `·`, `.`), a `/`
putting all after it (to the end or its bracket) under the line, so `J/mol K` is J/(mol K) as a chemist writes it,
whole powers (`^2`, `3`, `²`, `-1`), brackets, `1`. `+` and `−` need one dimension; log10, ln and exp a plain number;
sqrt a unit with a square root; a dimensional base a constant power giving whole exponents.

**°C.** The rule chosen: °C or K alone is a temperature (a point; °C's offset 273.15 K); Δ°C and ΔK are differences;
inside a compound unit a degree is a kelvin's size (J/(g °C) is J/(g K)). Points are counted statically through the
formula (a weight: a point 1, a difference 0; added and subtracted with the terms; scaled by a plain number that names
nothing; carried through a product with anything else, as its kelvin; not known where two sides that count points are
multiplied): T2 − T1 is a difference, T1 + rise a point, (T1 + T2) ÷ 2 a point, T1 × V2 ÷ V1 (Charles's law) a point,
q ÷ (m c) a difference. A result in °C must come to a point, in Δ°C to a difference, in K to either (a kelvin is the
same number for both), never to a sum of temperatures (T1 + T2) nor, in °C or Δ°C, a product of them; each refusal
says which. A temperature worked out by a law from no temperature (P V ÷ (n R)) counts none: it is stated in K. Why: the difference of two Celsius readings is the first-year calculation (q = m c ΔT) and must
not shift by 273.15; a typed rise is a difference by its unit (Δ°C, or K), never by its name. A temperature in a product
is its kelvin (R × T), as the gas law needs.

**Puzzle 53's example.** As the user wrote it, "chalk dissolved per 1 mL of vinegar (g)" × "vinegar volume (mL)" =
"chalk amount (g)" is a mass times a volume, and a checked unit refuses it ("the formula gives a quantity in kg m^3, not
a mass (g)"): what dissolves per 1 mL is a mass per volume, g/mL, and with that unit it gives grams (the test holds both).
No special case reads "per 1 mL" in a name. Stage E writes puzzle 53's calculator with g/mL.

## Formulas

Recursive descent: `expr = term (± term)*`, `term = unary ((×|÷) unary)*`, `unary = ± unary | power`, `power = primary
(^ unary)?` (right to left; −2^2 is −4), `primary = number | name | constant | M(formula) | fn(expr) | (expr)`. Two
values side by side are refused (no implicit ×). Each refusal names its column (characters, from 1) and its reason; the
dimension refusals name both sides with their units ("mass (g) + volume (mL): a mass and a volume cannot be added").
Arithmetic through `chem::portable` (ctest `lab_no_libm`); a whole power by repeated products.

**Constants** (`data/calculators.json`'s `constants`): R, F and N_A, CODATA 2018's, exact from the SI's defining constants
(N_A k, N_A e); `docs/DATA_SOURCES.md` "Calculators' constants (Stage 1432)", the citation in `data/references.json`.
**M(formula)**: `lab::calc::molar_mass` on the table the calculator is evaluated with (a refusal says which element the
tables lack).

## Completion

`complete(calc, result, typed)`: the longest end of `typed`, starting at a word's start, that some name begins (any
case), and every name it begins, in order: the inputs, the results above, the constants, the functions. After an
operator or a space, every name. Pure: the screen (stage C) replaces from `from`.

## CA1: a result is its formula's

`check_CA1(table, calc, inputs, shown)` evaluates each result again over the inputs and the results **shown** above it
(each held alone, so a moved earlier value shows in the later one), and fires where a result shown differs from it by
more than 1e-12 (relative), where one is shown that its formula cannot give (a name not there, a unit of the wrong
dimension or a point/difference mismatch), where one is refused that its formula gives, or where the count differs. The
self-test (`calculators: CA1 holds ...`) fires it on each. `chem_tool calc` runs it on its output (exit 3 where it
fires).

## The given calculators

Stage 58's sums in the form, each held equal to `lab::calc`'s at 400 sets of values (relative 1e-12): an amount from a
mass (`moles`), a mass from an amount (`grams`), making a solution (`solution_grams`: M × mL × g/mol, the 1/1000 the
units' own), a dilution (`dilution_ml`), the percent yield (`percent_yield`: g ÷ g in %). Stage 58's molar mass takes a
formula, which is no quantity: it is `M(...)` in any formula. The limiting reagent stays the reaction view: a reaction is
no input, and the least of its reactants' extents is no formula (no `min`); a given reaction's could be written, but not
the view's choice of reaction.

## Records

None moves: nothing a bench, a play, a session or a picture runs reads `lab::calcs` (the screen does not use it yet),
and Stage 58's `lab::calc` is unchanged. No golden is added.

## Left out

- A number with a unit inside a formula (pH's `−log10(c ÷ 1 M)`): log10 of a concentration is refused for now; stage C
  decides with Screen whether a formula takes unit literals.
- The format in `lab/schema.hpp` and `data/schema/` (above): with the first authored file that holds a calculator.
- The C API (`cg_*`): the screen's stage adds what it needs.

## Tests (lab_tests, `test_calculators.cpp`)

- `calculators: puzzle 53's chalk in vinegar, its names one token each and its units read past (Stage 1432)`
- `calculators: the form is strict, naming where; names are words, their units apart (Stage 1432)`
- `calculators: a formula's refusals name the place and the reason (Stage 1432)`
- `calculators: units are checked and converted, the refusals saying why (Stage 1432)`
- `calculators: names complete what is typed, the longest part that any name begins (Stage 1432)`
- `calculators: the constants are CODATA 2018's, R and F from the SI's defining constants, and M(formula) the tables' molar mass (Stage 1432)`
- `calculators: the given calculators are Stage 58's sums, equal to them over many values (Stage 1432)`
- `calculators: CA1 holds a calculator's results to its formulas and fires on one corrupted (Stage 1432)`
- ctest `chem_tool_calc`: a given calculator over values in other units, a formula in a unit asked, a refusal (g + mL).
