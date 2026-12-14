# TDD 452: a column solved implicitly (Stage 452)

Stage 444's Open (`docs/TDD_444_SOLUTION_GRADIENT.md` §7), before T-SEP-3's long steps (`docs/roadmap/SEPARATION.md`;
R-SEP-2). The user's choice (2026-12-13): the implicit column solve next, the centrifuge after Stage 316.

A column's layers exchange what is dissolved, and their miscible liquids, gap by gap: each gap's flux explicit, at the
step's start, capped half the way to its rest, applied top down (Gauss and Seidel's order). Thin layers at steps far
past dz²/D (a centrifuge's, the game's 1e6×) make the cap, not D, set how fast a column comes to rest: a column of n
layers relaxes its slowest mode by some 1/n² a step, whatever the step. This stage solves each column's exchange in
one implicit (backward Euler) step: every mode decays by 1/(1 + λ dt), the slowest at diffusion's own pace, and a
step past every λ lands on the rest at once.

**Δ:** every column with two layers that hold a solution moves (the same rest, the way to it a little different):
the records are judged by their readings (§5).

| Phase | What | Status |
|---|---|---|
| 452.1 | Each species' gap law linear in the step's end amounts; the column's tridiagonal solve | Done (`linear_step`, `thomas`) |
| 452.2 | The ions together: each gap's no-current field and the cells' amounts by Newton's on the block-tridiagonal system | Done (`ions_step`, `dense_solve`) |
| 452.3 | The moves: each gap's flux at the solution, whole quanta carried, neutral, applied in the flow's order | Done (`neutral_moves`, Stage 444's tail) |
| 452.4 | Gates: the rest unchanged, the way to it at long steps (Mason and Weaver, the explicit's cap-bound case), conservation | Done; and the drift's P dv̄ (§4), found by T2 |
| 452.5 | Records | Done: three made again within resolution (§6) |
| 452.6 | The user's review | Signed off 2026-12-14 |

## 1. The law, linear in the step's end

Stage 444's flux down gap i (between layers i and i + 1) for species s, Scharfetter and Gummel's:

  J = G [B(−x) cᵤ − B(x) cₗ],   G = D A / dz,   x = Φ − z Δ

Φ (buoyant weight and ln γ's fall) is read at the step's start and held through it; so is each layer's volume, its
temperature, each gap's dz and area. In the amounts N at the step's end (c = N / V):

  J = a N_i − b N_{i+1},   a = G B(−x) / V_i,   b = G B(x) / V_{i+1}

and the step is N − N⁰ = dt (J_{i−1} − J_i) in each cell: a tridiagonal system whose diagonal is 1 + dt (b_{i−1} + a_i)
and whose off-diagonals are −dt a_{i−1} and −dt b_i. Its columns sum to 1 (what moves is conserved, to rounding) and it
is an M-matrix (B > 0): no amount goes under nought, nothing oscillates, at any step. Its fixed point is J = 0 in every
gap: the rest is Stage 444's, to the bit's meaning. No cap is needed.

- **Neutral species** (and liquids, below) each alone: the Thomas algorithm, n cells.
- **Liquids** (`liquids_cross`, Stage 99/444) between layers that mix: J = D A / dz C [B(−Φ) aᵤ − B(Φ) aₗ] / γ, with
  each layer's activity a = γₖ N / Nₖ (Nₖ its liquids' amount) and the γs at the step's start: linear in N as above.
  Across a boundary between liquids that do not mix, the explicit crossing stays (its saturation is far from linear,
  and it parts in a step).
- **What is not a column's** (a split vessel's sides, a tube's slugs): two cells, Stage 112's aged profile: explicit as
  before.

## 2. The ions together

Ions move with no current: in each gap Σ z J = 0, Δ its root. With Δ held at the start's, an implicit step would
carry each ion to its own rest at that field: a current. So the column's ions (each one carrying a thousandth or more
of its conductance, `TRACE_SHARE`) are solved together with each gap's Δ, unknowns y_i = (N_{1..m,i}, Δ_i):

- equations: each ion's step in each cell, and each gap's Σ z J = 0 (scaled by Σ z² G c̄);
- each block of equations reads y_{i−1}, y_i, y_{i+1}: block-tridiagonal, (m + 1)² blocks, solved by block Thomas
  with partial pivoting within each block;
- Newton's from the start's amounts and the start's no-current field (Stage 444's root), 12 rounds at most, done when
  no amount moves by more than a 1e-12 of the column's and no Δ by 1e-12;
- a gap that carries no ions (a boundary, a layer of no liquid) has Δ = 0;
- the traces after, each alone at the found field.

