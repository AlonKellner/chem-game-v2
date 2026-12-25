# TDD 1277: the compendium's list (the compendium's row c)

The user (2026-12-24, inbox q1179): "Perhaps include additional useful labels, like acids, bases, salts, etc. They could
be searchable labels", and the compendium is "the substances you have met"; q1211 (the periodic table): an element is
looked at by hovering a substance whose formula has it, or the element's name, and is new until seen. The design:
`docs/roadmap/COMPENDIUM.md` (row c, mock-up C). GAME_SPEC §13.27, §18 LB1; the progress format, §13.1's Progress.

| Phase | What | Test (`test_compendium.cpp`) |
|---|---|---|
| 1 | `data/labels.json` (chem-labels/1): fourteen labels, each a rule over the species table's facts, with its work (Gold Book, Red Book; `data/references.json`); the collective names' elements as IR-3.5 lists them. Embedded as `lab/labels_data.hpp`. `lab::compendium::labels_of`, worked out once per table (its serial). | `compendium: each label is a stated rule's ...` |
| 2 | LB1: `check_LB1` over the rows shown; the gate reads the formula's rules again from `data/species.json` and holds every substance of a puzzle's or an experiment's bench to a label, but a listed few. | `compendium: the labels' gate ...`, `compendium: LB1 fires on ...` |
| 3 | `compendium::Memory` (met, looked, new) in `Ui::Impl`; `meet_frame` each frame: the vessels the player handles (the group, the selected, the dragged, a pour's two), their contents as the readout tells them; `meet_card` from `open_card`: the card's substance and the names it shows, the elements of its formula. Kept in progress as `met`, `looked`, `looked_new`, each only when not empty. | `compendium: progress keeps ...`, `... met by handling its vessel ...`, `... a name shown on a card ...` |
| 4 | The page: the reference tab's second page, "compendium" (once "species"): title and count, search field, chips, rows by first letter, scrolled eased, rows faded at the list's edge, the footer; a row's name a name of §13.26; a press on a row pins its card. | `... typing in the search narrows ...`, `... the wheel scrolls ...`, `... a press on a row pins ...` |
| 5 | The tree and the keys: the field, the chips, the rows a grid (`compendium rows`), scrolled at its edge; Enter on a row pins its card. `Ui::locate` finds a row wholly in the list. | `... the page is in the element tree ...` |

**Why the species page became the compendium**, rather than a fifth page: the species' table listed every species the
build knows, which tells the player what they have not met (the opposite of row c), and its columns (molar mass, density,
heat capacity) are row d's page's. q1211 sees the tab as "substances · elements · periodic table"; the elements' page
stays where it was, so the reference tab is elements, compendium, reactions, solubility. The calculator's test and play
pressed `notebook:ref:species`; they press `notebook:ref:compendium` now (its shot `reference-compendium`, no golden).

**Not its own panel space.** The brief asked for the page "in its own panel space so it slides with Stage 1183's panels".
The notebook is not a panel of the room: it is laid in the screen's coordinates (`NOTEBOOK`, over the details' side), and
on this branch's base (Stage 1254 on main's) there is no sliding of panel spaces; Stage 1183 (not landed) slides the
drawers and adds the menu's space, and leaves the notebook where it is. The page is the notebook's, so it moves with it:
when the notebook is given a panel space, the page goes with it, as every other notebook page.

**Met.** Handling is what the screen already knows each frame (no ids kept across benches): the group, the selected item,
the one dragged and a pour's source and target. Their contents are met as the readout tells them (no walls; a dissolved
trace of under 0.05 mg is not told), so a flask of dilute sulfuric acid meets water and the ions the readout lists in it. An instrument's vessel (a balance's pan) is not handled as a vessel. A card
read meets its substance and the names it shows; a name in a lesson opens its card whether met or not.

**Labels: the rules, and what is left off.** acid and base by the conjugate pair (Gold Book, Brønsted acid B00744 and
base B00745): the dissolved species (and water) grouped by their basis less the hydrogen ion; a retired formula unit
(NaOH(aq): its ions together) is labelled by its partners but is none itself, so the sodium ion is no acid. Hydrated
metal ions are acids where the table has their hydroxo complex (Cu2+, Fe3+, Al3+, Mg2+: their hydrolysis), not where it
has none (Ag+, Li+). salt and hydroxide by ions (dissolved) or by the formula less its waters (solid; one cation kind k of
it, or two kinds one each, the alum's), the charges cancelling; oxide a binary with oxygen, hydrogen's left out; hydrate
by the water after the dot (the burnt alum is no hydrate; the alum's two cations make it a salt). ion, cation, anion,
element by charge and atoms; the four collective names by IR-3.5's lists. Left off: **metal** (no element's class is in
the tables; the collective names cover two groups), **organic** (a C-H bond needs a structure: row e's SMILES). Without a
label, among the benches' substances: water, ice, hydrogen peroxide (no Ka in the table), and the organic compounds and
plastics; the gate lists them.

**Scrolling.** A notch or an arrow adds a row's height to where the list is going, eased (`FOCUS_FADE_S`, a longer way up
to three) from where it is shown now: a turn mid-way never jumps (SM1). Clamped to the first and last rows. A row not
wholly in the list fades over 14 px past its edge (the draw list has no clip); `Ui::locate` finds only whole rows, so a
pupil presses only what is seen.

**Records.** None moves: no experiment's bench or tutorial changed, the reference page is no tutorial's step; the
calculator's play shot is no golden. No `bench/`, `data/times.json` or `data/pace.json` change.

## Runs

This machine's slots were full (other sessions' holds): every run went to GitHub's runners.

| Run | What | Outcome |
|---|---|---|
| [51685269127](https://github.com/AlonKellner/chem-game-v2/actions/runs/51685269127) | a scratch test printing every species' labels | read by hand: the alum had none (the two-cation search stopped at the hydrogen ion), the sodium and potassium ions were acids (by NaOH(aq), retired): both fixed |
| [51686652144](https://github.com/AlonKellner/chem-game-v2/actions/runs/51686652144), [51687141490](https://github.com/AlonKellner/chem-game-v2/actions/runs/51687141490) | `test_compendium.cpp` | the build: a parameter shadowing the pointer's `px`; a doctest expression too complex: both fixed |
| [51687870042](https://github.com/AlonKellner/chem-game-v2/actions/runs/51687870042) | `test_compendium.cpp` | 6 of 10 cases green; four test faults fixed: a range over a temporary's member (the benches' list), the jar's air met with its malachite (carbon dioxide, nitrogen, oxygen, steam, as its readout tells it), the scroll sampled once after its settle, a card's share sampled after the rest had opened it |
| [51690844562](https://github.com/AlonKellner/chem-game-v2/actions/runs/51690844562) | lab_tests by file: `compendium`, `name_cards`, `ui`, `a11y`, `a11y_twins`, `a11y_gaps`, `text_spans`, `calculator`, `experiments` (progress), `puzzles`, `names`, `booknotes` (289 entries) | all green but one compendium case: the click's first frame was not sampled (the card's share seen move two frames' worth), the test's click made two of its frames |
| [51695280177](https://github.com/AlonKellner/chem-game-v2/actions/runs/51695280177) | `test_compendium.cpp` | 10 cases, 3404 assertions, green |

## After main's merge (2026-12-25)

The labels' gate found three substances main had brought onto benches with no label: potassium chlorate, kaolinite and pink
rock salt. None has an anion among the solution model's ions, so no stated rule calls it a salt; they join the gate's list
of substances left unlabelled rather than be labelled by guess.

