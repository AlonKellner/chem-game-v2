# TDD 468: a bench centrifuge (Stage 468)

T-SEP-3 (`docs/roadmap/SEPARATION.md`; R-SEP-1, R-SEP-2). The user's choices (2026-12-14):
- **The machine:** a Hettich ROTOFIX 32 A with its swing-out rotor 1619, every number from the maker's documents
  (its manual states the sample's warming, so windage is calibrated, not guessed).
- **The whole machine in this stage:** its speed's closed form and events, the lid's lock, imbalance (warned, shaken,
  tripped, never refused), windage with its knob, the rig word `spin`, conditions, its panel.
- **Settling by depth:** Kynch's fronts (Stage 316) move at the field where they stand.

Built on Stage 316 (unlanded when this began: merged from `origin/stage-316`), Stage 420's field (T-SEP-1) and
Stage 423's holders (T-SEP-2).

**Bit for every old record:** no bench holds a centrifuge; every law at g computes what it did.

## Phases

| Phase | What | Status |
|---|---|---|
| 468.1 | Spec (GAME_SPEC §6, §11, §13 centrifuge, §18 CF1), `data/centrifuges.json`, its sources | Done |
| 468.2 | The floc laws take a field; Kynch's fronts by depth (a held tube's wall keeps g's convection: §20 `centrifuge_windage`) | Done |
| 468.3 | The kind: `Kind::Centrifuge`, `Place::Held`, `load`/`unload` into any holder, `lid`, `spin`, `stop`; the run's closed form; each held tube's field (CF1); its events | Done |
| 468.4 | Imbalance (shake, trip, coast), windage (calibrated, knob `rotor.windage`, W4), the rig word `spin`, condition `spinning`, quantities `rpm` and `rcf` | Done |
| 468.5 | The screen: its body, its readout's controls, loading by hand; a person-paced play | Done |
| 468.6 | Records (none move: sessions digest for digest), docs, the user's look | In progress |

## 1. The machine's numbers

From the maker's documents (`docs/DATA_SOURCES.md`, "A bench centrifuge (Stage 468)"):

| What | Value | Source |
|---|---|---|
| Places | 6 (15 and 50 mL conical) | AB1206, rotor 1619 |
| Speed | 500 to 4000 rpm, steps of 100 | AB1206 |
| Force | 2701 × g at 151 mm (1.118e-5 · 15.1 · 4000² = 2701) | AB1206, rotor 1619 |
| Run-up | 22 s to 97 % of 4000 rpm | AB1206 |
| Run-down | 25 s (brake step 1) | AB1206 |
| Timer | 1 to 99 min, or continuous | AB1206 |
| Warming | 10 K after an hour at 4000 rpm, without cooling | AB1206 |
| Size | 366 × 430 × 257 mm; housing and lid metal | AB1206, DS.0625-EN |

Design (not in the documents): the imbalance's thresholds (shakes over 2 g, trips over 10 g), the coast unbraked
(120 s from 4000 rpm: the manual's wait before the lid opens after a fault), the timer counted from the start.

## 2. The field on a held tube

A swing-out bucket hangs along the resultant of g and ω² r, so along its tube the acceleration is
a(d) = g cos θ + ω² (R + d sin θ) sin θ: a₀ = g cos θ + ω² R sin θ, w₂ = ω² sin² θ (§6 Its field, Stage 420), with
tan θ = ω² r_c / g at the tube's middle and R the radius of the liquid's surface. Over a step the rotor's speed is a
closed form (piecewise linear in time), so its ω² has an exact mean; the field is set at that mean.

## 3. Settling by depth

Stage 316's fronts move by a settling law tabulated at 24 shares. In a field each law is tabulated twice, at the
surface's field and at the foot's, and a front's speed is read between them by its depth on a log–log line, exact
where the speed is a power of the field (a grain in Stokes's regime a¹, in Newton's a^½; a network draining a¹).
At g both tables are one, and each front moves as before, bit for bit.

## 4. What was built

- **The machine's laws** (`lab/centrifuge.hpp`, `src/centrifuge.cpp`): the rotor from `data/centrifuges.json`; a run's
  speed a closed form of the seconds since its start (up at 176.4 rpm/s to its setting, at it, down at 160 rpm/s braked
  or 33.3 rpm/s coasting from its stop, the timer's end or a `stop`); the mean of ω² over any interval, exact (the
  integral of a piecewise linear speed's square, (b − a)(r_a² + r_a r_b + r_b²)/3 a piece); its events (its run-up's
  end, its stop, its rest), which no step passes (`until_event`); the field on a tube, the bucket's angle solved as
  a fixed point to the last bit (at most 64 rounds; each round at most a quarter of the last's change, where ω² r_c
  is near g); `check_CF1`.
- **In the lab** (`src/lab_centrifuge.cpp`): `load`, `unload`, `lid`, `spin`, `stop`; `set_fields()` before
  `set_stirring()` in `step_once` (settling runs there, so the field is set before it): each held tube's field at the
  step's mean ω², every other vessel at g (set_field leaves an unchanged one alone); its windage on an edge from the
  mains into its lowest layer, as the spectrophotometer's cell holder's.
- **`Place::Held`**: a held tube is off the bench (no squares, not drawn), its cells and processes as they were.
  `Lab::Impl::item()`, the lookup every command names an item through, refuses one for any command but `load` and
  `unload` ("unload it first"): one rule, not a check in each command that takes a vessel straight from storage.
  Stowed or trashed, a centrifuge lets go of what it holds to storage (`release_held`).
- **`load` and `unload` reach any holder**: `instrument()` picks, of the kinds that take a command, the one whose
  name the command keys (a rack's or a centrifuge's); the screen's `kind_takes` asks the kind's own commands.
- **The knob** `rotor.windage` (W4, mechanics: a machine's loss, as a pump's and a plunger's). Heat (H) held ten and
  its tab's rows filled the panel (`lab_tests.settings.7`); its first name, `heat.windage`, moved with it.

## 5. Results

**Settling.** Copper hydroxide made in three 15 mL tubes (0.0016 mol of copper sulfate in 8 g of water, 2 mL of
1 M sodium hydroxide), two spun at 4000 rpm for a minute, one left beside them: after 90 s the spun tubes hold up
nothing (`suspended` 0), the one beside them 0.93 of its cloud.

**The field.** At 4000 rpm a 10 mL tube's liquid surface stands 7.4 cm in from the tip: its field 13,442 m/s²
(1371 × g), rising 17.5e4 /s² a metre deeper to the tip's 2701 × g. CF1 holds to 1e-9 on the laws at 50 to 4000 rpm
and 0 to 10 cm of liquid; in the lab, read after the step its field was set for, to 1e-5 (the liquid's level drifts
some millionths over a step).

**Windage** (`windage_w`, calibrated): two capped 15 mL tubes of water at 4000 rpm for an hour.

| windage_w (W) | 0.1 | 0.3 | 0.505 | 0.51 | 0.512 | 0.513 | 0.516 | 0.52 | 0.525 | 0.53 | 0.569 | 0.7 | 1.0 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| warming in an hour (K) | 2.46 | 6.14 | 9.72 | 9.91 | 10.00 | 9.88 | 9.80 | 9.90 | 10.08 | 10.29 | 10.73 | 13.06 | 17.57 |

Concave (the losses rise faster than ΔT), and jittering by ±0.15 K between neighbours: the hour is 49 steps of some
73 s, the tube's losses explicit over each, and a small change of power moves where the guide's steps fall. 0.52 W,
read off the trend; its test holds 10 K within 5 %.

**Records.** No bench holds a centrifuge: `make sessions-check` reproduces every session digest for digest.

## Open

- **A ramp's swirl and a bucket's swing** are not modelled (§20 `centrifuge_swing_bucket`): a fast run-up can lift a
  soft pellet; a real bucket takes a second or two to swing out.
- **A held tube's losses** are a tube's in still air (§20 `centrifuge_windage`): a cooled centrifuge (the maker's
  ROTOFIX 32 A has none) would want the chamber as a cell of its own.
- **The windage's jitter** (§5): the hour's warming moves some 1.5 % with the guide's steps; a finer guide while a
  tube warms, or the losses implicit, would steady it.
- **Taking a tube out** by its place: the readout takes the first held one; a tube's own row a button, or the rotor
  drawn when the lid is open, would let a person choose.
