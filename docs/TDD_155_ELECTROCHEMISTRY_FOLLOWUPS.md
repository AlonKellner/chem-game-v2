# TDD 155: Electrochemistry's follow-ups (Stage 155)

## The request

The user, 2026-12-03, after Stage 140 landed: "Electrochemistry follow-ups": the Open items left by Stages 139, 151 and
140 (`docs/TDD_151_ELECTROLYSIS_EXPERIMENTS.md`, `docs/TDD_140_BATTERY.md`).

## Phases

| Phase | Work | State |
|-------|------|-------|
| 155.1 | The iodide split behind a porous divider: the experiment's step lays one between the rods; its colours stay apart for minutes (the pink 126×, the triiodide 44×) | done |
| 155.2 | The battery discharged through a 10 Ω resistor and the multimeter for ten minutes, the zinc weighed before and after (30 mA, 18 C, 6.2 mg, Faraday's) | done |
| 155.3 | 0.3 A through potassium iodide (TDD 151 Open): heat conduction, the circuit's solve, J2 and J3 at thin layers | done |
| 155.4 | Docs, the commit gate and the pre-land, the user's sign-off | docs done; awaiting the user |

## 155.3: what 0.3 A through potassium iodide found

Each by an invariant, its cause read, the rule made general:

- **T1** (heat conduction past its network's extremes): the network's solution is linear in each cell's heat capacity
  as the step began; a thin layer the circuit heated, holding hydrogen before it rises, is not linear in its
  temperature. Stage 100's guard (the network held back until every sealed cell, by its own state, ends within the
  extremes) now covers every cell, a non-sealed one within half of T1's own slack (so ordinary steps, the demo's and the
  sessions', are unchanged digest for digest). Not T-CORE-3's "heat sees its sources" (the refactor's): the circuit's
  heat is still applied before conduction.
- **J3, a law** (a segment's current with no solve): the circuit's Newton solve stopped short of its tolerance of
  10⁻¹² A at rounding's floor (1.4×10⁻¹² A at 0.3 A); a hundred-node network stalled at 1.7×10⁻¹⁰ A. The tolerance is
  now also 10⁻¹⁰ of the largest branch's current, and a stalled solve is taken within 10⁻⁸ of it (far inside J3's own
  10⁻⁹ A and 10⁻⁶ of the currents).
- **J2** (a segment's ions against its current): its rounding allowance of two quanta; the spanning tree's segments
  balance every interface's whole quanta, so it is now two and the electrons of the circuit's interfaces together.
- **J3, the shares**: potassium 1402.9, iodide 1453.7 and the indicator's dianion 1.69 of a segment's charge leave one
  unit, half a divalent ion's, that a monovalent ion must close: 1.1 past its share. J3 allows a monovalent ion two
  wholes where a divalent ion takes part. The remainders are now placed a unit at a time, first to ions still within
  their share.

## Open

- **A bubble plume at the rod** (TDD 151's Open): an electrode's gas still bubbles through the whole liquid. What it
  needs: a vessel's bubbles are one extinction a centimetre at each height (`bubbles_at(body, y)`, a body's vec4 6, read
  at three places of `optics_pixel.glsl`: a layer's haze, a chord's extinction, a scattering's); a plume is a vertical
  column at the rod's x, so a body needs its plume's extinction, x and width (a vec4 more a body, every body's layout
  changed), and each place its chord through the column in closed form (2√(w² − (x − x₀)²) through a cylinder at the
  vessel's axis) beside the liquid's. The tracers and the truth share the source, so one change; the GPU's compile cost
  (Stage 136) and O2/O4 against the truth to measure. A renderer stage of its own.
- The iodide experiment stays at 0.1 A (a classroom's pencil-lead current): 0.3 A holds every invariant now, at some
  three times the step's cost.
