# Stage 1736: the pour bars' coloured rails and ranges (rail option A)

GAME_SPEC §13.26 (the stacked bars). The user, 2026-12-28: "The effective pouring range is whatever quantity can be poured without exceeding the
maximum volume marker of the target vessel ... green regions which pour within max markers, yellow regions which pour over the max markers, and red
regions which overflow. Regions without color are just strictly impossible"; "I like rail option A". Folds Stage 1683.

## After

- `lab/pour_range.hpp`: one pure function, `pour_range(held, into0, mark, spill_at, drop)`, in true mL poured: green up to the target's maximum
  mark (or its brim where it has none), yellow from there to the brim, red past it, none under the least (one drop) and past what the vessel in hand
  holds. Both holdings are fixed at the press. The rails, the lines' colour and the words all read it (`Region`).
- `paint_bar`: four rails, one per bar column, 6 px wide, a 2 px gap between strips, on the column's outer side (the mL bar's on its left, the layers'
  bar's on its right), each mapped through its own bar's y map and drawn at its bar's opacity (so 25 % while pouring). No green: no icons. The least
  is marked by one drop, the most green by three, beside the rail's outer side. The words stand 40 px further out for them.
- The pouring line takes the region of what stays, the target's line the region of what it will hold; the target's words say `N mL over the brim`
  (was `spills N mL`) and `, past its mark` past the maximum mark.
- From the first frame of the aim, waiting or pouring, with rails both lines take their region's colour (before: only once it poured, so a waiting aim over the mark drew a green pouring line and an amber target line in the middle of a yellow rail). The old GOOD / WARN / BAD colours stay only where there are no rails (the tap, a standing vessel, an aim outside the range). Main told waiting from pouring by the line's colour (GOOD green waiting, white-ish writing colour pouring) on the bars with a range; that is lost there, and the bars' own state tells it nowhere else but the lines' words. Cases: "pour rails: both lines take their region's colour as the aim waits ... / as it pours" (new, fail on the base).
- The words stay white; only the red colours them (`N mL over the brim`, red). The spec, the CHANGELOG and this TDD say so (the review found an earlier sentence saying the words take the region's colour). The "as it pours" case holds the aim until liquid has left the vessel poured from, and matches rails by their colour (a pour's veil cuts their alpha); the sweep requires rails on every pair of the bench. `bar_stack` keeps the rails' and drops' 40 px (`RAIL_PAD`) more of room each side, so a press near the screen's edge keeps its words (the review's major); the drop icons' dead "never nearer than 10 px" branch is gone (the green's height and both offsets are on one side, at least 12 px). Left as they are, for the next stages: the words' unit with the pointer on the layers' side ("N% of the air" loses "past its mark"), and the reaction signs and chips going with the bar in one frame. Gaps left, for the next stages: no test presses at each screen edge (the long warnings' words are clamped into the view, over the column's left rather than off the screen), the words' unit with the pointer on the layers' side ("N% of the air" loses "past its mark"), and the reaction signs and chips going with the bar in one frame.
- The hazard icons (the reaction signs, the label ring and the chips) are not drawn while a pour bar stands; they come back after.

**Why two bars' numbers may differ by a few percent.** A bar is linear in true mL, but each vessel's marks are printed with their own error (Stage 345,
`print_scale`; `marks_error` is 5 % for a beaker). One pour of p mL reads `p x scale` on the pouring vessel's marks and on the target's. The rails are in
true mL: the green ends where the target really reaches its maximum mark (its nominal volume over its own print scale), which the target's own marks
show a few percent off.

**What the red is.** The red begins at the glass's brim. Up to about 5 % more (15 mL on a 250 mL beaker) can stand above the brim, heaped by the
surface, before it runs over (`contents.cpp`, the edge over the brim), so a pour aimed in the first of the red may spill nothing. The red warns early and
never late. It is not claimed that the liquid spills from the red's start. (Stage B, queued: the red's start from the kernel's own edge over the brim.)

| Phase | What | Test | passes on base |
|---|---|---|---|
| 1 | the regions over 20000 random holdings: ordered, the colour is where the level ends; the mockup's example and its edges | `test_pour_range.cpp`, "pour range: ..." (2 cases) | no (new) |
| 2 | each of the four bars' rails on its outer side, unbroken, at most 2 px between strips, green lowest on the target and highest on the pouring bar | "pour rails: each of the four bars ..." | no |
| 3 | a real pour aimed 1.5 px inside each strip's ends spills nothing in the green and the yellow, spills at the red's end; the green ends and the yellow begins at the target's maximum mark's true volume (a target whose print is over 1.5 % off) | "pour rails: a real pour aimed ..." | no |
| 4 | no target line and no boundary line crosses a rail at any aim on either column | "pour rails: no line of the bars crosses a rail ..." | no |
| 5 | the sweep: every pair of a test tube, 50 and 2000 mL beakers, a conical flask, a bottle and a round flask (196 builds, a volumetric flask among them) at fit, 1x, 2x and 4x: strips in order and not over each other, their interior edges within 1.5 px of `pour_range`'s volumes by the bar's own map (92 edges), 1760 drops each against an end of a strip beside its rail, no word over a rail, no yellow where the target has no marks (56 builds); rails running off the screen's edge counted and printed (0 here) | "pour rails: every pair of seven vessels has its rails right at fit/1x/2x/4x" (four cases, 49 builds each, so no entry nears the 60 s budget) | no (new) |
| 6 | aimed at each edge of the mL rail, the target's line in the layers column stands at the layers rail's same edge within 1.5 px, four pairs | "pour rails: aimed at an edge of the mL rail ..." | no (new) |

The words `N mL over the brim` reword `spills N mL`: `test_ui.cpp`'s overflow case (a rewording; it is on the ask's list).

## Vessels with one mark, and with none

A one-mark vessel poured into (`Vessel::mark`: a volumetric flask, a pipette, a dropper) has its ring for its maximum mark (Judge, 2026-12-29: past the ring the solution is spoilt): green to the ring, yellow above it, "past its mark" in its words. The sweep has a 250 mL volumetric flask among its targets and finds its yellow edge where `pour_range` puts it.

A target with no mark at all (`Vessel::marks` empty and no ring: round flask, bell jar, test tube, foam cup, filter and separating funnels, crucibles, cuvette, thistle funnel, ultracentrifuge tube, sector cell, thermometer) has nothing to be "over": `pour_range` is given mark 0, so its green runs to the brim, there is no yellow, and its words never say "past its mark" (they did, from its nominal volume, before this stage). The sweep builds a test tube and a round flask as targets (56 builds) and finds no yellow on any of them.

## Why the sweep's limit is 1.5 px

A rail's end stands a pixel inside its bar's and the boundary between two strips has a pixel's half-gap each side, and the sweep reads the bar's height back from the rail itself (the screen shortens a bar to fit), so the edges it can compare are good to a pixel and a half, not a pixel.

## The layers column

The layers rails' edges are held without their map (`layer_y`): a real aim at each edge of the mL rail, and the target's line drawn in the layers column against the same edge of the layers' rail, within 1.5 px, on four pairs ("pour rails: aimed at an edge of the mL rail ...").
