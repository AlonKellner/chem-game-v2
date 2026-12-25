# TDD 773: a crop filtered, washed and dried on a suction flask

The demo's crystals were poured off their liquor and handed in wet. A chemist filters a crop on a filter crucible over a
suction flask, washes it with a little ice-cold water and lets the pump's air dry it. Stage 773 gives the lab that
procedure, and the physics it stands on: what a filter's cake keeps of its liquid, what a wash takes out of it, and how
the pump's air dries it. It stands on Stage 1167 (a wet solid: a settled bed keeps `bed_keeps_m3`, Brownell and Katz),
whose rule is the one for any bed; 773 adds the filter's own.

## What it does

| Behaviour | Where |
|---|---|
| A paper's or a frit's cake keeps what its drain leaves: under a pump, Wakeman's capillary-pressure curve (breakthrough 4.6 (1 - e) sigma / (e d), (P_b / dP)^5 down to the irreducible 0.155 (1 + 0.031 N_cap^-0.49)); on a paper alone, its pores full (its own weight is far under its breakthrough); less the paper's or frit's own share | `Lab::Impl::solids_keep_m3`, `cake_keeps_m3` (`lab_pouring.cpp`); `glassware.json` `cake_dewatering` |
| Any other vessel's bed keeps Stage 1167's `bed_keeps_m3`; a grown block keeps nothing | `solids_keep_m3` |
| The view says what a vessel's solids keep (`ItemView::pores_ml`); a tutorial's `drained` is the liquid down to that, the paper's own and a drop; a residue is scraped from a funnel where it is drained (one rule, the screen's, play's and `lab::actions`'s) | `lab_views.cpp`, `conditions.cpp`, `play.cpp`, `actions.cpp` |
| A tip from a filter carries the cake's share of its liquid (`wet_with`, Stage 1167's, now with the filter's rule) | `lab_commands.cpp` |
| A wash: each portion mixes through the pores' liquid and is drawn off to what the cake keeps, so n washes of ratio r leave (1 / (1 + r))^n of a salt | `test_filter_cake.cpp` |
| A drained cake on its suction flask is dried by the room's air the pump draws, 6.67 L a minute (a water jet pump's 400 L an hour), its frit passing several times that | `glassware.json` `filter_crucible` `frit_air`, `pump` |
| The demo: its crystals filtered on the suction flask's crucible, washed three times with 3 mL of water chilled in an ice bath, dried by the pump's air, then handed in (the goal still 99.9 %) | `data/tutorials/demo.json`, `data/benches/lab.json` (`suction`, `crucible`, `bath`, `wash`, last in the cabinet) |
| separate and copper_cycle wash their residue on the paper and dry it in a 110 C oven to constant mass before it is weighed; yield weighs copper oxide made in hot base | their tutorials |

## Its sources (`docs/DATA_SOURCES.md`)

Wakeman's curve as three readable sources give it (a Virginia Tech dissertation's chapter 5; Urwin et al. 2023; le Roux 2003),
held to the chapter's five coal cakes; ROBU's dry-air chart for a porosity-4 frit; BRAND's water jet pump; Whatman grade 1
paper; cellulose's density (Sun 2005, second-hand); copper sulfate in strong ethanol (Comey and Hahn, via Kiper). Every entry
cites its works (`data/references.json`).

## Checks

| Check | Where |
|---|---|
| A cake's breakthrough is the chapter's five coal cakes'; over it the saturation falls toward 0.155 and no lower | `measured:` gates (`test_measured.cpp`) |
| A porosity-4 frit passes its chart's dry air; the pump draws 400 L an hour | `measured:` gate |
| A washed cake keeps (1 / (1 + r))^n of its salt within 2 % for two washes; the third's 2.5 % is on the known-wrong list (the frit drains while a portion is poured) | `test_filter_cake.cpp`, GAME_SPEC §18 |
| 773's five cases, held to the view's `pores_ml`; Stage 1167's `test_wet_solid.cpp` as it is | `test_filter_cake.cpp` |
| The strict plays: demo, gravimetric, separate, copper_cycle, yield, quota, alum, ksp, sulfate, hydrate, carbonate | `chem_tool verify --modes strict` |

## Main's merge

- Stage 738's `lab::actions` had its own copy of the old rule that a funnel's residue is scraped only when nearly dry; it
  now has the wet rule, so yield's and quota's "tip the solid" shows again.
- Stage 1027's `recorded_of`, put by git's line merge on the wrong check in separate and copper_cycle, is back on "its mass
  recorded".
- heating_curve's record is left to main: it moved here by 272 readings, at most 13.6 of a resolution, the same count and
  size main's own trains show for its known flip between two ways of settling. That it is the flip is Watch's reading of
  the same figures, not a proof.

## Records and pace

Made again on Stage 1167 merged (`make records`, `make sessions`). Every one below moved beyond its resolution and is listed
for the user (`make approvals`); they are 773's procedures and its wet cake:

