# Stage 1710: a beaker's contents flip between dark and clear blue in one frame

Owner: Watch, by the Judge (2026-12-28). GAME_SPEC §12.3 (a layer is only a depth), §12.8, SM1. The walk's rows: quota steps
10 and 12 to 16, separate step 6 (walk 52258806897; TDD 1690 lists quota's as left standing).

## What was found: two causes, both in the drawing

The lab's own numbers are right on both sides of every flip.

1. **quota: the dew on the glass.** The beaker was boiled down and cooled, so there is dew on its glass, inside and out: a
   coat, a flat thing at its vessel's axis' plane. The frames either side of each flip hold the same contents, and the
   beaker's depth goes from exactly 0 to something else or back: it is lifted, let go, or set down (Stage 557 eases the
   depth, so the place is continuous). Since Stage 1616 a layer's flat things are met by depth against a body that stands
   off the plane. The dew then lay at the axis' plane, inside the beaker: a ray that ended in the crystals before it, or
   turned back at a rim, met none, and the foot was drawn clear and bright. At rest the dew is met where the line of
   sight meets the glass. That is the true picture: the near wall's dew is in front of what the ray does inside.
2. **separate: what is stirred up.** The typed pour runs in one command, 1.65 s of the lab's between two frames. In it the
   oxide goes from all stirred up (`suspended` 1) to all lying (0), and the vortex from its whole to none. The screen eases
   the liquid that left (Stage 666), the solids and the colour (Stage 764), but not these two: the next frame drew the
   beaker nearly full and clear. quota's step 12 has the same in small (0.55 to 0).

## The mend

- `lies_on(k, met, root)` (the pass) and `lies_on_of` (the reference): a print, a coat, a crack or soot (FORM w under
  nought) at the depth of a body the ray met is met on the line as it arrives, at any depth. A bar, a pan, a foot line are
  met as Stages 1616 and 1690 have it.
- `Flowing::Held`: where liquid is poured off at once, what it held up of its solids and its vortex are drawn from what was
  drawn then to the lab's own over `ARRIVE_S`, on the clock its level goes by (`held_left`). `hold_up` draws the share
  between: what is up as the view that holds more has it (sizes, flocs, by height), what lies as the one that holds less has
  it, less what is still up, off its top. So no grain is drawn twice. What is up goes with the liquid it is in, too (its
  share times the volume left): otherwise the last drops held it all, ever darker, and lost it in one frame.
- A second pour before the first's ease is over goes on from what is drawn, its level included (`drawn_ml`).
- Only a pour starts it: a stirring begun or ended by a command is the lab's, as before (`test_vortex.cpp`, Stage 32).
  Nothing where solids float.

No easing lies over a value that is wrong: cause 1 has none, and cause 2's value is the lab's, over the lab's time.

## The proof (`native/tests/game/test_flip_1710.cpp`, each failing on main's sources)

| test | main | this stage |
|---|---|---|
| a band on a beaker's glass over opaque crystals, 5 px off the plane against on it: pixels that differ, of 14, by the pass and by the truth | 14 | 0 |
| quota's own frames, steps 12 and 13: the beaker's foot at each of the 4 switches, on the eye metric (limit 4, half of what is visible) | 8.9 to 17.0 | 0.8 to 2.0 |
| separate's own frames, step 5: the largest share of what is held up that goes in one frame (limit 1/6) | all of it | 0.10 |
| a stirred beaker poured in one go, and in two, the second 6, 12 or 40 frames after the first: the largest step of what is held up, and of the vortex; and what is drawn at the end | all of it, all of it; the lab's | 0.105, 0.083; the lab's own, to the bit |

The second row reads the pass alone; the first reads the truth's new code too (TDD 1690 said no check did for its own).

The walks (`chem_tool smooth`): separate@6-6 holds SM1 (2741 frames walked). quota@12-16 (16352 frames walked): none of the
beaker's rows is left (main: up to 102.4 over 9 tiles). Four small ones are, each 5 or 6 samples of a tile against the
limit of 4, and none is this stage's:

- steps 13 and 14, a drop under the funnel's stem, there whole in the frame the typed pour begins (up to 48.0). It changes
  the same 54 pixels on main's sources; the beaker's row, larger in the same frames, stood in its place there.
- step 16, a flask (8.2) and a mark of the screen's (26.7): main's own rows.

## The shader's ratchet (tools/shader_budget.json, raised in the open)

`code_lines` 11062 to 11074, `functions` 502 to 503, `written_out:corner_step` 55678 to 55688, `relay_step` 71649 to 71659,
`step_pixel` 421669 to 421729: `lies_on` and its one use.

## Said, not mended here

- separate's step 5 says "the stirring keeps the powder up, and much of it goes with the liquid". By the spec (§13.4, a typed
  pour is decanted) none goes: all 0.951 g of the oxide stays in the beaker. The sentence is wrong, not the lab; told to
  the lessons' owner.
- The film is one flat thing for both walls: the far wall's dew is not seen through the liquid. As before.
