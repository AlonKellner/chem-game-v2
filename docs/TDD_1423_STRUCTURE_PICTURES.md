# TDD 1423: structure pictures from SMILES (the compendium's row e)

The user (2026-12-24, inbox q1179), on a name's card: "It should just say names and have the diagram. The table of
properties belongs just in the compendium page itself". The design: `docs/roadmap/COMPENDIUM.md` (row e; its approved
answers: pictures drawn at build from SMILES by the game's own 2D layout, never placed by hand; an ionic solid drawn as
its ions; a species with no SMILES shows its formula alone; PubChem's SMILES (CC0) cited, documented and gated; 3D later).
GAME_SPEC §13.26, §13.28, §18 ST1.

**What.** Each substance's card shows its structure under its names, and its page shows it too. 189 pictures cover 229
species: 13 from `data/species.json`'s own `smiles`, 176 from PubChem's SMILES (`data/structures.json`), each laid out
at build by `chem_tool structures --write` into `data/structure_pictures.json` (ASCII, embedded in 30 KB pieces), held
to a fresh layout by the ctest `structures_drift` and to its species by ST1.

**Why a separate file of SMILES.** A `smiles` in `data/species.json` turns on the Joback estimates and the isomers'
identity (`tables/src/phases.cpp`, `estimate.cpp`): writing PubChem's there would move the simulation. In
`data/structures.json` they draw and do nothing else; no record moves.

| Phase | What | Test |
|---|---|---|
| 1 | `tools/structures_fetch.py`: each substance of `data/names.json` that no species `smiles` draws, asked of PubChem's PUG REST by its scientific name (a generic client name, under five requests a second, each answer into a new folder of the cache), kept where the record is the substance: its name among the record's synonyms, its formula's atoms and charge PubChem's. `data/references.json` `pubchem2026compound`, `data/sources.json`, `docs/DATA_SOURCES.md` "Structures from PubChem (Stage 1423)". | `measured: PubChem's SMILES are its species' structures, ...` (`test_structures.cpp`) |
| 2 | `lab/structures.hpp`: `layout` (rings as regular polygons, fused on their shared edge; chains zigzagged at 120°; a linear atom straight on; the crowded side of a bond mirrored away; the long axis laid across), parts grouped by constitution with their count, cations first; `check_ST1`; `chem_tool structures`. | `structures: a ring is a regular polygon, ...`, `... a salt is drawn as its ions, ...`, `... data/structure_pictures.json is the layout made again, ...`, `... ST1 fires on ...` |
| 3 | Brackets (Screen's review): a counted polyatomic ion drawn once in brackets, its count before them, its charge outside, "3 [SO₄]²⁻" (13 pictures: the nitrates, aluminium sulfate, the alums, the phosphates). | `structures: a counted polyatomic ion is drawn once in brackets, ...` |
| 4 | The screen: `paint_structure` (bonds as lines, a double's second inside its ring, shortened at labels; labels in the card's face with hydrogens on the side away from their bonds, charges raised; counts; brackets), in the card's 272 x 120 box (`card_laid`, the formula on its own line under it) and on the page (`page_now`, at full size). The tree: `card:structure:<species>`, `page:structure:<species>`, regions labelled "structure of <scientific name>". | `test_structure_cards.cpp`, below |

**Person-paced tests** (`test_structure_cards.cpp`, written first and failing against stubs):

- `structure cards: at a person's pace, resting on a substance's name opens its card with its structure picture, named in the tree, its formula on a line under it (Stage 1423)`
- `structure cards: at a person's pace, a substance with no picture, and a big dye whose bonds would be under 16 px, show the formula alone on the card (Stage 1423)`
- `structure cards: at a person's pace, a substance's page shows its picture, a big dye's at full size (Stage 1423)`
- `structure cards: at a person's pace, the picture fades in and out with its card, every frame from the rest, no frame's jump (SM1) (Stage 1423)`
- `structure cards: at a person's pace, a card with a picture opened by a name low on the screen, beside a vessel, stays whole in view, off its name and off the vessel (Stage 1423)`
- `structure cards: at a person's pace, a card's "made of" line puts commas between the element names, none in a name's box (Stage 1423)`

**Screen's review (2026-12-25)**, each built in:

1. The 272 x 120 box stays. The card is 40 px taller (and a formula line), and stays placed as Stage 1254's is: beside
   its word, clamped whole into the screen, never over the name it is the card of. **Off the vessel too** (Screen's
   pre-check, after the first sign-off): the person-paced case was extended first, a name just right and just left of the
   bench's lowest vessel (the flask, in the right half of the screen), at its middle's height and its foot, the card's
   box checked against the vessel's drawn rectangle. **It failed**: a name right of the flask opened its card on the
   left, away from the screen's middle side as Stage 1254 places it, over the flask (the card at x 1077, the flask from
   1177). The fix (`open_card`): for a word on the screen, not in a panel or the notebook, the card goes where it meets no
   vessel standing on the bench and not its word: the side as before, else the other side, else over its word, else under
   it, each whole on the screen; none free, the side as before. The case passes on every placement. Stage 1254's case
   `name cards: ... an item under an open card is located at a part of it the card leaves seen ...` set its card over the
   jar by a name just left of it, which now has a free place: its name stands where it has none (the other side past the
   screen's left edge, the jar over and under it), and the jar is found at its top, above the card, where it was at its
   left; what it holds is unchanged.
2. Brackets round a counted ion's picture, the charge outside and the count before them: `3 [SO₄]²⁻`.
3. Below a 16 px bond the card shows the formula alone; the substance's page shows the big dye's picture at full size
   (bonds of 28 px where its box, 120 to 320 px tall, lets them). Today two: phenolphthalein (15.6 px) and crystal
   violet chloride (14.4 px).
4. The formula on its own line under the picture box, not over its corner (in phenolphthalein it crowded the OH).
5. (Screen's pre-check) "made of aluminium sulfur oxygen" had no commas: the card's line (`cards::content_of`) now puts a
   comma, a run glued to the name before it and no part of its box, between the element names: "made of aluminium,
   sulfur, oxygen" (`structure cards: at a person's pace, a card's "made of" line puts commas ...`). The compendium
   page's "made of" line (`ui_compendium_page.cpp`) is left as it was.

**Choices.** Bonds at most 28 px (the box's default; small molecules are not blown up). Labels 0.55 of a bond, from 9 to
15 px. Element colours in labels (O, N, S, P, halogens; carbon and hydrogen the card's ink), the bonds the ink. A hydrate's
water is a part with its count ("5 H₂O"). An ionic solid PubChem draws as one molecule (a metal bonded inside a neutral
part, `O=[Mn]=O`) is left out rather than redrawn; an unbracketed atom past its valence (`[O-]Cl(=O)=O`), which the
game's SMILES reader refuses, is left out rather than the reader widened. The big dyes stay as they are for now.

**Left out** (95, each listed with why in `docs/DATA_SOURCES.md` "Structures from PubChem"): 15 by rule (polymers,
glass, quartz, minerals of no molecular unit, haemoglobin, starch and its iodine complex); 56 PubChem has no compound of
that name (most hydrates and minerals written by their common names); 10 whose record is another formula or charge
(methyl orange's is the sodium salt); 10 salts PubChem draws as one molecule; 4 halogen oxyanions past the reader's
valence. An atom alone (a metal, a monatomic ion) is its own formula and is not asked. Not done here: 3D, and drawing
stereochemistry (wedges); a bond's crossing in a cage is not untangled beyond mirroring.

**Records.** None: no simulation input changed (the SMILES live apart from `data/species.json`), and no record's bench
opens a card.
