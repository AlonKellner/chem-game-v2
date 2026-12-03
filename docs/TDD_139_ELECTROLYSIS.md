# TDD 139: Electrolysis (Stage 139)

## The request

This is the second of the three electrochemistry stages the user approved on 2026-12-02. Stage 110 built the cells and
the circuit; Stage 140 is the battery. Stage 139 adds four things:

- a bench supply and an ammeter;
- several half-reactions competing on one electrode, so that Faraday efficiency emerges from them;
- gases made at an electrode, drawn as bubble plumes at the rod;
- two rods splitting and holding their vessel. This was left to this stage by Stage 110.

It has two experiments:

- **`electroplating`** (curriculum experiment 49): copper rods in acid copper sulfate at 0.2 A. The cathode is weighed,
  and F = Q·M/(2Δm).
- **`iodide_electrolysis`**, the visible one: 0.5 M KI with phenolphthalein, two graphite rods, the beaker split and
  held. The cathode's half turns pink with H₂ at its rod, and the anode's turns yellow-brown with I₃⁻.

The full plan is the session plan, "Stage 139". Its "Shared design" sections apply here.

## Phases

| Phase | Work | State |
|-------|------|-------|
| 139.1 | The supply element (CV with a CC limit, softened by tanh), its work from the mains; limiting currents both ways (a limit of nought blocks that way, `NO_LIMIT` none); a gas probed as a bubble at its layer's pressure; J4 checks the mains | done (5dd1522) |
| 139.2 | Half-reactions with gases and without a solid (`hydrogen`, `water_hydrogen`, `oxygen`, `water_oxygen`, `iodine`); the half-reaction refusals of a gas and of no solid lifted | done |
| 139.3 | Couples' kinetics by paths (the user's choice below), `alpha_a` per couple; graphite (species, material); the couples on copper and graphite, gated at their sources (graphite's n and k with its drawing, 139.6) | done |
| 139.4 | Two rods standing in one vessel split it at its middle and hold it (each rod its side by its order, as the screen stands them; one lifted out lets it go); a tube's end in a split vessel joins its side's layers (`Tube::side_a`, `side_b`, set by the lab from the end's x); the circuit's liquid paths each edge once (a side edge was walked twice: Stage 110's); the lab's circuit set first in a step and at the command, never mid-step | done |
| 139.5 | Lab: Kind `Supply` (volts and amps as controls), the meter's mA jack (Fluke 177: about 2 Ω burden), `Cond` "amps", weighing a rod | Stage 151 |
| 139.6 | Drawing: bubble plumes at a rod's x (closed-form chord, beside `bubbles_at`), the sides' colours | Stage 151 |
| 139.7 | The experiments `electroplating` and `iodide_electrolysis`: strict, as a person, free | Stage 151 |
| 139.8 | GAME_SPEC §6, §9, §18, §20; DATA_SOURCES rows; CHANGELOG; ARCHITECTURE; the commit gate, the pre-land, the user's sign-off of the core | done (2026-12-03) |

## The landing (2026-12-03)

The user chose to land the core alone ("Land the core now"), for the refactor session's core lane waits on it. The
lab's supply and ammeter, the plumes and the two experiments (139.5 to 139.7) are Stage 151's, built as the electrode
and the meter were (the refactor's T-LAB-5 takes the three kinds together later).

## The user's decisions

- **2026-12-03, the copper couple's rate in acid.** Choice: "An order in H⁺".
  - The two measurements: Parsons 1959 (Tanaka and Tamamushi) give 0.2 A/m² in neutral 1 M CuSO₄. Mattsson and
    Bockris 1959 give 3.7 mA/cm² (37 A/m²) in 0.075 M CuSO₄ + 1 N H₂SO₄.
  - The model: a couple's exchange current is the sum of its paths. Parsons' path is the neutral one. Mattsson and
    Bockris's path is first order in H⁺ (and 0.75 in Cu²⁺, Newman's), at the model's own H⁺ in their bath.
  - Each is gated at its own conditions. Stage 110's galvanic cell is unchanged.

## Design so far (139.1, 139.2)

- **The supply** is `Circuit::Element::Kind::Supply`. `a` is its positive terminal and `b` its negative. Fields:
  `volts`, `amps` (its current limit), and `ohms` (its output resistance).
  - Its law: i(a→b) = −amps·tanh((volts − ΔV)/(ohms·amps)). This rises with ΔV, so the solve's convexity holds.
  - What it gives, `Conducted::supplied`, comes from `Circuit::mains`. The mains is a node of the energy tree, reached
    by an edge from it to an electrode's cell.
  - J4 checks that the mains gave −supplied, and that the room took the loads (Tellegen).
- **Limits.**
  - `interface_current(i0, alpha_c, limit_c, limit_a, …)` gives i0(e^{αa fη} − e^{−αc fη}) / (1 + (i0/iLa)e^{αa fη} +
    (i0/iLc)e^{−αc fη}).
  - Each way's limit comes from what that way uses:
    - an ion, by free convection;
    - a gas, nought (no gas is dissolved, so a gas couple runs only the way that makes its gas);
    - a solid or the solvent, none.
- **A gas's activity** at the equilibrium potential is that of a bubble of the gas alone at the layer's pressure. The
  gas the conduct leg puts in the layer rises out by the column's process.

## Measured data found (the research of 2026-12-03; to be read into DATA_SOURCES at 139.3)

- **HER on copper** (high confidence). Nomura and Kita 1967, J. Res. Inst. Catalysis Hokkaido Univ. 15, 35: log i0 =
  −5.9 (A/cm²), a Tafel slope of 131 mV/decade. The same in acid and in 1 N Na₂SO₄.
- **HER on graphite** (medium-high). Despić et al. 1972, Croat. Chem. Acta 44, 79, HOPG at pH 1–2: i0 from 0.2×10⁻⁸
  (basal) to 2.5×10⁻⁸ A/cm² (edge), 120 mV/decade, first order in H⁺.
  - Water reduction appears at higher pH but has no i0 measured (a design value: to be stated).
- **OER on graphite** (low confidence): Wu et al. 2017, 447 mV at 10 mA/cm², 62 mV/decade.
  - The plan is to leave it out: the KI anode oxidises iodide well before oxygen.
- **I₃⁻/I⁻ on carbon** (low confidence): no readable source. The primaries are paywalled: Dané, Janssen and Hoogland
  1968; Newson and Riddiford 1961.
  - Our estimate: k0 about 10⁻² cm/s, from a glassy-carbon peak separation.
  - The experiment is transport-limited, so its result is not sensitive to this.
- **Copper coulometer.** Richards, Collins and Heimrod 1899, Proc. Am. Acad. Arts Sci. 35, 123 (read): the deposit is
  between −0.21 % and +0.02 % of theory, at under 0.01 A/cm².
- **Graphite.**
  - Optics: Djurišić and Li 1999, the ordinary ray (refractiveindex.info, Djurisic-o): n 2.65–3.01, k 1.22–1.74 over
    380–780 nm.
  - Thermodynamics: JANAF C-002, Cp 8.517 and S° 5.740 J/(mol K).
  - Density: 2.26 g/cm³ (crystal).
- **Supply:** Korad KA3003, set to 10 mV and 1 mA, accurate to ±(0.5 % + 20 mV) and ±(0.5 % + 5 mA).
- **Ammeter:** Fluke 175/177. Its 60.00 mA and 400.0 mA ranges read to ±(1.0 % + 3 counts) with a burden of 2 mV/mA.

## Open

- 139.5 to 139.7: Stage 151 (`docs/TDD_151_ELECTROLYSIS_EXPERIMENTS.md`).
- Graphite's n and k (Djurišić and Li 1999) with its drawing, Stage 151.
- Zinc's hydrogen (zinc corrodes in acid) is not listed: no source read.
- Copper's cuprous chemistry (Richards' small losses and gains) is not modelled.
