# TDD 1378: a tap fills to a volume

GAME_SPEC §13 water tap; the tap track's T2 (the inbox's q1372 answers: a command `{do: fill, tap, to_ml}`, no overshoot,
the stream smooth, gated at 100 mL a second and at a trickle). Stacked on Stage 1373 (the sink).

## The command

`{"do": "fill", "tap": "tap", "to_ml": 600, "rate": 1}` fills the open vessel under the tap's spout to 600 mL. `fill`'s
other form (Stage 52: `item` and `from`, a pipette or a volumetric flask to its mark) is as it was; its keys are no longer
required by the schema, the command naming what is missing.

- **As a hand does it**: open as far as `rate` (a share of full, 100 mL a second at 1) while far from it; eased over its
  last second (`left / (full x 1 s)`, no less than 1 % open); never more let out in a step than is still wanted.
- **No overshoot**: what is still in the air between (its cell's matter, and what hangs at the nozzle) counts as in the
  vessel. Shut within 0.05 mL, and said: "big filled to 600 mL from tap".
- **Smooth (SM1)**: the handle eases shut over the last second; nothing moves at once.
- **Refused**: nothing open under the spout; more than the vessel holds to its brim; no more than it has.
- **Let go**: the vessel taken from under it, or another under it: shut, and said. The handle turned by hand: the fill
  let go, the handle as the hand left it.
- **Saved**: `fill_to_ml`, `fill_most`, `fill_into` on the tap's item.

## Tests

| test | what it holds |
|---|---|
| "tap fill: full open…" | 600 mL in a 1000 mL beaker: full open at 2 s, within 1.2 mL of it and never over 600.5, the tap shut and said once, nothing more after, none in the sink |
| "tap fill: at a trickle…" | 40 mL at 10 mL a second at most, within 0.4 mL, never over 40.2 (Stage 1406: and at 5 mL a second, since Stage 1384) |
| "tap fill: with nothing under it…" | the refusals; the beaker taken away shuts it; the handle by hand lets it go |
| "tap fill: saved mid-fill…" | the loaded lab fills on as the one not saved, the digest equal |

## Found on the way

Counting what is in the air from `Air::aloft` overcounted by about 30 mL (it keeps landed lengths a while for the
screen): the air cell's own liquid is what is there. A tap open 2 to 5 % over a dry beaker fails T2 at its first step
(Stage 1164's tap, not this stage's: the entropy of the main's 90 L cell taken as a difference, about ten rounding units
over T2's tolerance with nothing to mask it): told to Chem (the kernel) and Watch (the ledger). Chem takes it as a stage of its own (by its sum, the main's temperature's
rounding, a unit of its 1.43e9 J of heat, 8.1e-10 J/K at 20 C; T2 to count the heat its rounding lost, its limit as it
is). The trickle gate at 5 mL a second is held for that stage, at Chem's word; this one's is at 10. (Stage 1384 mended it; Stage 1406 put the 5 mL a second case back.)

## Records

No experiment has a tap; no record moves. The command's and the save's schemas gain their keys (`make schema`).
