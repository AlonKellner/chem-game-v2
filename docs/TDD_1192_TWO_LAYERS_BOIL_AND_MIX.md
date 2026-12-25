# Stage 1192: two layers boil to their surface, and boiling mixes them

The user, playing Two layers (`data/benches/layers.json`) on a lit burner (2026-12-24, by the inbox): "something is off,
it's as if it stops boiling at some hard line before reaching the surface, doesn't look good"; and "boiling should
introduce enough turbulence to encourage more mixing among the layers. In fact, hot liquids should have a tendency to
rise, which should create even more turbulence from the lower layer into the top layer. Make sure that the diffusion and
mixing are adapted realistically to the temperature and the bubbles present in the layers. Also, bubbles which get
smaller at a layer transfer material into that layer, which might account for more mixing." The inbox's design ask: each
driver from a law with a cited source, all as exchange on the link between the layers (no new cells), Sep's cold "stays
two layers for an hour" kept. The design was answered (a)+(b)+(c) together.

## The hard line (the lab's bubbles)

`bubbles.cpp` `boil()` drew one boiling point straight from the floor's to the surface's. The floor's is the lower, salty
layer's (101.4 °C in the user's save), so the fresher upper layer, boiling at its own 100.4 °C, read about 0.9 K under its
boiling point, and Chen and Mayinger's law condensed every bubble 1 to 1.5 cm under the surface: the hard line. Now each
layer boils at its own boiling point (its own water activity, `bubbles::Floor::layers`' third value, at the pressure at its
height), read between its foot and its top (`saturation_at`). Not the kernel, not the drawing.

## Boiling mixes the layers (the kernel, `src/strata.cpp`)

- (c) **A vapour stops in the first layer under its boiling point.** The column's gas rose through every layer to the top
  in one pass, warming none. Now a vapour whose vapour pressure in a layer (its saturation fraction times its liquid's
  activity there) is short of that layer's pressure by more than `SUBCOOLED_SHARE` (a thousandth) stays in it (`move`'s
  `kept`), and that layer's settling condenses it: its liquid and its latent heat the layer's. Chen and Mayinger's
  collapse length is millimetres at a kelvin of subcooling, so the layer it enters is where it goes.
- (a) **Bubbles stir.** Gas leaving a liquid layer across the interface over it (`rose`) does `rho g V h` of work on each
  layer it rises through, V its volume there (`R T / P` a mole), h the layer's height: a bubble column's power input,
  `P / V = rho g u_G` (Deckwer 1992). That power joins a stirrer's in the existing path: the blend (Grenville and Nienow's
  time, Stage 697, the gas taken as a stirrer as wide as the column) spends Linden's 0.2 of it on the interfaces, as fast
  as the blend time lets it; the layers' fronts are made again (Stage 909, `stirred_up`). The bubbling knob (M, Stage 270,
  `Ideal::Bubbling`) holds it off.
