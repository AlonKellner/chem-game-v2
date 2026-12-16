# TDD 508: the ultracentrifuge, part 1 (Stage 508)

T-SEP-10 (`docs/roadmap/SEPARATION.md`; R-SEP-2, R-SEP-4, R-SEP-6). The user's choice (2026-12-15): **part 1**, the
rotor (about 100,000 g, in vacuum, refrigerated), caesium chloride, and a salt gradient that forms by itself with beads
banding in it (year 3, `isopycnic`). Part 2, a stage of its own: the scan against radius (absorbance, interference), a
protein, `sedimentation_velocity` and `sedimentation_equilibrium`.

Built on Stage 485 (floating and banding), 474 (a column read by height), 468 (the bench centrifuge) and 452 (the
column's implicit solve).

## Phases

| Phase | What | Status |
|---|---|---|
| 508.1 | Sources read and verified: the rotor, its gradients, caesium's data; spec (GAME_SPEC §13, §18, §20) | Done |
| 508.2 | Caesium: the element, Cs⁺, CsCl, its crystallization, activity, volumes, diffusion, refraction; each held to its source | Done |
| 508.3 | The gradient in a rotor's rising field: the kernel against Ifft's measure (§4), the lab against the maker's curves (§2) | Done |
| 508.4 | The machine: a second rotor in `data/centrifuges.json`, its tube, its vacuum and cooling; a micropipette | Done |
| 508.5 | `isopycnic` (year 3): its bench, its tutorial, played strict, by hand, free and by keys (§5) | Done |
| 508.6 | Records (§7), docs, the user's look | Done; signed off 2026-12-16 |

## 1. The machine (read)

A **Beckman Coulter Optima MAX-XP** (data sheet DS-16528A) with the swinging-bucket rotor **MLS-50** (TL-TB-023D), a
benchtop machine whose numbers the maker gives in full. Every one, with what is a design where the maker gives none:
`docs/DATA_SOURCES.md`, "An ultracentrifuge (Stage 508)".

| What | Value |
|---|---|
| Most speed | 50,000 rpm |
| Field at it | 268,000 × g at 95.8 mm, 201,000 at 71.7, 133,000 at 47.5 |
| Places, tubes | 4 swinging buckets; 13 × 51 mm, 5 mL, filled to some 3 mm of the top |
| Up to speed, and down, full | 8¼ min, 4 min |
| Contents' density at the most speed | 1.2 g/mL; denser, at most 50,000 √(1.2/ρ) rpm (warned of, not refused) |
| The buckets | sealed by O-rings: the room's pressure inside, the chamber's vacuum outside |
| The chamber | 0 to 40 °C |

The bench centrifuge's kind with another rotor: every law of Stage 468 takes its rotor (`centrifuge::rotor_of`), and CF1
checks each tube's field against its own.

A larger rotor (the SW 55 Ti, TL-062M: 55,000 rpm, 60.8 to 108.5 mm) was read first. It is not in the game: its radii are
`test_caesium.cpp`'s, where the kernel alone is spun (§4).

**A held tube's field was taken from its solvent's height, not its solution's** (Stage 468). In a strong salt solution that
put the surface 9 mm too low in the tube, and the field with it. It is now the whole contents' height. A precipitate's tube
on the bench centrifuge moves by what its solids and solutes take up (§7).

## 2. The gate: the maker's equilibrium gradient

TL-TB-023D, Figure 2: caesium chloride at rest at 40,000 rpm and 20 °C, from a uniform 1.573 g/mL, read off its grid to
0.003 g/mL at eight radii (54 to 89 mm: 1.402 to 1.777). The lab's tube, ten days at 40,000 rpm, is **within 0.008 g/mL at
every one** (held to 0.01). Its rise from 54 to 89 mm is 0.362 g/mL against 0.375. The kernel flattens a gradient by its
pressure, which goes that way; the maker does not say whether its curves hold the pressure.

## 3. Caesium's data (read)

Every number with its source and its confidence: `docs/DATA_SOURCES.md`, "Caesium chloride (Stage 508)". In short: the
NBS tables (the ion, the crystal, heats of dilution), Krumgalz, Pogorelsky and Pitzer 1996 (volumes, to 11.4 mol/kg), Hamer
and Wu 1972 (activities, to 11), Cohen-Adad's evaluation (solubility), NBS Circular 539 (the crystal's cell), OBIGT (the
ion's heat capacity), Boudreau 1997 (diffusion), Fajans and Lühdemann 1935 (refraction). PHREEQC's `pitzer.dat` and
`phreeqc.dat` hold no caesium.

**Why the activities are fitted here.** The 1973 set's values (known to 5 mol/kg; not read from their source here) run
12 % off in γ at 11 mol/kg and 18 % off in the gradient's measure below, so a fit to the whole of Hamer and Wu's table is
used.

**Solubility is the weak one off 25 °C**: 0.8 % under the measured molality at 25 °C, 1.4 at 20, 4.9 at 0.3. The kernel
tapers an activity's temperature terms past an ionic strength of 10 (Stage 341), where this salt saturates.

**The gradient's measure, the second gate** (Ifft, Voet and Vinograd, *J. Phys. Chem.* 65 (1961) 1138, as reprinted in
Ifft's thesis, Caltech 1962, read): at rest in a rotor d rho/dr = w2 r / beta(rho), with beta (x 1e-9, cgs units, 25 C,
compression left out) from their Table I:

