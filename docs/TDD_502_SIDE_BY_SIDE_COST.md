# TDD 502: a pair side by side drawn at its frame's cost

Stage 502 (GAME_SPEC §12, §13.20; R-GPU-5, the 8.33 ms frame; the user's goal of 2026-12-08, "120 fps if possible").
The next heaviest mark after Stage 494: freezing_ideal's waiting, and the other experiments shown beside their ideal
lab (thermometer_ideal, combustion_ideal).

| Phase | What | Status |
|---|---|---|
| 502.1 | The census's heaviest marks on main after Stages 494 and 495 | Done (§1) |
| 502.2 | The cause: the CPU, not the passes (§2) | Done |
| 502.3 | Composing: the room painted once a view; kept, what a frame worked out again (§3) | Done |
| 502.4 | The host: no wait for the steps, texts kept, the halves' cost counted (§4) | Done |
| 502.5 | The A/B, a player's frames (§5) | Done |
| 502.6 | The user's look | Signed off (2026-12-15) |

## 1. The census

`tools/census.py --seconds 60`, a player's mean frame in the waiting (the governor on, M3 Pro), on Stages 494 and 495:
freezing_ideal 13.5 ms, thermometer_ideal 10.2, freezing_point 8.82, boiling_point 8.77, bell_jar 7.67, fizz 7.42,
siphon 7.20. The two heaviest are the two that show a pair side by side (Stage 301).

## 2. The cause

The two halves' passes are small: some 6.3 ms each waited for, at a quarter of the screen's pixels. A stack sampler on
a governed run (a frame about 16.4 ms under it, the main thread some 95 % busy):

| What | Share | A frame |
|---|---|---|
| The two halves' composing and passes asked for (`side_optics_frame`) | 50 % | 8 ms |
| Painting the two screens (half of it in the font's `draw_string`) | 22 % | 3.6 ms |
| `side_screen` waiting for the lab's steps (`collect`) | 19 % | 3 ms |

None of it was in the census's CPU parts, nor in what the governor is told: the host timed only its own screen's.
`chem_tool study compose` (Stage 312) did not see it either: a pair's own screen composes nothing. It composes the two
side screens now, while they are shown.

## 3. Composing

`chem_tool study compose` on freezing_ideal's play, both halves, the waiting's frames:

| | Instructions a frame | Mean |
|---|---|---|
| Before | 57 M | 7.2 ms |
| The room painted once a view | 46 M | 5.8 ms |
| A wet powder's row kept; a suspended grain's scattering kept; a large grain's size held | some 31 M | 4 ms |
| The width a glass has for what stands in it kept | 30 M | 3.5 ms |

(The times on a machine at work, the colour reader's 2 ms by the clock among them; the instructions are the measure.)

- **The room.** The wall behind glass is read from the draw list's first part. `room_now` painted the whole screen for
  it, every label, button and panel, once a scale: two whole paints a half, three while zoomed, thrown away.
  `paint_under` is that first part alone, once a view, in a list of its own: the list a host was last given stands.
- **A wet powder's row** (Stage 457) was worked out at 401 wavelengths for each solid at every frame: `mie::wet_row`
  keeps it by the row's own values, its grain's step of size and its medium's step of index. The same bits.
- **A suspended grain's extinction** asked Mie's series of its exact size at every frame. Freezing_ideal's ice grows to
  4 mm: a size parameter of 31,000, 35,000 terms, 0.6 ms. Its inputs change once in some eight calls
  (5,358 calls, 629 different): `mie::sphere_kept`. The same bits.
- **A large grain's size.** A step of size (a 200th) asked the series at 22 wavelengths in the liquid and in air, some
  20 ms at 4 mm: a growing crystal's long frames. Past a millimetre light goes through a grain as rays, and what it
  turns aside over its shadow hardly follows its size. The ratio of in-liquid to in-air at a 1 mm grain against a
  4.1 mm one, as a powder's reflectance (of 0.2 to 0.95):

  | Index | In water (1.333) | In 1.380 |
  |---|---|---|
  | 1.31 (ice) | 0.0034 | 0.0024 |
  | 1.45 | 0.0045 | 0.0140 |
  | 1.55 | 0.0024 | 0.0025 |
  | 1.76 | 0.0014 | 0.0027 |
  | 2.40 | 0.0008 | 0.0004 |

  `mie::RAYS_UM`, 1 mm: a larger grain scatters as one of it (class B: the picture moves by less than is seen). Its
  scattering in air is kept apart from that in its liquid, which alone changes as a liquid does.
  Beside Stage 490 (landed ahead of this one; ice's absorption and its air bubbles), the millimetre is its surface's
  scattering alone: what a grain takes in, and what its bubbles turn aside, are of its own size.
- **What stands in a glass** (Stage 382) was placed by its clearance at 33 heights, each a bisection along the wall,
  wherever its place was asked: 14 % of composing. The two glasses' alone: `clear_inside` keeps it.

**Tried and taken out: the halves' colour reading in turns.** Each half's colour reader has a millisecond a frame; a
frame each in turns would halve it. What a cooling beaker's reader looks through changes every 280 ms, and it barely
finishes between two changes with its whole millisecond: with half its rays the colour was never named ("reading" for
good, 400 frames). Left as it was.

## 4. The host

- `Ui::side_screen` collected the lab's steps first (Stage 250, two replays' screens, each a lab of its own). A pair's
  halves are painted and composed of the view, which stands until they are done (Stage 164), as one screen is: no wait.
  The steps go on meanwhile, past their budget while nobody asks: the pair's labs get more of them. Two replays wait as
  before.
- Godot's font keeps the last 128 texts it shaped. One screen's fit; two screens' do not, and each text was shaped
  again at every frame. 2,048 now.
- The halves' composing, passes and painting are in the host's CPU parts: what the census prints, and what the
  governor is told of a frame (it had the numbers of the last frame before the pair was shown).

## 5. The A/B

The stage's build against its base (651d7762d), turn about, three turns, the machine at other sessions' work (M3 Pro);
each mark's mean frame, ms, the mean of the turns and each turn:

| Play, mark | Governor on, base | New | Governor off, base | New |
|---|---|---|---|---|
| freezing_ideal, waiting | **13.3** (13.8, 12.1, 14.0) | **7.7** (8.5, 6.2, 8.4) | 13.8 | 7.5 |
| freezing_ideal, acting | 7.4 | 6.6 | 7.5 | 5.8 |
| thermometer_ideal, waiting | **10.6** (10.4, 10.5, 11.0) | **8.4** (8.5, 7.9, 8.8) | 10.5 | 7.2 |
| thermometer_ideal, acting | 7.3 | 6.0 | 6.7 | 5.7 |
| freezing_point, waiting | **9.6** (9.6, 9.4, 9.8) | **6.8** (8.0, 6.2, 6.2) | 9.3 | 6.6 |
| freezing_point, acting | 7.2 | 4.2 | 6.6 | 4.9 |

Every turn's waiting is shorter than its base's. Several of the new build's marks stand at 8.3 ms, the display's own
120 a second, which a window is at times held to: there the frame was ready sooner than its number says.
freezing_point is one screen: what it gains is §3's, its ice as large as freezing_ideal's.

## 6. Tests

- `test_mie.cpp`: what is kept is what is worked out, bit for bit, another table's row in the same memory its own; a
  grain past `RAYS_UM` as one of it, its powder's reflectance within 0.01 of the series at its own size.
- `test_threaded.cpp`: a pair side by side painted and composed while its steps run waits for none (`Ui::waits`), each
  half the scene and the text an unthreaded screen shows.
- As they stood: `shadow sides: a half draws what one screen draws of its lab` (Stage 301), the compose test of every
  answer kept (Stage 312).

## 7. Open

- The colour reader's 2 ms a frame for a pair.
- Each screen is painted twice a frame by the host (what is under its pass, what is over it), each a whole list made.
