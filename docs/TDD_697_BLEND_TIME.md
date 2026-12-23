# TDD 697: a stirred vessel blends in its own time (Stage 697)

GAME_SPEC §6 (Blending), §4.7 (`blended`), §13.19 (M12), §18 (BL1), §20. The blend time's second part (T-SEP-15): the
inbox's question 176, answered on the user's behalf (2026-12-22): "Go ahead with A-whole, B-stir bar and C-declared":

- (A) Readings keep the vessel's whole this stage; a probe or an indicator reading its own layer is a later stage
  (T-SEP-16, a roadmap row).
- (B) The seven titration tutorials get a stir bar on their flask, as a chemist would.
- (C) Grenville's law is declared for baffled impeller tanks; a stir-bar source looked for during the stage; the law
  gated at its source's conditions. Every number in `data/sources.json`.
- Conditions: every end point or reading that moves listed under the records rule; a slower pace asked before it lands;
  BL1 with its self-test on a corrupted trace; the knob M12 off gives today's digests exactly.

## 1. The law

Stirring mixed a layered column at once, as far as the turning's work paid (Stage 49, Linden's 0.2): two layers of one
density were one in a step, whatever the vessel. A stirred vessel takes time to blend, set by its size and the power put
in. For a turbulent, baffled tank at H/T = 1, Grenville and Nienow (2003) correlate the time to 95 % homogeneity:

    n θ95 Po^(1/3) (D/T)² = 5.20 (± 10 %)

With P = Po ρ n³ D⁵, the speed and the power number drop out: θ95 = 5.20 T² (ρ / (P D))^(1/3). The book is not open;
Fořt and Jirout 2011 (Chem. Process Eng. 32(4) 311–319, eq. 1) quote it, read from their PDF. Their own pilot plant
blends faster than the law: a six-blade 45° turbine (Po 1.65, D/T 1/3, 133 rpm, T 300 mm) at n θ95 28.6 ± 2.2, where
the law gives 39.6. Their Table 3 holds the logarithmic decay: θ98 / θ95 = 1.30 ± 0.10 and 1.30 ± 0.08 for two
impellers, against 1.305 from ln(0.02) / ln(0.05). So a step of dt blends f = 1 − 0.05^(dt / θ95) of the way to one.

- T: the liquid's width at half its depth (a conical flask's mean); ρ: its mean density; P: the turning's power
  (`CellMeta::stirring`, the game's own since Stage 49); D: the stirrer (`CellMeta::stirrer`).
- **The stir bar** (B): no measured blend time for a stir bar in a beaker was found. The law is taken for it as for an
  impeller of the bar's length, declared (§20): a common 25 mm PTFE bar (BRAND 137120, IKAFLON 25), no longer than 0.6
  of the floor's inside width. Shaken by hand, the vessel's whole width.

## 2. In the column

Each run of liquid layers with no step between them (no boundary of liquids that do not mix) takes its largest layer as
a hub. Each other layer exchanges q = f V V_hub / (V + V_hub) with it, both ways. All parcels are reckoned before any
moves; each is neutral (a share of every species and of its energy) and carried layer by layer, so the layers it passes
are as they were. What returns is the hub's mix at its temperature, read fresh.

The exchange at f = 1 costs Σ q (ρ_hub − ρ) g (z − z_hub). The turning's Γ share pays for it, as before: where the work
pays for less, f is less. The first designs and why they went:

| Design | What it did | Why not |
|---|---|---|
| Cap each interface's exchange in Stage 49's `mix()` | blended layer by layer | many layers blended like diffusion (the Stage 49 test took 8 steps, not one) |
| Net crossings at each interface | moved ions unpaired | broke the energy's books: T2 fired (−4.6e-4 J/K), a heat pump split the layers 295.7 K against 290.2 K |
| Exchange f V with the hub | — | twice the potential energy Linden allows |
| Relaxation's mean work | — | 1.16 of the work paid |
| **The star exchange, its own cost** | 0.90 of the work paid | (this stage) |

The Stage 49 tests measure the at-once law; they hold the vessel at M12 off (`Ideal::Blended`).

## 3. What lands in a vessel (left out)

The plan put a burette's or a pipette's delivery into a layer of its own whenever the flask's top was the mixed bulk,
as a hand pour's first landing is (Stage 47). Built and tried: a burette's water run onto 200 mL of 1.4 mol/kg copper
sulfate, by drops or by a stream, ends as one layer either way, M12 on and off 3e-7 mL apart. A drop falling a few
centimetres brings more than it costs to mix itself in (Stage 51's law: its kinetic energy at Linden's 0.2 against
g Δρ v d), and a stream's entrainment (0.32 Q0 x / d0, a burette's thin bore) lifts the bulk into what it lands in. The
rule changed nothing but the outlet's saved flag. It is left out: an arrival mixes by its own landing first (§6), and
part 3 draws what is fresh.

