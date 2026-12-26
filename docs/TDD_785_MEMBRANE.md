# TDD 785: a membrane between a split vessel's sides

T-Y1-3's core link (Year1's q343; the design `docs/roadmap/UPPER_YEARS_ANALYTICAL_PHYSICAL.md` §2.2, the research
`docs/roadmap/research/R3_analytical_physical.md` §1). The inbox's answer to q348 (2026-12-22, on the user's behalf): all
five choices as recommended. Built on Stage 112's sides (GAME_SPEC §6, Side by side): a membrane is a divider that passes
water by its chemical potential, the levels either side free.

## The law

Kedem and Katchalsky's J_v = L_p (ΔP − σΔΠ), written as an affinity (the research's "thermodynamic form for this
engine"): at each height where both sides hold liquid,

  J_v = L_p (Δp + (RT / V̄_w) σ_eff Δln a_w)   (`chem::membrane_drive`, times L_p)

Δp the two sides' heads at that height (each over its own surface, in the vessel's field), a_w each side's layer's water
activity (the engine's own: Pitzer's φ for the salts), σ_eff the solutes' driving share, (held + σ crossing) / all, by
their moles. Water alone is moved, from the higher potential's layer to the lower's: it never runs up its potential, so
the entropy it makes, J_w Δμ_w / T, is never below nought (T2 holds by construction). The step's flow is held to half the
way to one potential: the drive falls by the heads' stiffness (ρa over each side's area) and the activities'
(RT/V̄_w² each side's osmotic moles −n_w ln a_w over its water's square) as water crosses; never past the receiving
side's room (its share of the vessel's whole, which L2 already bounds) nor more of a layer's water than ACROSS_AT_MOST.

What is dissolved crosses the membrane's slab as the porous divider's (thickness × formation at its own D, Stage 112's
path): the solution-diffusion model's salt permeability is B = D / slab. What is heavier than `holds_above_g` (a
dialysis membrane's cut-off) is held back whole.

A membrane switches off what the porous divider keeps: the levelling (its two surfaces at one level) and the exchange by
height. Its sides are held apart while it stands (as a divider's).

## The data

`data/walls.json` `membranes`, read by `lab::walls::membrane(id)`:

| Membrane | L_p | slab | holds above | σ | Source |
|---|---|---|---|---|---|
| `bw30` | 3.34 L m⁻² h⁻¹ bar⁻¹ | 0.2 µm × 128,000 | nothing | 1 | DuPont FilmTec BW30-400, Form 45-D01505-en Rev. 4 (calibrated: docs/DATA_SOURCES.md, Membranes) |

Visking (regenerated cellulose dialysis tubing) waits for Ginzburg and Katchalsky 1963, its L_p, σ and ω for urea,
glucose and sucrose: paywalled at its publisher, behind PMC's browser check and refused by Europe PMC from here. (Stage 882: they came by
Katchalsky's review, docs/DATA_SOURCES.md, "Membranes (Stage 882)".)

## The knob's code (the inbox's request 405)

Stage 697 (queued before it) gave M12 to `mixing.blend`, as this stage gave it to `mixing.osmosis`: 697 is merged in
and the membrane's knob is M13 (`Knob::MixingOsmosis` 50, `Ideal::Osmosis` 14). ctest `knob_codes`
(`tools/knob_codes.py`, its self-test `knob_codes_self_test`): no knob's code or id given twice in `data/knobs.json`,
its ids knobs.hpp's `KNOB_IDS` in order, each code the one its enum's comment names.

## Moved to the next stage

Sucrose's Pitzer self-interaction (q348's choice 4) moves to the funnel and bag stage, the first to read sucrose's rate:
the kernel's Pitzer has no neutral terms (it returns ideal for neutral particles alone), and adding λ_nn and μ_nnn
through the data reader and datagen is a stage of its own. Its data is found: sucrose's water activity at 298 K from
four independent sets (doi 10.1016/j.fluid.2016.12.024 to fit, 0.43 to 5.4 mol/kg; 10.1016/j.jct.2017.08.023,
10.1021/acs.jced.9b00694 and 10.1021/acs.jced.7b00682 to check), by Chemeo's compilation, the originals to be read.

L2 needs no widening (q348's choice 5): it bounds each side by its own share of the vessel, which free levels keep.

## Phases

| Phase | What | Test |
|---|---|---|
| 1 | `CellMeta::Divider` gains `water_permeability`, `holds_above_g`, `reflection`; `Ideal::Osmosis`; set_divider refuses a membrane with no slab, a negative term, a reflection past one | `test_membrane.cpp` |
| 2 | `Simulation::sideways`: a membrane's water by its potential at each height; no levelling, no exchange by height | `a membrane: water runs to the sucrose until its head is its osmotic pressure`: at rest ρgΔh is RT/V̄_w Δln a_w within 2 %, the sucrose held |
| 3 | the step's flow held to half the way | `a membrane: however permeable, its water comes to rest without passing its potential` (L_p 1e-3: no step turns back) |
| 4 | a crossing salt spreads and gives the water back | `a membrane: a salt that crosses it comes to either side alike, and the levels with it` |
| 5 | the knob `mixing.osmosis` (M13): off, a porous divider | `a membrane: off (the knob M13) ...` |
| 6 | the lab: `data/walls.json` membranes, `divider {vessel, on, membrane}`, a bench's `"sides": {"membrane"}`, its save (since 785), the schema | `test_membrane_lab.cpp` |
| 7 | BW30 held to its sheet: the table's feed Π 1.58 bar, 45.05 L m⁻² h⁻¹ and 99.5 % | `BW30: its water's flux and its salt's rejection at its data sheet's conditions` |
| 8 | docs: GAME_SPEC §6 "A membrane", the knob's row, §20 `membrane_rigid`, DATA_SOURCES "Membranes (Stage 785)" | `make gate` |

## Records

No bench holds a membrane before this stage, and a vessel without one runs as before (no new arithmetic on its path):
every digest stands.
