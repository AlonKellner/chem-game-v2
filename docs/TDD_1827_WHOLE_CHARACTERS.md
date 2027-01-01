# TDD 1827: a text is cut at a character, never inside one

**Found by the user** (their log of 2027-01-01, 16:29 to 18:52Z): "Unicode parsing error: Byte 2e is not a correct
continuation byte after c2", 871 times.

**Where.** The foot of the clock's menu shows the newest notice, cut to 40 bytes with ".." after it
(`ui_notebook.cpp`). In "Water, three ways" the goal met reads `05:07.0  goal met: the cool water at 0 °C for five minutes`:
byte 40 falls inside the °, whose two bytes are c2 b0. The text was drawn so in every frame the menu stood open. A
puzzle's solution played with that menu open draws it on main: the test that was red first.

**What changes.** `lab/text_metrics.hpp`: `start_of`, `end_of` (the longest start or end of at most so many bytes that is
whole characters) and `drop_last`. Every place that cut a drawn text by bytes uses them: the clock's menu, the cards of a
vessel's parts and of a layer's, the card of a thing that is no glass vessel, the cabinet's names, the notebook's last
quantity, the compendium's scientific names, the tutor's and the recorder's panels, the laws' list, the menu's packs and
sections, the frame log's line, the replay's, and the line that says what is held back. A text of ASCII alone is cut where
it was. Typed text is ASCII alone or already takes whole characters back.

**Invariant TX2** (GAME_SPEC §18): a text drawn is whole characters, `lab::typeset::check_TX2`, with a self-test.

**Tests.** `test_whole_characters_1827.cpp`: the played case above; every puzzle's and every lesson's bench opened, each
thing hovered, its details asked, held, chosen, its two cards rested open, put in storage, and each panel open. The sweep
of benches found nothing on main: the cut needs a goal met. `test_text_cuts_1827.cpp`: the helpers and the self-test.
