# TDD 882: a membrane between two vessels: the thistle-funnel osmometer (Stage 882)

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

## 2. A membrane between two columns

A vessel whose mouth is covered by a membrane (a thistle funnel inverted, its bell's mouth tied over) stands with its mouth
under another vessel's liquid. Its column's foot faces the outer column's layer at the mouth's height across the mouth's
area. Water and solutes cross there by §1, the drive's dp the outer's head at the mouth less the inner's at its foot (its
liquid's column over the mouth: the funnel's stem). One kernel routine for a pair of facing cells serves both 785's split
vessel (each height slice) and this link (one face).

## 3. The data

`data/walls.json` `membranes`: `visking` (regenerated cellulose dialysis tubing) from Ginzburg and Katchalsky 1963 as
Katchalsky's review gives them (Table 1, p. 237; read 2026-12-23 from https://d-nb.info/1377291448/34): L_p 3.2 × 10⁻¹¹
cm³ dyne⁻¹ s⁻¹; urea ω 20.8 × 10⁻¹⁵ mol dyne⁻¹ s⁻¹, σ 0.013; glucose 7.2, 0.123; sucrose 3.9, 0.163. Its temperature,
thickness and water content are not in the table.

## 4. Phases

| Phase | What | Test |
|---|---|---|
| 882.1 | Divider: per-solute σ and P_s; the crossing of one facing pair (water, solutes, drag) one routine | `test_membrane.cpp`: J_s at J_v = 0 is P_s Δc; σ_eff; drag |
| 882.2 | the link: a column's foot membrane facing another column at a height | `test_membrane_link.cpp`: the stem rises to σ-weighted head, then falls as sucrose leaks; entropy never falls; conserved |
| 882.3 | data: visking; sources; DATA_SOURCES; the gate at its source's own coefficients | "measured: Visking ..." |
| 882.4 | lab: the thistle funnel (glassware), a membrane tied over a mouth, stood in a beaker | `test_membrane_lab.cpp` |
| 882.5 | the experiment `osmometer`: the stem's rise against time | its record |
| 882.6 | docs, records, gate, ask | |
