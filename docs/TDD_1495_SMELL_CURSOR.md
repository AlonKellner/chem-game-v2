# TDD 1495: the smell under the cursor (T-SMELL-7, cursor mode) — DRAFT, the plan

**Status: the plan, written 2026-12-25 for session Torch (the user gave it the smell track that day, through the Inbox).
Nothing is built: no code, record or digest moves.** The failing tests are written
(`native/tests/game/drafts/test_smell_cursor.cpp`) against a planned API (`native/tests/game/drafts/smell_card_planned.hpp`),
both **out of every build**: `lab_tests` globs `native/tests/game/*.cpp` (`native/CMakeLists.txt`, `LAB_TEST_SOURCES`), and
CMake makes a ctest entry of every `TEST_CASE` it finds there, so a file in that folder is built at once. The draft waits
one folder down; when the stage builds, the header becomes `native/game/include/lab/smell_card.hpp` (with its line in
`docs/ARCHITECTURE.md`'s map, which ctest `doc_test_names` asks for), its free `Ui` calls become `Ui` members, and the test
file moves up to `native/tests/game/`. The draft passed `c++ -std=c++20 -fsyntax-only` against main's headers.

Requirement: **R-SMELL-5** (`docs/roadmap/REQUIREMENTS.md`). Plan: `docs/roadmap/SMELL.md` §8 (T-SMELL-7) and §9.
Under it: Stage 684 (`data/smell/table.json`, `lab/smells.hpp`), Stage 813 (`lab/smell.hpp`, `Ui::gases_at`, `Ui::smell_at`).
Sharing the space near the cursor: Stage 1254 (name cards), Stage 1245 (HUD labels), Screen's coming Stage 1427 (HUD icon
rows above vessels). **Screen leads the group:** §4 is the placement proposed to it.

## 1. Goal

With cursor mode on, the airborne compounds in a disc under the cursor are averaged, and their smell is shown on a card
beside the cursor: the bands' glyph under its pleasantness' tint with the face over it, **its top words written beside the
glyph**, and its level in words. The same words go to the screen reader and are reached by the keyboard; a still version
serves a player who turns motion off. An odourless room shows nothing. The card never stacks with a name card or a HUD
label stack or icon row, and covers nothing it names.

## 2. The user's decisions this stage follows (`SMELL.md` §9; never asked again)

