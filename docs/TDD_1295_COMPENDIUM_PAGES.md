# TDD 1295: a substance's page and an element's page (the compendium's row d)

The user (2026-12-24, inbox q1179): "clicking on the word for one should bring you to the full list, and open the page of
that molecule. It should have full details about it, including everything so far, but more, descriptions, properties,
calculators, anything required to work with it"; on mock-up D, "LGTM, Love it!"; atoms apart, "those should lead to atom
pages with that information". The design: `docs/roadmap/COMPENDIUM.md` (row d, mock-ups D and F). GAME_SPEC §13.28,
§18 PG1.

| Phase | What | Test (`test_compendium_pages.cpp`) |
|---|---|---|
| 1 | `chemdata::SourceEntry` keeps its `refs` and whether it has them (`cites`). `calc::crystallization_of` (a solid's way into water among the model's reactions: the solid alone on one side, dissolved species and water on the other), `calc::solubility_of` (where that reaction is at equilibrium, searched up from 1e-10 mol/kg by tenfolds, then halved: a sparing salt's too, which `calc::solubility` searched only from 1e-4), `calc::log10_k_dissolving` (its constant from the terms' standard Gibbs energies). | `pages: the model's own solubility, a sparing salt's too ...` |
| 2 | `lab/compendium_page.hpp`: `Works` (`data/references.json`'s short forms), `Source`, `sourced`, `cited`, `Fact`, `check_PG1`, `substance_page`, `element_page`, `sources_of`, `figures`. | `pages: every fact a page shows has its source (PG1) ...`, `pages: PG1 fires on ...` |
| 3 | The page on the screen (`ui_compendium_page.cpp`): in the list's place in the notebook's reference tab; "‹ back" and Esc; the parts laid once per page and kept by a key; scrolled eased; a fact's marker opens its source's box, faded; the calculators' fields; written to the notebook. `references.json` read beside the catalogue, as `sources.json`. | the person-paced cases |
| 4 | Opened: a card's quiet last line "open the page ›" (`cards::Content::page`, `card_laid`; a nested element card's too), a list row's "›" (`compendium:open:<species>`), an element page's met substance (`page:goto:<species>`). | `... a name's card says "open the page" ...`, `... an element's page lists the substances met ...` |
| 5 | The tree: the page's parts the group `page` (a grid, scrolling at its edge), a card's "open the page" in the names'; the calculators' fields text fields with their values; a marker's value its sources in words. | `... the page is in the element tree ...` |

