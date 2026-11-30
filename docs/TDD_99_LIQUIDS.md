# TDD 99: Liquids of their own, and liquids that do not mix (Stage 99)

## The request

The first stage of the plan's second part (approved by the user on 2026-11-28: "liquids of their own, and liquids that
do not mix"), what every instrument of liquid in glass, of mercury and of floats stands on. Split with Stage 108
(`docs/TDD_108_LIQUIDS.md`), which gave each liquid its density, viscosity and rows, and NRTL for liquids that mix; it
left here: mercury's vapour, each liquid's compressibility and surface tension, and layers of liquids that do not mix.
The user's choice on 2026-11-30 ("Approved, proceed"): whether two liquids mix comes from the activity model fitted
to measured mutual solubilities, not from a table of pairs that never mix.

## The design

- **Mercury and dodecane** (GAME_SPEC §10): entries in `data/liquids.json`. Mercury's density Holman and ten Seldam
  1994's (Cook's density at 20 C, Beattie's expansion), its compressibility theirs, its vapour a species calibrated to
  Huber, Laesecke and Friend 2006's vapour pressure. Dodecane by Lemmon and Huber 2004's equation of state and Huber,
  Laesecke and Perkins 2004's transport, its vapour calibrated as Stage 108's vapours were.
- **Each liquid's compressibility**: `compressibility` in Kell's form, a cubic fitted to each reference equation of
  state's values at 1 atm. Stage 88's potential summed over a cell's liquids: every term of `Sealed` and `Pressed`
  that held `V_l κ` becomes a sum of each liquid's own, written so that one liquid's is Stage 88's to the bit.
- **Each liquid's surface tension**: `tension`, Mulero, Cachadiña and Parra 2012's terms; a cell's liquid's the mean
  by volume. Read by the tube's long bubble (Stage 98).
- **Two liquids in a cell: the hull.** The pairs that split are used with their own NRTL parameters. A flash
  (Michelsen's convex `Q` for the liquids' shares, successive substitution for their γ) finds the liquids a cell's
  composition stands as (`thermo.cpp`: `flash`, `liquids_of`); each species' activity is its activity in any of them.
  One Gibbs function still: the entropy `−R Σ n ln a` and every equilibrium read it through `ln γ` as before.
- **Solutes' solvent**: molality per 55.51 mol of the liquids that dissolve (`dissolves`; `Mix::solvent`), not of
  every liquid.
- **Layers** (GAME_SPEC §6; `strata.cpp`): a column's alikeness counts liquids (`contrast`); neighbours that would be
  two liquids meet at a boundary (`apart`: no merge as alike, no gradient to resolve, no exchange by stirring), a
  cell of two liquids parts (the densest into a layer under it), each liquid species crosses between layers down its
  activity among the liquids alone (`liquids_cross`: Fick between layers that mix; to saturation across a boundary).
- **The lab**: the quantity `liquids` (how many stand in a vessel, one over another); the experiment
  `oil_and_water` (dodecane, then mercury, into a blue solution).
- **The picture** (`optics_scene.cpp`): a body's liquid has one index, its liquids' mean by volume. A liquid metal
  lying under another liquid is left out of that mean (with mercury in it, all of the beaker was black) and drawn in
  its own layer's band by its extinction, 4πk/λ: a level band no light crosses, as mercury was drawn before Stage
  78. Alone in its vessel it is still Stage 78's mirror.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 99.1 | Data: mercury, dodecane, the vapours' calibration, compressibilities, surface tensions, the pairs' solubilities; sources and gates | Done |
| 99.2 | Each liquid's compressibility and surface tension in the core; water to the bit | Done |
| 99.3 | The hull: two liquids in a cell, the solutes' solvent; the invariant L1 | Done |
| 99.4 | A column's layers of liquids that do not mix: alikeness, boundaries, parting, crossing | Done |
| 99.5 | The lab: the quantity `liquids`, the picture, the experiment `oil_and_water` (strict, free, at a person's pace) | Done |
| 99.6 | Documents, the commit gate and the pre-land, the user's sign-off (2026-11-30: "Approved, merge and proceed. Please document the mercury thing and implement the mirror version on a later stage, but soon") | Done |

## Measured

- Mercury: density within 2 parts in 10⁶ of Holman and ten Seldam's equation from −20 to 300 C (13595.08, 13545.854,
  13533.59, 13351.42 kg/m³ at 0, 20, 25, 100 C); vapour pressure within 0.15 % of Huber, Laesecke and Friend's from
  0 C (0.261 Pa at 25 C), boiling at 629.84 K (629.77); compressibility 4.018·10⁻¹¹ per Pa at 25 C, a twelfth of
  water's; brim-full and sealed it rises 45 bar a kelvin (α / κ; water 4.5); its Cp / Cv comes out 1.148 (measured
  about 1.14).
- Dodecane: vapour pressure within 1.6 % of its equation of state's from 0 to 216 C, boiling at 490.15 K (489.41).
- A cell of water and cyclohexane, whatever their shares: water at an activity of 0.999988, cyclohexane 0.99963
  (their measured solubilities, 1.2·10⁻⁵ and 3.7·10⁻⁴); it boils at 69.41 C (measured heteroazeotrope 69.40).
