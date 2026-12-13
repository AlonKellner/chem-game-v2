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
| 452.1 | Each species' gap law linear in the step's end amounts; the column's tridiagonal solve | |
| 452.2 | The ions together: each gap's no-current field and the cells' amounts by Newton's on the block-tridiagonal system | |
| 452.3 | The moves: each gap's flux at the solution, whole quanta carried, neutral, applied in the flow's order | |
| 452.4 | Gates: the rest unchanged, the way to it at long steps (Mason and Weaver, the explicit's cap-bound case), conservation | |
| 452.5 | Records | |
| 452.6 | The user's review | |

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

## 4. Gates

- **The rest:** every Stage 444 gate as it was (SD1, 1 g, 4,000 g, 100,000 g, M9 off, ethanol).
- **Long steps:** Stage 444's Svedberg gate at steps 20 times longer, within 10 % of Mason and Weaver's at each age;
  ethanol rising in a full column from two strengths (the case the explicit's cap held back).
- **Conservation and the second law:** T2, Z1 and the ledger on every step of every gate (`check_all`).
- **The same end at short and long steps** (M4's kind).

## 5. Records

## 6. Open
