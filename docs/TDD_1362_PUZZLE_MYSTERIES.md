# Stage 1362: the which-is-which puzzles keep their answers

**Why** (Playtest, through the Inbox, main 6d4601830): right-clicking a mystery cup or lump listed what it held in
Details: heavier_for_size's lump_3 "aluminium, Al(s) 27.0000 g", the chloride and sodium ions of acid_or_water,
acid_water_base and two_dyes, sharp_or_deep's "vinegar (acetic acid)"; a lump over the measuring glass offered "tip in
the iron". Stage 1170's `"limits": {"secret": true}` is made for this, and no puzzle used it.

**What changes**
- Secret: `hold_salt` (27), `heavier_for_size` (18), `acid_or_water` (37), `acid_water_base` (38), `four_clear_cups`
  (41), `two_dyes` (44), `one_dye_a_little_base` (45), `sharp_or_deep` (52).
- A secret vessel's pH as told, with no instrument (Details' line, the element tree's value, the notebook's "+ pH"), is
  no longer shown (`ui_readout.cpp`, `ui_reports.cpp`): it is the answer told (the inbox's (1)). Salt water reads pH
  5.59 to 5.65 and water 5.69 to 5.74 on `hold_salt` (the air's CO2, ionic strength), so even there it told. A pH
  meter's reading ("pH meter 5.6", the measured branch) is the experiment and stays (the inbox's (2)); no bench's meter
  is taken away: whether a puzzle keeps the meter off its table is put to the user (P16).
- Channels: secret already covers Details, the element tree, the notebook's search and the tip verb (a secret bench's
  carried solid offers "Tip the solid", `tip:solid`, actions.cpp). No channel needed another builder.

**Tests** (`native/tests/game/test_puzzle_mysteries.cpp`, failing first on main's benches): for each of the eight, each
mystery chosen (right-click) adds no answer-bearing word (names, formulae, ions; "strong", "weak", "vinegar" for 52) and
no pH as told ("pH 5.59"), to what is painted or to the element tree. Lines already on the screen (the jugs', the
trays', the goal's) and the cabinet's own list are not counted. Every action between it and any other item, carried
either way, names nothing it holds ("salt bridge", offered between any two cups, is passed over). Each bench is secret.
Flow's puzzle tests (1290, 1305, 1308, 1309, 1324, 1334, 1335) drive the lab by commands and pass on the secret benches.

**Records**: none moves. The eight benches' level identities (SHA-256 over the bench) change with their limits, as any bench edit's do.
