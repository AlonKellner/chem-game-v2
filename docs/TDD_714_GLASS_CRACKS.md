# TDD 714: glass that cracks from sudden heat or cold (Stage 714)

T-MISHAP-1, R-MISHAP-1 (`docs/roadmap/`): the first mishap with consequences. A vessel's glass is read each step for
its thermal stress from its wall's cells and profile (Stage 591); past half its strength the player is warned, at it
the glass cracks where the stress peaked and its liquid leaks out below the crack onto the floor. Warned and allowed,
never refused (the user's standing rule). GAME_SPEC §6 "Glass that cracks", §18 CR1; `lab/shock.hpp`.

**Status: built** (the design the inbox answered for the user, q201, A in all five, §2; what was built, §3).

| Phase | What | Status |
|---|---|---|
| 714.1 | The design question, with pictures of the three readings and the outcomes (inbox q201) | A in all five (2026-12-22) |
| 714.2 | The prototype: every experiment's three readings, the floor's corner found a lumped artefact (§4) | Done |
| 714.3 | `lab/shock.hpp`: materials, strength at the maker's conditions, the readings, the slit, CR1; its tests | Done |
| 714.4 | The lab: stress each step, warnings, the crack and its leak, saved, CR1 checked | Done |
| 714.5 | The screen: the crack drawn growing over 0.3 s, the readout's rows | Done; its look the user's at the sign-off |
| 714.6 | Every experiment swept: none cracks; those past half listed (§5) | See §5 |
| 714.7 | Records, cost | See §6 |

## 1. What there was

A vessel broke only by pressure (Stage 28, W3): a sealed vessel past its glass's burst pressure shatters, its contents
to the floor. Heat never stressed the glass. Stage 591 gave each vessel three wall cells (floor, wet wall, dry wall)
and the fin equation's profile along the wall; the edges between the glass and what it touches carry each face's heat.

## 2. The design (the inbox for the user, q201: A in all five)

1. **The law**: thermal stress from the wall's own cells and profile, three readings, the greatest: (a) the steady
   parabola through the glass from its two faces' fluxes, a wall held round (its faces against its mean), a floor a
   plate free to bow (only the curve stresses it); (b) a sudden contact's step at the contact temperature, `e_c / (e_g +
   e_c)` of the difference by the effusivities `√(k ρ c)`, carried and fading over the slab's own time `t² ρ c / (π² k)` (counted as a contact arrives, its share rising: §3);
   (c) along the wall, the profile against its own smoothing by a shell's beam-on-elastic-foundation kernel. Stress
   `E α / (1 − ν)` times (a) or (b), `E α` times (c).
2. **The limits, sourced**: the strength is the maker's rated quench step read at the maker's conditions (into water at
   20 °C): DURAN's 100 K gives 13.5 MPa. Soda-lime glass (about 31 K) and fused silica (about 550 K) are data kinds no
   shelf item uses yet; porcelain (a crucible) its own (mullite's 300 K as a stand-in). `docs/DATA_SOURCES.md` "Glass
   that cracks".
3. **What becomes of it**: cracked, not shattered. A hairline slit 0.1 mm by 2 cm where the stress peaked (in the floor,
   across it) lets the liquid over it out by the pour's law into the floor's puddle under the vessel (on a shelf, the
   tray). The vessel keeps the rest and its uses. Drawn growing over 0.3 s (SM1).
4. **Warned, never refused**: at half its strength a notice names the vessel, the share and the cause, once until it
   falls back under 0.4; before a pour, the step the poured liquid would make on the hottest of the floor and the wet
   wall, warned at half. W3 off: unbreakable glass, no crack, no warning.
5. **The guard**: no shipped experiment cracks; those past half are listed for the user (§5).

## 3. What was built

- `lab/shock.hpp`, `shock.cpp` (pure): the materials from `data/walls.json`'s `shock`; `props` (a material's own
  conductivity, density and heat capacity, or its species'), `effusivity`, `water_effusivity` (the solvent's table),
  `stiffness`, `contact_share`, `rated_strength`, `strength` (`strength_as`: a stand-in's strength another's); `slab`,
  `through` (a), `onset`, `relax_s` (b), `shell_beta`, `hoop` (c, a 24-point kernel over half a wave each side, read from
  half a wave over the foot); `slit_m3_s`; `check_CR1`.
- `lab_strain.cpp`: `strain_walls` (after `relieve_pressure`, the ledger empty): each wall cell's faces read from its
  heat edges (inside: its column's cells and its contacts; outside: the rest), the contact's effusivity of its condensed
  part alone; the hoop read once a profile is made (`profile_made`); the warning and the crack. `set_cracks` (after
  `set_outlets`): a cracked vessel's drain edge to the floor's puddle, its rate the slit's. `warn_pour_shock` at a
  pour's start.
- The onset counts a contact as it arrives (its share of the step rising), not the glass warming under a contact that
  stays: the first build counted both, and the crack's own picture (specific_heat's dish of a metal lump under a full
  flame) cracked at 4.8 s, the lump's contact read again each step as the floor warmed past it. That is the heat
  through the glass, which (a) reads.
- A contact's liquid and its largest solid are each a contact of their own (a lump lying in water touches the glass
  beside it): the second picture, the same dish dry on the flame and then cold water poured in, did not crack, the
  lump's share of the floor (copper's, near 1) hiding the water's arrival (0.52). A test holds both: copper heated in a
  dry beaker cracks nothing; cold water poured on its 314 °C floor beside it cracks it.
- A solid takes the face it covers alone (its volume to the two thirds over the face's area): the records found
  copper_cycle's beaker cracked at 69.9 s (2.3 of its strength) when its magnesium was dropped into the acid on a floor
  130 K hotter, the ribbon counted as covering the floor (share 0.92). Weighted by its cover it is a spot, and
  copper_cycle runs as before.
- Only what came arrives, and a solid and its liquid share a face (the third records): heating_curve's ice cup cracked at
  166.5 s, at eight times its strength, when its first meltwater appeared on a floor at 810 °C, and freezing_point's
  tube and alum's beaker were warned as the ice-salt bath's brine and ice each counted as the whole face. A melt or a
  crystal forms where its matter lay, on a face it touched already: a contact's rise counts as much as the room all
  that touches the face takes grew (a pour, a lump dropped in, a bath set round it: all of it; a melt: none), and its
  liquid takes the face its solid leaves. All four run as before (heating_curve warned at 0.83, the heat through its
  floor; freezing_point under 0.45).
- Left for Wall's model (Stage 591), not this stage's: heating_curve's ice cup's floor reaches 556-810 °C under its ice
  on the flame, the ice taking little heat through its contact; the strain reads that floor as it is.
- Saved: `cracked`, `crack_cm`, `crack_ticks`, `cracked_at` (since 714, written only when cracked). The rest is read
  again from the cells: a loaded lab's onsets start from nought.
- CR1 (§18): checked on every checked step; its self-test in `test_shock.cpp`.
- The screen: `print::crack` (a two-armed walk of 0.2 cm pieces, each turned within 0.6 rad of the last, its seed the
  vessel's id), a print of `ground_glass` on the vessel; the readout's "cracked: it leaks below N cm" and "its glass
  strained: N %"; the report's `cracked`, `crack_cm`.

## 4. The prototype: what it found

Every experiment's three readings through a prototype (glass properties for every wall, 13.5 MPa):

- The floor-to-wall corner, read along the wall from the floor's single temperature, gave 18 to 52 MPa over every
  burner: an artefact of the floor's one cell (its mid-plane, not its corner). The hoop reading starts half a wave over
  the foot.
- The steady through-flow of a burner under a floor, read with the floor held flat, gave 45 MPa; a plate free to bow
  takes only its parabola's curve, 4 to 11 MPa.
- Left over: the burner going off under a hot floor (heating_curve, specific_heat) at about 11 MPa, 0.83 of its
  strength; the bell jar's onset at 0.66; precipitate's floor at 0.62. The porcelain crucible (magnesium_oxide) at
  about 0.7 by its own properties.

## 5. Every experiment

Every shipped experiment played through its strict session with the built lab (`chem_tool verify ID --modes strict`,
the stress printed wherever it passed 0.3; 94 of 95, solubility's past the sweep's 280 s, held by the records instead):
**none cracks**, every one passes. Those past half, warned of (the inbox's list for the user, the design's item 5):

| Experiment | Vessel | Most | When | What |
|---|---|---|---|---|
| hydrate | the dish | 0.89 | 44 s | a sudden contact on its hot floor |
| specific_heat | the bath | 0.83 | 278 s | the heat through its floor as its burner goes off |
| magnesium_oxide | the crucible (porcelain) | 0.72 | 1052 s | a sudden contact on its hot floor |
| precipitate | the beaker | 0.62 | 103 s | the heat through its floor |
| heating_curve | the ice's beaker | 0.59 | 276 s | the heat through its floor |
| thermometer_ideal | the thermometer | 0.57 | its first step | the heat through its glass, 1.6 cm up |
| copper_cycle | the beaker | 0.51 | 67 s | the heat through its floor |
| (the demo) | the flask | 0.51 | step 5835 | the heat through its floor as it boils dry |

Under half: vacuum and vapour 0.42, antacid 0.40, rate 0.38, alum 0.36, bell_jar 0.34, dumas 0.34; the rest under
0.3.

That sweep was the first onset's (§4's findings after it). The records with the last (§6) warn, against main's, in
eight sessions and crack none: copper_cycle (67.2 s, twice, and 218.3 s), the demo (1793.5 s), heating_curve (166.5 s,
its first meltwater on a floor at 810 °C, and 275.3 s, the heat through it), magnesium_oxide (1045.9 s), precipitate
(103.1 s), quota (666.5 s), specific_heat (277.8 s), thermometer_ideal (its first step). hydrate's 44 s warning was the
first onset's over-count of a contact that stays, and is gone.

## 6. Records and cost

`make records` (2026-12-22, on the branch with main to Stage 751, the onset's last form): every experiment's session
holds. Beyond their resolution only the warnings, new readings (`make approvals`): heating_curve's two and
magnesium_oxide's 1045.9 s, inserted before its warning that was at 1051 s (the list for the user). Two records before
this one were dropped, each finding a false crack (§4: copper_cycle's magnesium; heating_curve's meltwater, its list
44 in `make approvals` stale). What moved:

- **The warnings, new readings**: each strain warning is a reading of its session (its time): copper_cycle (two, at
  67.2 s), the demo, heating_curve, hydrate (43.9 s), magnesium_oxide, precipitate, specific_heat (277.8 s),
  thermometer_ideal: §5's list.
- **Digits far under their resolution**: nernst's conductivities, its pH and its temperatures in the thirteenth figure
  (c4's 101366.94923961812 to …63452 uS/cm), entropy's and quota's alike. The stage reads temperatures
  (`Simulation::temperature`, its cache `kept_thermal`) where nothing read them before; that a read moves the
  thirteenth figure says a cache is filled at a different moment and kept: a kernel finding left for a stage of its
  own (the reads change nothing the kernel holds).
- `data/pace.json`: alum's and solubility's parts with their work.

Cost: the land's pace hold first refused it (boyle 2.0 times its record's work; with the strain switched off it held,
so the strain alone): every vessel's stress each step, its contacts' effusivity from their fill (`chem::fill_of`), its
four cells' temperatures, the hoop reading again each time a profile was made (24 heights by 49 points of the
kernel). Now, in three cuts, each measured on the pace hold:
1. **A vessel at the room's is skipped**: its cell and three wall cells within 1 K of the room, nothing carried from
   a contact (each under 0.05), not cracked: no stress (boyle held; combustion 1.27, quota up to 1.46, heating_curve
   1.25 still over).
2. **Read every fourth step** (`STRAIN_EVERY`, 0.2 lab-seconds), its onset's fade over the four steps' time: a sudden
   contact still read within 0.2 s, its slab's own time (about 1 s for 2 mm of glass) longer (quota 1.25 to 1.36,
   mixtures 1.31, hydrate 1.77).
3. **The hoop every fourth read, each vessel in its own turn** (its index modulo four, so they are not all read at
   once): a profile changes over seconds. All 58 experiments held (`make pace-hold`: ok).
The readings these cuts moved, the records made again after them (2026-12-22, `make records`), all within their
resolution but one, the stage's own: magnesium_oxide's warning 1045.91 to 1045.95 s and specific_heat's 277.84 to
277.87 s (read at a fifteenth of a second), and thermometer_ideal's warning at 0.017 s gone. That one was the bench's
start (its hot water in its room-temperature glass at the first step): read first at 1/15 s, its glass's surface
already on its way to the water's, it is no longer past half. The read every 1/15 s under-reads a glass whose own time
is shorter than that (a slab under about 0.6 mm); a beaker's, a flask's and a dish's (1 to 2.5 mm: 0.3 to 2 s) are read
within their own time. `data/pace.json`: alum's and solubility's parts with their work.