- (b) **The layer on the floor, heated from below, entrains the one over it.** Past Rayleigh's onset (`g alpha F h^4 /
  (k nu kappa)` over 1707.8, Chandrasekhar 1961; the solvent's conduction and diffusivities) its plumes entrain across the
  density step at Deardorff, Willis and Stockton's `w_e / w* = A / Ri*`, A = 0.25: the column's potential energy rises by
  `A / 2 g alpha Q h / c_p` a second (`penetrative_power`), Q the heat into the layer through its links other than the
  column's, spent by `mix`. A layer over another is warmed through its sides, not from below, and takes none. Two bounds:
  the plumes raise no more than the heat's own flow can pay for (Carnot: each link's heat `q (1 - T / T_other)`, the
  layer's temperature times the entropy the link makes), and they act only in a uniform field, the law's own tank. In a
  spun tube (a field that grows along it) `mix` priced the work at one field and lowered the column's potential where it
  meant to raise it: the isopycnic and ultracentrifuge spins' entropy fell by 2.6e-9 J/K a step (T2, found by the full
  lab suite). A centrifuge's gradient stands unstirred, as it does in one.
- (d) **Diffusion follows temperature already:** `ion_diffusion`, D as T over the solvent's viscosity to Walden's power
  (Stage 65), some 3.4 times at 100 °C what it is at 25 °C. Nothing added.
- **Their energy.** What the bubbles and the plumes raise of the column's potential energy is taken from no cell's heat
  (`unweighed`, as M9's weightless merges are): the bubbles' work is the liquid they lifted as they formed, falling back as
  they leave, and the plumes' is the heat passing through, a heat engine's; the ledger holds neither as work. Taken from
  the cells' heat, a spun tube's entropy fell (T2), and the mixing of two halves of one solution makes none to pay it back.
- **Order in a step.** The condensing vapour's heat reaches its layer in the step's settling, after the column's process;
  the plumes read the step's conducted heat alone, once (Sep's point), so nothing is counted twice. The condensing heat
  warming the upper layer drives no entrainment of its own here.

## The screen's bubbles over a dry floor

The user's beaker boiled dry on a full flame and said "boiling" at 540 °C over its salts: 13,000 bubbles a second over
micrograms of water. A bubble leaves a pool at least as deep as it is wide: a film of the floor's water shallower than a
departing bubble boils off its surface without departing bubbles (`bubbles::Floor::water_kg`, its lowest layer's water).
The salts at 540 °C are physical: the water was gone. That nickel sulfate hexahydrate never dehydrated there went to Chem
with its failing test (the inbox, 2026-12-24).

## Tests

- `test_layers_boil_line.cpp` (the user's save, `native/tests/data/two_layers_boil_hard_line.json`, at a person's pace):
  - "layers boil line": its bubbles reach its surface from boiling's first frame, never end at the boundary, and none are
    drawn over under 10 mg of water (the limits set before the play was read: 0.5 mm, 30 s, 5 s, 10 mg).
  - "layers boil mix": in a full boil its two layers are one within 10 lab seconds (the limit set from the closed form
    before reading: the bubbles' work against the step's potential energy closes in about 0.02 s, the steps' and the
    blend time's own length the most of it). They are one at 3.13 s.
- `test_column.cpp`:
  - "measured: a layer heated from below entrains ... Deardorff, Willis and Stockton's": `penetrative_power` against the
    law's own form for three heights, three fluxes and two steps, to 1e-12.
  - "column: gas rising through a layered column stirs it ...": 1 mL of nitrogen through water over copper sulfate gains
    90.37 µJ of the 89.82 µJ paid (Linden's 0.2 of `rho g V h`, M12 off), within 10 %.
  - "column: gas in a layer rises ...": its 24 mL of gas now carries 3.9 mJ against the 2.7 mJ its step takes to make one:
    the oxide in the lowest liquid either way (its check that the top held none dropped).
- Sep's cold "stays two layers" (no burner, no gas, no heat from below past the onset) and `knobs`' diffusion-off test
  (none of the blue's copper in ten minutes, cold) unchanged; the spun tubes keep their eight layers and their entropy.

## Records

Made again on the runners (`make records`): battery, density_column, extraction, separating_funnel and triiodide move
within their readings' resolution (a few parts in a million of a conductivity at most); iodide_electrolysis moves one
reading beyond it, the beaker's conductivity at its fourth reading, 56,734.7 to 56,733.5 uS/cm (listed for the user,
`make approvals`). The spun tubes (isopycnic, ethanol_rises) stand as main has them: their plumes entrain nothing. The
sessions are as they were.

## Simplifications (GAME_SPEC §19)

- Deardorff, Willis and Stockton's A is a mixed layer under a buoyancy step in a tank; H. Jonker's review (2008) reports
  saline two-layer tanks near 0.02, a tenth: a heated layer's entrainment here may be ten times too fast. The range in
  Ri* the law was fit over is not known here (the abstract read). Boiling's bubbles, some 1e5 times stronger in the user's
  beaker, mix it first.
- Grenville's blend time is an impeller's; bubbles are taken as one as wide as the column.
- A spun tube's heated layer entrains nothing (the law is a tank's, in a uniform field).
- A layer warmed through its sides drives no entrainment (no wall plume across the interface); the condensing heat in the
  upper layer drives none either.

## Left for later

Nickel sulfate hexahydrate's dehydration: Chem (the inbox, 2026-12-24).