| rho, g/mL | 1.15 | 1.20 | 1.25 | 1.30 | 1.35 | 1.40 | 1.45 | 1.50 | 1.55 | 1.60 | 1.65 | 1.70 | 1.75 | 1.80 | 1.85 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| beta | 2.491 | 1.984 | 1.715 | 1.546 | 1.430 | 1.346 | 1.286 | 1.245 | 1.216 | 1.197 | 1.190 | 1.190 | 1.199 | 1.215 | 1.236 |
| from the two sets above | +0.2 % | +1.1 | +0.5 | -0.1 | -0.2 | +0.1 | +0.5 | +0.8 | +1.2 | +1.6 | +1.5 | +1.2 | +0.2 | -1.5 | -3.7 |

- They measured the gradient itself at 1.287 g/mL and 56,100 rpm by schlieren optics: within 0.7 % of the table's.
- Compression adds 8 to 11 % to the density's gradient, and does not move the salt (Hearst, Ifft and Vinograd, *PNAS* 47
  (1961) 1015, Table 2, in the same thesis). A layer's volume stands at its column's top's pressure (GAME_SPEC §6 "Its
  head"), so a bead's band is compared with the gradient of composition.
- The last row is arithmetic done from the two sets, outside the game. In the engine: §4.

## 4. The kernel spun (508.3)

