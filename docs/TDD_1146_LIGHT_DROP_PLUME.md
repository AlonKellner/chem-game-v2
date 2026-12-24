# TDD 1146: a light drop's plume (Stage 1146)

GAME_SPEC §13.4 (What it brings, where it lands), §18 `SM1`. Stage (b) of `docs/TDD_1087_EVERY_LANDING_DRAWN.md` (the
inbox's q980, on the user's behalf: one stage each). The screen alone: the kernel is unchanged and no record moves.

## 1. The runs

The solver (TDD 716) takes g' under nought unchanged (TDD 1087 §2.2). `data/drop_plume.json`'s `reynolds` gains -8, -25
and -60: a number under nought is g' under nought, its size sqrt(|g'| a) a / nu, its ring's start and times over
sqrt(|g'| a). With 2 ring starts and 3 floors: 18 more runs, 36 in all.

**Why 18 and not fewer.** §2.2's depth estimate, (I2 / (V g'))^(1/4) times some 3.5, is about 5 sqrt(ring) radii: 9
radii at ring 3, 19 at ring 15. So floors of 16 and 32 radii solve nearly the same flow at ring 3. But the play maps a
run's floor onto the vessel's floor, so a run stands for its floor's scale as well as its flow: dropping one would
stretch a light plume in depth.

**Keys.** A run's key is the solver's and packing's text, `drop_plume.hpp`, the data's `solve` and the run's own
numbers. None of these changed, so only the 18 light runs were solved (the sign is handled in `plumegen.cpp`,
`drop_plume_table.cpp` and `drop_plume_table.hpp`, none in the key). `make plume-fields`, on GitHub's runners:
https://github.com/AlonKellner/chem-game-v2/actions/runs/51548381595 (20 to 345 s a run, 46 runner-minutes).
`tools/flame_fields.py`'s plume store keeps 120 (was 60), for some three of the solver's versions.

## 2. What draws

- A drop into a liquid it mixes with, denser or lighter. A lighter one takes the nearest light run, by the same rule in
  the logs of |g'|'s numbers, among the light runs alone.
- **None for two liquids that do not mix** (`ItemView::landed_apart`, the kernel's `chem::liquids_apart` of the liquid
  landed in and the liquid that left the tip): the bead's stage (TDD 1087 (c)). Before this stage the only condition
  was "heavier": it kept cyclohexane out by its density, and would have drawn a heavy immiscible drop (mercury into
  water) as a dense plume. That one draws none now.
- Colour, fading and the grid as TDD 716's.

## 3. Tests

Failing before the build (the tests alone): https://github.com/AlonKellner/chem-game-v2/actions/runs/51545718905.

| phase | test | state |
|---|---|---|
| 1 | `drop plume: every run has its light twin, ... down and then up (Stage 1146)` | built |
| 2 | `drop plumes' bench, person-paced: ethanol dripped from a burette into water ... (Stage 1146)` | built |
| 3 | `drop plumes' bench, person-paced: from the experiments' list, ... (Stage 1080) (Stage 1146)` | built |

| 4 | `drop plumes' bench, person-paced: a purple drop lighter than the brine it lands in is seen in the picture ... (Stage 1146)` | built |

Passing: https://github.com/AlonKellner/chem-game-v2/actions/runs/51557573723. Its readings for ethanol's drop (0.016 mL at
0.95 m/s, g' -2.05 m/s2, into 5.7 cm of water): the middle of its liquid 0.42 cm down as it lands, 1.14 cm at its
deepest 0.15 s on, 0.03 cm at 1.6 s. The purple drop into brine changes the traced picture by up to 0.73.

**The assertion that changed.** Stage 1080's bench held that ethanol draws none. By this stage's physics it draws one;
cyclohexane still draws none. The bench's labels lose ethanol's "(not yet)".

TDD 716 and 1087 have no gate on a ring's spread against Landeau et al., so none applies to the light rings.

## 4. Cost

The pass and its shader: unchanged. The table: the light runs 4.7 MB packed, beside the dense ones' 5.1 MB.

## 5. What the player sees

- **Ethanol into water: nothing.** Clear into clear: the plume is drawn by what its mixes absorb, and the pass bends
  nothing by it. By q980's rule a clear liquid's effect is refraction alone, and a plume's refraction is not built, so
  the plume is in the scene and invisible. The same holds for any clear drop in a clear liquid, dense ones too (TDD 716).
- **A coloured light drop is seen**: permanganate in water into strong brine, or anything whose mix with the liquid it
  lands in is coloured.

## 6. Evidence and limits

`~/Library/Caches/chem-game-v2/evidence/stage-1146/`: the drop's run from the built table, the drop's liquid in false
colour (not the game's colour): `ethanol_in_water.png` (the whole), `ethanol_turn_fine.png` (0.12 to 0.40 s, as the
play reads it), `ethanol_turn_kept_frames.png` (the run's own kept frames there).

`purple_in_brine_game.png` is the game's own picture (the truth tracer, 2 to 40 frames after landing) of the permanganate
drop into brine: a dark purple blob goes in and comes back to lie as a hard dark line under the surface. The whole liquid
pales to pink meanwhile, as the lab mixes what lands at once (TDD 716's limit).

For ethanol's run:

It goes down to about 1.4 cm by 0.17 s, turns, climbs back at about the speed it went down (6 to 8 cm/s, its buoyant
speed sqrt(g' a) being 6 cm/s), and by 0.4 s lies as a thin film under the surface. That motion is the run's own. A drop
takes its run as it lands and keeps it.

- **A double image in the rise.** The play blends linearly between the run's kept ages, 13 % apart. Where the light
  blob climbs 2 mm between two of them, half way between shows two faint copies for a frame or two (0.30 s in the fine
  strip). Removing it means more kept ages: every run solved again and the table some twice the size; not done.
- The film reaches the run's side wall (6.5 drop radii), where in a beaker it would spread on.
- Ethanol's g' puts its buoyant Reynolds number (87) past the runs' 60: the nearest is taken.
