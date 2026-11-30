# TDD 125: A nucleus's own size (Stage 125)

## The request

Stage 117 found (its Open): a solid nucleating from a solution makes each nucleus a whole quantum of the solid (1e-12
mol, some 6e11 formula units, where a real critical nucleus holds tens to thousands). A burst of nuclei then asks far
more than the solution holds, so each step takes all there is, and the fast equilibria refill it at the step's end: the
copper cycle's copper oxide grew from base as the inverse of the step (40 s into the heating, 6.3, 3.2 and 1.7 mg at
1/120, 1/60 and 1/30 s), with no limit as the step shortens; the demo's crystallisations held the guide the same way.
Stage 117 holds such a step to 1/60 s, where the rates were calibrated. The user (2026-11-30, "Approved, land and
proceed"): the later stage that gives a nucleus its own size and recalibrates.

## The design (GAME_SPEC §9, Nucleation; §7)

- **A nucleus is a count, not a quantum.** Nucleation adds particles to the solid; their own mass is nought to the
  world's quanta (a critical nucleus is far under one). Where the solid is absent its first nuclei bring its first
  quantum (the world holds no particles of a solid it has none of): the smallest it can hold. The nuclei then grow by
  the surface law, N particles of the solid's whole amount: dn/dt = g N^(1/3) n^(2/3), exact over the step for N fixed.
- **The guide where a growth takes all its solute holds** (Stage 117 held such a step to 1/60 s): the step is
  shortened by what the reaction took against what it asked, to 1/240 s at least, as any change the guide sees.
- **Calibrations moved by it** (each held to its target again, at steps where it has converged):
  - copper oxide from base (Stage 92, the user's choice): half black within two minutes at 90 C in 0.1 M excess base,
    all of it in five; in water at 90 C, 4 % in five minutes; in base at 20 C, none;
  - the crystals bred by stirring (Stage 66, design: each fragment one quantum): a 10 mg seed in a solution 5 % over
    saturation at 25 C, stirred, sets out half in about a quarter of an hour, all within half an hour;
  - the measured nucleation rates (the pentahydrate's, Sheng; ice's, Wilson and Haymet): their first nucleus as before
    (the first quantum), their gate tests unchanged.

## What was found

- **The nucleation's quanta.** With nuclei a count, the copper cycle's blackening no longer went as the inverse of
  the step from its onset; up to its ramp the runs at every length agreed.
- **Rounds within the step, tried and withdrawn.** A growth held short of its rate was run again after its cell's
  fast equilibria for the share of the step it did not use. Capped (8), the cap itself made the steps differ (in water
  at 90 C, 5.8 % black, not 4); run to the step's end, a long step converted at once (0.1 s: all black in two
  minutes, against 0.73 at 1/480 s). The blackening's ramp is stiff (its supersaturation moves with the crystals'
  count and size from step to step), not a quantum's: it converges as the step shortens, and the guide shortens it.
- **The calibration at converged steps.** 1.35e9 mol/m²/s per mol/kg: black at two minutes 0.70, 0.73, 0.73 at 1/120,
  1/240, 1/480 s; all of it in five; in water at 90 C 3.7 % in five minutes; in base at 20 C none. Steps of 1/60 s lag
  the ramp (0.49), so the guide, where the growth takes all its solute holds, shortens the step by what it took
  against what it asked (to 1/240 s at least): the copper cycle in guided steps within 1.6 resolutions of 1/240 s, in
  8,640 steps (48,040).
- **The seeds** (Stage 66) alike: their mass is the crystals', not the fragments'.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 125.1 | Spec; the copper cycle's conversion across step lengths and guided as the measure | done |
| 125.2 | A nucleus a count; the first quantum | done |
| 125.3 | Rounds for a reaction held by what its cell holds | tried, withdrawn |
| 125.4 | Recalibration: copper oxide from base at converged steps; the bred seeds; the measured rates' tests | done |
| 125.5 | Stage 117's hold made a shortening; the converge scenarios; tests; goldens with the user's approval (2026-11-30) | done |

## Open