**The rule for a source.** The brief: every fact shown comes from `data/` with a source, a row with none left off. A fact
is a value of the data (its path, as `data/sources.json` names values) or one worked out from such values (a molar mass
from the standard atomic weights; the model's solubility from every term's enthalpy and entropy, or a salt's given log
K). It is shown only where every value it stands on has an entry that is a claim (measured, calibrated or estimated; a
design is the game's own choice and claims no source) and names its source: each work its `"refs"` cites, in
`data/references.json` (its marker shows the work's short form, "Wagman et al. (1982). The NBS tables of chemical
thermodynamic properties"), or, for an entry not yet migrated to the registry (no `"refs"`; it is on
`data/references_todo.json`), its own words, which do name a source ("NIST WebBook: CODATA, Chase; ..."). An entry with
`"refs": []` says it names no work: left off. **A choice to confirm**: counting an unmigrated entry's own words as its
source shows water's density and enthalpy, and most of the table's; the strict reading (a work in the registry, or left
off) would leave water with its molar mass alone (of the 276 species with thermodynamic rows, 87 cite a work today).
It is one predicate (`lab::page::sourced`): the strict reading is a line's change, and the page fills as Watch's
migration (`references.py`) goes on.

**What is shown, and from where.**

| Row | Value | Source |
|---|---|---|
| molar mass | from the formula (the table's, `molar_mass_ug`) | each element's `elements.json/elements/<symbol>/mass`: CIAAW (Prohaska et al. 2022) |
| density | a solid's or liquid's molar mass over its molar volume (the table keeps the volume from the data's density) | `species.json/species/<id>/density` |
| ΔfH°, S°, heat capacity | the table's thermodynamic row | `.../thermo/hf_kj`, `s0`, `cp` |
| heat conduction | a solid's thermal conductivity | `.../conductivity` |
| viscosity at 25 °C | a gas's own rows, read by `chem::species_gas_viscosity` | `.../viscosity/upa_s/#`, `kelvin/#` |
| dissolves at 25 °C | the model's solubility, mol per kg of water | every term's `thermo/hf_kj` and `s0`, or a salt's `dissolves/log_k` |
| solubility product (Ksp) | into ions: from the terms' standard Gibbs energies | the same |
| atomic number, standard atomic weight | `data/elements.json` | `elements.json/elements/<symbol>/z`, `mass`: IUPAC's table, CIAAW |

Names, formula, phase and labels are what the substance is (the names' table, its row, LB1's rules), not facts with a
source of their own.

**Left off for want of a source, or of data the lab reads.** Every fact whose value is the game's design (a dissolved
species' apparent volume where it is one, the stand-in heat capacities marked design), cites no work, or has no entry. Not
in the rows the lab reads at all, and so not on the page: melting and boiling points (`melts` is turned into the
liquid's row at build; boiling is the model's own vapour pressure, a search not made here), "phase at 25 °C" as a claim
(the page shows the species' own phase, which is what it is, not a measurement: steam is a gas), a liquid's viscosity and
an electrolyte's conductivity (`data/liquids.json`, `solutions.json`: a later row), colour, hazards and a description
(row f), the element's shells and configuration (row d2). Over every species and element the build knows, the PG1
case counts 1269 facts shown and 588 left off for want of a source (run 51710370437).

**Calculators.** grams and moles (either field typed, the other worked out by `calc::moles` or `calc::grams` with the
table's molar mass), making a solution (`calc::solution_grams`), warned "only about X mol per kg of water dissolves: this
will not all go in" where the molarity passes the model's solubility at 25 °C (a molality: for a dilute solution the two
are within a few per cent, and the warning says "about"), and dilution (`calc::dilution_ml`). Each writes its result to the
notebook (`n <formula>` mol, `m <formula>` g, `V1 stock` mL), as the notebook's calculator does. The page is open only while the
notebook is open on its reference tab, so the note lands out of sight (on the notes tab): once written it is told once
to the reader (`take_spoken`: "written to the notebook: n CaCO3, 0.5 mol"), by a press or by Enter on its button.

**Reactions you have seen.** A titled hook only (`page:reactions`): Stage 1165's reaction signs, which would say which
reactions the player has seen, are not on this branch's base (stage-1277 on stage-1254 on main).

**The mini periodic table** on an element's page is left to row d2: its slots open by a rule of their own (q1211), and
drawing period 1-4's grid here without it would show what the player has not looked at.

**Where the page is.** In the notebook's space, as the list (Screen approved the list's place for 1277): the notebook is
530 px wide, so the page replaces the list (mock-up D's two columns are a wider screen's), and back returns to the list,
its scroll as it was left (the list's scroll is not touched while a page is open).

**SM1.** The page scrolls 40 px a notch, eased over `FOCUS_FADE_S` (longer for a longer way, up to three times) from where
it is; a part out of the view fades over 14 px (no clip in the draw list), and `Ui::locate` finds only whole parts. A
source's box fades in and out as a card does (`cards::share`). Opening a page, or going back, replaces the list at once,
as a notebook tab does. Turns of the wheel inside one ease add to it: each moves the target by
a notch and eases on from where the page is, over a time grown with the way left (one notch's pace while up to three are
left, faster past that), so a fast turn never slows or stops the page (the SM1 case turns four notches three frames
apart and holds every frame's step to no less than the one before). A name's card near the screen's foot is moved up
whole, its "open the page ›" line with it (a substance's card and an element's, checked at 1050 px).

**Records.** None should move: no experiment's bench or tutorial changed; the list's rows gain a "›" and their formula
moves 24 px left, a card a line ("open the page ›") under its facts, neither on any golden. No `bench/`,
`data/times.json` or `data/pace.json` change.

## Runs

On GitHub's runners (`tools/remote.py check --os linux --lsf FILE`, one file a run; this machine's slots were full):

| File | Cases | Assertions | Run |
|------|-------|------------|-----|
| `test_compendium_pages.cpp` | 10 passed | 5145 passed | [51712443561](https://github.com/AlonKellner/chem-game-v2/actions/runs/51712443561) |
| `test_compendium.cpp` | 10 passed | 3405 passed | [51712537253](https://github.com/AlonKellner/chem-game-v2/actions/runs/51712537253) |
| `test_ui.cpp` | 55 passed | 17321 passed | [51714484316](https://github.com/AlonKellner/chem-game-v2/actions/runs/51714484316) |
| `test_calculator.cpp` | 5 passed | 53 passed | [51714417011](https://github.com/AlonKellner/chem-game-v2/actions/runs/51714417011) |
| `test_a11y.cpp` | 12 passed | 1615 passed | [51714355367](https://github.com/AlonKellner/chem-game-v2/actions/runs/51714355367) |
| `test_name_cards.cpp` | 11 passed | 2529 passed | [51722764104](https://github.com/AlonKellner/chem-game-v2/actions/runs/51722764104) |

`test_name_cards.cpp` failed three times first (runs 51712506707, 51713997508, 51716631115): Stage 1254's "left without a press" step moved
its pointer 200 px below the word, and a card taller by its "open the page" line still spans that point (a card is held
over the span of its word and itself), and leaving sideways out of the details panel shut the panel. The step now leaves down the panel past the card's bottom; nothing else of it changed.

After Screen's review (a card at the screen's foot, a note told to the reader, fast wheel turns in one ease), on the
merged stage-1277: `test_compendium_pages.cpp`, `test_name_cards.cpp` and `test_ui.cpp` in one run, 78 cases and 26341
assertions passed ([51725604473](https://github.com/AlonKellner/chem-game-v2/actions/runs/51725604473)).
