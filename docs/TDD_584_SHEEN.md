# TDD 584: a crystal's sheen (Stage 584)

Roadmap T-LIQ-18 (R-LIQ-13). The user at Stage 425's look (2026-12-12): iodine's crystals "look almost black". They
are drawn as a print of needles, each a diffuse 0.05 (the powder's, Stage 382): a real crystal shows besides its faces'
mirror, its lustre. GAME_SPEC §12.3 "A crystal's face is a mirror"; §11 "A vapour on a cold wall".

| Phase | What | Status |
|---|---|---|
| 584.1 | Where the faces' index comes from; what light a face sends | The user's choices, 2026-12-19 (§1) |
| 584.2 | Each needle a face, turned with its vessel | Built (§2) |
| 584.3 | A face's mirror, walked: the pass and the truth | Built (§3) |
| 584.4 | Tests: the faces, a face's share, the truth's rays | Built (§4) |
| 584.5 | The user's look: k by their eye | Signed off 2026-12-19 ("Go ahead, finish 584 and land it"): k 1 kept |
| 584.6 | X2 at the look: a ring's dew boiled off whole left its iodine dry | Fixed (§6) |

## 1. The user's choices (2026-12-19)

No visible-range n and k of solid iodine could be read from here: the one source found, "Some optical properties of
iodine single crystals" (J. Phys. Chem. Solids, 1963), is behind a publisher that refuses an automated fetch, and its
abstract gives only an index of about 2 from the infrared. Asked, the user chose:

- **The index by their eye**: n 2 (that abstract), k set by eye, Fresnel's reflectance of n + ik at the angle a face is
  met. To begin, k 1: 0.2 at normal incidence (`docs/DATA_SOURCES.md` "A crystal's face is a mirror", calibrated).
- **The light a face sends: the room's, as a metal's is** (Stage 109's walk, not a closed form of the room's light by
  direction, and not waiting for lamps and flames as light sources, T-BURN-12b).

## 2. Each needle a face

`print::deposit` (`optics_print.cpp`) gives each needle a face: the glass's own normal where it grew (its section's face
`x / r` across it, toward the eye), turned by a tilt uniform over a cone of `SHEEN_TILT` (30°, design), its way round
uniform: two more of the site's hashed numbers (4 and 5), so no needle moves. The normal rides the stroke
(`Stroke::nx, ny, nz`; `OpticsPrint`'s strokes carry 8 floats: ends, half, normal as the screen has it, turned with the
vessel in `place_print`) and the print's block (a stroke's second vec4: half, then the normal).

## 3. A face's mirror

- **The index**: a surface's `faces` in `data/optics/media.json` (an `nk_table`, as a material's), read into
  `MediaDef::faces_n`, `faces_k` (`chem::optics::faces`). A print whose surface names one has them in its set's liquid
  index row (3) and k row (8): a print holds no liquid. Its k over nought marks it a mirror (`optics_scene.cpp`'s
  `mirror`): its pixels follow every body its faces may show, as mercury's.
- **The pass** (`ray_met`, the first leg, a flat thing met heading away): where the ray's point is within a faced
  stroke (`print_face`, the nearest stroke's normal; `print_near` beside `print_from`), its share is the print's solid
  times `metal_reflectance(1, n, k, cos)`, and its mirror's ray starts at the crossing along the reflected way. One
  mirror is walked a ray: a face takes the walk where its share passes the mirror's met before it (the first clear
  surface, a vessel's glass in front of the crystals), whose share then shows the wall's light at the pixel (the limit
  Stage 465 draws a branch with). A face whose share does not pass it has none.
- **Kept in its pixel's beam.** A beam keeps a mirror only for the two bodies it records (those that bent its rays), so a
  face's slot is met as kind `FACE_MET` (0.25: a flat thing to every test of a kind) and the first such slot's share and
  light at each node are kept apart (`Beam::fshare`, `flit`; a kept beam two vec4s longer, `KEPT_GEOMETRY` 51,
  `KEPT_VECS` 69, `CG_OPTICS_KEPT_VECS`), read where that layer is (its share up to what the crystal covers). A ray's
  own shading (`slot_does`) passes a flat thing's mirror as a bent one's. Found by the test: before both, the pass showed
  the bare diffuse while the truth showed the glint.
- **A print over no vessel** would show no glint: a pixel is traced only where something bends its view (`beamed`), and
  a flat pixel walks no ray. A print is always on a vessel's glass (its graduations, a deposit), which does.
- **What is not turned away** is the crystal's diffuse colour as before (body_does: a print passes all, so its mirror
  adds to what it shows).
- **The truth** (`exact_ray`) walks every face's mirror and the first clear surface's both; the beam's own truth
  (`every` false) does as the pass does.

## 4. Tests

- `test_things.cpp`: a deposit's faces (unit, toward the eye, within the tilt of the glass's normal; the same face as
  the coat grows); the coat of crystals against the truth's rays, now with its faces.
- `test_reflection.cpp`: one crystal across a beaker of water in the game's room, its face met straight on and turned
  0.3 rad: at 450, 550 and 650 nm it shows 0.146 over its diffuse (0.2 of the front face's 0.73), the truth's ray's to
  1e-4; the pass's walk the truth's ray by ray (O9); its pixels settled against 64 of the truth's rays, the worst 0.55
  on the eye metric.

## 6. Found at the look: a ring's dew left its iodine dry (invariant X2)

The user's cold finger (2026-12-19) failed X2: its tube's top ring held 1e-12 mol of dissolved iodine and no water (a
save past it cannot be loaded). The room's humid air leaves dew on the ice-cold tube (Stage 441), iodine dissolves in
it, and a ring's dew given back to its gas (`deposit_on_walls`) could take its last quantum of water. Everywhere else
the last of a solvent stays while something is dissolved in it (the equilibrium's own rule); now the give-back keeps
it too: a liquid that dissolves, holding a solute, no other such liquid there, keeps one quantum. Test
(`test_cold_deposits.cpp`): a ring's iodine-bearing dew boiled off into a hot dry gas, X2 at every step (it fails
without the rule at the step the dew is gone).

The sanitizers' run found the next step: the kept quantum lets go of what was dissolved in it a quantum a step (the
wall's own settling), and the face gives that iodine straight back to the gas, from a wall that held none of it as the
step began. WD1 read "from a deposit the wall held" as the wall at the step's start (a wall that took in the step
excused); it now reads what the wall held of its solid as it gave (`Deposited::had`, the face's own clamp), and fires
on more given than that: the property as GAME_SPEC §18 states it, stricter on the amount. Its self-test gains the
corruption. The test holds every invariant at every step (a release build reports one and goes on: the first run's
WD1 went unseen here).

The land's train found one more (merged with Stage 572, whose iodine melts): a gas given back from two of its phases in
a step (the crystals given whole, then the melt's quantum) is two rows along one face, and WD1 held each row to the
ledger's sum for that gas. It now holds the rows' sum to the ledger's, read once (the amount and the enthalpy each row
carried): a quantum or a joule out of place still fires; its self-test gains a gas moved as two rows.

## 5. Open

- **Sparkle needs lights.** The room's light is the only one a face can send: most faces see the room's front face, so
  the coat shows a sheen that differs by each face's angle and the room's faces, not sparks. Lamps and flames as light
  sources: T-BURN-12b.
- **A face seen before the vessel's first clear surface** (no glass in front of the crystals): the pass makes that
  glass's mirror a later branch (Stage 133), the beam's truth its first mirror; the crystals cover what is behind them,
  so neither is seen where a crystal is.