On the way, a reading looked like a cause: a verify record written into a directory that already held one kept the
first (`chem_tool verify --record DIR` keeps a record that is there), so two runs compared alike. Each run here was then
recorded into a fresh directory.

## 4. Gates and tests

| Test | Holds |
|---|---|
| `measured: a stirred vessel's blend time is Grenville and Nienow's (Stage 697)` | the constant from `blend_seconds` at the source's tank, 5.200000000000003; the law slower than Fořt and Jirout's turbine (39.6 against 28.6); a 250 mL beaker at 10 mW in 2 to 6 s (3.59 s) |
| `measured: the time to blend to 98 % over that to 95 % is Fort and Jirout's (Stage 697)` | 1.3061, within their 1.30 ± 0.10 |
| `blending: stirred, two layers of one density go 95 % of the way ...` | in θ95, 0.962 of the way; unstirred, still (3e-7) |
| `blending: the knob M12 off ...` | Stage 49's at-once mixing |
| `blending: a stirred column's potential energy rises by no more than Linden's 0.2 ...` | 17.9 µJ gained of 20 µJ paid |
| `blending: BL1 holds ... fires on a trace ...` | the invariant and its self-test: a share past the time's, a time not the law's, a row with no power |
| `blend lab: a layered beaker stirred by its bar is one in Grenville's time ...` | the layers bench's beaker: one in 9.3 s stirred (M12 off: 1.2 s) |

M12 off gives today's digests: a build of this stage with the two paths M12 gates turned off (the column's blend and,
then, the landing rule) and main's tutorials, every experiment's record and both sessions held to main's on the runners
(`run/stage-697-m12off/...`, below).

## 5. Records

`make records` on 71bfb6308: eleven golden records made again, every reading within its instrument's resolution, no
report's answer moved. The seven titrations' records have a command more (the stir), so `make approvals` lists each as
"not to be compared" (lists 38 to 44); compared here step by step by name:

| Experiment | Its end point | Largest pH move (resolution 0.01) |
|---|---|---|
| titration | base run in 2.599 mL, the acid 0.05198 M: as before | 0.0027 (the end point's 7.134 to 7.132) |
| vinegar | as before | 0.0003 |
| titration_curve | as before | 0.0003 |
| carbonate_curve | as before | 0.00003 |
| conductivity | as before | 0.0001 |
| hardness | as before | 0.0006 |
| ksp | both filtrates as before | 0.0008 |

Within resolution, also made again: antacid, entropy, nernst, standardise (stirred vessels of one layer, their
temperatures a few mK). Pace: `data/pace.json` gains its work counts alone, no floor moved; `data/times.json`: each
titration a person's 4 s on the screen and 28 s of reading longer (the stir's step).

## 6. Phases

| Phase | What | State |
|---|---|---|
| 697.1 | The kernel: the law, the column's blend, M12, BL1, the data and its gates | done |
| 697.2 | The lab: the stir bar; the titrations stirred; the landing rule tried and left out | done |
| 697.3 | Records (eleven, within resolution) | done |
| 697.4 | The gate, the walk, the sign-off | in progress |
