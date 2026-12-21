# Stage 651: the zoom track closed, what is left said plainly (T-REN-ZOOM-22)

Track T-REN-ZOOM (approved 2026-12-14) set out to hold a vessel seen close at 120 frames a second. It ends here (the Inbox,
on the user's behalf, 2026-12-21, question 86: the user defers deep renderer problems, as the FPS track stopped, question
38). Nothing in the game changes. This stage writes down what is built and what is left, so the user or another session can
take it up later. Every time here is on the M3 Pro, governed (`make pass-times ... GOVERNED=1`), a mark's mean (TDD 449).

| Phase | What | Status |
|---|---|---|
| 651.1 | What the track built, what is left | Done (§1, §2) |
| 651.2 | The roadmap's section and R-GPU-5 say it | Done |
| 651.3 | Findings only | Signed off by the inbox, on the user's behalf (2026-12-21; inbox request 92) |

## 1. Built (Stages 465 to 636)

The plan's stages, all built except the last two (rows ZOOM-6 and ZOOM-7):

- **The zoom measured, and the limits on a ray** (465, 484, 521): the user chose the limits by pictures, lifted while the
  frame holds.
- **One budget** (495): a frame's colouring, rays and corrections under the governor's one number.
- **Keys that do not follow the zoom** (496): what a vessel holds is drawn again only when it has moved visibly; a liquid's
  surface by a 16th of a pixel (O43). A grain in the vessel's own units was judged not needed and not built.
- **Arrivals in turns and a kept record a tile** (511, O44); a view at rest leaves still squares alone (550, O46).
- **What moves, read only where it moved**: a level (553, O48), a slight move (564), ice (568), a vessel that holds no
  liquid (636, O52).
- **A changed pixel's second colour by ratio** (622, O51).
- **Findings**: 517, 534, 537 (the census at 2.4x and 6x, `make census CLOSE=1`), 573, 590, 610, 634.

## 2. Left

**Views still over 8.33 ms held at 6x:**

- **The freezing mixture a minute in: about 19.5 ms**, 15.7 at 20 s (TDD 634, 636). About 13 ms is the full pass:
  the bath's own vortex, its ice fronts and its brine creep under some 200,000 pixels at every step (TDD 573 §1).
- **The mixtures: 19.6 to 20.7 ms.** The cost is Stage 538's soot on glass (TDD 625), which belongs to the FPS track, not
  to this one.

**Fizz** held at 6x is 7.8 ms since Stage 622, under the line.

**What would take these further.** Each is a deep renderer change or a physics change, and none is started:

1. **A record of the bodies a beam met** (TDD 573 §3): a pixel retraced only where a body its rays met has moved, not
   wherever its rows were drawn again. It would spare 15 to 25 % of what is retraced, too little to reach 8.33 ms alone
   (the Inbox, request 55).
2. **The slurry's physics** (TDD 573 §4, §6): ice in the brine damping the vortex, so it no longer grows and is
   redrawn. It was built and measured (16.6 ms), then taken out, left for a physics stage (code at 22ffe4662).
3. **ZOOM-6, a one-way beam's colour by a table** of its liquid against its chord. This is only worth doing if colouring
   grows past its millisecond again.
4. **ZOOM-7, render scale with a spatial upscaler** (T-GPU-3). This is the one change bounded by construction and the
   most likely to reach 8.33 ms for the bath. It needs the 1080p constants re-plumbed through the view transform.

The one optimisation the user refuses stays refused: `LAB_MEMBERS_BENT=0` (Stage 465, the user).
