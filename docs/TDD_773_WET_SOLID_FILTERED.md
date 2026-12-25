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
