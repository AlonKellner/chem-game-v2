# TDD 1411: the periodic table (the compendium's row d2)

The user (2026-12-24, after q1179): "This also connects to the periodic table, which should be another view of the atom
pages. It should be unlockable like in games where there are hidden slots. When a slot is encountered and looked at by
the player, it's discovered and opened in the periodic table." The design's six points, accepted by the user as inbox
question 1211: `docs/roadmap/COMPENDIUM.md` ("The periodic table, as answered"). Screen approved the mock-up
(`~/Library/Caches/chem-game-v2/wip/ptable/ptable.png`) with two changes: the switch's chosen half drawn as 1277's filter
chip is chosen, and group 3's place in periods 6 and 7 a dim "57–71" and "89–103". GAME_SPEC §13.33, §18 PT1.

| Phase | What | Test (`test_periodic_table.cpp`) |
|---|---|---|
| 1 | `lab/periodic_table.hpp` (namespace `lab::ptable`): `place_of` (the eighteen columns; the f-block's two rows below, 7 and 8), `BLOCKS` (group 3's place in periods 6 and 7), `Slot`, `openable` (its atomic number sourced, `lab::page::sourced`), `slots` (the 118 as the memory has them), `label_of`, `said`, `check_PT1`. `compendium::Memory::seen(symbol)`: one element's "new" cleared, where `seen()` cleared all. | `all 118 slots have their places ...`, `a slot opens for an element looked at whose atomic number has its source ...`, `PT1 holds ... and fires on ...` |
| 2 | The screen (`ui_ptable.cpp`): the switch over the list's place (`compendium:view:substances`, `compendium:view:table`), the two views eased one into the other (`fade_commands`), the table painted, a slot fading open the first time it is drawn new, its dot fading out once seen; `pt_frame` (a rest on a slot of `REST_S`, the pointer's or the keys' focus's, sees it); a press or Enter on an open slot opens its element's page (`pt_open`, also from `names_press`: the slot is a name of §13.26, its card the element's). | the person-paced cases |
| 3 | The tree and `Ui::locate`: `ptable:<z>` (the group `periodic table`, a grid: one stop of Tab, the arrows slot to slot), `ptable:lanthanides`, `ptable:actinides` (regions: "lanthanides, 57 to 71: the rows below"), the switch's halves (buttons, On when chosen). `Ui::compendium_view`, `Ui::periodic_table`. | `... Tab then the arrows go slot to slot ...`, `a hidden slot never names its element ...` |

**What a slot shows.** A hidden slot: "?" and its outline, nothing of its element (q1211, 1): not its symbol, name,
weight or a colour; the tree says "hidden element", "not found yet: its slot opens when you meet the element and look at
it". Its place still tells its atomic number, as any periodic table's grid does, and its tree name is `ptable:<z>`. An
open slot: its atomic number, symbol and name (`data/elements.json`), in one tile colour (the file holds no category, and
a colour by category would be a fact with no source here); its tree words "copper", "Cu, atomic number 29, standard
atomic weight 63.546; new; press for its page". A rest on it opens the element's card (Stage 1254's, beside the
notebook), a press or Enter its page (Stage 1295's `page:element:<symbol>`); back from the page comes to the table.

**When a slot opens** (q1211, 2): when its element is looked at, which Stage 1277's memory already keeps (`looked`): a
card of a substance whose formula has it opens (a rest on its name, or a press), the element's own card opens, or its
page is read. Kept with progress as 1277 keeps it (`chem-progress/1`'s `looked`, `looked_new`): the file's form does not
change, an older file loads with every slot hidden, and a file round-trips byte for byte.

**Only sourced data** (q1211, 5). A slot opens only where its element is in `data/elements.json` and its atomic number has
its source by 1295's rule (`lab::page::sourced`: an entry that is a claim, each work it cites in the registry): today
the file's 30 elements, IUPAC's periodic table and CIAAW's weights. The name stands with the number: it is the same
table's (the entry's work, `iupac2022periodic`; the file's note says so). `data/sources.json` names values by their
paths and `check_sources` counts numbers alone, so a name's own path would be "stale": no entry was added, and none moved.
The other 88 slots stay hidden for good until the file has their elements: no element of the game's species is missing
from it, so none can be looked at. A screen given no sources opens no slot, as it shows no fact.

**New until seen** (q1211, 3; Screen's review). A slot looked at is new; its dot stays until the pointer rests on its slot
`REST_S` (the card's rest), the keys' focus rests on it as long, or its page is opened from it. Then it fades out over
`FOCUS_FADE_S`; no sound. 1277 cleared every element's "new" when the reference's "elements" page was shown, standing in
for row d2's table: that page sees no slot now (its 1277 case holds it so).

**One switch** (q1211, 4). The compendium's list and the table are the two views behind one switch, "substances ·
periodic table", at the right of the list's search field (now narrower by the switch). 1277 and 1295 made no list of
elements (the list's "elements" chip filters substances that are elements, and the element pages open from cards and
from substance pages), so the switch has the two views that exist; an elements' list would be a third half.

**Where it is.** In the notebook's space, as the list and the pages: 530 px across, so a slot is 25 by 40 px on a 27 by
43 px pitch (the mock-up's tiles are 78 px). A name is drawn at 7 px, smaller where it is wider than its tile ("phosphorus"
at about 4 px): legible names are the element card's and the page's. The reference's own "elements" page (periods 1 to
4, every element the tables hold, with its weight) is unchanged: it is the tables' reference, not the player's discovery,
and shows what the hidden slots hide; whether it should go, or become this table, is a question for the inbox.

**SM1.** The switch eases the views one into the other over `FOCUS_FADE_S` (linear, from where it is when turned midway):
the list's commands faded out as the table's fade in, the names of the one going no names of the screen. A slot first
drawn new fades from its "?" to its element over `ptable::OPEN_FADE_S` (0.5 s); one seen before is open at once. A dot fades
out over `FOCUS_FADE_S`. The SM1 case looks at every frame from the press: the two titles' alpha moves no more than a
frame's share of `FOCUS_FADE_S`, the slot's share no more than a frame's of `OPEN_FADE_S`; the dot's case likewise.

**PT1.** `ptable::check_PT1`: no word shown of a hidden slot (drawn in its rectangle, or its tree's label and value) is
its element's symbol, name or weight. The self-test fires on a hidden slot told by its name, its symbol drawn, its weight
drawn. On the screen: every element of the file looked at but four, every slot's drawn text and tree words checked; a
hidden one draws "?" alone.

**Records.** No record moves: the table is drawn only when the notebook's compendium is switched to it, which no
experiment, walk or session does; `data/` is unchanged.

**Tests run** (one remote run, `make remote-check LSF=...`): see the stage's report.
