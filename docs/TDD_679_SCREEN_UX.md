# TDD 679: the lab across the screen, its panels behind booknotes (Stage 679)

GAME_SPEC §13.1 (the screen), §13.18 (the element tree and the keyboard), §12.3 (the optical pass's size); the roadmap's
T-UI-1 (new), R-UI-1; the first of the user's four screen tracks (2026-12-21).

## 1. The user's words

From the user's tracks of 2026-12-21 (`~/Library/Caches/chem-game-v2/inbox/user-tracks-2026-12-21.md`), verbatim:

> Screen UX: The lab portion of the screen is tiny right now, I want it to cover almost all of the screen. The supply
> cabinet and outbox should be hidden by default, with a small booknote indication of their positions, when the cursor is
> over the booknotes, they should pop up and be available for interaction. When the cursor leaves them, they hide again.
> Same should be true for all panels on screen. There should be a debug view with the full details of stuff, but the
> current view where everything about the selected element is dumped in front of you shouldn't be usually available. A
> more summarizing view should be displayed HUD style, like the pouring bars, but that's the next track.

The layout, chosen from five mock-ups (`~/Library/Caches/chem-game-v2/wip/screen679/`, D and E), typed in Smooth's
session:

> I like the panel of B with the focus of A. One thing I want, instead of a box border, and actual thick white outline of
> the selected element complex, to signify it's in focus. The outline should be of the actual vessel, and the attached
> instruments and elements, not its bounding box.

The size (inbox question 154): "Go with A." The full lab at every pixel.

## 2. What the screen becomes

| | Today | After 679 |
|---|---|---|
| The room's view | 1150 x 696 px (`VIEWED`), 32 % of the screen | 1920 x 1016 px under the top band, 94 % |
| Supplies (the cabinet), Storage (the outbox), the trash | panels always shown, 240 and 300 px | behind booknotes on the left edge; open under the cursor, shut as it leaves |
| The readout (what is pointed at, in full) | a 520 px column on the right, always | in the debug view only; the summary (HUD) is the next track's |
| The tutorial's card, the notices, the notebook | over the readout's column, or over the bench | behind booknotes |
| The top bar | eleven buttons and the clock's slider | one band: the goals in a line and the clock; its other buttons behind a booknote |
| The element in focus | its name in the readout | a thick white outline round it and what is attached to it (§3) |

- **A booknote** is a small tab on the screen's edge with its panel's name (`goals`, `supplies`, `storage`, `notebook`,
  `clock`, and `tutorial`, `notices`, `menu`, as there are). The pointer over it opens its panel beside it, over the lab.
  The panel stays open while the pointer is over the booknote or the panel, and shuts once the pointer has left both.
  It opens and shuts without a jump (SM1, §5).
- **Carried over a booknote**, an item opens its panel: carried to Supplies it goes to Storage, carried to the trash
  it is put away, as today.
- **Pinned**: a click on a booknote keeps its panel open until clicked again. That serves a hand without a hover (a
  touch screen, a pen) and a player who wants a panel open.
- **What the hand takes out of a panel shuts it as the hand leaves the panel** (pinned, it stays): a supply taken from
  Supplies goes to the bench the cabinet covered; shut, it opens again only over its booknote. (First it shut at the
  press: a click's own release, on the same spot, then fell beside the bench, and a part went back in its drawer.)
- **The tutorial while the details are shut** (Dev, 2026-12-21): the details' booknote says the step ("step 3/7",
  "done" at its end), so a step passed is seen with the panel shut; the element tree keeps the tutorial's words (its
  card, its checks, why, its clock) as a live region is kept, at the booknote, nothing to press (`Ui::locate` finds
  none), the focus on one opening the details. The text player plays as a person: over a booknote, never opening one.
- **An opened circuit** (Stage 14) opens beside Supplies, over where Storage opens, while it is open (before, it opened
  over the outbox beside the cabinet: the two still side by side).
