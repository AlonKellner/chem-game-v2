# TDD 882: a membrane's own solutes: Kedem and Katchalsky in full, Visking (Stage 882)

T-Y1-3, part 3. Stacked on Stage 785 (the membrane inside one split vessel). The inbox's question 518 (2026-12-23),
provisionally on the user's behalf: Q1 C (one mechanism, a vessel whose mouth is a membrane set into another vessel's
liquid: the funnel first, the bag on the same link later), Q2 A (Kedem and Katchalsky in full: a reflection below one and
a solute permeability for each solute), Q3 B (another open source for regenerated cellulose until the user saves
Ginzburg and Katchalsky's PDF).

## 1. The law (Kedem and Katchalsky)

Across a membrane of area A, per unit area:

- the volume flow J_v = L_p (Δp − Σ_i σ_i Δπ_i);
- each solute's flow J_s,i = ω_i Δπ_i + (1 − σ_i) c̄_i J_v, ω_i RT the solute's permeability P_s,i (m/s).

785 kept one σ for every crossing solute and let solutes cross by their own D over the membrane's slab. This stage gives a
membrane a list of solutes with their own σ and P_s (a listed solute crosses by them, and is dragged by the water at 1 − σ);
an unlisted one is as 785 has it. The water's drive stays 785's, in activities: dp + (RT/V_w) σ_eff Δln a_w, σ_eff the
solutes' σ weighted by their Δc across the membrane (each held one's 1).

## 2. A membrane between two columns: the next stage

A vessel whose mouth is covered by a membrane (a thistle funnel inverted, its bell's mouth tied over) standing with its
mouth under another vessel's liquid needs the kernel to join two vessels' columns: an edge of a new kind between the
inner's foot layer and the outer's layers (a side edge joins only one vessel's two sides), crossing by §1 with the
drive's dp the outer's head at the mouth less the inner's at its foot. It is its own stage, on this one's law: the
thistle funnel and its glassware, the bag after it (q518 C). This stage gives the law it runs on, and Visking.

## 3. The data

`data/walls.json` `membranes`: `visking` (regenerated cellulose dialysis tubing) from Ginzburg and Katchalsky 1963 as
Katchalsky's review gives them (Table 1, p. 237; read 2026-12-23 from https://d-nb.info/1377291448/34): L_p 3.2 × 10⁻¹¹
cm³ dyne⁻¹ s⁻¹; urea ω 20.8 × 10⁻¹⁵ mol dyne⁻¹ s⁻¹, σ 0.013; glucose 7.2, 0.123; sucrose 3.9, 0.163. Its temperature,
thickness and water content are not in the table.

## 4. What it does

- **BW30** (Stage 785) lists no solutes: every bit as before (its σ 1, its one slab).
- **Visking between a split vessel's sides**: sucrose behind it draws water at 0.163 of its osmotic pressure and leaks at
  9.7 × 10⁻⁷ m/s, so the water it draws rises and then falls back as the sucrose comes to either side alike.
- No record moves: no experiment uses a membrane yet (785's are tests and a bench's).

## 5. Phases

| Phase | What | Test |
|---|---|---|
| 882.1 | `Divider::solutes`: per-solute σ and P_s, checked; the save's `membrane_solutes` | `test_membrane_solutes.cpp`: each once, a share, not below nought, on a membrane alone |
| 882.2 | `sideways`: a listed solute at J_s = P_s Δc; the water's σ by Δc; every crossing solute dragged at 1 − σ | J_s at no water's flow; σ's share of the drive; a solution runs across whole; the rise comes and goes, every invariant |
| 882.3 | Visking (`data/walls.json`), its sources, DATA_SOURCES "Membranes (Stage 882)" | "measured: Visking: its water's flow and sucrose's are Ginzburg and Katchalsky's terms"; a bench's Visking saved and read back |
| 882.4 | GAME_SPEC §6 "A membrane's own solutes", §20 `membrane_rigid`, the docs | `make gate` |
