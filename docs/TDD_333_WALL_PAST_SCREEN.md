# TDD 333: the room past the screen's edge while the view moves (Stage 333)

GAME_SPEC §12.3 ("A view's change resamples the settled pixels"), §13 ("The view of the room"). Stage 330's first Open
item: past the screen's edge the wall was plain while the view moved, so a pan by more than the screen's room showed
the wall's ruling stop at the edge until the view rested. The user chose this stage next (2026-12-08, "go ahead with
the grid stage").

**Bit:** no lab digest, save, session or golden reading moves. The scene's tables, its revision and its wall's
revision are as they were; the per-pixel source (`optics_pixel.glsl`) is unchanged, so the CPU's passes and every GPU
pass but the resample are main's. What is new is read only while the view moves, and only past the screen's edge.

## Phases

| Phase | What | Status |
|---|---|---|
| 333.1 | The room past the screen as eight wall tables (`OpticsScene::wall_tiles`), made as the scene is | Done |
| 333.2 | `cg_optics::wall_tiles`; the Godot host's buffer and the resample pass's `wall_seen` | Done |
| 333.3 | The native case: each table read as the room at 1x laid out by the view; its self-test | Done |
| 333.4 | The GPU's play (`data/plays/pan.json`), the user's look | Done: signed off by the user 2026-12-08 ("Approved, land it") |

## 1. What the resample pass read

While the view moves, a pixel of the room the anchor does not hold shows the room's picture at 1x where some view has
shown it, else `wall_seen`: the bare wall the scene draws at the pixel's place on the anchor's screen (Stage 330). The
scene's wall table covers the screen, 1920 x 1080 pass pixels. Since Stage 294, while zoomed, it holds the room
continued past the view's part of the screen. Past the screen's edge it has only the edge's rows and columns (Stage 30,
for a bent ray). At 4x the screen is a quarter of the room across. Any pan that takes the view past where the anchor
held it reaches that edge, and the ruling stopped there.

## 2. The tables

- **Eight places.** The places about the screen are the screen's extent across and down: `k = (row + 1) * 3 + column + 1`,
  each of row and column -1, 0 or 1. `k = 4` is the screen's own, the wall's table. `optics_wall_tiles` (`optics_scene.cpp`)
  makes a wall table for each other place, laid out exactly as `optics_wall`'s. `OpticsScene::wall_tiles` holds nine vec4s
  first, each place's first vec4 among them (-1: none), then the tables.
- **What each holds.** `Impl::room_tiles` (`ui_compose.cpp`) starts from the room at the view and shifts it by the place's
  extent: the bench's rectangle, the cube's middle, the layout's pixels. It drops the panels' glass, never past the screen,
  and the screen's own wall (Stage 294's `screen`). Its shapes are the whole room's at 1x, laid out by the view as
  `room_continued` lays them past the view (each edge on the pixel the view puts it on). Past the room itself (its 1x
  screen, laid out by the view) is the endless plane (`beyond`), as past the screen at 1x.
- **Made seldom.** The tables have their own key (the places' rooms) and revision. They are made again only when the
  view rests somewhere new or the room's drawing changes. A change past the screen restarts no pixel's history: the
  scene's `revision` and `wall_revision` don't move for it. Not zoomed, or drawn flat, the directory is all -1.

## 3. The host

- `cg_optics` gains `wall_tiles_count`, `wall_tiles` and `wall_tiles_revision` at its end.
- The Godot host puts the tables after the wall's own table in the wall's buffer (`OpticsCompute::upload`) when either
  revision moves. Every other pass's reads (`wall_of`, from `wall_base`) are as they were. No binding is added, and no
  pass but the resample has new code.
- The resample pass's push constant carries where the tables start in its `listed` word, unused by that pass
  (`wall_tiles_at_`; -1: none). `wall_seen` picks the place of the pixel's place on the anchor's screen,
  `floor(a / extent)` clamped to -1..1. If that place has a table, it reads that table at the place less the place's
  extent; otherwise it reads the room's table as before.

## 4. The checks

- `lab_tests` "view: zoomed, the room past the screen is the room at 1x laid out by the view ... (Stage 333)": the bench of
  Stage 290's cases zoomed to 2x and then 4x on the acid. In each of the eight tables, a grid of samples (every 41st
  column, every 37th row) is read as the per-pixel source reads a wall table. Each sample is held to the room's table at 1x
  at the place the view maps it to. **Self-test**: the screen's own table read at the same places past its edge, as
  Stage 330 read it, is not the room.

  | Zoom | Samples | The tables as at 1x | The screen's edge as at 1x | Of the room at 1x |
  |---|---|---|---|---|
  | 2x | 11,280 | 11,280 | 7,050 | 4,230 |
  | 4x | 11,280 | 11,280 | 0 | 11,280 |

  At 2x most samples are past the room, where the edge's column and the room's endless plane agree. Of the 4,230 that
  are the room, the screen's edge got none right.
- `data/plays/pan.json` on the GPU, `LAB_SHOTS=$PWD/build/screenshots make pass-cost PLAY=data/plays/pan.json`: every
  moving picture holds 0 black pixels, as in Stage 330. In `pan-moving-left` and `pan-moving-past` the wall's ruling runs
  on past where the anchor held the room. Where no view has been it is sharp (these tables), and where the room's picture
  at 1x holds it, softer. The lines meet.
- `data/plays/shadow_pan.json` (Stage 331, the side screens: made by the same compose, they carry the tables too): every
  moving picture 0 black pixels, the ruling run on in both halves.
- `tools/pass_compile.py --write`: the resample pass grew from 6,798 to 6,871 instructions (written out 15,001 to 15,073).
  Every other pass is at its record's counts.
- `scene_file.hpp` (the fixtures' scenes) writes and reads the new members (`chem2sce7`).

## 5. Measured

- Making the eight tables: 0.50 to 0.68 ms of the frame the view rests in, zoomed (the M3 Pro, `lab_tests`). A frame
  whose tables are current spends 0.015 ms on the key.
- The buffer: the wall's table is 178 to 239 kB, the tables some 400 kB more. Both go up together where either changes.

## Open

- **Beyond one screen's extent past the edge**, a place reads its side's table past that table's own edge (its edge rows
  and columns, or the endless plane). At 4x a pan reaches it only after more than a screen's width in one move.
- **The room's picture at 1x is soft** zoomed in (Stage 330's Open). Where a view has shown the room the moving view
  shows that picture, not these tables, so the ruling there is fainter than the ruling the tables give beside it.
