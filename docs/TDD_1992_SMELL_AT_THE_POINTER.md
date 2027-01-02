# TDD 1992: the smell at the pointer (T-SMELL-7)

The smells' first showing in the game: cursor mode, as `docs/roadmap/SMELL.md` §9 decided it. GAME_SPEC §12.5 "The smell at the pointer".

| Part | Where |
|---|---|
| a look as the shader takes it, its strength, pulse and words | `lab/smell_look.hpp` |
| the card: what is smelled, when, where it stands, the tree | `ui_smell.cpp` |
| the disc's drawing | `CG_DRAW_SMELL`, `smell_glyph.cpp`, `shaders/smell_glyph.gdshader` |
| the table, a file beside the game | `cg_ui_set_smells`; `ChemLab` reads `data/smell/table.json` |

**One text of the bands.** `tools/smell_shader.py` writes the host's shader from `tools/smell/viz/bands.glsl`, the text the user reviewed; ctest
`smell_shader` holds the two to each other, `tools/smell/tests/test_shader.py` the noise's waves to the Python's. Godot's canvas shaders run on
every renderer it has, so there is no flat fallback to write.

**Decided here** (each within §9's decisions):

- It opens after the half second every card of the room waits, and stays open while the pointer moves about in what smells: a nose sniffs by moving.
- It names no compound. An unknown in a puzzle is not given away: a smell is told by what it is like (decision 31).
- A source's word for strength ("faint") is left out of the words: how strong it is here has its own line, by what is in the air.
- A mixture's words: each part's, by its share of the smell over the word's place in its row, four at most.
- A worn mask takes away the gases it stops (`breath::mask_stops`); a stoppered vessel's air is not smelled from outside.
- Still: no band moves, no tint, no face; the pleasantness is in the words, as it always is.

Tests: `test_smell_card_1992.cpp` (six cases, a hand's pace through the card; the colours held to the research's own numbers).
Nothing of it is state, and a screen given no table draws what it drew: no digest and no record moves.
