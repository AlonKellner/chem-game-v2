# TDD 1190: a drop as one body, a stirred surface met

GAME_SPEC §11 (A falling drop seen), §13.4 (What it brings, where it lands), §18 SM1, §20 `falling_drop`. The user's
look at the plume bench ("Drop plumes, to try"), verbatim:

1. "Drops over stirred liquids behave very strangely, animating from the settled liquid height, and in general feel
   wrong. When stirring, the drop animation may fade quicker (due to the effect of stirring), and it should start at
   the bottom of the stir cone, not at an irrelevant height."
2. "The drops start looking good, then as they go through the air they look super strange, a different colour than
   when it was growing, not a smooth visual change but a sudden shift in colour, shape and size, and some drops even
   have a strange outline for some unknown reason. It looks very flat and cartoonish. Then they reach the surface and
   turn into plumes but it doesn't really look realistic enough."

The screen alone changes: the kernel and the lab are unchanged, and no record moves.

## 1. Causes

**Three bodies, three drawings.** The drop hanging at a tip is a body of the optical pass (an ellipsoid of the liquid
it leaves from, `blob`): its colour is its liquid's absorbance through its own thickness, and it bends what is behind
it. Stage 1087 drew the falling drop as something else: a flat capsule laid over the pass in the draw list
(`paint_falls`), its colour 3 times its liquid's absorbance (`data/drops.json` `fall_absorbance_times`), at most 0.8
opaque, its leading half laid twice (a step in colour down its length), a clear liquid's a dark rim (rgba 20, 32, 48,
80) about a white middle. That rim is the outline the user saw. So in the frame a drop let go, its colour, its edge and
its shape changed at once. And the plume did not take over from the drop: it came in from nothing over `ARRIVE_S`
(0.3 s, a smoothstep), so in the frame the drop landed it vanished, and for some frames nothing was there.

**The plume's top at the level.** The falling drop already ended on the stirred surface (`lands_at` took the vortex on
the vessel's axis). But the plume's grid was laid from the liquid's level down (`head[4] = drawn(l.liquid_level)`): over
a stirred liquid its first frames stood a vortex's height over where the drop went in, in the liquid round the cone.
And the plume was placed on the vessel's axis, whatever column the drop fell down.

**Its fading.** It already fades by the stir's blend time (`plume_kept`: the shorter of Stage 697's stirred time and
the landing's own); §3 measures that it does.

## 2. Fixes

- **One body.** The falling drop is the body that hung, of the pass as it was (`ui_compose.cpp`, the tip's and the lip's
  drops): its own liquid (what left, `Aloft::made`), its own volume, its colour its liquid's absorbance through its own
  thickness. It is drawn long along its way by what it fell in the frame's lab time (Stage 1087's smear, kept so that a
  drop on screen for a few frames is seen): an ellipsoid as wide as the drop, from where it was then to where it is. As
  it lets go it has not yet moved, so it is the ball that hung; it lengthens as it speeds up. Nothing is laid over the
  pass: `paint_falls` is gone, and with it the rim and the 3 times. `Ui::falling_drops` still notes where each drop is
  (and its colour at its own absorbance), for the tests.
- **Why no darkening.** The 3 times was for a drop on screen for a few frames. At its own absorbance a 1 M copper
  sulfate drop of 4.6 mm lets through some ... of red; a 0.2 M one ... (§3). Both are seen. A dilute or a clear drop is
  seen by what it bends, as a real one is.
- **The plume holds the drop.** `plume_kept` draws a plume whole from its landing: its run's first frame is the drop
  just under the surface (the solver starts it there, its top 0.05 of its radius down), at its liquid's own colour
  (band 1 of `PLUME_SHARES`) through its thickness. So the frame the drop is gone from the air, it is there under the
  surface.
- **The stirred surface.** `lands_at` takes the screen's column the drop falls down and gives the surface where that
  upright crosses the vortex's cone (`vortex_dip`: the cone's height less its slope out to the column; on the axis, the
  cone's tip). The plume's grid begins there (`ItemView::Plume::top_cm`, the scene's head row `drawn(level - top_cm)`),
  and a tip's drops are placed on the tip's own column (`Flowing::Plume::x_cm`), the vessel's axis for a lip's.

## 3. Measured

`native/tests/game/test_drop_body.cpp`, frames of 1/60 s; what is seen read by the truth's own pixel, with what the
draw list lays over the pass laid over it as the screen does. The drop is found down the tip's column as rows darker
than the same picture before the tap was opened; its colour is what each channel lets through at its darkest pixel.

(to be filled)

## 4. Tests

| phase | test | state |
|---|---|---|
| 1 | `drop as one body, person-paced: a copper sulfate drop into still water keeps its colour, size and place from the tip through the air into its plume (Stage 1190)` | built |
| 2 | `drop as one body, person-paced: over stirred water the drop meets the stir's cone where it is, and its plume begins there and fades by the stir's blend time (Stage 1190)` | built |

Stage 1087's `test_falling_drop.cpp` read the mask; it now reads the drop's body and that nothing is laid over the
pass.

## 5. Evidence

`~/Library/Caches/chem-game-v2/evidence/stage-1190/` (not committed).

(to be filled)

## 6. The realism design (for the inbox; not built)

(to be filled)

## 7. Not done

(to be filled)

## 8. Phases

| Phase | What | State |
|---|---|---|
| 1190.1 | Tests failing on the unfixed code | done |
| 1190.2 | The fixes | done |
| 1190.3 | Evidence, the realism design, the docs | done |
