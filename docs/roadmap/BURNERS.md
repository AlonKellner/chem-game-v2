# Burners and torches

The user, 2026-12-08, at Stage 336 (a Bunsen at a laboratory burner's gas): "document the ideas for air and gas
controls on burners, and the other burner types ... we might introduce some of them into the game at some point".
§1 to §5 are those ideas, kept as they were written.

**Approved as a track on 2026-12-14** (Stage 480, `docs/TDD_480_BURNERS_TRACK.md`). The user asked to "start the
torch/burner track, making flames look better, and making torches and burners more realistic and extensive", and
approved the plan in §6 the same day; their decisions are §7. Each stage's scope is still the user's when it is taken.
The roadmap's track is T-BURN (`ROADMAP.md`), its requirements R-BURN-1 to R-BURN-4 (`REQUIREMENTS.md`, source U9).

Figures marked *(to source)* are general knowledge, not yet read from a source. Every one must be sourced and held by
a gate test at its source's conditions before it is used (`data/sources.json`, `docs/DATA_SOURCES.md`).

## 1. What the game has

- **A Bunsen** (`kind: burner`). One control, its `valve`, moves its gas and its air together:
  - its gas runs from a fifth of its rating to the whole (Stage 336: 105 L/h of methane through a 13 mm bore);
  - its primary air runs from none to 0.85 of what its gas needs.
  - So it has a small yellow flame and a big blue one, but no big yellow flame and no small blue one.
  - In the lab it is a reservoir at 1927 C through 0.25 W/K times the valve (some 475 W into a cold vessel wide open).
  - Its flame's shape is solved ahead of time on a ladder of the valve (Stages 313, 314, 320, 336).
- **A spirit burner** (Stage 124): a wick, a cap, lit by a match. Its flame follows its burning rate. It has no
  control.
- **A drying oven** (Stage 85): a shelf at a set temperature, no flame.

## 2. A real Bunsen's controls

- **Its gas**: the bench's tap turns it on and roughly sets it. Many burners also have a **needle valve** at their
  base to set it finely (the Tirrill burner, safety burners such as Karl Hecht's).
- **Its air**: a **rotating collar** over holes at the barrel's foot sets the primary air mixed in before it burns. On
  a Tirrill burner the barrel screws up or down instead.
- Gas sets the flame's size; air sets its colour and stiffness, independently:
  - air closed: a tall, sooty, yellow, lazy flame (a diffusion flame), cooler, that blackens what it touches;
  - air open: a roaring blue flame with a sharp inner cone, its hottest zone just above the cone's tip;
  - much gas, little air: a big yellow flame; little gas, much air: a small blue one.
- **Its limits**:
  - **Flashback (strike-back)**: too little gas with the air open, and the flame runs down the barrel and burns at the
    jet inside it, roaring and heating the barrel. It happens where the stream leaves slower than its flame speed.
  - **Lift-off and blow-off**: too much flow, and the flame lifts off the rim and goes out.
  - Both follow from what the game already has: the stream's speed against methane's laminar flame speed (Stage 313's
    `flame_speed`).
- **Safety burners** add a pilot flame and often a push button, or a cutoff that shuts the gas when the flame fails.

## 3. Other burners and torches

| Burner | Controls | Its flame | What it would teach or allow |
|---|---|---|---|
| **Teclu** | gas; a disc that sets the air | a Bunsen's | the Bunsen with separate controls; a look of its own |
| **Tirrill** | a needle valve; the barrel screwed for air | a Bunsen's | the same |
| **Meker (Fisher)** | gas and air | short, hot, evenly blue across its mouth: a grid makes many small inner cones in place of one | strong, even heat for a crucible's ignition; the hottest of the air burners *(to source)* |
| **Safety burner** | a pilot; a button; a flame-failure cutoff | a Bunsen's | what happens when a flame goes out: a plain burner's gas then flows unburnt into the room |
| **Gas cartridge** (butane or propane, e.g. Labogaz) | a gas knob; the air fixed | a Bunsen's, of another fuel | a fuel with its own flame speed, soot, and flame temperature; a cartridge that empties (as the spirit burner's bottle does) |
| **Spirit burner** (in the game) | none; a cap | a small, soft diffusion flame | a wick raised or lowered would be its control |
| **Propane hand torch** | one valve; air drawn in | fast and hot | heat where it is pointed, held in the hand |
| **Oxy-fuel torch** (oxy-propane, oxy-acetylene, oxy-hydrogen; a glassblower's bench torch) | two valves: fuel and pure oxygen | carburizing (little oxygen, sooty), neutral, or oxidizing (much oxygen, short and hissing); some 2800 to 3100 C against a Bunsen's 1500 C *(to source)* | glass working: softening and drawing borosilicate, sealing a tube; an oxygen cylinder as a supply |
| **Wing-top (fishtail) attachment** | a Bunsen's | the flame spread into a wide, flat fan | bending glass tubing evenly (with the tubing of Stages 94 to 102) |
| **Microburner** | a fine needle valve | a tiny flame | small, careful heating |

## 4. What separate gas and air controls would need

- **The lab**:
  - The burner's heat follows its gas (its power) and its air (where its hottest zone stands, and how much a luminous
    flame radiates rather than heats).
  - A sooty flame deposits soot on what it touches (a black film on glass: a behaviour change).
  - Flashback and lift-off as the stream's speed against its flame speed.
- **Its flame's fields**: a grid of gas and air in place of today's one ladder, read bilinearly, a sweep smooth both
  ways (R-LIQ-8).
  - Today's ladder: 8 rungs, each solved free and under four floors, some 5 minutes on this machine.
  - A grid of 6 by 6 would be some 180 rungs, near half an hour.
  - So it wants the generator's output cached by its inputs (its source, its data), shared by every worktree, and
    solved on the runners when it changes. Or a coarser grid where the flame changes slowly.
- **The screen and the commands**:
  - two controls (a valve and an air collar), each by its arrows and typed (accessibility);
  - the commands' formats (`valve` gains its air, or an `air` command);
  - old journals and replays: their one valve read as today's coupled line.
- **Data**, each sourced and gated: burners' ratings, fuels' flame speeds and adiabatic temperatures (propane, butane,
  acetylene, hydrogen), flashback and blow-off limits, soot thresholds, oxy-fuel flames' temperatures.

## 5. A possible order

1. **The Bunsen's air collar** (separate gas and air), with flashback and lift-off: the most teaching for the least
   new kit (a lazy flame or a roaring one by choice; why a flame strikes back).
2. **The Meker burner**: a second air burner, for strong, even heat.
3. **A gas cartridge**: a second fuel, its cartridge emptying.
4. **The safety burner**: a pilot and a flame-failure cutoff, and unburnt gas when a plain flame goes out.
5. **An oxy-fuel torch and a wing-top**: glass working, with the tubing.

## 6. The stages (approved 2026-12-14)

### 6.1 What was found (Stage 480's survey)

- **The flame's shape** is solved at build time (`chem_flamegen`, `native/game/src/flame_field.cpp`): an axisymmetric
  buoyant jet of methane, four channels (inner cone, mantle, soot, hot gas) on a grid 16 across by 48 up, a ladder per
  burner (a Bunsen's valve, a spirit burner's burning), floors (Stage 320), a flicker of three harmonics (Stage 314),
  shimmer and a plume over it (Stages 319, 380). The generator takes some 5 minutes and solves every flame again
  whenever `flame_field.cpp` or its data changes.
- **What its stages left Open:**
  - the flames are 12 to 35 % short of Roper's height (the grid not converged, the solve settled too briefly; TDD 313,
    336), and a lazy Bunsen's puffs are irregular (TDD 336);
  - the spirit burner's flame stands still (TDD 314);
  - the hue is off by up to 4 in b* where soot and mantle puff unlike each other (TDD 314);
  - soot is calibrated by eye, not modelled (TDD 313; modelled since Stage 535);
  - the inner cone's and the mantle's light are Gaussians placed by eye (`data/optics/media.json`, `flame_blue`,
    `flame_mantle`), not a measured chemiluminescence spectrum;
  - a narrow floor, a warm floor, a gauze as a mesh and the spirit burner's floors are not modelled (TDD 320);
  - potassium's lilac and copper chloride's blue are missing (TDD 82);
  - no flame lights anything around it (GAME_SPEC §20).
