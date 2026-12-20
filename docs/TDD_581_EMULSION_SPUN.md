# TDD 581: an emulsion spun

T-SEP-13, part 4 (`docs/roadmap/SEPARATION.md`; R-SEP-3, R-SEP-6), on Stage 572. The user's choice (2026-12-18): **an emulsion
spun** before soap and the triiodide's share: shaken oil and water spun in the bench centrifuge, clearing in seconds where it
takes the better part of a minute at the bench; the `emulsion` experiment gains its "spin it", as the plan's year 1 experiment
was written.

## Phases

| Phase | What | Status |
|---|---|---|
| 581.1 | What exists: the drops' laws read the column's field | Done (§1) |
| 581.2 | `emulsion`'s second part, strict, by hand, free, by keys | Done (§2) |
| 581.3 | Found on the way: the S key on a second vessel | Done (§3) |
| 581.4 | Records (`emulsion`'s moves: the user's approval), its changes at once, docs, the user's look | Done (signed off 2026-12-19) |

## 1. The field was already there

Stage 560's drops take their field from the column's (`field_at` in `strata.cpp`, a spun tube's `a0 + w2 depth` since
Stage 468): their rise (Archimedes' number), the widest drop (the capillary length) and the film between a drop and the oil
(Laplace's number) all go with it. No law is new; the field reaches each.

Two capped 15 mL tubes of 8 g of water and 3 g of cyclohexane, shaken six seconds alike (`test_spun_emulsion.cpp`):

| | Clear after the shake |
|---|---|
| standing, 1 g | 37.75 s |
| spun from then, 3000 rpm (1520 x g at full speed, reached at 17 s) | 6.5 s |

The drops rise in a second or two either way; the time is the cream's, the water between packed drops draining. Spun, it
drains while the rotor is still at a few hundred g: clear before full speed. Not 1500 times sooner, as the rise alone would
be: the ramp, and a film's drainage quickening as the field to the 1.4 at most (Henschke's law as Stage 560 has it), and less where the drops are few.

A tube loaded alone trips the rotor's cut-out (Stage 468's imbalance, as it should): the experiment loads a tube of water
of the same weight opposite it.

## 2. The experiment

`emulsion`'s bench gains the centrifuge, tubes A and B (8 g of the 0.2 M blue solution and 3 g of cyclohexane each) and a
balance (11.3 g of water). Its tutorial gains a part, "Spun":

1. Cap both tubes (the screw cap of each, chosen first).
2. Log tube A's boundary, tube B's and the rotor's rpm, every second (each recorded, then logged: `notebook:log:1` logs the
   quantity just recorded).
3. Shake tube A, then tube B (S six times each; each its own step, the cylinder's checks: shaken, drops under 1.5 mm).
4. Tube A and the balance into the centrifuge; a minute at 3000 rpm; both clear; the rotor at rest; both out.

The report reads the two boundaries 15 s after the rotor started (A at its 8 mL, clear; B at some 6.4, its cream under the
oil), and asks which clears first. Not the times to clear: the tube's scale reads in whole millilitres and a boundary creeps
up its last millilitre at 0.07 mL/s, so a time read off it is good to some fifteen seconds (the verifier's readings
support 48 to 66 s for such a time against a tolerance of 5); a boundary read at a moment is good to its mark.

## 3. Found on the way

- **The S key on a second vessel** while the first's shake (its six seconds) still ran waited for the next frame to pass the
  shake over (`shake_frame`), and a tutorial's clock stands until what it asks is shaken: a step shaking two vessels in turn
  never went on. The key ends the other's shake and starts its own at once (`ui_shake.cpp`; a case in
  `test_spun_emulsion.cpp`, which fails without it).

- **A boundary with no solid under it.** The picker offered a vessel's `boundary_ml` (Stage 560) only inside the
  branch for a vessel holding solids, so two tubes of water and oil had none to pick, and the report's truths naming it
  failed `report_goals` (Stage 240's reach). It is offered wherever the vessel shows a boundary (`conditions.cpp`); the
  check reads each bench a second in, when two liquids have parted, as a person first meets it.

## 4. Records on the merge with main (Stages 572, 579, 584, 585, 565 and others)

- Every golden record made again: digests moved in 85 experiments by main's stages since 572's records, every reading
  within its resolution (none moved by any of it); `data/times.json` emulsion 73.7 to 72.7 s on screen. Shares: none
  pending.
- `bench/smooth/emulsion.json`: main's (Stage 579 names a row by what moved) walked again on the merge: the same four rows
  the user approved (6.4, 12.8, 14.2, 76.7 on the eye metric, at the same steps), under 579's names; three of the old
  ones gone.

## Open

- **A tube's clearing time** is not read by an instrument, only by eye: a person sees the haze go. The notebook has no
  observation of "cloudy" (Stage 560's `drops_mm` is the model's, not an instrument's).
- **Soap** and **the triiodide's share** are T-SEP-13's last parts.
