# TDD 839: the throw (Stage 839)

T-MISHAP-3b, R-MISHAP-1 (`docs/roadmap/`): what a bump (Stage 802) lifts past its brim is thrown out of its mouth
through the air and lands on the floor around it, its flight drawn. The inbox's q423 (A, 2026-12-22): 802 landed with
what the burst lifts running over its brim and down its outside; the throw a stage of its own, built next. GAME_SPEC §11
"Bumping" (The throw); `src/lab_throw.cpp`, `lab/thrown.hpp`.

**Status: built.**

| Phase | What | Status |
|---|---|---|
| 839.1 | The launch: the steam pushing the liquid out of the mouth; its spread | Done |
| 839.2 | A drop's flight in still air (weight and square-law drag), pure, shared by the lab and the screen | Done |
| 839.3 | The lab: the overflow to an air cell while the burst lasts; each side's air (as a pour's), landing in the floor's puddles | Done |
| 839.4 | Saved and loaded; the drains taken away when all has landed | Done |
| 839.5 | The screen: each length in the air a spray of drops along its flight | Done |
| 839.6 | Every experiment: none bumps, so none throws (the records) | See §4 |

## 1. What there was

Stage 802's burst lifted its liquid past its brim by the swell (Stage 768's), and the kernel's overflow spilled what
passed it to the vessel's coat (Stage 264): down its outside to the floor's puddle at its foot. A bump looked like a
boil-over.

## 2. What was built

- **The launch** (`lab_bump.cpp`, at the burst): a slug where the burst's bubble fills the bore. Stage 802's burst lasts
  as long as one bubble takes to grow to half the liquid's depth (Plesset and Zwick): then it is as wide as the liquid is
  deep, and where the vessel is no wider there (a test tube) it is a Taylor bubble, which pushes the liquid over it up
  through the mouth as a piston would, at the steam's volume a second (its whole volume over the burst's time) over the
  mouth's round. In a wider vessel (a flask, a beaker) the steam rises past the liquid, and what it lifts past the brim
  runs down the outside as before (a first try pushed every vessel's so: a 250 mL flask's left at 4.8 m/s, because its
  mouth is narrow, though its bubble never filled its body). It leaves spreading at a round turbulent jet's slope,
  dr½/dx = 0.094 (Hussein, Capp and George 1994): its speed split up and out by that slope, half to each side.
- **What it comes to**: an 18 mL test tube of 10.2 mL boiled, cooled and heated again on a low flame bumps at 7 K over;
  its burst takes some 6 s (Plesset and Zwick, Ja 22, 9 cm deep), so the slug leaves the mouth at 0.29 m/s up and
  0.03 m/s out, in the air 0.45 s, landing 1.2 cm out from the mouth's edge on the floor 81 cm under it: a gentle throw.
  A faster burst (many bubbles at once, not one) would throw farther: not built (§3).
- **The flight** (`lab/thrown.hpp`, pure): dv/dt = −g − (g / v_t²)|v|v, integrated at a fixed 1 ms step (midpoint, the
  same on every machine), from the mouth's edge to the floor under it; v_t a 2 mm drop's terminal speed in air, 6.49 m/s
  (Gunn and Kinzer 1949). The lab reads where and when it lands; the screen draws the same path.
- **The air** (`lab_throw.cpp`, `throw_spills`, after `set_brims`): while the burst lasts the vessel's overflow goes to an
  air cell of its own (`<id>~thrown`, `World::set_spill_to`), then back to its coat. That cell lets go of what it holds as
  the burst goes on, half each side, through `aired` (Stage 174's air between, as a coat's foot's: its own aloft cell,
  what leaves and what lands), each length's flight its own time (`Outflow::falls_s`, new: a fall's time otherwise),
  landing in `puddle_at` where it comes down (the bench's edge at most). Less than 1e-12 m³ in it is left there, as a
  pour's last trace is (the drains cannot take less than a quantum: a residue kept dripping a 1e-8 mL drop every
  quarter second before).
- **Saved**: `thrown` (its cell, the burst's end, the launch, each side's air), since 839; a lab that never bumped saves
  as before.
- **The screen** (`ui_compose.cpp`): each length a side's air holds, a spray of up to six drops spread over the time it
  left in, each at its place on the flight at its age (ahead of the lab's step as other drops are), at most 24 a side.

The tests (`test_bump.cpp`): "a test tube's bump throws what its slug lifts": the flask bumps and throws nothing (its
overflow runs down its outside); the tube bumps, both sides' air holds drops, all of it lands (on the floor beside it),
conserved at every step. "a drop's flight comes down where and when its weight and drag have it": without drag a
parabola to 1e-4, with a 2 mm drop's drag longer and nearer.

## 3. Not built

- A burst of many bubbles at once (faster than one bubble's growth, so a more violent throw): Stage 802's burst time is
  one bubble's.
- Drops of several sizes (one terminal speed, a 2 mm drop's) and a spread of angles: every drop of a side lands in one
  puddle.
- Landing on what is in the way (another vessel, a shelf): it lands on the floor.
- A liquid other than water (802 holds only water).

## 4. Records

No shipped experiment bumps (Stage 802, §4), so nothing is thrown: no digest moves. `make records`: see the ask.