- **The lab's Bunsen burns nothing.** It is a reservoir at 1927 C through 0.25 W/K times its valve (`lab.cpp`, kind
  `burner`): no gas is used, no oxygen taken, no carbon dioxide or water made. The spirit burner really burns its
  ethanol in a zone cell (Stage 124), and is the pattern. 30 benches use the Bunsen. Methane is not yet a species.

### 6.2 The stages

In the order the user approved. Each label is claimed as a stage number (`make claim`) when it is taken. "Picture"
means no reading of an instrument moves: the digests, records and sessions stay; O4 and the GPU's cost are measured.

| Label | Stage | Size | What moves |
|---|---|---|---|
| T-BURN-0 | The generator's output cached by its inputs. **Done: Stage 481** | M | nothing |
| T-BURN-1 | Converged flames. **Done: Stage 488** | M-L | the picture |
| T-BURN-2 | A flame's light from measured spectra. **Done: Stage 498** | M | the picture |
| T-BURN-3 | A Bunsen that burns its gas. **Done: Stage 514** | L | the 30 Bunsen benches' records (the user's approval) |
| T-BURN-4 | Gas and air apart. **Done: Stage 523** | L | none: an old journal's one valve is today's coupled line |
| T-BURN-5 | A flame's limits. **Partly: Stage 531; left: a lifted flame drawn** | M | where a flame goes out |
| T-BURN-6 | Soot modelled. **Done: Stage 535** (the smoke point to T-BURN-8) | L | the picture |
| T-BURN-7 | Soot on what a flame touches. **Partly: Stage 538; left: washed off by hand, the wall's own radiation** | M | where a sooty flame meets glass |
| T-BURN-8 | Fuels and a gas cartridge burner. **Partly: Stage 565, and T-BURN-8b by Stage 587; left: each fuel's own soot and smoke point** | M | new kit |
| T-BURN-9 | A Meker burner. **Done: Stage 595** | M | new kit |
| T-BURN-10 | A safety burner. **Done: Stages 608, 613** (its button from the keyboard) | M | new kit |
| T-BURN-11 | A flame against what it meets. **Partly: Stage 616; left: T-BURN-11b, the narrow floor, the warm floor and the gauze** | M-L | the picture |
| T-BURN-12a | A reflection reaches its own layer: flames seen in glass. **Open** | M-L (renderer) | the picture; the GPU's cost |
| T-BURN-12b | Light sources: a flame lights what is around it. **Open** | L (renderer) | the picture; the GPU's cost |
| T-BURN-13 | Torches. **Open** | L | new kit |

