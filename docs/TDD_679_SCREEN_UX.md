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
- **What the hand takes out of a panel shuts it** (pinned, it stays): a supply taken from Supplies goes to the bench
  the cabinet covered. Without this, a drop on the part of the bench under the open panel would put it back.
- **An opened circuit** (Stage 14) opens beside Supplies, over where Storage opens, while it is open (before, it opened
  over the outbox beside the cabinet: the two still side by side).
- **The debug view** (the top bar's "debug", as before): the details kept open at their place, the debug panel
  (§13.6) beside them, no longer over them. Nothing of the lab differs between the two views.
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

The chosen element (the selection, §13.1) is drawn with a thick white outline round its shape as the scene has it:
the vessel's own outline and those of what is attached to it, not a box. "Attached" is what holds, heats, closes or
stands in it: a stopper, a tube or a funnel in it, a probe in it, a clamp and its stand, a tripod and its gauze, the
burner under it, what is on its pan.

Asked of the user and not yet answered (2026-12-21):
1. A thin (2 px) dark edge outside the white, so the outline shows against a white heap or the white wall (recommended:
   yes; `W_outline.png`).
2. Whether the parts at a wire's other end (a monitor, an alarm) count as attached (drawn: no).

This phase is built last, after the answers.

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
- **SM1.** A booknote's panel and the outline come and go over a few frames, never in one. The view's own move to the
  new size is no gesture.
- **The lab is as it was.** No digest of a session moves. The records of the screen move: every smooth record
  (`bench/smooth/`), the carry records, the O4 screenshots' record and the supplies' pictures. They are made again in
  one run at the stage's end, with the full SM1 walk (the user, 2026-12-21: one full walk a stage), their moves for the
  user's approval.
- **Room for what comes next**: the focused element's HUD (the next track) beside it; a vessel's widgets and its labels
  (a later stage) over it, readable without focus.

## Phases

| Phase | What | State |
|---|---|---|
| 0 | Mock-ups, the user's pick, the frame cost at the full size, the size chosen | done |
| 1 | The layout: the view 1920 x 1016; the panels in spaces of their own, behind booknotes; the debug view | built; `test_booknotes.cpp`, the screen's tests green |
| 2 | Booknotes: hover, carry, pin, keys, the tree; plays reach behind them | built; every lab entry on the runners next (run/stage-679/376a682bb was before the last fixes) |
| 3 | One door for what is told of a vessel; the tree asks it | |
| 4 | The focus outline (after the user's two answers) | |
| 5 | The records made again with the full walk; docs; the sign-off | |