- **The debug view** (the top bar's "debug", as before): the details kept open at their place, the debug panel
  (§13.6) on the screen's left, no longer over them, the lab's middle clear between the two (where it first opened
  beside the details, it covered the bench's middle, the very thing selected to look inside). Supplies or Storage
  opened over it hides it while they are open. Nothing of the lab differs between the two views.
- **Where a panel is laid out.** Before, the cabinet and the outbox lay beyond the view's part of the screen, and the
  screen told a panel's point from the bench's by where it was. A panel opened over the full-screen view would have
  made that ambiguous (Storage opens over the bench's floor, where most vessels stand). So each panel is laid out,
  pressed and named in a space of its own past the screen's right edge, as the cabinet and the outbox were beyond the
  view; an open one is shown where it opens, in four places alone: a point of the pointer over it is moved into its
  space; the draw list's commands are moved onto the screen on their way to the host (a shut one's left out, a line to
  one ends at its booknote); `Ui::locate` and `Ui::elements` give its places on the screen (a shut one's: none); the
  pass's bodies of a panel move with it. The pass's one new rule: a pixel within an open panel is past the view, so the
  bench's bodies under it are not seen, in the GPU's pass and its truth alike (one source, `beyond_view`).

## 3. The element in focus

The chosen element (the selection, §13.1) is drawn with a thick white outline round its shape, not a box. The inbox
answered the two open details on the user's behalf (question 167, 2026-12-22), both as recommended, to be shown at the
look so the user can change them there:
1. The white line (4 px, 2 px off the glass) has a thin dark edge (1 px) outside it, so it shows against a white heap or
   the pale wall.
2. "Attached" is what stands in or on it and moves with it: what is on its mouth (a stopper, a balloon, a funnel), what
   stands in it (a probe, a thermometer, a tube), what it holds in its places, and theirs in turn (`complex_of`). What is
   joined to it only by a line (a tubing's other end, an electrode's meter, a part rigged to its controls, a monitor or a
   notice part watching it, a viewer's probe on it: `joined_to`) gets a thin line (1.5 px) of its own while the pointer
   is over the element. The burner under it is not attached: it does not move with it.

Built (`ui_booknotes.cpp`): the parts' shapes are filled on a mask of the screen's pixels about them (glassware by its
outside's profile row by row, `radius_outside`, upright; anything else, or a vessel tilted or turned over, by its drawn
rectangle), each pixel's distance from them found by a chamfer (3 and 4), and the ring's pixels sent as spans, one span
for the rows it repeats over (a beaker's sides: one each). It is made in the screen's pixels, as thick at any zoom, and
made again only when a part moves (`focus_rings`, by where each part is drawn). It fades in over 0.15 s of the screen's
own time as the choice changes, the last choice's out as long, the change taken at the frame it was made in
(`focus_follow`). What is in hand has none (the hand's own layer shows it). Its test (`test_booknotes.cpp`): a conical
flask's outline beside its foot and over its mouth, none at its box's top corners or over its glass, faded in and out;
with a balloon on its mouth, round the balloon too. The thin lines of what is joined are seen at the look: no test yet.

## 4. What it costs a frame

Measured before building (the inbox's condition (b); `wip/screen679/size/figures.md`; this Mac, M3 Pro, `make
pass-cost`, the view fitted to the experiment, each run twice, no game window open beside any run, every mark's picture
looked at). With the detail level held, the full lab costs about 1.3 to 1.5 times today's mean once a scene has
settled, and every mean stays under 8.33 ms:

| Held, settled (mean / 95th percentile, ms) | Full, 1920 x 1016 | Today, 1150 x 696 |
|---|---|---|
| A beaker boiling | 4.1 / 5.8 | 2.8 / 3.8 |
| Near the boil | 3.6 / 4.7 | 2.7 / 3.4 |
| Tubes in a bath, the view settling | 6.2 / 12.4 | 5.6 / 15.6 |
| Tubes in a bath, held still | 5.0 / 11.5 | 4.7 / 15.1 |

The first frames after a scene changes (a boil reached, the view moved) cost 15 to 25 ms for up to half a second at
every size, today's included; the game spreads them by its detail level, as today. Fewer pixels does not mend them.
Computing fewer pixels only for frames the game would otherwise miss is a stage of its own (T-GPU-3), not this one's.

The first probe of this (a bench moved without its view) drew an empty wall and its figures were void; every figure here
comes from runs whose pictures were looked at.

## 5. What must hold

- **The element tree and the keyboard reach all that hides** (the inbox's condition (c)). Every booknote is a tab in the
  tree, with its panel's state (open, shut, pinned); Tab reaches it; Enter or Space pins it open; the panel's elements
  are in the tree only while it is open, as a scrolled list's rows are. `tutorial:card` (Stage 685) stays in the tree
  whether its panel is open or not. Dev is told before any name or the tree's order changes.
- **One door for what is told of a vessel.** The words the screen says about a vessel (the debug view's readout, the
  tree's value, later the HUD and the widgets) come from one function, which the tree asks directly; the tree no
  longer reads the drawn text back (`headline`, Stage 686). Puzzles' secret vessels (a later stage) close that door.
  Built as `Ui::Impl::told_of` (ui_readout.cpp): a vessel's lines under its controls, a thermometer's and every item's
  whose readout its kind does not write; the readout draws them and the tree's value is its label and the first of
  them. An instrument's, a burner's and a stopper's readouts are their kinds' own and still read back (`headline`),
  until the HUD's track gives them a door of their own. A test holds the tree's value to what is drawn
  (`test_a11y.cpp`, by instruments and without, a thermometer's, a label's).
- **SM1.** A booknote's panel and the outline come and go over a few frames, never in one. The view's own move to the
  new size is no gesture.
- **The lab is as it was.** No digest of a session moves. The records of the screen move: every smooth record
  (`bench/smooth/`), the carry records, the O4 screenshots' record and the supplies' pictures. They are made again in
  one run at the stage's end, with the full SM1 walk (the user, 2026-12-21: one full walk a stage), their moves for the
  user's approval.
- **Room for what comes next**: the focused element's HUD (the next track) beside it; a vessel's widgets and its labels
  (a later stage) over it, readable without focus.

## 6. Found by the look (2026-12-21, the pictures in the GPU's pass)

- **The first view of an empty bench** (Stage 290, the user's word: "nothing placed, the room's middle at 2x") showed
  the wall above the bench: the room is now all of the screen, and its middle is the bench's no longer (it was, the
  old room the bench and a margin). The bench's middle at 2x now (`default_view`): the picture Stage 290 chose.
- **A panel's glass at 1x**: the bodies went to the pass as laid out unless the view was zoomed, so a panel's, in its
  own space, were drawn nowhere. Mapped onto the screen whenever a panel is open (`ui_compose.cpp`); the truth's test:
  a supply's glass in Supplies is seen.
- **The supplies' pictures** were made in the cabinet's own space, past the screen, where the pass draws nothing of
  the room behind the glass: dark glass. Made where Supplies opens now; the pictures' key's format 4 (the store
  shared by every worktree keys a picture by it and by the renderer's key, which reads the renderer's files alone: the
  same key would have kept the dark ones). Its test fails without the fix (a picture with no flask in it, or a dark one).
- Left as it was: the readout's own layout (its buttons over its first line), the selection's box (phase 4 replaces it).

## 7. Found by the gate (2026-12-22)

The commit gate's first run on the layout failed 72 entries of its third of the lab; what they found:

- **Storage's booknote** stood under Supplies' on the left edge, at y 378: a hand going from it to the outbox (y 760 and
  under, beside the bench's foot) left the panel's reach on the way and shut it. Each booknote is now a tab beside where
  its panel opens: Storage's at the outbox's top (y 768), the others at y 308.
- **The scripted hands** went straight to a thing in a shut panel, or pressed a booknote's thing before it was in hand
  and so opened the panel the thing was dragged over. Each goes as a hand goes now, and they share one way of doing it:
  `lab::drag` (the thing in hand first, then where it goes, by its booknote), the pupil's person (`Pupil::person`, its
  `reach`), the keys' pupil (Tab on round the ring, which holds every panel's, where a name is in a shut panel), a play's
  step (`Play::next`: its glide by the booknote and into the panel, a like share of the step's frames each leg, or by the
  top bar's empty part where an open panel covers it), and the tests' own hands (`tests/support/reach.hpp`:
  `reach::way_to` for a hand that glides, `reach::locate` for a test's click that jumps). A test that asks whether a thing
  is found asks it as a hand finds it; one that asks that it is not found asks the screen as it is.
- **What is held** stays in the tree where it is, though it came out of a panel shut since.
- **The tutorial's guide** outlined a thing in a shut panel where nothing is drawn: the panel's booknote stands for it
  now, the arrow from there.
- **The debug view** first opened beside the details, over the bench's middle: the very thing selected to look inside
  was under it. It opens on the screen's left now, the lab's middle clear between it and the details; Supplies or
  Storage opened over it hides it while they are open.
- **A report of five or more** put its "check" under the screen's foot (y 1133 for five): a press no hand can make (the
  tests pressed there). A row is 96 px apart under the card as before; where that would take "check" past the foot,
  closer (80 px at the least), and then begun higher, over the finished card's foot (six: from y 556).
- **Tests that count the screen's pixels or walls** (`test_work.cpp`, `test_kept_walls.cpp`) were set on a screen with
  the cabinet's glass always on it: Supplies is pinned open for them at the play's "settled", the scene they were set by.
  Tests that read the scene's bodies by place skip those in a panel's space (a supply's beaker is the tallest vessel).
- **A lone beaker fitted** to the room across the screen comes to the view's most, 4x (in the old room it came to less):
  there the pass's beam reads an iodine headspace's chord off the truth by up to 0.01 of the room's light at 450 nm
  (0.0013 at 1x). Any player could zoom to 4x before this stage: the renderer's, at that zoom (T-REN-ZOOM's), not the
  layout's. Its test (`test_iodine_lab.cpp`, Stage 382) reads the bench whole.
- **What is carried over an open panel** was laid out in that panel's own space and never brought onto the screen: it
  left the hand while over Supplies or Storage. The hand's point is brought onto the screen first (`at_view`).
- **A play's step to a cabinet's item** chose its way before the item was laid out (its tab shown, its row scrolled to),
  so it went straight, the panel shut, and pressed nothing (`data/plays/carried.json` took no bottle). The item is
  scrolled to first, then its way chosen by the panel it is laid out in.
- **The O12 tests' counts** (`test_kept.cpp`): their bench seen with Supplies shut holds 135 of the sampled pixels' beams
  (over 250 with the cabinet's glass); the tests whose play counts its held beams pin Supplies open from the start, and the
  one that dyes every body asks for over 100 read again (it was set at 500 with the cabinet's glass). The torn share of a
  carry shown two moves behind (`test_tear.cpp`) is 0.064 at the least on the new screen, over the 0.05 it is fired at.
- **A zoom about a fixed point** (`test_flocs_lab.cpp`) went black when the beaker moved: it zooms about the beaker found
  where it is (`item:beaker@0.5,1.0`), its liquid's floor read 1.46 at the most off the truth in double.

Found by CI's gate after main was merged (Stages 684, 682, 678; run 50964909301):

- **Two labs side by side** (the `*_ideal` experiments) put the details' booknote mid-screen, at x 904 of the left
  lab's half, its panel opening to its left. The person's hand went "into the panel beside it" by the screen's middle
  (x < 960: to the right), off the screen, and the panel shut before the button was pressed (freezing_ideal's "stir",
  combustion_ideal's "light", thermometer_ideal's "record"). Every hand (the person's, a play's `way_by_note`, the
  tests' `reach.hpp`) now steps into the panel on the side the thing it goes to is found.
- **A square the keys go to** (beer's spectrophotometer to `square:17,28`) lay at the zoomed view's left edge, under the
  Storage booknote: Enter pressed the booknote's place, not the bench's, and the strict tutorial refused the drop. The
  keys' focus on a square now brings it into the view where its middle is under a booknote or an open panel, as it did
  where its middle was past the view (`reveal`, Stage 290).
- **The census's thermometer** (`test_rekey.cpp`) creeps in 237 of 599 frames of its waiting (160 with Stage 445): the
  bench first seen at about twice its old size across the screen, its column twice the pixels a second. The bound is
  half the frames now (a third before).
- **The air over a vessel** (`data/plays/shimmer_vessel.json`, `test_rest.cpp`): its zoom to 8x came where the bent
  sight met no wall's line. It pans 200 px down first, as `shimmer.json` already does.
- **A heap seen through water** (`test_strata_lab.cpp`): its pixel is as bright as what the bent line of sight meets
  beyond it, 0.80 from the new eye (0.56 before), so its blue no longer stayed under the sludge's. What the test means
  holds: the band bluer for its red than the heap, and the heap's pixel grey.
- **A count of held beams** (`test_lean.cpp`) is 135 with Supplies shut: over 100 asked, as `test_kept.cpp`'s.
- **The Godot host's tests** pressed `item:flask`, `journal:keep` and the library's rows where `locate` found them: a
  shut panel's are on no screen now, so nothing was taken, no journal kept, and every test after it in the same run
  failed. `cg_ui_reveal` (`lab::bring_into_sight`) brings a name from behind its booknote as it scrolls one into sight;
  the tests' presses go by it, and a drop under the panel it came from goes by the top bar first, as a hand does.

## 7a. Found by the train (2026-12-23, game train 3e6eaa502)

The train's failures were 679's. Each was traced against main and fixed without touching a limit. Where a choice was
needed, the inbox chose for the user, provisionally.

- **first_year.1** ("yours is within it" not drawn): the entropy report's last item has chips that wrap to three rows, and
  they were laid over "check" and the verdict. An item now takes the rows its chips wrap to (`report_extra`). The rows
  before it and "check" move down by that much, and the pitch is still clamped to 80–96 px.
- **lay.10** (freezing_point seen close: no frame with a tube frozen through): the person's 22 gestures take 58.2 s on
  679 against 47.8 s on main. The difference is all travel to shut panels: stir and record through the Details
  booknote take 4.53 s each against 2.20 s, the predictions take +1.0 s and +1.3 s, each drag +0.34 s, and the notebook
  takes one click more. So the person reached step 10's wait at the play's minute, and the tubes had not frozen. This
  is a slower game by the user's own design, panels shut until hovered (inbox q472 A). The test gives the person 72 s;
  the census's play is as written. The controls a person uses most come near the item in the Controls/HUD track.
- **optics.12** (19 changed scenes where over 20 were wanted): traced float by float, the demo's content changes in the
  same 19 commands on main and on 679. On main, two more commands counted only by the renderer's own bookkeeping: a
  slight index move from the pour was still being taken up tile by tile (Stage 564's share, `STOOD_BASE+1.w`), and on
  679 it ends within the pour's own frames. Every scene is now scanned, 29 of 29 (inbox q480 C).
- **meniscus_stripe** (Stage 702, landed first): its region set where 679 shows the bottle's surface at the close mark:
  926,824,200,10. 35 of 2000 pixels are yellower, at most 100; 702's own layout measured 36. A region taken from the
  scene is Artifact's, after both.
- **pass_limits**: two checks read a play whose frames or places were laid out for the old screen.
  - *The lift in turns.* Traced pixel by pixel, nothing was missed. Lifted at once, the fresh traces all come in one
    frame, and the corrections begin the next frame, with that frame's budget unspent. In 8 turns, the turned tiles'
    fresh traces spend the whole budget until the last turn (scale 0 for six frames, no corrections). After that, a pixel
    whose beam goes one way asks an eighth of its want, and has a 16-band batch by its tile's draw: about one frame in 28
    at a scale of 0.07. The old play left the turns run 8 sampled frames after its last turn, where the lift at once had
    15. That was an unequal time, and on 679's larger bottle at 6x a few pixels lost the draw (3 visible, against 0).
    The turns run now has a play of its own (`data/plays/zoom_beaker_turns.json`): zoom_beaker held 432 frames more,
    the 7 sampled frames the lift at once had over it and one draw's expected wait (29). There it reaches 0, and the
    tolerance is as it was. The visible cost on 679's layout: after a lift taken in turns, a few pixels of a large
    vessel seen close take that much longer to reach their colour. Measured before choosing (inbox, 2026-12-23): a
    fresh pixel asking in full did not help (3 visible) and cost level 0 (13 to 25), so it was dropped. The user may
    instead want Stage 521's trade redesigned, a lift in turns that does not spend the whole budget.
  - *The glass seams* (Stage 517): the strip moved to where the seam between the first two tubes is now, 1380,700,110,6
    (1000,424 before, which is now in an empty part of the screen and asked no corrections).

## 8. The records

- **The carry record** (`bench/carry/carried.json`, `make carry-check`, this Mac, 2b240ab4b): ten marks worse, none
  better. The play now takes its bottle out of Supplies by its booknote, and the bench is seen at the new size, so more
  of the screen changes in each move. All frames: the share over another body 11.4 % (8.2 recorded). Before another
  bottle: worst share 10.3 % (7.7), over another 5.5 % (4.2), its worst 21.7 % (16.4), its jumps 10.2 % (7.4). The pour:
  7.5 % (5.9), over another 13.8 % (4.7). Set down: ghost at the most 8 pixels (2). To the pour: worst 8.1 % (6.0).
  Upright: worst 50 % (32.6, in a frame of 43 changed pixels). For the user's approval with the sign-off: it is
  another golden (CLAUDE.md, step 4).

## Phases

| Phase | What | State |
|---|---|---|
| 0 | Mock-ups, the user's pick, the frame cost at the full size, the size chosen | done |
| 1 | The layout: the view 1920 x 1016; the panels in spaces of their own, behind booknotes; the debug view | built; `test_booknotes.cpp`, the screen's tests green |
| 2 | Booknotes: hover, carry, pin, keys, the tree; plays reach behind them | built; the gate's finds (§7) fixed; every lab entry on the runners |
| 3 | One door for what is told of a vessel; the tree asks it | built (`told_of`); its test |
| 4 | The focus outline (the inbox's answers, question 167) | built; its test |
| 5 | The records made again with the full walk; docs; the sign-off | |