Glass working (a wing-top, softening, bending, sealing and drawing tubing) is a track of its own, T-GLASS, not yet
written (the user's decision 4, §7); it stands on T-BURN-13.

**T-BURN-0: the generator's output cached by its inputs** (dev). *Done: Stage 481.*
`chem_flamegen`'s ladders kept under a key of its source, its data (`data/flame.json` "field") and the solver's code, in the cache every worktree shares
(`~/Library/Caches/chem-game-v2/`), as the build cache is; a key missing is solved on the runners (`make remote`) and
fetched, or here where it fits in five minutes. The build reads the cache; nothing about a flame changes. Every later
stage that solves a flame again stands on it: a grid of gas and air (T-BURN-4) would be some half an hour a solve.
Gate: a cached build's ladders the same bits as a fresh solve's.

**T-BURN-1: converged flames** (picture; R-BURN-1, R-LIQ-6). *Done: Stage 488
(`docs/TDD_488_CONVERGED_FLAMES.md`): six cells were enough, and the height is held to a measured stoichiometric one,
not to Roper's luminous one. As it was planned:* The solve at eight cells a radius (six today) and
settled 0.8 s, averaged 1.0 s (0.3 and 0.4 today: TDD 336 measured both at 2.5 times the time); the drawn grid finer
where a flame is larger on the screen than its grid's rows (195 px at 1x for 48 rows), its cost in the images'
buffer measured. Held: Roper's height within 15 % (a third today), the puffing frequency within 30 %, the lazy
Bunsen's harmonics holding most of its fluctuation. The spirit burner's flame flickers where it is tall (its
fluctuation a cycle at its bore's frequency), and stands still where it is small, as a small laminar flame does.

**T-BURN-2: a flame's light from measured spectra** (picture; R-BURN-1). *Stage 498 (`docs/TDD_498_FLAME_LIGHT.md`):
all of it, the soot and mantle's hue with no third read. As it was planned:* The inner cone's and the mantle's light
from a measured chemiluminescence spectrum of a premixed methane flame (CH* at 431 nm, C₂* Swan bands at 473, 516 and
563 nm, CO₂*'s continuum) in place of today's Gaussians, the C₂*/CH* ratio by the equivalence ratio (a rich cone
greener, a lean one bluer), sourced and held at the source's ratios. The hue where soot and mantle puff unlike each
other: the third read TDD 314 named (the soot dark alone). Potassium's lilac (its continuum and 404 nm doublet) and
copper chloride's blue bands (TDD 82).

**T-BURN-3: a Bunsen that burns its gas** (lab; R-BURN-2). *Stage 514 (`docs/TDD_514_BUNSEN_BURNS.md`): its gas burned
as it comes, not in a zone that holds it. As it was planned:* Methane a species (NIST-JANAF's thermochemistry) and its
burning a balanced reaction. The Bunsen built as the spirit burner is: its gas from the bench's tap at the burner's
rating (Stage 336's 105 L/h wide open), its primary air drawn in by the valve as today, a zone cell where it burns,
its carbon dioxide and water into the room's air (the room's humidity), its heat into what stands over it by a
premixed flame's impingement (a measured stagnation heat flux, sourced: TDD 124 found none for a lamp) and what its
radiant fraction sends to the room. Energy, atoms and the ledger kept; no reservoir. Today's reservoir stays as the
ideal limit of a knob, so a theory-against-reality pair can show it. Every Bunsen bench's record moves: the evidence
is brought, and the user approves before they are made again (decision 2). With T-GEN-7 (combustion as a role)
later: this stage lists methane and its reaction; T-GEN-7 makes them a role. Peer Stage 479 (alum's crucible over
the burner) lands first.

**T-BURN-4: gas and air apart** (lab, picture, screen; R-BURN-3). *Stage 523 (`docs/TDD_523_GAS_AND_AIR.md`): the grid
is the old ladder and a side either way of it, so no rung solved before was solved again.* A needle valve and an air collar in place of one
valve: gas sets the flame's size, air its colour and stiffness (§2). The lab's heat by both: a luminous flame
radiates more and heats less, the hottest zone just over the inner cone's tip. The flame's fields a grid of gas and
air, read bilinearly, smooth both ways (R-LIQ-8; from T-BURN-0's cache). Two controls by their arrows and typed
(accessibility), the commands' formats, the about card; an old journal's or replay's one valve read as today's
coupled line, so no record moves.

**T-BURN-5: a flame's limits** (lab; R-BURN-3). *Stage 531 (`docs/TDD_531_A_FLAMES_LIMITS.md`): a Bunsen strikes back and goes out; on its mains it is never blown off, the law there for the torches.* Flashback where the stream leaves slower than its flame speed (the
flame runs down the barrel and burns at the jet: the barrel heats, a roar), lift-off and blow-off where it leaves too
fast, from Stage 313's `flame_speed` and sourced limits. A flame that goes out: the gas flows on unburnt into the
room's air, and a match or a striker lights it again (warned of, never refused).

**T-BURN-6: soot modelled** (picture; R-BURN-1). *Stage 535 (`docs/TDD_535_SOOT.md`): measured rates held to NIST's methane flames, soot's glow at its measured temperature; one equation did for methane, and the smoke point went to T-BURN-8 with the fuels that smoke. As it was planned:* A two-equation soot model (formation from the fuel where rich and
hot, oxidation by oxygen and OH, each rate sourced) in the solver in place of the calibrated rate; the yellow flame's
luminous tip; the smoke point, past which a flame sends soot out of its tip (a smoke for T-LIQ-7's cloud). Held: a
methane diffusion flame's measured soot volume fraction at its source's conditions.

**T-BURN-7: soot on what a flame touches** (lab; R-BURN-3). A sooty flame meeting a floor deposits soot on it (Stage
425's ring deposits): a black film on glass, its absorptance and emissivity, its weight on a balance; washed off.
Built (2026-12-17, Stage 538, `docs/TDD_538_SOOT_ON_GLASS.md`; landed after Stage 441, dew and frost): the soot that
Stage 535 solves under a floor is drawn to the colder glass by thermophoresis, as NIST weighed it (Technical Note
1985-upd1); made of its methane's carbon, laid on the wall's rings, drawn as one more kind of Stage 441's coat, burned off
where the wall is hot. Left: washed off by hand; what it does to the wall's own radiation.

**T-BURN-8: fuels and a gas cartridge burner** (kit; R-BURN-4). A fuel's row (propane, butane; each one's flame
speed, adiabatic temperature, stoichiometry and soot, sourced), so the solver and the lab burn any of them. A gas
cartridge burner (butane or propane): a cartridge that empties, its pressure its liquid's vapour pressure, so it
cools and weakens as it runs. The spirit burner's other fuels (methanol, propanol, TDD 124) and its wick raised or
lowered as its control. *Stage 565 (`docs/TDD_565_FUELS.md`): propane, butane, methanol and propan-2-ol in the tables;
a flame of any fuel solved for each make of gas burner; the cartridge burner (butane), cooling and emptying. The
spirit burner's fuels and its wick went to T-BURN-8b: they want their own flame fields and burning data, and a new
control.*

**T-BURN-8b: the spirit burner's fuels and its wick** (kit; R-BURN-4; Stage 587, `docs/TDD_587_SPIRIT_FUELS.md`). Methanol and propan-2-ol in its bottle (Spalding's
B, the film's k/cp, autoignition and radiant share of each, sourced; the solver's spirit flame of any fuel); its wick
raised or lowered (a command, its journal, its condition, its readout and keys, as Stage 523's collar).

**T-BURN-9: a Meker burner** (kit; R-BURN-4; Stage 595, `docs/TDD_595_MEKER.md`). Many small inner cones over a grid: short, hot and even across its
mouth, for a crucible's ignition; its fields from one small cone solved and repeated over the grid, its mantle
merged. Done as that: a 32 mm head of 97 holes 2 mm square at 2.6 mm (Meker's own), 2000 mL/min of methane; one
hole's flame solved, tiled over the head as the ladders load; never strikes back (its holes under methane's quenching
distance). Its flame's temperature is a Bunsen's: the makers' figures disagree on a hotter one.

**T-BURN-10: a safety burner** (kit; R-BURN-4). *Done: Stage 608 (`docs/TDD_608_SAFETY_BURNER.md`): a flame-failure device fitted to any gas burner, its thermocouple in its own flame (no pilot apart); its times from its tip's heat, CPSC's engaging and dropping temperatures, held to the gas code's 90 s.* As it was planned: A pilot, a push button, a thermocouple's flame-failure cutoff (its
time to drop out, sourced); beside a plain burner whose flame goes out (T-BURN-5).

**T-BURN-11: a flame against what it meets** (picture; R-BURN-1, R-LIQ-12). A floor's width as a parameter of the
ladder (a crucible's bottom narrower than the flame: the flame curls up its sides), a warm floor's thinner quench
layer, a gauze as a mesh that passes some flame, the spirit burner's flame under a floor; a flame's plume and its
vessel's merged into one (TDD 380). *Split (the inbox, on the user's behalf, 2026-12-20, question 18): Stage 616
(`docs/TDD_616_FLAME_MEETS.md`) the two that need no change to the solver, the spirit burner's floors and the merged
plume; T-BURN-11b (Stage 616b) the narrow floor, the warm floor and the gauze in one solver change (every rung re-keyed
once, some 23 h on the runners), asked of the inbox with its measured cost before it starts.* *Built as Stage 648
(`docs/TDD_648_WHAT_A_FLAME_MEETS.md`; question 95, 2026-12-21: the user turned down 40 runner hours): everything over a
burner stands at the bench's one gap, so each reaching rung is solved again under a beaker's bottom on a wire gauze and
under a crucible's base (84 rungs, some 4 to 5 runner hours over two solves, no re-key); Stage 320's four floors retired; the warm floor
not made (no readable source for the quench distance by the wall's temperature).* Found there (question 109, A): a spirit burner's heat is a flame striking at 25 mm while the bench stands its vessel
51.05 mm up, over flames 12 to 48 mm tall; a lab stage after 648 heats it by its plume at the bench's gap, held to a
measured spirit-lamp heating rate.

**T-BURN-12: a flame lights what is around it** (renderer; R-BURN-1; the user's scope, 2026-12-15, §7 decision 5). Two
parts, each a stage of its own. O4, the GPU's cost and the compile cost are measured first, against the governor.

*T-BURN-12a: a reflection reaches its own layer.* Today it does not: a ray meets nothing of the layer it left (Stage
114's rule, GAME_SPEC §12.3), so a flame beside a vessel is never seen in its glass.
- A reflected ray may meet the things of the layer it was turned back in, beside it, as it meets the other layers'.
  A ray that is only refracted keeps Stage 114's rule.
- Still no reflection after a reflection (the user's rule of 2026-12-01, kept): what the reflected ray meets is shaded,
  and what its surfaces would turn back shows the room's mean.
- A flame then shows in the glass and the metal beside it: what this part is judged by.
- Known costs, from TDD 114: a vessel's pixels that follow every neighbour of their layer began their history again at
  every step beside a steaming bath, and the search of the layer after every body cost some 6 ms. Here the search is
  the reflected ray's alone, and a pixel should follow only the neighbours its reflections may meet. What Stage 465's
  limits leave of a reflection on the GPU is to be read first: the first surface's is walked, a later one's is not.

*T-BURN-12b: light sources.* What colour a thing shows comes from the lights around it and its material's properties.
- **The lights.** Today the one light is the room's ambient light (Stage 90's "lights"), which the wall behind shows.
  It becomes the first of a list; a flame is the second kind. The list is general: a discharge lamp, a hot solid or
  another thing that glows can join it later.
- **A place's colour, where a ray meets it, is a sum of factors**: what passes through it (less what it absorbs), what
  it reflects, what it emits (where it does), and its **scattered, diffused base colour, worked out from every light**:
  each light's spectrum, as it arrives there, times the material's own at each wavelength.
- **Only a surface that faces a light is lit by it**; one turned away gets nothing from it.
- **The glow around a flame** is this: it lights what is near it, less with distance.
- **A light too dim or too far to matter is left out** (if the cost asks for it), so a dim light costs only where it
  reaches: a flame's is local. The threshold may follow the frame's own brightness, since that sets how much a light
  shows: a flame in a room at 1 % reaches farther than at 100 %. The display's exposure (Stage 90) already measures
  it. A light's reach should fade out at its edge, so nothing pops as the exposure moves.
- **Shadows and obstructions are optional**: in if the pass affords them, else a simplification in GAME_SPEC §20.
- To settle when it is taken: what a flame sends out in each direction (its radiant fraction and its solved fields), a
  flame's light as it puffs, a flame's size against a near surface (a point is wrong beside it), and whether an
  instrument reads the light (as the picture's alone, none does).
- GAME_SPEC §20's "no lamp or glowing gas lights the scene yet" goes, for flames first.

**T-BURN-13: torches** (kit; R-BURN-4). A propane hand torch held by the hand and pointed (its jet's momentum over
its buoyancy, so its field turned along its axis); an oxy-fuel torch: two valves (fuel and oxygen), an oxygen
cylinder as its supply, its flame carburizing, neutral or oxidizing, its temperature with dissociation (the kernel's
equilibrium), some 2800 to 3100 C *(to source)*.

## 7. The user's decisions (2026-12-14)

1. **The order:** the looks first (T-BURN-1, T-BURN-2), then the Bunsen that burns.
2. **The Bunsen that burns** moves the Bunsen benches' records, its reservoir kept as a knob's ideal limit.
3. **A flame lights what is around it** is in this track, late.
4. **Glass working** is a track of its own (T-GLASS).
5. **The lighting stage is two parts** (2026-12-15, T-BURN-12a and 12b above): reflections that reach things of their own
   layer, with no reflection after a reflection; then flames as light sources, a surface's scattered colour worked out
   from every light that it faces, dim or far lights left out where that is cheaper, shadows optional by their cost.

## 8. What every stage keeps

- What a flame looks like is a closed form of simulated time and the burner's state, never state, smooth in every
  parameter (R-LIQ-8); instruments read the mean scene.
- What is computed ahead is computed at build time (the generator), never in play.
- Every number sourced, with a gate test at its source's conditions (`docs/DATA_SOURCES.md`, `data/sources.json`).
- A simulation's violation is warned of, never refused (a flame that strikes back, gas let into the room).
- A picture stage measures O4 against `bench/o4`, the pass's cost (`make pass-times`) and its compile cost (`make
  compile-cost`).
