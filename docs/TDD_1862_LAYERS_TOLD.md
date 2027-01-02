# TDD 1862: the text screen tells which liquid is which on a pour's bars

Playtest's picture round of 2026-12-31. A pour's bars told a player by text how much is in a vessel and where its liquids meet, but not
which liquid lies over which: the picture shows their colours. Each bar now also tells its layers' titles from the top, in the words of the
layers' own cards: "a boundary at 50 mL; from the top: 100 % oil, then ...".

Nothing is told of a vessel whose contents a secret bench keeps, nor where readings are by instruments alone, as on the cards. Nothing on
the screen changes.

Test: `test_text_player.cpp`, puzzle 2's oil over its water, and the same bench made secret.
