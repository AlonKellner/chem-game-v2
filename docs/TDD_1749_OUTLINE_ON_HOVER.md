# Stage 1749 — a vessel is outlined while hovered, held, a pour target or stirred; its card only while hovered

The user, 2026-12-29: outline on hover, held and focus; the info card only while the pointer is over the vessel (GAME_SPEC §13.1 "In focus").

## Behaviour

- One shared hovered state (`Ui::Impl::hovered_item()`): the vessel `hud_hover` holds (after `HOVER_SWITCH_S`), or the keyboard's focus when keys are shown. The outline and the card both read it.
- `focus_targets()`: 1.0 for a chosen, held (a pour's tilted source too: its ring turns with the glass, `focus_part`), pour-target or stirred vessel; `HOVER_LEVEL` (0.55) for the hovered. At most two strengths. `focus_follow()` eases each level (SM1: nothing changes in one frame), so a hand crossing from one vessel to the next crossfades, never two at rest.
- `hud_items()`: only the hovered vessel's card. A chosen vessel has none while the pointer is away. Its knobs, which are on the card, go with it: a burner's knobs need a hover (the arc is a later stage).
- What a card says is untouched (Screen's S3 does that).

## Tests

New `test_hover_outline.cpp` (21 cases; the first 10 as follows): hover brings an outline of about 0.55 alpha and its card over 0.15 s by frames, away takes both; a shift-chosen vessel keeps a full outline without a card, the pointer back brings it; held: outlined, no card; crossfade vessel to vessel; keys' focus counts as hover; a vessel held is full and changes nothing in a frame when set down (a set-down vessel stands chosen, so it keeps its outline); a sweep over four vessels of the crowded bench never shows more than two outlines nor jumps one in a frame; at the least zoom the hovered vessel has its outline and card; at a close zoom its card only (no outline: its ring would be dear). A pour by hand between two beakers of the test's own bench: the target comes to a full outline over frames (none jumps by 100 or more) and eases away after, (the source, turned about its lip, is outlined with its turn (a ring made upright and turned as drawn); the case reads below the target's middle only and does not check the source). A stirred vessel is full with the pointer away and eases away when the stirring stops. A busy bench whose steps run on a thread, unwaited (frames are kept short before and after, the precondition): the pointer on a vessel brings its outline in, away takes it out, the level moving on every frame part way and no frame jumping; no frame is kept short while an outline moves (`at_rest()` counts it), and once it stands frames are kept again, waited for up to 4000 frames. The SM1 easing runs with the frame's own seconds every frame (`focus_follow(seconds)` in `Ui::frame`, and `at_rest()` counts `focus_moving()`), so the frames of a busy bench ease it as well (a frame kept short is made when nothing moves, and none is while an outline does).

Old tests ported. Each changed only how the card is brought up, with every check kept:

| test | what it checked | now |
|---|---|---|
| booknotes.18/19/21 (Stage 779 readings, burner knobs, layers card) | the card's readings, knobs, layers text | the pointer rests on the vessel (15 frames) instead of away; the layers case ends with the pointer on the glass, the pointer first away (the card goes, required), then on the glass: the card reads `in 2 layers` again |
| reference_body.14 | burner knob reachable | pointer rests on the burner |
| tables_front.12/13/17 | the sweep, SM1 on a busy bench, the card's side as the panel opens, hidden under the panel | pointer on the vessel (or keys on it: counts as hovered) while the panel is opened by keys |

Nothing was reachable only through a chosen vessel's card except a chosen burner's knobs, now reached by hovering it.

passes on base: booknotes: a burner chosen is turned by its card's knobs: pressed, the pointer carried round the knob's centre, gas and air follow it (Stage 779): ported: it brings its card up by resting the pointer on the vessel, which main also shows; it holds the same readings on both sides (the new law only stops showing a card without the pointer)


fails on base (it counts the outlines, which main does not draw): hover outline: at a person's pace, a pointer sweeping the crowded shelf: never more than two outlines at a frame, none jumps in a frame, and each vessel the pointer comes to from the clear bench is outlined at rest; the straight sweep along the shelf is held to a floor of 3 of 7 by the glass's near lines and 1 of 7 by the ring alone, not the aim (Stage 1749): the sweep holds the law against crowding and, for the straight sweep, two floors (3 of 7 with a card's near lines, 1 of 7 the ring alone)

passes on base: reference body: the tab covers the room: a burner card's knob and the tree's items under it are not the room's (Stage 1649): ported: it brings its card up by resting the pointer on the vessel, which main also shows; it holds the same readings on both sides (the new law only stops showing a card without the pointer)

passes on base: tables front: a chosen vessel hidden under the open panel shows no card out from behind it, and one beside it has its card clear of the panel (Stage 1714): ported: it brings its card up by resting the pointer on the vessel, which main also shows; it holds the same readings on both sides (the new law only stops showing a card without the pointer)

passes on base: tables front: a chosen vessel's card that changes its side as the panel opens and shuts slides there, no frame's jump (SM1) (Stage 1714): ported: it brings its card up by resting the pointer on the vessel, which main also shows; it holds the same readings on both sides (the new law only stops showing a card without the pointer)



passes on base: tables front: on a busy bench whose step outlasts a frame, its steps on a thread and unwaited, a card that changes its side slides there all the same, no frame's jump (SM1) (Stage 1714): ported: it brings its card up by resting the pointer on the vessel, which main also shows; it holds the same readings on both sides (the new law only stops showing a card without the pointer)

## How it is now

(The history of the mends is in git; this section says what the code does and what holds it.)

- **The ring follows the drawn glass.** It is cut from `seen()` turned back about the lip's pivot, so held, pressed, held-over, tilting, flipped and
  let-go vessels have it, and a pour's tilted source too. Its test reads the glass where the painter draws it (`Ui::optics()`), standing at two zooms,
  carried, held over, tilting past 30 degrees, let go and lifted by the keys; a side of the glass in the view is held to 3 to 9 px, a side past the view
  ends within 1 px of the view's edge.
- **One path.** A ring is made once for the whole box of its vessel (a mask and two chamfer passes: white, then the dark edge), upright and relative to the
  first part's corner, kept by its key (sizes and offsets, not place or turn), and drawn moved and turned: a rect when upright, a quadrilateral turned.
  A tilting source costs 0.005 ms a frame (95th percentile) instead of 3.1 ms (36.8 ms at 4x). A ring whose whole box is within the room's view is
  relative; past the view's edge, up to 2.5 million cells (`FOCUS_RELATIVE_CELLS`), one relative ring is made and cut as it is drawn; larger, it is made where drawn and cut to the view (VIEWED), as main did. Parts whose turned box lies wholly out of sight (a
  centrifuge's held tube at (-10000, -10000)) are left out (`focus_parts_in_sight`).
- **A ring too dear to build has no level.** `FOCUS_BUILD_CELLS` is 120 thousand cells of the vessel's whole box (`focus_cells`: uncut up to `FOCUS_RELATIVE_CELLS`, past that cut to the view) (about 2 ms on this Mac: 1.7 ms at 98
  thousand cells, 2.3 ms at 132 thousand). A hovered, held, poured-into or stirred vessel's level (`cheap()` in `focus_targets`) falls from full at 0.3 of
  the limit to 0 at it, so zooming in eases it away and out brings it back; nothing is skipped when drawn: the levels alone decide. A view that
  jumps (a fit, a fast wheel) lets such a level outlive the limit by up to 5 frames, each one a build while the view still moves: dearer for a moment,
  but nothing pops. A chosen vessel's ring is main's at any zoom (main also rebuilds it on a zoom), and a chosen one given up fades over 0.15 s at its
  cache's cost. A vessel seen very close has no outline on hover: its own row, `closeoutline`, for later. Counted by `Ui::focus_rings_made`: a vessel wholly
  in the view is not rebuilt by a carry, a tilt or a pan (1x and 2x). One past the edge, up to `FOCUS_RELATIVE_CELLS`, is kept as one relative ring and cut as drawn, so a pan should not rebuild it either (no test counts this: the build count is held only for a vessel wholly in the view); a larger one is made where drawn and rebuilt.
- **Levels ease** (SM1): 0.15 s, a level moves at most 1/9 a frame; the hover waits 0.2 s (0.35 s from the pointer's arrival to a standing outline).
  The joined line of a chosen vessel has its own level (`joined_level`), read by a test frame by frame: no step over 80 of 255, falling only on its way
  out, 0 at the end, no 255 exempt.
- **The pointer and the keys:** whichever moved last decides (`hovered_item()`). A key takes the outline and the card at once; the pointer takes them back
  as soon as it really moves. The pointer on a shown card hovers that card's item, so a burner's knob press finds it. The held vessel is outlined while the
  pour panel is open and while its command runs beside the frames (`alongside.drag`), painted at the panel's place (`alongside.over`).
- **Straight sweep along the shelf:** a vessel's card lies over the next and keeps the hover (Stage 779's `hud_hover_follow`), so a straight sweep outlines
  only 1 of 7 stops by the ring alone (read within 12 px of the glass, where a card's bar lines do not stand; the stop's own card is up at 0 to 1 of 7); the first reading, 30 px, counted a card's lines near the glass as well and gave 3 of 7. The test holds both floors, 3 of 7 and 1 of 7; the follow-up stage "a card
  must not take the hover from a vessel the pointer is on" mends it.
- **Tests:** `test_hover_outline.cpp` (21 cases), `test_tubing.cpp` (the old case as first mended, and one for the level), `test_threaded.cpp` (the pour
  panel's target, threaded), and the old tests ported.

passes on base: booknotes: a burner's card brought up by the keys has its knob pressed at once, before the hover's wait (Stage 1749): a guard, not a fail-first: the review's order (a press before the 0.2 s hover wait) could not be made to fail on the stage's code or on main; it holds that the knob answers at once on both.

passes on base: tubing ui: the thin line round what a chosen vessel's tubing joins comes in over frames from nothing, never at its ring's level in one frame; it goes the same way (Stage 1749, review of e8519e662): main's chosen vessel also draws a line to the far end that eases in by frames (no hover ring existed to jump); the test holds the same smoothness on both and fails on the stage's own earlier tip (169 of 255 in the first frame), which is the fault it was written for.

passes on base: hover outline: a centrifuge with a tube loaded in it has its chosen outline, at the whole view and at 4x (Stage 1749, review of 10c53caaf): a guard: main outlines a chosen vessel and cuts it to the view; the stage's round-6 design lost it and this holds it

passes on base: hover outline: a chosen vessel panned past the view's edge, and a tilted source at the edge, have rings cut to the room's view (Stage 1749, review of 10c53caaf): a guard: main cut every ring to the view; the round-6 design left the parts that do not turn together uncut and this holds it
