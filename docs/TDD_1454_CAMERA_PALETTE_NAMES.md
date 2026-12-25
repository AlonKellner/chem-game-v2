# Stage 1454: each thermal camera palette button says the palette it sets

Playtest, on main da959a7ec, writing Stage 1438's gesture scripts: the camera's five palette buttons carried the wrong
names. "arctic" set white_hot, "iron" set arctic, "white" set black_hot, "black" set ironbow; only "rainbow" was right.
The short names were a fixed list in one order (iron, white, black, rainbow, arctic), and the palettes come from
`thermal_palette_names()` in the table's (alphabetical) order. GAME_SPEC §13.1: every control in a readout does what it
says.

## What changed

- `Ui::Impl::camera_buttons` (ui_geometry.cpp) gives each button its own palette's short name, made from the name:
  `ironbow` is "iron", a `_hot` palette its colour ("white", "black"), any other its own name. A palette added to the
  table is named by the same rule, wherever it sorts.

## Tests

- `test_camera_ui.cpp`, "camera: at a person's pace, each palette button is labelled by the palette it sets": the words
  drawn on each palette's button are its short name, and a press on it then sets that palette. It fails on the commit
  before the mend (four of five wrong) and passes after.

No record moves: no play or session reads a palette button's words.