Not converged (it never was in the gates): the step falls back on the start's field held (one linear solve), its
current made neutral by Stage 351's carrier as before.

## 3. The moves

Each gap's flux at the solution, J dt in moles, carried in whole quanta (`carry_over`, as each gap's was), each
direction made neutral (Stage 351's carrier, Stage 88's trim): the same tail as Stage 444's `diffusion_moves`, made a
function of its own. Applied in the flow's order: what goes down, top to bottom; then what goes up, bottom to top. A
cell that passes on what it is given in the same step (a salt sinking through a column) is given it first. Each move
is held to what its giver holds then.

## 4. The head's P dv̄ (found by T2)

At 100,000 g in steps of 20,000 s the world's entropy fell by some 3e-9 J/K a step (T2's tolerance 1e-9) while every gap
was still short of its rest (RT d ln a a 0.994 to 0.999 of its buoyant weight). Probed: the moves scaled to a tenth,
none; the head off (V5), the same; an ideal electrolyte alone, the same; ideal volumes (Stage 427's mixing off), none.
Moving dn down a gap changes the two layers' volumes by v̄ᵤ dn and v̄ₗ dn, and these differ (a partial molar volume
moves with the strength): what stands over the gap rises or falls by (v̄ₗ − v̄ᵤ) dn / A, and the column's weight (Stage
426) books it. The species' potential's head is v̄ P; down the gap it changes by v̄ dP (Stage 444's buoyancy, v̄ ρ a dz)
and by P dv̄, which Stage 444's drift left out:

  Φ = [(M − v̄ ρ) a dz − P (v̄ₗ − v̄ᵤ)] / RT − (ln γₗ − ln γᵤ),   P = (P̄ᵤ + P̄ₗ) / 2

P̄ each layer's mean head (the weight over its mean depth). The column's weight, worked to first order in dn for a
cylinder, gives exactly this P. SD1 holds the same rest. Stage 444's explicit gaps moved too little a step for T2 to
see it; its rests were off by it (some 1 % at 100,000 g), and its sedimentation potential (1.641 mV against the closed
form's 1.652) is now 1.652. The profile's and the split's exponents (`rest_exponents`) keep v̄ dP alone: a layer's own
P dv̄ is second order in it.

## 5. Gates

- **The rest:** every Stage 444 gate as it was (SD1, 1 g, 4,000 g, 100,000 g, M9 off, ethanol).
- **Long steps:** Stage 444's Svedberg gate at steps 20 times longer, within 10 % of Mason and Weaver's at each age;
  ethanol rising in a full column from two strengths (the case the explicit's cap held back).
- **Conservation and the second law:** T2, Z1 and the ledger on every step of every gate (`check_all`).
- **The same end at short and long steps** (M4's kind).

`native/tests/test_sedimentation.cpp`, Stage 452's cases, and every Stage 444 case as it was:

| Gate | Condition | Result |
|---|---|---|
| Long steps, Mason and Weaver | 0.5 M in eight layers, 100,000 g, steps of 2,500 s (dz²/D some 200 s) | mean height fell 125, 535, 1,210 µm; the closed form's 134, 543, 1,177 (within 10 %); 250 s steps: 133, 540, 1,213 |
| A few long steps to rest | 1 M, 100,000 g, 150 steps of 20,000 s | ≥ 16 layers, SD1 within 2 %, T2 on every step |
| Ethanol, a full column of two strengths | 20 % over water, 100,000 g, 200 steps of 20,000 s | SD1 within 2 % |
| Sedimentation potential | 1 M, 100,000 g | 1.652 mV, the closed form 1.652 |

Before the solve (the explicit gaps): the long-step salt and the ethanol column 5 to 7 % off their rest (SD1).

## 6. Records

`make verify-check` (on the runners) and `make sessions-check`: 75 experiments and both sessions the same, digest for
digest; three digests moved, every reading within its resolution, made again as they are (`make records`):

| Experiment | Readings moved | The most, of its resolution |
|---|---|---|
| electroplating | 32 | 1.85e-6 |
| iodide_electrolysis | 18 | 1.31e-5 |
| oil_and_water | 0 | 0 |

At 1 g a layer's exchange in a step is far under its relaxation, and the implicit step moves what the explicit gaps
did to within the readings' resolution.

## 7. Open

- A ten-thousandth of a cell's matter moved in a step reads its drift again at the step's end; under it, the start's
  drift holds (at 1 g every step). T2 is held on the gates' steps; a column whose start's drift is far from its end's
  with smaller moves than that is not probed.
