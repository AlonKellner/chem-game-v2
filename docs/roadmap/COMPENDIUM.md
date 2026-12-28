# Compound names, their cards and the compendium

The design, asked of the user as inbox question 1179 (2026-12-24), with mock-ups reviewed by Screen. Session Year1 builds
it, Screen reviews each screen stage frame by frame. Stage 1240 writes this document and builds stage a.

## The request, in the user's words (2026-12-24)

> when any chemical compound is mentioned it should be colored or bold or something, and as a subscript it should have
> the chemical formula for it. Hovering over the word should show the actual details of the molecule, its daily name,
> scientific name, its formula, molecule diagram or 3d visualization, and any other crucial detail about it (atomic
> number if it's one atom type). There should also be a full list of discovered molecules, and clicking on the word for
> one should bring you to the full list, and open the page of that molecule. It should have full details about it,
> including everything so far, but more, descriptions, properties, calculators, anything required to work with it.

## The user's answers (q1179, 2026-12-24)

- **Names:** "I like the subscripts version": the name in the accent, semi-bold, its formula after it as a small,
  lowered, grey subscript ("chalk CaCO₃"), at the line's own height. (The formula under the word was rejected: it doubles
  every line's height and drifts from its word.)
- **A molecule's hover card:** "It should just say names and have the diagram. The table of properties belongs just in
  the compendium page itself."
- **Atoms apart from molecules:** "I don't want atomic pages on molecule names, each molecule may have atom names in it,
  and those should lead to atom pages with that information. The hover of atom pages is different from the one of
  molecule pages. In fact, hovering an atom name in a molecule page should open an atom preview, leading to the atom
  page. It's a sub hover thing." So an element has its own page and its own hover card (atomic number, mass, shells); an
  element's name inside a molecule's card or page is itself a name, and its hover opens over the first (a nested card),
  leading on to the element's page.
- **The list:** "LGTM. Perhaps include additional useful labels, like acids, bases, salts, etc. They could be searchable
  labels, because there can be lots of them." Category labels are data with a source, never guessed; they are searched
  and filtered like names.
- **The page:** "LGTM, Love it!"
- Everything else as proposed (below).

## As proposed and accepted

1. **The card's behaviour** (Screen's review): it opens beside its word, on the side away from the panel being read,
   clamped to the screen, never over a panel's header or its buttons; after a 0.3 s rest; it fades in and out over
   FOCUS_FADE_S, turning back from where it is (SM1); held while the pointer travels to it, pinned on a press, gone when
   the pointer leaves both word and card (Stages 1028 and 1191); one card per side. Each name is an element of the
   accessibility tree (`name:<id>`), reachable by Tab and locatable by the person-paced tests.
2. **Which names:** those Watch's names table (Stage 1163, `data/names.json`) knows, marked in the data's own text as
   `{name:species}`. No name is guessed in free text.
3. **Discovered:** a substance is met once it has been on the bench in a vessel the player handled, or named on a card
   they read; kept in the progress file. Unmet substances stay out of the list; a name on a card still opens its card.
4. **Structure pictures:** drawn at build from SMILES with a 2D layout of the game's own, never placed by hand; ionic
   solids drawn as their ions; none, and the card shows the formula alone. SMILES not in `data/species.json` come from
   PubChem (CC0), each cited in `data/sources.json` (stage e; the user said yes, 2026-12-24). 3D later, if
   wanted.
5. **Facts:** only what `data/` holds with a source, each row with its source marker: names, formula, molar mass
   (computed), phase at 25 °C, density, enthalpy and entropy, melting or decomposition, how it dissolves (from the
   model), the reactions the player has seen; an element's atomic number, mass and shells. Colour, hazards and a short
   description are new data rows, each sourced.
6. **Calculators on a page:** grams and moles; making a solution (molarity × volume → grams, warned past solubility);
   dilution; then the limiting reagent with a second substance. All from `lab/calculator.hpp`.
7. **One font:** one bundled open font (OFL), the file the Godot host draws with, its advances precomputed at build, a
   gate holding the native widths to the host's within 1 px; the font in the citations registry and the credits.

## The stages, in order