| # | Decision (quoted) | What it fixes here |
|---|---|---|
| R-SMELL-5 | "the airborne compounds averaged around the cursor (a radius of **1/20 to 1/25 of the screen's diagonal, scaled by the zoom**), their smell shown on a side panel" | the disc: 1/22.5 of 2202.9 px = **97.9 px** at 1x (88.1 to 110.1 the range), times the zoom |
| 3 | "True to the nose: strength by measured odour thresholds; **a gas with no odour shows nothing**; an irritant shows as pungency." | the strength is 813's `smell::Point::intensity`; an irritant's card says "pungent" (open question 6) |
| 4 | "**the intensity is the look's opacity**; the pleasantness has an element of its own" | the glyph's opacity is the strength shown; the face and tint are pleasantness' |
| 6 | "**The bands are the look**" | the glyph is the bands (`tools/smell/viz/bands.glsl`, `procedural.py: bands_at`) |
| 9 | "Mixtures are one blended look" | the glyph is 813's blended `Point::look` |
| 11 | "the intensity is 0 and the opacity should be 0 as well, making the smell layer **fully transparent, changing nothing about the lab visuals**" | no card, no disc: the draw list the same as with the mode off |
| 12 | "Smells are always as they are ... The strength shown is like the frame brightness, normalized to the max value if it's above a **standard room smell threshold**" | the strength shown: intensity over 0.33, held to 1 |
| 15 | "a slow blinking every couple of seconds opacity ... tint ... and **an emoji with the same color is displayed in the cursor mode**"; "**burnt orange** where unpleasant ... **light sky blue** where pleasant, darker against lighter"; "In the peak of the tint flash, I want the icon to flash as well, coming from invisible to visible and back again, reaching full opacity for a moment" | the tint: `procedural.py` FOUL (0.62, 0.32, 0.06), FAIR (0.60, 0.84, 1.00), NEUTRAL (0.62, 0.62, 0.60), PERIOD **3 s**, UP **1 s**, PEAK **0.4** × √abs(p); the face over the glyph, its opacity the pulse's |
| 16 | "shifting the bands in their two directions" | the drift: SPEEDS **0.11, 0.07** look units a second, carried (`moved`), never speed × clock |
| 18 | "The cursor's glyph is drawn at its panel's own size whatever the zoom." | the glyph is 96 px at every zoom; its edge a pixel wide |
| 19 | "smell animations should always fit the **host time**, and not be affected by the speedup or slowdown of the lab" | drift, pulse, face and the strength's easing go by the screen's own clock (`a11y_clock`, the host's frame seconds), not the lab's |
| 24 | "the standard room smell level **0.33**; the pulse and the drift as designed; the edge a pixel wide" | the numbers above |
| 31 | "A smell visualization should have the **top descriptor words written beside the visualization** in cursor mode ... Also, this should be considered in terms of accessibility." Accessibility: "**a readable size and contrast over any background; the same words to the screen reader and reachable by keyboard; nothing said by colour or by movement alone (a still version** for a player who turns motion off). **A borrowed smell ('like X') says so** in its words." Screen's proposal of 2026-12-21: "a card that follows the cursor (the glyph, the words, the strength), **flipped to the cursor's other side near an edge; a docked corner as the still, keyboard-reached form**; the one text style and backing all words over the scene will use; eased in and out; the words in the semantic tree" | §3 and §4 |
| 33 | "up to six words a row ... **Where a compound has no words the cursor says so.**" | `Smell::said()`'s "no words for it"; the card shows the first **3** (open question 2) |
| 29 | the table "loaded as a file beside the game ... **a build without it shows no smell**, as a neutral room does" | no table: no card (a test) |

Not decided anywhere, and so listed in §8: the mode's switch, the level's words, how many words, the glyph's drawing.
**Decision 31's layout** "waits for the user's pick of Screen's mock-ups": this plan takes Screen's proposal above as its
draft; Screen brings the mock-ups with §4.

## 3. The design

**The disc.** Centre: the pointer (`Ui::Impl::name_px`, `name_py`, set by `Ui::pointer`, `native/game/src/ui.cpp:620`),
or under the keyboard the focused item's mouth (below). Radius `disc_radius(zoom)` = 97.9 px × the view's zoom (the same
bench area at every zoom; `Ui::Impl::zoomed`, `vw` against `view_whole`, `ui_impl.hpp:1180`). Read by `Ui::smell_at(x, y,
r, smells)` (`ui.cpp:2410`, Stage 813: the room's fractions plus every mouth's share over the disc), once a frame, only
while the mode is on and the pointer is over the room (`ROOM`, `ui_impl.hpp:119`) and over no panel. Drawn as a thin
circle (1 px, INK at 35 % of the card's share) while the card is shown, so the player sees what is smelled.

**The strength shown** s = min(1, intensity / 0.33), eased toward its reading by the host's seconds (a first-order ease,
time constant 0.25 s, a design value) so that a pointer's sweep does not flash. Under `SHOWN_LEAST` (0.02) there is no card.

**The card** (300 px wide; its height by its lines, about 120 px), on an opaque plate (a name card's fill `0x2b2f36`, edge
`0x5a6270`; `ui_name_cards.cpp:31`), so its words read the same over any background:

```
+------------------------------------------------------------+
| +----------------+                                         |
| |~~~~bands~~~~(:(|  sharp, sweet, fruity       18 px, INK   |
| |~~~glyph 96px~~~|  like diethyl ether        (if borrowed) |
| |~~~~~~~~~~~~~~~~|  strong · unpleasant        14 px, DIM   |
| +----------------+  threshold guessed         (if guessed)  |
+------------------------------------------------------------+
     (: the face, 26 px, over the glyph's top right corner, the scale's colour
```

- *The glyph*: the blended look's 16 numbers drawn as bands at 96 x 96 px, its opacity the strength shown, moving by the
  drift, shifted by the tint at each pulse. How it is drawn is open question 1 (the draw list's images carry no alpha
  and are keyed by a hash that moves with every pixel; the host has no canvas shader and no GDScript to spare).
- *The face* (decision 15), in the scale's colour (`scale_colour`), over the glyph: its opacity the pulse's level, full at
  the pulse's top.
- *The words*, to the glyph's right on the same plate: the strongest smelled part's first 3 words (`Smell::words`), in one
  line, wrapped to two at most (the longest row's first three, "rotten cabbage, garlic, sulfurous", is 33 characters,
  about 300 px at 18 px: two lines at the card's width); "no words for it" where the row has none; "like X" under them
  where borrowed (`Smell::like`); the level and pleasantness in words under that; "threshold guessed" where
  `Smell::guessed()` (§8 "a guess or a borrowed smell said as one").
- *Its level in words*: VDI 3882 Part 1's seven odour intensity categories (to confirm at the source; §6): none, very weak,
  weak, distinct, strong, very strong, extremely strong, over the strength shown at the bounds 0.02, 0.10, 0.25, 0.50,
  0.75, 0.95 (design values), each kept until the strength is 0.02 past its bound (no flicker).
- *Pleasantness in words* too (nothing by colour alone): "unpleasant" under -0.2, "pleasant" over 0.2.

**Its states.** Off (the mode off, or nothing smelled: nothing drawn). Fading in over 0.15 s (a name card's `FADE_S`) once
the strength shown passes 0.02; shown; fading out, turned back from where it is (SM1, as `NameCard::share`). It follows the
pointer eased at most 1500 px/s (a HUD label's `SPEED`), so a side change slides, never jumps. Its words change by a
cross-fade (the old line out, the new in, 0.15 s) where the strongest part changes. While the pointer rests over a panel
or a name card is open or opening (§4), it fades out.

**The still version** (a setting, "motion: still"; none exists today, open question 4): no drift (the shift held), no pulse
(the tint at none), the face shown steadily at full opacity, the card's fades kept (a fade is not motion). The same words.

**The keyboard and the reader.** The tree gains `smell:card` (role Label, group "smell"): its label the drawn words' line,
its value the level and pleasantness as drawn, while the card is shown; one stop of Tab after the bench's items.
With the keyboard's focus on a vessel (`Ui::focus`, `focus_means`) the disc stands over its mouth (its located point raised
by the disc's radius) and the card is **docked** (decision 31's "docked corner as the still, keyboard-reached form"), its
words said once as the focus comes (`take_spoken`), as a reading is (Stage 273).

**The mode.** A switch for smell: off, cursor, overlay (T-SMELL-8 adds the overlay). Where it lives is open question 3.

**What reads the table.** Nothing in play reads `data/smell/table.json` yet (only `chem_tool smell`,
`native/hosts/headless/smell.cpp:39`). The stage adds `Ui::use_smells(table)` and a C API call taking the file's text
(the host reads it beside the game as Stage 478's tables are; absent: no smell, decision 29).

**Its cost.** C1 (SMELL.md §9 "What works means"): the native work under 0.3 ms a frame: one `smell_at` over a disc (813:
seven points), the placement over a handful of boxes, the glyph's drawing (open question 1).

## 4. Placement, proposed to Screen: three cards near the cursor

Who is near the cursor:

- **Name cards** (Stage 1254, `ui_name_cards.cpp:130-209` `open_card`): open after a 0.3 s rest on a *word* in a panel, the
  tutorial's card or `Ui::show_text`; placed beside the word on the side away from its panel (`to_left` by the panel's
  centre), clamped to the screen, `CARD_GAP` from it; one a level, a nested element card over the first.
- **HUD labels** (Stage 1245, `ui_labels.cpp:83-260` `follow_labels`): above each vessel's mouth, a stack tied by a line,
  clear of one another by `APART` 10 px (a stack goes up a tier), eased at 1500 px/s.
- **HUD icon rows** (Screen's Stage 1427, `docs/roadmap/PUZZLE_WALKTHROUGHS.md` "The HUD, not the picture": "above each
  vessel, a row of small icons that animate"; an icon "may glow, inside its own box only"). Its branch `stage-1427` has no
  commit yet (at main 5e6c022252); this proposal assumes the row is part of its vessel's stack (above the labels or
  between them and the mouth) and so one box with it.

**The rules** (the smell card yields; the others never move for it):

1. **The smell card is the room's, a name card the words'.** The smell card shows only while the pointer is over the
   room and over no panel, card or word; a name card opens from a word. So the two follow different pointers' places
   and never ask for the same frame, but for `Ui::show_text`'s words over the room: there the name card wins, the smell
   card fading out from the moment the rest begins (`name_resting` set) and back in when it is left.
2. **What names something is never covered.** The card's place is chosen clear, by `GAP` 12 px, of: every HUD stack's
   box (labels, their lines and the icon row, as `follow_labels` places them), every open or fading name card, the
   hovered item's drawn box (`seen(i)`), the focus outline, and the disc itself (what the card names).
3. **Sides in order:** East (right of the disc, centred on the cursor's height), West, NorthEast, NorthWest, SouthEast,
   SouthWest; the first that lies in the room (4 px margin) and meets nothing in rule 2. The side it has is kept while it
   stays free (no flip-flop); a change slides at 1500 px/s.
4. **None free: docked** in the room's bottom right corner (bottom left where the cursor is there), checked against rule 2
   too; the keyboard's and the still form's place (decision 31).
5. **SC1** (a new invariant, GAME_SPEC §18): every frame the smell card lies in the room and meets none of rule 2's boxes;
   its self-test lays a card over a stack, over the disc and past the edge.

A frame with all three (a vessel's stack and icon row, a name card open from a tutorial word, the smell card):

```
  y=64 +---------------------------------------------------------------------------------------+
       | [tutorial card: "...the {acetone} evaporates..."] +-----------------+                   |
       |                                                   | name card       |                   |
       |                                                   | acetone (CH3)2CO|                   |
       |                                                   +-----------------+                   |
       |              [T^][pH 7][g v]   <- 1427 icon row                                         |
       |              [ acetone     ]   <- 1245 labels                                           |
       |              [ 40 g        ]                                                            |
       |                    |                .-------.        +--------------------------------+ |
       |                    |              /     +   \  GAP  | [glyph](: sharp, sweet, fruity | |
       |                    |             |  disc r=98 |------| [96px ] strong . unpleasant    | |
       |                    |              \         /        +--------------------------------+ |
       |                 \______/           '-------'          smell card: East, clear of all    |
       |                 | beaker |   (plume rising)                                             |
       +---------------------------------------------------------------------------------------+
```

(Here the cursor is over the plume to the beaker's right: East is free. Over the beaker's own axis East would meet its
stack, and the card goes West or below.)

**Asked of Screen:** the HUD stack's box with its icon row, as `follow_labels` will hold it (a `Rect` a stack, readable by
the smell card); whether 1427's icons above a vessel can ever reach past the stack's box (a glow is "inside its own box");
and the mock-ups' layout pick decision 31 waits for.

## 5. Tests, their limits written now (`native/tests/game/drafts/test_smell_cursor.cpp`)

| Test | Limit |
|---|---|
| `smell cursor: at a person's pace, the pointer glides over an open beaker of acetone and away ...` | 8 px a frame at 60 Hz, a frame at a time; the share moves at most 1 / (0.15 × 60) + 1e-4 a frame; the card at most 1500 / 60 px a frame; the strength shown at most 0.02 a frame (813's SM-M2); shown: acetone's first 3 words, drawn, right of the glyph, inside the card; SC1 held; shown over it and gone after |
| `smell cursor: an odourless room shows nothing ...` | over a grid of 13 x 6 points: no card, share 0, the draw list's commands and text the same as with the mode off (N1 for the cursor); no table: nothing over the acetone either |
| `smell cursor: the words are read over the darkest and the lightest backgrounds ...` | WCAG 2.2: the words against the plate composited over black, white and grey at least **7:1** (1.4.6), the level's at least **4.5:1** (1.4.3); today's inks give 10.8 and 4.78; the self-test: a plate a quarter opaque over white fails; the plate and the words' ink as painted are those measured; the words at least 18 px |
| `smell cursor: the screen reader's words are the drawn words ...` | the tree's `smell:card` label equals the drawn line; its value holds the level; every word said is in the draw list's text; "like X" spoken; no element once the card is gone |
| `smell cursor: by the keyboard, Tab's focus on a vessel puts the disc over its mouth ...` | the disc within 1 px of the vessel's x, above it; docked; acetone's words; said once |
| `smell cursor: the still version holds the bands and the tint ...` | still: the shift unchanged and the tint's spread under 1e-9 over 4 s, the face at 1; moving: the drift a frame the same (1e-6) at speed 60 as at 1 (decision 19) |
| `smell cursor: the level in words, VDI 3882's categories ...` | at most 2 changes across a bound with a 0.005 wobble; a word for each level; pleasantness' words at ±0.2 |
| `smell cursor: placed beside the cursor clear of the HUD's label stacks ...` | the disc 2202.9 / 22.5 px (1e-3) and twice at 2x; East where free, not East where a stack is, West at the right edge, kept West while free, Docked when boxed in; SC1's self-test fires three ways |

The SM1 walks (`make sessions`' smooth walk) gain nothing until the mode is on in an experiment; the person-paced test
is the stage's SM1 check. GUT gains nothing: the host only hands in the table's text.

## 6. Data, with sources

| What | Value | Source |
|---|---|---|
| The smell rows, words, looks, thresholds, pleasantness | `data/smell/table.json` (1171 rows, 1170 with words, up to 7) | Stage 684, under CC BY-NC 4.0 (`data/smell/LICENSE.md`, `CREDITS.md`) |
| The standard room smell level | 0.33 | the user, decision 24 |
| The tint's colours, period, rise, peak; the drift's speeds | §2 rows 15, 16 | `tools/smell/smell/procedural.py` (Stage 639), the user's review (24) |
| The level's words | seven categories, "not perceptible" to "extremely strong" | VDI 3882 Part 1 (1992), *Olfactometry: determination of odour intensity* (to confirm at the source before it enters `data/` and `data/sources.json`; the bounds over the strength shown are design values) |
| Contrast | 7:1 and 4.5:1, WCAG 2.x relative luminance | W3C, WCAG 2.2, success criteria 1.4.3 and 1.4.6 |
| The disc's share of the diagonal | 1/22.5 (the middle of 1/20 to 1/25) | the user, R-SMELL-5 |

Design values (no source; said in the code as such): the card's sizes, `SHOWN_LEAST` 0.02, `HOLD` 0.02, the ease's
0.25 s, the pleasantness' words at ±0.2, 3 words shown.

## 7. Code map (main 5e6c022252)

| What | Where |
|---|---|
| The pointer on the screen; on the screen unzoomed | `native/game/src/ui_impl.hpp:995` (`name_px`, `name_py`), `:2786` (`screen_px`); set in `Ui::pointer`, `native/game/src/ui.cpp:620` and `ui_name_cards.cpp:135` |
| What is under the pointer | `Ui::Impl::item_at`, `ui_impl.hpp:3064`; a panel over the room: `Ui::covered`, `native/game/include/lab/ui.hpp:363` |
| The zoom | `Ui::Impl::zoomed`, `vw`, `sx`/`sy`, `ui_impl.hpp:1179-1183` |
| The smell at a point (813) | `lab::smell::point`, `of_air`, `Point`, SM-R1/N1/M1-M3 checks: `native/game/include/lab/smell.hpp`; `Ui::gases_at`, `Ui::smell_at`: `ui.hpp:649-651`, `ui.cpp:2370-2412`; its test `native/tests/game/test_gas_share.cpp:122` |
| The table | `lab::Smells`, `Smell::said()`, `like`, `guessed()`: `native/game/include/lab/smells.hpp`; read in play by nothing yet (`native/hosts/headless/smell.cpp:39` alone) |
| A card: placing, fading, painting | `ui_name_cards.cpp:130-209` (`open_card`: away from its panel, clamped), `:360-399` (`paint_name_cards`: plate `CARD_FILL`, edge, faded runs); `cards::share`, `FADE_S`, `check_NC1`: `lab/name_cards.hpp`; view `Ui::NameCardView`, `ui.hpp:416` |
| HUD labels apart | `ui_labels.cpp:83-260` (`follow_labels`: stacks placed level by level, `APART`, eased at `SPEED`), `:313` (`paint_labels`) |
| Paint order (the card goes after the name cards, before the focus) | `ui.cpp:1400-1405` |
| Text over any background: white edged black | `ui_paint.cpp:529-538` (`edged_text`, the pour bar's: the user's "white edged in black", `BAR_WRITING`/`BAR_EDGE`, `ui_impl.hpp:1599`); the plate: `ui_name_cards.cpp:31` |
| Inks | `INK`, `DIM`: `ui_impl.hpp:181`; `cards::INK`, `DIM`, `ACCENT`: `lab/name_cards.hpp:50` |
| The screen's own clock (the host's seconds) | `a11y_clock`, `ui_impl.hpp:2205`, advanced in `ui_a11y.cpp:1313` |
| The tree, the keyboard, what is said | `Ui::elements`, `ui_a11y.cpp:1743`; groups and Tab stops `ui_a11y.cpp:368`, `:414`; `a11y::Element`, `spoken`: `lab/a11y.hpp:19-32`; `Ui::focus`, `focus_means`, `take_spoken`: `ui.hpp:363-376` |
| The person-paced pattern | `native/tests/game/test_name_cards.cpp:32-60` (`Hand`: `pointer`, `frame`, `draw`, a view a frame), `:288`, `:357` |
| The draw list (no alpha in images, keyed by hash) | `lab::DrawCommand`, `DrawImage`, `DrawList`: `ui.hpp:35-61` |
| The bands, the tint, the face | `tools/smell/viz/bands.glsl`; `tools/smell/smell/procedural.py:149` (`bands_at`), `:271-344` (`moved`, `pulse`, `tinted`, `scale_colour`, `face_at`) |

## 8. Open questions

1. **How the glyph is drawn.** A 96 px picture a frame changes its hash every frame (a new texture a frame for the host);
   the draw list's images have no alpha. Proposed: the bands as rows of spans (48 rows of 2 px, each cut where the field
   crosses its level, the edge a span of the mixed colour): some 500 rectangles a frame, within C1 if measured so; the
   still version one picture. The alternative, a host shader, is T-SMELL-8's and costs GDScript the host lacks.
2. **How many words**: 3 proposed (beside a 96 px glyph at 18 px, two lines at most); the table has up to 7.
3. **The mode's switch**: a top-bar button (off, cursor; overlay later) and a key; off by default. Where it lives is the
   screen's: asked of Screen with §4.
4. **The still version's setting**: there is no "reduce motion" setting today. Proposed: one setting, "motion: still",
   read by the smell's layer first (and later by anything that moves by itself).
5. **A closed vessel under the cursor** (SMELL.md §11): its headspace is not in `gases_at`; proposed: not smelled.
6. **An irritant** (decision 3, "shows as pungency"): proposed, "pungent" as a word on the level line where
   `Point::irritant`, never added to the row's own words.
7. **VDI 3882's words** to be confirmed at the standard before the stage lands; English names as the standard's
   translation gives them.
8. **Decision 31's mock-up pick** is Screen's to bring; this plan's §4 is the proposal Screen reviews.

## 9. What the stage keeps

No record, digest or session moves: the smell's layer is in no record's digest (decision 19) and the mode is off by
default. ctest `doc_test_names`: the new header named in `docs/ARCHITECTURE.md`. The invariant SC1 enters GAME_SPEC §18
with its self-test.

## Addendum (2026-12-25, from Screen): decision 34's wait is over

Decision 34 paused T-SMELL-7 "for the user's pick of the screen's layout (31)". The user picked it on 2026-12-21 in
Screen's session (Stage 679): "I like the panel of B with the focus of A": panels behind booknotes and a thick
white outline of the focused vessel. Stage 679 built it; Stage 779 finishes the booknotes and the clock's menu. So
nothing more is asked of the user before building. The smell card's words are placed against 779's screen: the
booknotes at the screen's edges and the clock's pill and menu at the top right are kept clear like the HUD stacks
(rule 2 of §4). Stage 1427's icon-row box (Screen) is provisional until its mock-ups are signed.

### Stage 1427's icon row, as planned (Screen, 2026-12-25; provisional until its mock-ups are signed)

From docs/TDD_1427_HUD_ICONS.md §2 on stage-1427: recommended B, chips 24 px high, 4 px apart, centred on the vessel's
mouth, the row's foot 14 px above the mouth; four chips about 350 px wide, plus 28 px for Stage 1367's heat badge at
the row's end. Fallback A where two rows would meet: 24×24 tiles, four in 108 px. The row is the lowest tier over
the mouth, and Stage 1245's label stack begins above it. The box the smell card keeps 12 px clear of (rule 2 of §4)
is labels plus row: top at mouth.y − 14 − 24 − (labels' height), width max(row, labels), bottom at mouth.y − 14. Sizes
are screen pixels at every zoom, and the row follows a carried vessel; under the top bar it moves below the vessel
(1427 §2), and the box moves with it. SC1's self-test includes a vessel near the top bar.

### Stage 1427's icon block, as the user picked it (variant C; Screen, 2026-12-26) — replaces the row above

A two-by-two block, about 204 px wide with Stage 1367's heat badge and 48 px high, centred over the vessel's mouth, its
foot 14 px above the mouth, with the labels one tier above the block. Where two vessels' blocks would meet: A's tiles
(24 px high, four in 108 px). A carried vessel keeps C. The box the smell card keeps 12 px clear of is labels plus
block: bottom at mouth.y − 14, top at mouth.y − 14 − 48 − (labels' height) (or − 24 with A's tiles), width
max(block, labels). SC1's self-test covers C, the A fallback where two blocks meet, and a carried vessel.
