# TDD 1186: a drop's splash (Stage 1186)

GAME_SPEC §11 (Drops, A splash), §18 SM1, §20 `drop_splash`. Phase 3 of TDD 1087 (its §2.1 the design). The inbox's
answer to question 980, on the user's behalf: "measured shapes, declared, cheap"; "the splash lands at the very step the
liquid takes the drop. Its shape is set by the drop's Weber and Froude numbers ... precomputed and played like the
plumes." The screen alone: no kernel change, no record.

## 1. The shapes

`data/splash.json`, made by `tools/drop_splash.py`; each source and how it was read in docs/DATA_SOURCES.md, "A drop's
splash".

| part | shape | from |
|---|---|---|
| crater | a half ellipse, depth and half width against age | Bisighini et al. 2010's two equations (second-hand, Jain et al. 2019), solved for five falls, 1 to 20 cm; an extrapolation below their We and Fr |
| its closing | the same shapes back, in the time it opened | declared |
| ring | two crests: at the rim while it opens, then out at (4 g sigma / rho)^(1/4) | declared |
| jet | a cone with its drop on top, H/D against Fr, none under We 5; up and down as thrown, once the crater has closed | Iqbal et al. 2026 Fig. 4a from Fr 75; in proportion to Fr below (declared); We 5 Yamamoto et al. 2018 |
| size, time | twice the law's lengths; seen 0.18 s, fading over the last 0.07 s | declared |

A burette's 4.6 mm water drop fallen 5 cm (Fr 22, We 62), at the law's size: crater 6 mm deep and 14 mm wide at 21 ms,
closed at 43 ms, jet 1.1 mm. Such a drop is at the edge of splashing: measurements count no jet past half a diameter
under Fr 70, so the jet is small.

Not drawn: the trapped bubble and its fast jet, the crown, thrown droplets. The surface itself stays flat.

## 2. The screen

While a drop is in the air (1087's account of it, `ItemView::aloft`) the screen keeps what its splash needs: when it
left and how long it falls (so where and when it lands), its diameter, its speed g t, its capillary length and its
mask's colour. In the first frame it is gone from the air and its fall is over, the splash is drawn, its age the lab's
time since, the first frame's no younger than 1/120 s (the crater opens in under two frames). So it shows from the
frame the liquid takes the drop, whether or not the tap still drips. It is played in the lab's time; at clock speeds
where a whole fall passes between two frames there is no splash, as there is no falling drop.

Only onto a liquid (over 0.5 mL), no deeper than it, no wider than the glass. The colour is 1087's: the drop's liquid
at 3 times its absorbance, or a lens for a clear one; the crater's inside and the crests' feet are light, as air is.

**Cost.** No line of the pass or its shader. Each splash at most seven polygons of 3 to 13 points (the falling drop:
two of 18), on screen for about 11 frames; a plume costs 16 values of its grid and four mixes' sets in every pixel
under it. The maths per splash and frame is a table read and a few products.

## 3. Tests

- `native/tests/game/test_drop_splash.cpp`, person-paced, on the drop plumes' bench, read off the draw list alone: the
  tap opened by hand, shut as the first drop lands; a crater at the surface in that very frame, on the frames after,
  gone within 0.18 s, faded at its last; a copper sulfate drop and a clear one.
- `native/tests/game/test_drop_splash_model.cpp`: the table is the equations solved (solved again in the test); in
  steps of 0.1 ms no length changes by more than a twentieth of its most, and it ends at nothing seen (SM1). SM1's
  walk reads the pass's scene and does not see this overlay, as 1087's mask.

## 4. Evidence

`~/Library/Caches/chem-game-v2/evidence/stage-1186/`: a copper sulfate drop's and a clear drop's fall and splash, frame
by frame (the truth's picture with the draw list's polygons over it; `SPLASH_SHOTS=dir`).

## 5. Open

- For the user's look: the size (`times` 2) and the colour's strength.
- The crater's closing and the jet's timing have no source read; high-speed footage of a burette drop would settle both.

## 6. Where it stands (2026-12-24): held, not to be landed

The user found 1087's falling drop flat and cartoonish (the 3x tint, the outline, a jump in colour and size from the
hanging drop to the falling one and into the plume). That is fixed first, in Stage 1190, and a realism design goes to
the user before more is built. So this stage waits for that design's answer:

- **The colour model must change**: §2's colour is 1087's. The splash must use the fixed drop's (its liquid's real
  absorbance through its thickness, no flat tint, no outline); the dark rim and light inside of `paint_splashes` go.
- The shapes (§1), when a splash starts and how long it lasts (§2), and the tests' person-paced part are independent of
  the colour; the tint checks of the tests follow the new model.
- Not done: the look's judgement, a water drop on water in the strips, `make remote-check` of the whole tree, sign-off.

The last run of the splash's and the falling drop's tests (run/stage-1186/0720a7852,
https://github.com/AlonKellner/chem-game-v2/actions/runs/51584024664): **3 of the splash's 4 tests fail**; 1087's two
pass. The person-paced pair fails on main too (run/HEAD/d44756f48). Left so:

- **No crater is drawn** on the plume bench (no bowl at the surface; 1 px at most under it). Cause not looked for; the
  depth's clamp to the liquid under `lands_at`'s row is the first place.
- The clear drop's splash has hardly faded in its last frame drawn (alpha 0.46 of 0.51).
- The model test is wrong twice: its re-solving misses `tau_max` by rounding in some rows (depth 0), and it holds the
  depth within a fifth of D (Fr/3)^(1/4), where Fr 44 and 88 are 21 to 23 % under.
- The strips (`evidence/stage-1186/copper_sulfate.png`, `ethanol.png`) **do not read as a splash**: a tall thin spike,
  no crater, small ticks for the ring. The burette stands high on this bench, so the jet is far taller than a 5 cm
  fall's.
