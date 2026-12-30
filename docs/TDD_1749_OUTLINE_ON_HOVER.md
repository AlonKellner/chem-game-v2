# Stage 1749 — a vessel is outlined while hovered, held, a pour target or stirred; its card only while hovered

The user, 2026-12-29: outline on hover, held and focus; the info card only while the pointer is over the vessel (GAME_SPEC §13.1 "In focus").

## Behaviour

- One shared hovered state (`Ui::Impl::hovered_item()`): the vessel `hud_hover` holds (after `HOVER_SWITCH_S`), or the keyboard's focus when keys are shown. The outline and the card both read it.
- `focus_targets()`: 1.0 for a chosen, held (a pour's tilted source too: its ring turns with the glass, `focus_part`), pour-target or stirred vessel; `HOVER_LEVEL` (0.55) for the hovered. At most two strengths. `focus_follow()` eases each level (SM1: nothing changes in one frame), so a hand crossing from one vessel to the next crossfades, never two at rest.
- `hud_items()`: only the hovered vessel's card. A chosen vessel has none while the pointer is away. Its knobs, which are on the card, go with it: a burner's knobs need a hover (the arc is a later stage).
- What a card says is untouched (Screen's S3 does that).

## Tests

New `test_hover_outline.cpp` (10 cases): hover brings an outline of about 0.55 alpha and its card over 0.15 s by frames, away takes both; a shift-chosen vessel keeps a full outline without a card, the pointer back brings it; held: outlined, no card; crossfade vessel to vessel; keys' focus counts as hover; a vessel held is full and changes nothing in a frame when set down (a set-down vessel stands chosen, so it keeps its outline); a sweep over four vessels of the crowded bench never shows more than two outlines nor jumps one in a frame; at the least and a close zoom the hovered vessel has its outline and card. A pour by hand between two beakers of the test's own bench: the target comes to a full outline over frames (none jumps by 100 or more) and eases away after, (the source, turned about its lip, is outlined with its turn (a ring made upright and turned as drawn); the case reads below the target's middle only and does not check the source). A stirred vessel is full with the pointer away and eases away when the stirring stops. A busy bench whose steps run on a thread, unwaited (frames are kept short before and after, the precondition): the pointer on a vessel brings its outline in, away takes it out, the level moving on every frame part way and no frame jumping; no frame is kept short while an outline moves (`at_rest()` counts it), and once it stands frames are kept again, waited for up to 4000 frames. The SM1 easing runs with the frame's own seconds every frame (`focus_follow(seconds)` in `Ui::frame`, and `at_rest()` counts `focus_moving()`), so the frames of a busy bench ease it as well (a frame kept short is made when nothing moves, and none is while an outline does).

Old tests ported. Each changed only how the card is brought up, with every check kept:

| test | what it checked | now |
|---|---|---|
| booknotes.18/19/21 (Stage 779 readings, burner knobs, layers card) | the card's readings, knobs, layers text | the pointer rests on the vessel (15 frames) instead of away; the layers case ends with the pointer on the glass, the pointer first away (the card goes, required), then on the glass: the card reads `in 2 layers` again |
| reference_body.14 | burner knob reachable | pointer rests on the burner |
| tables_front.12/13/17 | the sweep, SM1 on a busy bench, the card's side as the panel opens, hidden under the panel | pointer on the vessel (or keys on it: counts as hovered) while the panel is opened by keys |

Nothing was reachable only through a chosen vessel's card except a chosen burner's knobs, now reached by hovering it.

passes on base: booknotes: a burner chosen is turned by its card's knobs: pressed, the pointer carried round the knob's centre, gas and air follow it (Stage 779): ported: it brings its card up by resting the pointer on the vessel, which main also shows; it holds the same readings on both sides (the new law only stops showing a card without the pointer)


fails on base (it counts the outlines): hover outline: a pointer sweeping the crowded shelf outlines the vessel it is on, never more than two at a frame, and no outline jumps in a frame (Stage 1749): a guard: the hover outline is new but main never draws more than the chosen one, so the sweep holds the new law against crowding and passes by construction

passes on base: reference body: the tab covers the room: a burner card's knob and the tree's items under it are not the room's (Stage 1649): ported: it brings its card up by resting the pointer on the vessel, which main also shows; it holds the same readings on both sides (the new law only stops showing a card without the pointer)

passes on base: tables front: a chosen vessel hidden under the open panel shows no card out from behind it, and one beside it has its card clear of the panel (Stage 1714): ported: it brings its card up by resting the pointer on the vessel, which main also shows; it holds the same readings on both sides (the new law only stops showing a card without the pointer)

passes on base: tables front: a chosen vessel's card that changes its side as the panel opens and shuts slides there, no frame's jump (SM1) (Stage 1714): ported: it brings its card up by resting the pointer on the vessel, which main also shows; it holds the same readings on both sides (the new law only stops showing a card without the pointer)



passes on base: tables front: on a busy bench whose step outlasts a frame, its steps on a thread and unwaited, a card that changes its side slides there all the same, no frame's jump (SM1) (Stage 1714): ported: it brings its card up by resting the pointer on the vessel, which main also shows; it holds the same readings on both sides (the new law only stops showing a card without the pointer)

## The mend: where the outline stands

The ring was cut from the item's resting rectangle and fell back to a box once the vessel tilted or flipped. It is now cut from `seen()` (where the glass is drawn) turned back about the lip's pivot, so held, pressed, held-over, tilting and let-go vessels are outlined round their own shape. Test: "hover outline: where it stands" (neck narrower than body, hovered, carried, held over, pressed, let go). It fails on base: no outline exists there.

## The mend: a pour's tilted source, and the test from the optical scene

The source of a pour in the hand had no outline ("drawn by its own turn"); the user asked for one in every direct interaction, and a pour is one, so
`focus_targets()` now puts the held vessel at 1.0 whether it pours or not. The ring's test no longer reads the ring against itself: it reads the glass
where the painter draws it, from `Ui::optics()` (the body's upright rectangle turned by its own cosine and sine about its pivot, made by ui_compose.cpp, not
by `focus_part`), and holds each side of the ring to the glass within -1 to 9 px (the ring's gap and width, 6 px as read on a vessel standing still at two
zooms, with 3 px for the chamfer's rounding). States: standing at two zooms, carried, held over, tilting past 30 degrees (REQUIRE), let go, and lifted, moved
to three squares and set down by the keys. A tilted source is compared on its left and top sides only: the target's ring stands by its right and bottom.

Review mends (01983366c): GAME_SPEC §13.1 and the pour test's name no longer say the tilted source has no ring; the joined line (a tubing, lead, rig) of a chosen vessel
comes in at the eased level of its ring over 0.15 s (it jumped to full); the pointer on a shown card hovers that card's item, chosen or not, so a burner's knob
press finds it; the held vessel is outlined while the pour panel is open and while its command runs beside the frames (`alongside.drag`); the close-zoom test zooms
about the beaker and requires it on screen; the sweep requires an outline at each vessel the pointer comes to from the clear bench (the straight sweep along the shelf is counted and printed, not held: its older fault, the card of the first vessel keeping the hover, is on main too); an upright ring stands 3 to 9 px beyond the glass (a turned one -1 to 9).

## The ring's cost while a bottle tilts (review place 10, the Judge)

A turned part's ring was made again every frame (its angle and place change every frame, so its cache key never held): a mask and two chamfer passes over the
glass's box. Measured on this Mac (RelWithDebInfo, the two-beaker bench, a pour's 150 frames of pressing; `paint_focus_outline` alone, the 95th percentile):
whole view 3.1 ms, at 4x 36.8 ms (main: no ring, 0). Now a ring is made once for the part(s) as they stand upright with the first part's corner at the origin
(its key holds sizes and offsets, not place or turn) and kept; each span is moved and turned as it is drawn (a rect when upright, a quadrilateral turned):
whole view 0.004 ms, at 4x 0.005 ms (p95; the build itself, once, 1.6 ms at 4x). Parts that do not turn together are made as before, in the screen's pixels.
The held vessel carried across the bench no longer makes its ring again either. Tests read a turned ring's pieces as thin quadrilaterals as well as thin rects.

## Review mends (e8519e662)

The pour panel's source, while its command runs beside the frames, is painted at the panel's place (`alongside.over`); `focus_part` takes the same rule, so
its ring goes with it and none stands on its empty place on the bench (the threaded test counts white pieces there: 24 without the mend, none with it). Every
ring check in the optical-scene test asks the strongest white near the glass to be over 100 of 255 (a hover's 0.55 is 140), as the old checks did.

The joined line (a tubing's other end, a lead's meter, a rigged part) has a level of its own (`joined_level`), 0 up to 1 over FOCUS_FADE_S while its vessel
is chosen with the pointer on it, down when not, counted in `at_rest` with the outlines: it came in at its vessel's ring level in one frame (169 of 255 from a
hover, 255 from a hand's set down) before. `test_tubing.cpp` (a siphon's two beakers, hovered then chosen): the strongest piece about the far end is 0 before,
at most 80 in the first frame, steps at most 80 a frame, and reaches full (on the earlier code: 169 in the first frame). The hover sweep's rest check reads
each vessel's glass from the optical scene (strong, the pointer coming from the clear bench, no neighbour's card over it). A burner's card brought up by the keys
has its knob pressed at once: a guard test (it passes without a change: the review's order could not be made to fail; left as a guard).

passes on base: booknotes: a burner's card brought up by the keys has its knob pressed at once, before the hover's wait (Stage 1749): a guard, not a fail-first: the review's order (a press before the 0.2 s hover wait) could not be made to fail on the stage's code or on main; it holds that the knob answers at once on both.

passes on base: tubing ui: the thin line round what a chosen vessel's tubing joins comes in over frames from nothing, never at its ring's level in one frame; it goes the same way (Stage 1749, review of e8519e662): main's chosen vessel also draws a line to the far end that eases in by frames (no hover ring existed to jump); the test holds the same smoothness on both and fails on the stage's own earlier tip (169 of 255 in the first frame), which is the fault it was written for.

### Review of 98c717df6 (round 4), and of c80b0761e (round 5)

- A ring is one path: made once for the whole box of its vessel, upright and relative to the first part's corner, moved and turned as drawn and
  every span or turned quad cut to the room's view as it is drawn (main cut every ring to the view). Nothing is rebuilt by a carry, a tilt or a pan:
  a test counts the rings built at 1x and 16x (`Ui::focus_rings_made`). Only a zoom step builds one.
- Round 7 (the Judge's ruling, the cut): the coarse cell and its cap are gone. A ring is c80b0761e's: relative while its whole box is within the
  view, else absolute and cut to the room's view (VIEWED), as main did; parts out of sight (a centrifuge's held tube at (-10000, -10000)) are left out
  (`focus_parts_in_sight`). Where the mask after the cut would hold more than `FOCUS_BUILD_CELLS` (120 thousand cells, about 2 ms on this Mac: 1.7 ms at
  98 thousand, 2.3 ms at 132 thousand), a hovered or held vessel has no ring; its level eases to 0 and back (a ramp from 0.3 of the limit to it), so
  nothing pops while zooming. A chosen vessel's ring is main's at any zoom. The Judge's limit "no ring built while only carried, tilted or panned"
  holds for a vessel wholly in the view; one that runs past the edge is rebuilt there (2 ms at most). The close zooms are a row of their own (`closeoutline`):
  a vessel seen very close has no outline on hover. Tests: the centrifuge with a tube loaded (chosen) has its outline; at 4x the white and its dark edge stand
  on a straight side; zooming in on a hovered beaker by frames, no step over 32 of 255; rings cut to the view panned and tilted at the edge; the joined line's
  way out (`joined_level`, seen failing with the ease taken out: a step of 255, 0 frames); the build count with a real tilt and a pan that moves.
- The keys against the pointer: whichever moved last decides. A key that moves the focus takes the outline and the card at once; the pointer takes them
  back as soon as it really moves (not by lying still). A test walks both ways by frames.
- The joined line eases in from nothing (tubing case) and out by the same code (`joined_level`); the tubing case holds only that it is gone at the end,
  by `Ui::joined_level_most` frame by frame (a card's 255 lines cannot hide it).
- `ring_hugs_glass`: a side of the glass in the view is held to the gap (3 to 9 px upright), at least one side in the view is required in every state; a
  side past the view must end at its edge within 1 px (x 0, y 64, x 1920, y 1080); the ring stays within the view.

passes on base: hover outline: a centrifuge with a tube loaded in it has its chosen outline, at the whole view and at 4x (Stage 1749, review of 10c53caaf): a guard: main outlines a chosen vessel and cuts it to the view; the stage's round-6 design lost it and this holds it
passes on base: hover outline: a chosen vessel panned past the view's edge, and a tilted source at the edge, have rings cut to the room's view (Stage 1749, review of 10c53caaf): a guard: main cut every ring to the view; the round-6 design left the parts that do not turn together uncut and this holds it