`native/tests/test_caesium.cpp`: 1.39 g/mL in the SW 55 Ti's tube at 40,000 rpm, the field rising with the radius, eleven
days in steps of 2,000 s. It rests after some six days in 33 cells, 1.19 g/mL at the top to 1.67 at the foot, where the
pressure is some 960 atm. Between each two layers the gradient is Ifft's within 2.3 %, once the pressure's share of it that
the kernel has (Hearst, Ifft and Vinograd's second term, up to 2 %) is taken. It took two changes to the kernel.

**A strong brine stayed four thick layers for eight days.** A layer whose field would order it is split a step at a time
(Stage 444). Its two halves are alike, and the lower a hair warmer, as what sinks warms what is under it: at the next step's
start the kernel read that as an overturn and merged them, before the drift had parted them. Now two halves the field orders
overturn only where the step's own drift would leave the lower the lighter (`drift_holds`, `drifted_half`).

**The world's entropy fell near rest**, by up to 1.8e-9 J/K a step against T2's 1e-9.
- The drift is not at fault. At rest, the exact free energy and weight of a little salt moved between two layers balance to
  5e-5 of 230 J/mol; on the way there each gap's flux times that force makes entropy, +7.2e-10 J/K in the step that lost
  1.6e-9.
- The rest is the weight's booking. As the salt parts from its water the column warms (some 1e-5 K a step), grows, and lifts
  its own weight: 6.9e-7 J in that step, 2.3e-9 J/K at 299 K. The kernel charges it to the column's heat.
- In a real liquid under its weight the heat of its compression, T (∂W/∂T), gives that back. The kernel's layers hold their
  entropy at their top's pressure (GAME_SPEC §6 "Its head"), which leaves it out.
- So the trace's row of a column's weight says what was lifted (`Weighed::lift`, J/K), and T2 counts it. No tolerance is
  wider, no amount, energy or digest moves. The worst fall is now 9e-11 J/K. The test also drops the row's lift and requires
  T2 to fire.

**What the kernel leaves out of the pressure** (Hearst's first term, 27 to 35 of 49 to 78 parts in a million an atmosphere): the
salt's own compressibility against its solution's. At 960 atm it would flatten the gradient by some 3 % more at the foot.

**A solid's weight in the ledger.** A solid was weighed as part of its layer's mass, spread over the layer's height. It is
weighed now where it lies, at its layer's foot, or its top where it floats, with the liquid it takes the room of: m ψ and
its volume times the head there (`column_potential`). So a bead that crosses a layer books what the field does on it and on
the liquid that takes its place, and T2 holds at this rotor's field.

Stage 426's closed form changes with it. Copper oxide sinking out of 100 g of water through 50 g of a copper sulfate
solution was weighed from the water's middle to the solution's, 860 µJ. It is weighed now from foot to foot, less the
solution it displaces: 465.223 µJ by hand from the amounts, 465.224 in the kernel (`test_column_weight.cpp`, held to 1e-4,
at g and in a field that rises with the depth).

## 5. The experiment

`isopycnic`, year 3: two 5 mL tubes of one caesium chloride solution (1.25 g/mL), in each 25 beads of nylon 6,6, PMMA and
PET; three days at 45,000 rpm; a 0.2 mL micropipette dipped into each band and its drop read on the refractometer.

| | Nylon 6,6 | PMMA | PET |
|---|---|---|---|
| Standing, before | floats | floats | on the floor |
| Its band after 72 h, mm over the tube's floor | 39.9 | 29.5 | 8.3 |
| A week more at speed moves it, mm | < 2.2 | < 2.2 | < 2.2 |
| Density by the drop's index, g/mL | 1.133 | 1.183 | 1.386 |
| The bead's density, g/mL | 1.135 | 1.19 | 1.39 |

The density by index is Ifft's line, ρ = 10.8601 n − 13.4974. `chem_tool verify isopycnic` plays it strict, at a person's
pace, free and by keys alone.

**A height is a place on the screen** (`depth:<vessel>:<mm>`): a tutorial asks for it, the hand puts the pipette's tip there
with the height beside it, and by keys "." and "," move the tip a millimetre.

Playing it found two faults:
- **A draw at a height did not count the beads' room.** The liquid over a band stands higher by what the beads take up, so
  the drop came from under the band's own height and read 0.01 g/mL off.
- **Bands jumped 0.6 to 4 mm** as a bead passed from one layer to the next: the bead's volume moved with its cell. Inside a
  rotor's gradient a band now stands where the layers' densities, as straight lines of the lesser neighbour's slope, are
  its own (`graded_of`). Outside such a gradient every band is where Stage 485 puts it.

**A pale band right under the surface** shows in the picture above the nylon's. It is the nylon's light off the curved
surface: with the nylon's band taken out of the scene it is gone, and with that band 0.5 and 1 mL lower it stays at the
surface and thins.

## 6. A filter crucible's last step (a fault of Stage 85, found by alum's record)

A solid's new weight (§4) moved one record past its resolution: alum's, its drying (step 19) ending 90 s later and its ice
bath melting 1.7 g more in that time. Nothing in the weight's millijoules does that. Traced frame by frame, the two runs
part as the wash is sucked through: the crucible's cake stood drained at 8.506 mL in one and 8.476 in the other.

Suction drew at its rate for a whole step, and only at the next step's start was the liquid held against what the cake and
the frit keep. So each cake was left drier than that by up to a step's flow. A cake keeping 1.602 mL, drained:

| A step's length, s | 1/60 | 0.3 | 1 | 2.7 | 5 |
|---|---|---|---|---|---|
| kept before, mL | 1.599 | 1.493 | 1.536 | 0.942 | 0.619 |
| kept now, mL | 1.602 | 1.602 | 1.602 | 1.602 | 1.602 |

The last step now draws what is left over what they keep, as a hand's pour already did (`set_outlets`; `test_alum_lab.cpp`,
"a filter crucible drains to what its cake and frit keep").

## 7. Records

Every digest moves: a save and a digest name the new species and reaction, and a solid's weight in the ledger is its own (§4).
Made on the Mac on the merge with main's Stages 485, 515 and 534 (2026-12-16). The sessions and every experiment stand within
their readings' resolutions but two, both the filter crucible's last step (§6), approved by the user (2026-12-15):

| Experiment | Most, in resolutions | The reading | Recorded | Now | Why |
|---|---|---|---|---|---|
| alum | 228 | step 19, bath ice (g) | 72.87 | 70.59 | the cake keeps all its pores hold, so it dries some 119 s longer and the bath melts on |
| ammine | 15.0 | step 22, bath ice (g) | 339.24 | 339.09 | the same |

What they report stands: alum's crop 7.028 g, now 7.027, its yield 79.94 %; ammine's salt 1.856 g, its yield 75.42 %.

The last step drawn to the same volume also steadies alum's drying, which moved with every stage that touched the crucible
(TDD 485, Open): the bath's ice at its end read 70.591 g on the merge with Stages 485 and 500 and 70.592 g with Stage 515
too, where main's own went from 71.14 to 72.87 g.

`isopycnic`'s record is new.

## Open

- **Crystals at the foot.** Past a speed and a density caesium chloride crystallizes at the tube's foot; in the game the
  crystals lie there. The maker warns that they can break the rotor: here the speed is warned of, nothing breaks.
- **A bench's two liquids are unparted until its first step.** A pipette dipped by a strict tutorial's very first gesture,
  before the clock has run at all, draws both at any height. No bench in the game asks for that.
- **Part 2:** the scan against radius, a protein, `sedimentation_velocity`, `sedimentation_equilibrium`.
- **A save made before this stage does not open.** A save names its reactions, and one whose list differs from the lab's is
  refused (Stage 177, `to_tables`), where a species it lacks is let be. Caesium chloride's crystallizing is a new reaction,
  so every older save is refused, as after each stage that adds one. Met by Stage 544, which matches them by their ids.