| Experiment | Readings moved | The most, in resolutions | Its time on the screen |
|---|---|---|---|
| demo (and its session) | as its 42 steps became 51 | | 180 s to 242 s (about 19 min with reading) |
| separate | 614 | 11.8 | 62 s to 112 s (the wash on the paper, the oven) |
| yield | 812 | 21.4 | 112 s to 179 s (copper oxide, the oven) |
| quota | 286 | 200 | |
| copper_cycle | 1362 | 118 | 100 s to 147 s (the oven) |
| ammine | 6106 | 6.1 | |
| alum | | | 1783 s to 1448 s |

heating_curve's record is main's (above). Alum's pace is a debt: tipping a gram of crystals from the frit into the
porcelain crucible carries the cake's share of its liquor, 15 mg of water with sulfuric acid and alum's ions. The burner
dries that film, and the step guide follows its dissolved species through it: part 3 (the burner) costs 14.0 times its
record's longest command and 1.7 times its whole. With the tip made dry, alum is main's 233 steps and 4.1 G again. A
general trial (species under the guide's floor not holding the step) moved nothing. The debt is owed to an optimisation
stage: a film that is only a trace of its vessel held by the vessel's measure, its dissolved species too.

### Alum's warning 3 (the inbox's question, 2026-12-25)

Under 773, alum's record gains a third warning. All three are on the porcelain crucible, at "Until its water is gone"
(tutorial step 25), in the order below. The texts were read from a strict play of 773 at 88d169d687 on GitHub's runners (before efd2224960's wall rule; the records are made again on main's merge, and this table checked against them),
with a print of each notice (run 51759202073; the print was in a throwaway probe, never committed).

| | at (lab s) | says |
|---|---|---|
| 1 | 12571.0 | the alum crystals are losing their water as steam: they are too hot or too dry |
| 2 | 12585.2 | dish's glass is strained: 51 % of what cracks it (the heat through its glass) |
| 3 | 12596.5 | the last water is leaving the alum: burnt alum is left |

The new one, 3, is the reaction `alum_trihydrate_dehydration`'s own notice (data/reactions.json, level warning).

**A player is meant to get it.** The step's check is "burnt alum left": no potassium alum and no 3-hydrate in the
crucible. Step 24's why says that past some 250 C the last three waters go and white burnt alum is left. The warning
says just what the lesson asks the player to do.

Main's record has warnings 1 and 2 only, about 3,350 lab s later (15921.8 and 15967.3). Under 773 the crystals come
off the frit nearly dry, holding only their measured share of liquor, not the funnel's wet heap. So the crucible
dries and heats sooner, and the last water's leaving is fast enough to be said. Why main's play never says it is not
traced here: its step passes on the same check.

## The pace, split (the inbox's q1310)

Watch read the gate's pace check: besides alum, yield, separate, copper_cycle and the demo were dearer than their records.
Measured on 773's build against main's (`chem_tool pace`), each added command set against main's own steps a lab second
at the 10x cap (about 6.0 to 6.3) and main's cost a step:

- **The mend** (`sim.cpp` `guide_after`, a general kernel rule): a solution under `trace` (1 %) of its cell's matter is
  held by the cell's measure, what is dissolved in it and the grains it grows too, as a liquid already is (Stage 256).
  A drained bed's 0.017 mL of liquor drying on a hot gauze held yield's step at its least (0.0042 s) by the micrograms of
  hydroxide, carbonate and sodium's salts it carried: its pour went from 1105 steps a sample to 387, its dearest command
  from 30.6 G to 8.4 G. As a kernel rule it moves digests in many experiments; they are made again.
- **(a), the longer lessons** at main's speed: yield about 15 G, separate 12, copper_cycle 22, the demo 21 (the washes,
  the oven, drying on the pump, cooling). Accepted as 773's own cost (q1310).
- **(b), truly slower**, a debt (q1310): yield about 50 G, separate 26, copper_cycle 178, the demo 50; and alum's part 3
  (14 times its dearest command). All of it is the micrograms of brine a wet cake now carries into a dish: their
  equilibria settled every step in 57 to 75 rounds (copper_cycle's dish, 48 ug of water with 1e-7 mol each of
  bisulfate, magnesium, nitrate, chloride and four salts: 109 M instructions a step against main's 10 M), and in alum a
  film over the trace's 1 %. Owed by the next stage, the trace film's settle, which brings it back.

At 1x the four keep the real time with room (`chem_tool pace -v`, their slowest stretch; this Mac does some 15 G
instructions a second):

| Experiment | Slowest stretch | Lab s a CPU s | A core at 1x |
|---|---|---|---|
| yield | step 22, Out, to cool | 131 | 0.8 % |
| separate | step 15, Its mass | 94 | 1.1 % |
| copper_cycle | step 21, Out, to cool | 7.7 | 13 % |
| demo | step 51, Hand in the crystals | 151 | 0.7 % |

copper_cycle's dearest step, 109 M instructions, is some 7 ms on the steps' own thread (Stage 164), under a 60 Hz frame's
16.7 ms even were it the frame's own.

## The third wash (the user, 2026-12-25)

The third wash's 2.5 % stays on the known-wrong list for now (the frit drains while a portion is still being poured). A
wash portion poured before the pump draws is modelled later, as a stage of its own.

