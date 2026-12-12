# TDD 425: a vapour deposits on a cold wall (Stage 425)

The user's ask: Stage 382's Open "A deposit on a cold surface" (a cell is one temperature: crystals came back only
where the whole cell cooled, never on a cold flask's floor over a warm beaker, the demonstration's), then "Approved,
land and proceed" (2026-12-12) with this stage recommended. Their choices (2026-12-12):

- **Any cold wall**: any wall ring (Stage 53) a gas touches, colder than its vapour's saturation, takes a deposit, a
  solid held by the ring's cell (GAME_SPEC §11 "Deposits"): a beaker's own upper walls, a flask of ice water resting
  on its mouth. One law, no lid's special case.
- **Iodine first**: the law is any vapour's, switched on by a reaction's data; iodine's now. "Generalized condensation
  should be one of the next stages" (the user): water's dew and every vapour's condensing on cold glass, liquid or
  solid, follow this one (Next).

**Bit:** a behaviour change only where iodine is (a reaction's new key; a ring's cell holds nothing but glass
elsewhere, and its rate is zero with no vapour). A digest moves where a bench holds iodine; the sessions with none
keep theirs (to be checked: a save that lists a ring's species).

| Phase | What | Status |
|---|---|---|
| 425.1 | Spec and data: the analogy (Chilton and Colburn, Lienhard eq. 11.73) and its source's rows, the gate at Example 11.13; `iodine_sublimation` deposits on walls; bare glass takes the first molecule (a simplification) | Done |
| 425.2 | The kernel: a wall's face (`Edge::deposit`, `LinkKind::Wall`), its coefficient the lab's; the vapour moved along it and made solid in the ring's cell, back where the ring holds it and is warmer than the gas's saturation (`deposit_on_walls`); WD1 | Done |
| 425.3 | The lab: each ring's face in a gas (its dry span, a dry floor; a stood vessel's outside in the other's gas) its coefficient from its air-side heat coefficient; a deposit in the view; a cold test tube stood in a warm beaker (the cold finger). The user (2026-12-12): "Cold finger now, flask next" | Done |
| 425.4 | The pass: a ring's deposit drawn as crystals on its glass, a print (Stage 345's) of needles each its own width, grown from nothing; the GPU's and the truth's | Done |
| 425.5 | The experiment "Iodine on a cold finger" (`data/benches/cold_finger.json`); a person-paced screen test | Done |
| 425.6 | The user's look; records; docs | |

## 1. The law (§8, §11)

A wall's face meets a gas whose vapour of species `X` is at concentration `c` (mol/m^3; the cell's, uniform). At the
face the gas holds `X` at `c_w`, its saturation over `X(s)` at the wall's temperature `T_w` (the reaction's
equilibrium there, as Stage 382's `c_eq`). What crosses the face, mol/s:

    N = h_m A (c - c_w)

`A` the face's area, `h_m` its mass-transfer coefficient. The flow that carries the heat between that face and that
gas carries the vapour too: the heat and mass transfer analogy (Chilton and Colburn), for the same geometry and flow,

    h_m = h / (rho c_p) Le^(-2/3),   Le = alpha / D

`h` the face's heat coefficient as the lab has it today (Churchill and Chu on a vertical ring, a disc facing down or up),
`rho c_p` and `alpha` the gas's, `D` the vapour's diffusion coefficient in it (Stage 382's, Takahashi's). Iodine in air
at 25 °C: `D` 0.081 cm^2/s, `alpha` 0.22 cm^2/s, `Le` about 2.7, `Le^(-2/3)` about 0.52.

- `N > 0`: the vapour deposits. On bare glass too: the first molecule is taken (no nucleation barrier: a
  simplification, `data/simplifications.json`; iodine deposits on glass at slight supersaturation).
- `N < 0`: the deposit sublimes back into the gas, only while the ring holds some (bare glass gives nothing).
- The latent heat is the ring's (the solid is made in its cell), so a cold wall warms as it takes the vapour.
- What the deposit does to the wall's heat (a crust's resistance, §11) is left out: iodine's 0.45 W/(m K) through a
  tenth of a millimetre is 0.2 % of a glass wall's resistance (a simplification).

## 2. Where (the lab, §6)

