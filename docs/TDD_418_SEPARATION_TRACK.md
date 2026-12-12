# TDD 418: the separation track written down (Stage 418)

T-SEP-0 of a new track, T-SEP: separation in a field (`docs/roadmap/SEPARATION.md`). The user asked for it on
2026-12-12 and approved the plan the same day. This stage writes the track into the roadmap set. It is docs only:
no code, data, digest, record or session moves.

## 1. The ask and the decisions

The user asked for:
- gravity's and acceleration's effect on separation and on equilibrium with entropy;
- a liquid layer that separates in time into layers, with a gradient between them, and that splits again;
- a centrifuge that speeds a separation or makes one possible;
- density-settling experiments for the first to third years, at 1 g and spun.

On the first draft they corrected the target: a true solution's continuous concentration gradient in a field is what
they mean, and it "should be simulated correctly". Their words and their six decisions are in `SEPARATION.md` §1.

## 2. How the plan was made

- **Three surveys of the code (read-only).** One of the kernel's column, gravity, diffusion and entropy; one of the
  lab's kinds and its drawing of a column; one of the roadmap and curriculum. What they found is `SEPARATION.md` §2.
- **A design check of the first draft against the code.** It changed the draft in five places:
  - A uniform solution is one layer and never splits on its own, so a drift needs a profile or a resolve rule.
  - The field is a parameter of a column's own laws only. Conduits and tubes keep the standard.
  - A swing bucket's field is exactly linear in depth: a0 = g cos θ + ω²R sin θ, w2 = ω² sin² θ.
  - Potential energy is one booking a column a step, on gravity's edge.
  - Gas layers are structural and costly (L–XL). The user kept them as the last stage, approved separately.
- **The user's correction** moved the solution's gradient to the centre. It added volumes that mix and the head in
  layers ahead of it, since the drift is set by each species' buoyant mass with its real partial molar volume.
- **The stage number.** 418 was confirmed free with the peer sessions (Dev, Knob, Haze, Chem, Flame, FPS). Their
  notes on 411, 413 (V2) and the knobs are in `SEPARATION.md` §5.

## 3. Phases

| Phase | What | Status |
|---|---|---|
| 418.1 | `docs/roadmap/SEPARATION.md`: the ask, what the game holds, the law, the stages, what every stage keeps, related ideas | Done |
| 418.2 | `REQUIREMENTS.md`: source U7, R-SEP-1 to R-SEP-8 | Done |
| 418.3 | `ROADMAP.md`: T-SEP-0 to T-SEP-14; T-AP-3's excess volume now T-SEP-5. `README.md`: its rows | Done |
| 418.4 | `docs/CURRICULUM.md`: tool T11, capability C17, step K | Done |
| 418.5 | The commit gate | Done |
| 418.6 | The user's sign-off (2026-12-12: "Signed off, land it and start T-SEP-1") | Done |

## Open

- **Every number in `SEPARATION.md` §3 is an estimate from the law.** Each is checked at its stage against its source.
- **The sources named are candidates.** Among them: the alcoholometric tables, Ifft, Voet and Vinograd's CsCl
  gradients, Perrin's atmosphere, and bovine serum albumin's s, D and v̄. Each is read and verified, with its
  `DATA_SOURCES.md` row and gate, at the stage that uses it.