| | What | Where the user's answers go |
|---|---|---|
| a | The font and the spans: bold, colour, subscript, hover regions; widths precomputed; the 1 px gate | |
| b | Styled names in the cards and the notebook; the molecule's hover card (names, formula, diagram) | the element's hover card and the nested hover |
| c | The met-substance memory; the compendium list in the reference tab: search, filters, scrolling | the category labels |
| d | The page: properties, reactions seen, calculators, sources | the element pages; **reactions seen: Stage 1488** (GAME_SPEC §13.28, `docs/TDD_1488_REACTIONS_SEEN.md`): each reaction of the log that takes or makes the substance, its other substances names, "none seen yet" where none; a secret bench's reaction on no page, hidden products "?" until solved (PG2) |
| d2 | The periodic table, another view of the element pages: every slot hidden until its element is met and looked at; an open slot leads to its page | the user's addition below; **built: Stage 1411** (GAME_SPEC §13.33, `docs/TDD_1411_PERIODIC_TABLE.md`): the switch (substances · periodic table: no elements' list exists yet), 118 slots, opened by 1277's looks, new until rested on, sourced by 1295's rule; Stage 1487: the reference's "elements" entry opens it, Stage 58's page of every element gone (q1473); the element's shells and configuration still to come |
| e | Structure pictures from SMILES at build; PubChem's SMILES fetched and gated to its source. **Done: Stage 1423** (`docs/TDD_1423_STRUCTURE_PICTURES.md`; 3D later) | Screen's review of 2026-12-25: the 272 x 120 box, brackets, a dye's picture on its page, the formula under the box |
| f | Colour, hazards and descriptions as sourced data | |
| g | **The four views** (Stage 1562, proposed stages A to F, `docs/roadmap/COMPENDIUM_VIEWS.md`): compounds over substances with the state facet, the "periodic table" button, mixtures, one search, reactions and phenomena | the user's decision of 2026-12-26 (below) |

Each screen stage has person-paced tests and Screen's frame-by-frame look. Mock-ups (placeholders, not data):
`~/Library/Caches/chem-game-v2/wip/compendium/` A–D.

## The periodic table (the user, 2026-12-24, after q1179)

> This also connects to the periodic table, which should be another view of the atom pages. It should be unlockable
> like in games where there are hidden slots. When a slot is encountered and looked at by the player, it's discovered
> and opened in the periodic table.

An element's slot opens by the substances' rule (on the bench in a vessel the player handled, or named on a card they
read), kept with progress; a hidden slot shows nothing of its element. It grows the notebook reference tab's table
(periods 1–4 until Stage 1487, `paint_reference`; since, the reference's "elements" entry is this table); no puzzle has one of its own (Puzzle, 2026-12-24). Its design picture goes to
the user through the inbox. Stage 1173's metal chart is a different thing, rows of metals by pH, and stays separate.

## The periodic table, as answered (q1211, 2026-12-24)

The table's design picture went to the user as inbox question 1211; the user accepted all six points:

1. **A hidden slot** shows "?" and its outline only: nothing of its element (no symbol, number or colour).
2. **A slot opens on a look**: hovering or opening a substance whose formula has the element, or hovering the element's
   name; it is saved with progress.
3. **A "new" dot** stays on a slot opened since the table was last seen, until it is seen; no sound.
4. **One switch** over the reference's lists: substances · elements · periodic table.
5. **Only sourced data** (IUPAC, CIAAW, NIST, CRC); a row with no source is left off, never filled in.
6. **Its place**: row d2, after the pages; Stage 1173's metal chart stays separate.

## The four views (the user, 2026-12-26)

> Let's have in the compendium multiple views, one for the periodic table, one for molecules, and one for more
> complicated compounds... iron goes to the periodic table, iron oxide goes to the molecules, and steel goes to the
> compounds

Then, to the recommendations (Stage 1562's design, `COMPENDIUM_VIEWS.md`): "Recommendations approved, including the
reactions and phenomena view". The decision, as the Inbox gave it on 2026-12-26:

> The compendium gets four views. 1. Elements: the periodic table as now (hidden slots). 2. Compounds: pure substances
> with a formula, molecular and ionic alike (water, iron oxide, NaCl, CuSO4). Not 'molecules': iron oxide is an ionic
> lattice. Filters: acids, bases and salts (sourced labels, q1179), and state at 25 °C as a facet. 3. Mixtures: named
> blends with no single formula (solutions like brine and limewater, air; alloys like steel and brass once the kernel
> has them). Only NAMED mixtures, each with a source in names.json/sources.json; never a page per arbitrary beaker.
> Discovered by the same rule as substances. 4. Reactions and phenomena: the reaction log as a collection (dissolving,
> precipitation, flame colours...), unlocked like the hidden slots. Later stage, after 1-3. Rules: states of matter are
> NOT a view (ice, water and steam are one page; the state is shown on the page and as a filter). Pages link across
> views: a compound's elements go to their slots, a mixture's components to their pages (steel -> iron, carbon). One view
> per tab, as 1487 settled. Also add a small 'periodic table' button atop the compendium list: it opens the same view as
> 'elements' (the user couldn't find the table today). There are no alloys in data/ or native/core (no steel, brass or
> bronze), so Mixtures starts with solutions and air, and steel waits for a kernel stage: name that gap in the design;
> don't fake steel.

Rows (status; ids proposed, numbers claimed when taken):

| Row | What | Status |
|---|---|---|
| g-A | substances, kinds, the state at 25 °C (engine-free; CV1, CV5) | proposed |
| g-B | the compounds view, the "periodic table" button | proposed |
| g-C | `data/mixtures.json`, its sources and gate (CV2) | proposed |
| g-D | the mixtures view (CV3) | proposed |
| g-E | one search over the views (CV4) | proposed |
| g-F | reactions and phenomena (its own design first) | proposed, after A to E |
| g-K | the kernel's alloys (steel, brass, bronze; Chem's, not designed here) | open, a gap |
