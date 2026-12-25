# Stage 1357: a boiling two-layer beaker's front widens; its bubbles are drawn to its surface

The user, playing "Two liquids, layered" (`data/benches/layers.json`) on main with Stage 1192, the beaker on a burner
opened full (2026-12-25, by the inbox): "as I boil them, the diffusion gradient becomes a crisp line, which is very
unexpected, the most expected thing is for the gradient to grow larger as the two liquids diffuse more and more"; and
the boiling heard popping at the surface while no bubble drawn reaches it. The same drawing was the user's third finding
on the nickel crystals (Stage 1196's bench): "the bubbles texture stops before the top of the liquid". Their saves:
`native/tests/data/two_layers_boil_crisp.json` (the beaker after its layers were one), and the nickel's with the inbox.

## The tests, failing first (`native/tests/game/test_layers_boil_user.cpp`)

- **The front** (`layers boil front`): the user's procedure as their save's screen holds it (the burner taken 2.1 s in,
  under the beaker at 2.6 s, opened full at 6.4 s), played from the bench at a person's pace (frames of 1/60 s) for five
  minutes. The limits, set before it was read: while two layers stand, the front's half-width
  (`LayerView::front_mm`) falls by no more than 1e-6 mm a frame, and it is wider when they are last two than when the
  burner was lit. On main: 11,666 frames of two layers, 10,841 of them boiling; the front fell in 403 frames, from
  0.071 mm to nought, a sharp step, the first fall at frame 5522 (the boil's first bubbles). Now: 7,982 frames of two,
  7,157 boiling; it never falls, 0.071 mm to 0.560 mm, and then the two are one.
- **The surface** (`layers boil surface`): the user's save played on for a minute. The limit, set before it was read:
  where the sound hears the bubbles reach the surface (`bubbles_surface` while boiling, `ui_sound.cpp`), the picture's
  bubbles end there (the scene's `STEAM_VEC` height) within 0.002 cm of the view's depth. On main: short of it in all
  3,600 frames, by 1.04 cm at most. Now: in none.

## The front (the kernel, `src/strata.cpp`)

Stage 1192 had a boil's bubbles stir a column as a stirrer does: their work, `rho g V h`, joins the blend (Grenville and
Nienow's time, Linden's 0.2 on the interfaces), and with it they set `stirred_up`, Stage 909's rule for a stirred,
shaken or streamed column: "its layers are made again: no front stands in them", each front's age nought at the step's
end. A stirrer blends the bench's two layers into one in seconds, so its fronts are made again only while the two
vanish. A boil's bubbles blend them in minutes (the user's full valve: two layers for two minutes of boiling), and for
all of it the front stood a sharp step, made again each step: the crisp line.

Now `stirred_up` is a stirrer's, a shake's or a stream's alone. A boil's bubbles still blend the layers they rise
through, by the same work and the same law (the two still become one: Stage 1192's `layers boil mix`, one layer after
2.8 lab s of its save's boil), and each front ages on as two still layers' does: wider as it boils (D grows with the
temperature), its contrast falling as the blend brings the two together. No front is narrowed by them. Cells and
profiles (the user's rule): one profile on the link, no cell made.

Considered, not done: a front widened beyond its molecular diffusion by the bubbles' own eddies (a bubble column's axial
dispersion, Deckwer's `D_L = 0.678 d^1.4 u_G^0.3`, cm²/s) would need a variance of its own on the link, beside its age (an
age is a time, each species widening at its own D). Their mixing is the blend's, which brings the layers to one; the
front drawn between them widens as their molecules spread. Asked of the inbox with the sign-off.

## The bubbles' end (the lab, `lab_views.cpp`)

`bubbles::boil` follows the bubbles up the column's own depth (`f.depth_m`); where they reach it, `end_m` is that depth.
Stage 768 draws a boiling liquid swollen by its vapour (`ItemView::depth_cm`, its level as its liquid and its swell
stand together), and the sound has its bubbles burst at that surface (`steam_rise_m` from `depth_cm`). The picture's
bubbles ended at `bubbles_end_cm`, the unswollen depth: short of the drawn surface by the swell, a centimetre in a full
boil. Now `bubbles_end_cm`, where they reach the surface, is the swollen surface, which the picture and the sound both
read; short of it (condensing in a cooler layer) it is where they end, as before. GAME_SPEC §11 already said "its
bubbles up to its swollen surface".

## Records

Made on the runners (`make records`, after main's merge): one experiment moved, iodide_electrolysis, one reading beyond its
resolution (listed for the user): the beaker's conductivity at its fourth reading, 56,733.5 µS/cm to 56,734.7, the gas off
its electrodes now leaving the front between its layers to age (the reading Stage 1192 moved, from 56,734.7, back).
Every other record, the pace and the times as they were.

## Found

- The user's save is of after the layers were one (its screen's procedure ends 256 s in): the front's test plays the
  procedure from the bench instead.
