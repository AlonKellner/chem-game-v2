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
| 468.2 | The floc laws take a field; Kynch's fronts by depth; a wall's Rayleigh number at its liquid's field | |
| 468.3 | The kind: `Kind::Centrifuge`, `Place::Held`, `load`/`unload` into any holder, `lid`, `spin`, `stop`; the run's closed form; each held tube's field (CF1); its events | |
| 468.4 | Imbalance (shake, trip, coast), windage (calibrated, knob `rotor.windage`), the rig word, conditions and quantities | |
| 468.5 | The screen: its body, its readout, loading by hand; a person-paced play | |
| 468.6 | Records (none move), docs, the user's look | |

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

## Open
