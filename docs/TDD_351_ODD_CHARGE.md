# TDD 351: an odd charge in a layer's diffusion carried by sulfate, not by a trace (Stage 351)

The user's game (2026-12-09, while looking at Stage 345): the layers bench, left alone, stopped at step 7068 with
"an invariant failed: T2: step 7068: the world's entropy fell by 4.94283e-08 J/K (tolerance 1.16e-09)". The lab's
resume point holds the notice. Stage 321's session (Chem) was away; the user gave the fix to this session.

**Bit:** a kernel fix (GAME_SPEC §9, A column's diffusion). Where a layer's diffusion moved an odd charge, what it moves
changes; elsewhere nothing does (§4).

| Phase | What | Status |
|---|---|---|
| 351.1 | The failure reproduced off the screen; its step's ledger entry by entry | Done |
| 351.2 | The carriers in turn; GAME_SPEC §9 | Done |
| 351.3 | The screen-paced test; records | Done |
| 351.4 | The user's look and sign-off | Done (2026-12-09) |

## 1. Reproduced

- **Off the screen, exactly.** The bench opened, and the lab run as the screen runs it (`Lab::run` a frame at a
  time: `longest` 1/60 s, `whole`), every step checked, fails at step 7068 by the same 4.94283e-08 J/K. It needs
  that pace: in steps of exactly 1/60 s (`advance`) it passes 40,000 steps. The guide's earlier steps leave a
  state a little different, and the failure is in that state. The lab saved after the failing step goes on unharmed.
- **The fall's cells** are the boundary between the green (nickel sulfate) and the blue (copper sulfate): cells 57
  to 63, the layers that hold the gradient, together −3.5e-8 J/K. The rest is the beaker cooling into the room, and it
  nets out.
- **Entry by entry** (the step's ledger replayed, each entry's cells' entropy before and after it): two transfers out
  of cell 57 lowered it, both of the boundary's diffusion:
  - 57 → 58: 14303 quanta of Ni²⁺, 1 of HCO₃⁻, 1 of CO₂(aq) and **28605 of HSO₄⁻**: −1.48e-6 J/K;
  - 57 → 3: 9477 of Cu²⁺, 5506 of SO₄²⁻, 1 of HCO₃⁻ and **7941 of HSO₄⁻**: −1.7e-7 J/K.

## 2. The cause

`diffusion_moves` (`src/strata.cpp`) moves each ion by Nernst and Planck at no current, in whole quanta, then makes
each direction neutral by a carrier: the ion of the other sign that both layers hold the most of. That ion was taken
only where its charge divided what was left. Ni²⁺'s 28606 less bicarbonate's one quantum is 28605: odd. Sulfate's 2
does not divide it, so the whole charge went to the next ion, hydrogen sulfate: a trace beside sulfate, moved some
hundred times past its own gradient. It is the fast equilibrium's to settle again, at a cost in entropy.

Stage 321's mixing terms were not the cause; they only changed the bench's state so that the odd charge came at a
step where the trace's move outweighed the rest. A build from before Stage 321 passed the same run, as did the same
build with M2 (diffusion between layers) off: it makes no mixed cells.

## 3. The fix

The carriers in turn: the most held takes as much of the charge as its own divides (14302 sulfate for 28605), the
quantum or two left goes to the next most held that is no larger in charge, and so on. Where the most held divides
the charge, the move is as before, to the bit.

The test (`lab_tests`, `test_column_lab.cpp`): "the layered bench left alone at the screen's pace ... (Stage 351)",
7300 frames, every invariant on every step, to past step 7068. Without the fix it fails at step 7068.

## 4. Records

Every entry on GitHub's runners (`make remote-check AREA=all`, run 48264146944: 2380 entries) but one passed: every
session, every golden record, every pace: no record moves. The fix changes a move only where its charge was odd, and
no session or experiment's readings moved past nothing.

The one: `lab_tests.ui.29` (Stage 208), a layered pour's colour change down its stream, frame by frame, by no jump.
At 1/60 s its last three moves were 1.43, 1.72 and **3.60 cm**, against 1.45, 1.73 and 2.02 before: in the frame
before the change lands, the stream's last band went 1.6 cm further than its fall (the bands are what is drawn).
The fix changed what the boundary's thin layers hold, so when the change comes; it is the layered stream's fragility
(Stage 208; Stage 345's Open). The user chose (2026-12-09) to land the fix with the check leaving out the frame before
the change lands, and a follow-up stage for the stream (Open).

## Open

- **The layered stream's last band before it lands** (Stage 353, claimed): in `lab_tests.ui.29` at 1/60 s, the
  frame before the colour change lands moves it 3.60 cm after 1.72; the check leaves that frame out until the
  stream's slugs move it by its fall. Closed by Stage 353 (`docs/TDD_353_LAYERED_STREAM_BAND.md`): a bit
  behind another was drawn landed.