- Mercury, water and dodecane in one cell: three liquids, each at an activity of 1 within a part in a thousand.
- A column: 50 g of water and 30 g of dodecane in one cell are two layers in half a second of steps, the oil holding
  6.1·10⁻⁴ of water; water put over dodecane goes under it; with mercury three layers, which a stirrer's full turning
  for ten seconds leaves three; dodecane crosses into the water at the law's rate (2.00·10⁻¹¹ mol in 10⁴ s against
  2.03·10⁻¹¹); copper sinks through water and floats on mercury.
- The experiment `oil_and_water`: 40.0 mL of dodecane over the blue solution (all its copper) over 9.97 mL of
  mercury; saved and loaded, the same lab.
- Goldens and every earlier test unchanged: a column of one liquid is as it was.

## Found

- **A gas under a pascal in a tube's void had no temperature (T3).** Mercury's vapour at 25 C is a quarter of a
  pascal; the closure and the tube hold anything under a pascal to be a void, and book a void's energy to a pascal
  of its volume: a few quanta of vapour parted off as a slug of their own stood in a cell whose energy was off by
  more than all the heat they hold. Now such a gas stays with its liquid when a slug parts (`tube.cpp`), and a
  barometer's void is a true one.
- **NRTL's third liquid.** Fitted at α 0.2 to solubilities of a part in 10⁹, the pairs with mercury had τ of 20,
  at which NRTL's Gibbs energy of mixing dips, half and half, under the two liquids that are there: the flash found
  the two, and the new L1 (a stability test worked out apart from the model) refused them. Refitted at α 0.1; the
  fitting tool now checks every pair for no liquid under its tangent (`hull_over`).
- **doctest's `Approx(x).epsilon(e)` allows `e (1 + |x|)`.** On a number far under 1 it checks nothing: a
  solubility of 1.8·10⁻⁴ "was" 6.1·10⁻⁴. This stage's tests compare with `.scale(0.0)` (relative). Made so, they
  showed two things the loose ones hid: a dry room's air draws the water out of an oil layer faster than it crosses
  in from the water under it (right: the tests' room is now moist), and a parting that sent the wrong liquid down
  when the other was under a quantum (mended). Some twenty older checks of small numbers in `native/tests` are loose
  the same way (diffusion coefficients, small amounts); not changed here (Open).

## Open

- (Built: Stage 127, `docs/TDD_127_STRATA.md`.) **Each layer's own index in the picture, and mercury a mirror under water** (the user, at the sign-off: to be
  documented, and the mirror built "on a later stage, but soon": **Stage 127**, the next of this plan's, before
  Stage 100). What is drawn now, and why:
  - A vessel's liquid bends light by one index, the mean of its liquids' by volume (`optics_scene.cpp`, where a
    body's liquid row is made); its layers differ by height in what they absorb (the band sets), not in index. So
    oil over water shows no line between them but by colour.
  - Mercury's index is a metal's (n about 1.9, k about 5 in the visible: Stage 78's reflectance is its Fresnel
    term at the surface a ray meets). Taken into the mean with water's, it made the whole liquid a grey half-metal
    whose surface turned every ray back: the beaker was black from its brim down, the blue solution with it.
  - So a liquid metal lying under another liquid (`metal_under_liquid`: a body with two layers or more, a liquid
    of a complex index, another liquid over it) is left out of the mean, and its own layer's band takes its
    extinction, 4πk/λ (`add_metal`; only where it is a thousandth of the layer or more: the 10⁻⁹ of it that
    dissolves in the oil greyed the oil): a level band no light crosses, dark, with nothing mirrored in it. That is
    how mercury was drawn before Stage 78. Alone in its vessel it is still Stage 78's mirror
    (`test_reflection.cpp`: "mercury under water ...").
  - What a real beaker shows and this one does not: the mercury's top a mirror seen through the water (the room
    and the vessel's own wall in it, tinted by the solution over it), its sides a mirror through the glass, the
    curve of its top (mercury does not wet glass); and a bright line where clear oil meets clear water, by the
    step in index (1.42 to 1.33).
  - Tried and dropped: mercury as the solids' bed (it lies as a powder's heap: `contents.cpp`'s sediment is a pile
    at its angle of repose, half of it pores).
  - What Stage 127 is to do: each layer of a body's liquid a medium of its own in both tracers and the truth (its
    own index, complex for a metal, and its own absorption), the boundary between two a level surface that bends
    and turns back by Fresnel's law as the liquid's top does; then the mean and `add_metal` go.
- **Older tests' loose comparisons** (above): every `Approx` on a small number should be relative; a pass over
  `native/tests` would show what then fails.
- **Dodecane with ethanol and with acetone** mixes ideally here. They mix fully at 25 C but far from ideally (upper
  critical points near 12.5 C); the vapour-liquid data read were of low confidence.
- **Solubilities at other temperatures**: τ is held at every temperature, so a pair's solubilities are its 25 C ones.
- **What is dissolved does not cross a boundary** (its partition between two liquids: iodine's extraction).
- **A heavier liquid falling through a lighter one in a wide tube** (Stage 102, with the columns of mercury: it needs
  the two liquids' interfacial tension). In a tube slugs of liquids that do not mix stay in the order they came.
- **Stirring makes no drops.** Each liquid is stirred in itself; a real stirrer breaks one into drops in the other
  for a while (an emulsion), which then part.
- **A cell's surface tension** is its liquids' mean by volume (a little ethanol lowers water's far more).
- **Boiling's bubbles** are still water's alone (`bubbles.cpp`): the other liquids boil without the picture.
- **A salt's effect on what a liquid dissolves of another** (salting out): the flash reads the liquids alone.