Each ring's contact with its vessel's top cell, over the liquid's surface (the dry span), and each ring's facing gas
(Stage 71: a vessel stood in another's gas), and a vessel resting on another's mouth: its floor's base faces the gas
of the vessel under it (no longer the room). The round flask of ice water on a beaker is the demonstration's.

## 3. Drawn (§12.3)

A ring's crystals are a print (Stage 345, `OpticsBody::Print`): straight strokes, each a capsule, on the side of its
glass whose gas left them (its outside where a stood vessel's facing edge deposits, else its inside), facing the eye,
in its solid's surface `<solid>_deposit` (`data/optics/media.json`: `iodine_deposit`, the powder's reflectance).
`print::deposit` (`lab/optics_print.hpp`) makes them:

- **Sites fixed on each ring**: as many as 100 a cm^2 of its face as seen, at most 200 a cm of its height, each in
  its own slice of the ring's height, across its arc as the eye sees it (foreshortened), its needle's way a hash
  (splitmix64) of its piece, the ring and the site. Fixed by the glass and the piece alone: a growing coat moves none.
- **Each piece's own** (the user, at the look, 2026-12-12: "add the item id to the hash"): the hash takes the piece's
  seed, its id's FNV-1a (`print::seed_of`: fixed on every platform, `std::hash`'s is not), so two tubes alike and alike
  coated are not crystal for crystal alike; the same piece draws the same crystals, bit for bit, at every frame, speed
  and replay (nothing of the pattern is state: it is a function of the rings' amounts, the glass and the id, all saved).
- **Grown from nothing (decision 6)**: a ring's share covered is `1 - exp(-V / (A 0.005 cm))` (iodine's crystals some
  50 um: 1.7 mg/cm^2, the tube's after 90 s, covers some 7 % of the glass, as crystals that size would). A site whose hash
  (in [0, 0.8)) is under it shows, its needle growing from nothing to 0.25 cm long and 0.015 cm half wide as the share
  passes on by 0.2 (each full grown by a share of 1).
- **Each stroke its own width**: a print's strokes were one width (the widest's). A crystal that came at a ring's
  width would come as a dot (0.6 px at 40 px/cm). The print's block takes a count under nought: each stroke's half
  in a second vec4 after its ends (`optics_pixel.glsl` `print_first`/`print_from`, `OpticsPrint::own`). A print as
  before reads as before: every play's every mark the same bits in double (`make pass-ab BASE=main`); in single
  precision 30 pixels of the bench's and the tubes' plays moved from their infrared and whole marks on, the worst
  1.59 on the eye metric, none visible, and the bench's moves as much against this tree's own source (`BASE=HEAD`:
  12 pixels, 1.26): that build's own noise at that mark, not this change. The source grew 3 lines, its written-out step 0.1 %
  (`tools/shader_budget.json`).
- **Held**: a coat grown in 1000 steps moves no crystal by more than 0.003 cm a step, and one comes no larger; on every
  glassware vessel wholly coated inside and out, fewer than 80 strokes begin within the longest's reach of a place
  (the pass reads 96: `PRINT_TRIED`). Against the truth's 64 rays, a pixel's first estimate where the crystals crowd
  at a tube's edge, foreshortened, is a few hundredths of its cover from it, nearly black, up to 11.5 on the eye
  metric (8 visible) at 4 of 830 pixels; its corrections settle it.
- **On the screen, at a person's pace** (the burner under the beaker at half its valve, the tube stood in it, the clock
  at 10x for 90 s of the lab's): 58 mg on the tube drawn as 103 crystals on it, at most 2 coming in a frame, none
  leaving; 0 of 150 of its pixels over the eye's least against the truth.

## 4. The experiment

`cold_finger`: a 250 mL beaker of 2 g of iodine powder at 60 C, a gentle burner (0.01 W/K: some 10 W at half its
valve), a test tube of 6 g of ice and 4 g of water at 0 C. The burner under the beaker at half its valve holds it near
63 C; the tube stood in it takes some 100 mg in two minutes and 200 in four, the beaker's own upper walls (cooler than
its air) some 400; its open mouth lets most of the vapour out, and the crystals are gone in some six minutes. A quarter
valve: 48 C, 90 mg in four minutes, 180 in ten. Its dense vapour sends a plume past the screen's top: the flat drawing (no compute)
outlined all of it, off the screen (ctest `lab_tests.flat.5`); its outline is now cut at the top, the row it crosses
there interpolated (`ui_flat.cpp`). A vessel cannot stand in one that stands in another (a water bath
would have kept the beaker at its temperature): the burner instead.

## Open

- **A ring's cell does not know its inside from its outside.** A deposit on a stood tube's outside, lifted out into the
  room, sublimes into the tube's own air as much as into the room's (both its faces' gases read the one ring).
- **A vessel in a vessel in a vessel** is refused ("cannot take a vessel standing in it now").
- **One Lewis number a vapour's**: the coefficient's `Le` is iodine's diffusion in air; another vapour depositing
  takes its own (`air_diffusion`), as the lab already reads it per vapour.
- **The flat drawing** (no compute) draws each crystal a line no thinner than a pixel: a coat comes there a pixel at a
  time.

## The user's look (2026-12-12)

"It looks alright. The flakes are very dark, they look almost black, is that expected?" Yes: iodine's 0.05 reflectance
(the powder's, Stage 382) is a violet-black; what a real crystal shows besides is its glint, its faces' mirror, which
a print's diffuse surface has not (Next: the crystals' sheen). Asked how the pattern is made, whether it is
deterministic, frame independent, memory efficient and replays: as §3. Their call: the item id in the hash, then land,
and the sheen a stage of its own.

## Next

- **A crystal's sheen** (the user, 2026-12-12: "document the sheen stage"): a deposit's crystals glint, each face a small
  mirror whose way is its needle's hash: the room's light and the lamps' sent to the eye where a face is turned to
  them, violet-grey, as iodine's lustre (its specular reflectance from its complex index, a source's rows); the print's
  surface diffuse plus a mirror term, in the GPU's and the truth's one source; continuous in the coat and the view
  (decision 6: a glint comes and goes as the light's way turns, never as a pop). Roadmap T-LIQ-18.

- **A flask of ice water resting on a beaker's mouth** (the user, 2026-12-12: "Cold finger now, flask next"): a vessel
  resting on a mouth wider than it seals, its floor facing the gas under it, the mouth's exchange through the gap.

- **Condensation on cold walls, every vapour** (the user: one of the next stages): water's dew on an ice-cold flask in
  the room's 45 % humid air, a liquid film or drops on a ring; the same law, liquid where the wall is over its triple
  point.
