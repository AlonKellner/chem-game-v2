# Stage 625: what a soot film costs a frame (R-GPU-5)

**Findings only** (the inbox, on the user's behalf, 2026-12-20, question 33): nothing in the game changes, to the bit.
Mixtures' close view at 6x had grown from 12.5 ms a frame to some 19 since Stage 568 measured it. This stage finds why and
records the fix it would take. Every time is on the M3 Pro, governed (a player's frames), the mean of 96 frames held in
`make census CLOSE=1`'s play (Stage 537), unless said.

| Phase | What | Status |
|---|---|---|
| 625.1 | Which land slowed the mixtures' close view | Done (§1): Stage 538, soot on glass |
| 625.2 | What of the soot costs it | Done (§2): its film's darkening traces every ray through it again |
| 625.3 | A film's darkness left out of what traces a ray again, tried | Dropped (§3): stale soot in traced pixels |
| 625.4 | A film held to 1/100 of lightness, tried | Dropped (§4): half the gain, pixels past 1 on the eye metric |
| 625.5 | Findings only | The inbox's answer, 2026-12-20 (§6); signed off by the inbox, on the user's behalf (2026-12-20; inbox request 37) |

## 1. Which land

The close census of ten heavy views on main with Stage 586 against Stage 573's numbers: the freezing mixture held at 6x
22 to 24 ms (573: 15.0), the mixtures 19.6 to 20.7 (573: 12.2). Each commit's tree built whole and timed by its own census
(the play and the tools are the same since 568), turn about:

| Tree | mixtures held 6x, ms | freezing_point held 6x, ms |
|---|---|---|
| Stage 568 (8b0445f4c) | 13.2, 12.5, 12.7 | 26.1, 22.1 |
| Stage 538 (8b0517353), the next land | 19.6 | |
| Stage 571 (bc57345c6) | 20.5 | |
| Stage 570 (5a8aeba29) | 20.8, 20.1 | |
| Stage 586 (3491ae13a) | 21.0, 23.1, 18.4, 18.7, 18.6 | 23.4, 24.0, 22.2 |

The freezing mixture is not slower: Stage 568's own tree gives the same through the census's play. Stage 573's 15.0 (on
568 too) came from a run this one does not repeat; the code did not change it. Stage 578's carry has no part: `LAB_NO_CARRY=1` on the same
build gives the same (freezing_point 22.6 and 23.1 against 22.2 and 22.7; mixtures 25.3 and 19.8 against 20.1 and 19.9).

## 2. What costs it

Mixtures' bath beaker stands over a burner whose collar is shut: a yellow flame, which since Stage 538 lays soot on the
glass over it (the notice "burner's yellow flame blackens ..."). The tutorial's clock runs at 10x, so the soot grows ten
times as fast as it would at 1x. The same play with the `burner.soot` knob off from its first frame (H13: "a yellow flame
lays no soot"), same build, turn about:

| View held | soot off | soot on |
|---|---|---|
| the fit | 2.6, 2.5 ms | 5.7, 6.1 ms |
| 2.4x | 8.1, 8.2 | 8.6, 8.7 |
| 6x | 12.4, 11.9 | 18.7, 18.9 |

The CPU's part is under 3 ms throughout; the rest is the GPU. With soot off, 6x is Stage 568's 12.5.

Why (`chem_tool study retrace` on the same play, every 12th pixel, a frame's mean):

| View held | traced again, off | on | corrections, off | on |
|---|---|---|---|---|
| the fit | 0.0 | 5.1 | 60.5 | 774.8 |
| 2.4x | 75.3 | 93.8 | 996 | 982 |
| 6x | 200.2 | 288.4 | 850 | 882 |

Every one traced again for its rows ("rows"): the beaker's content tag (lie 30) moved in 5 of the 60 frames held at the
fit and 6 of 96 at 6x. A coat's content tag is its whole block's hash (`optics_scene.cpp`, Stage 441), and its rings' change
is a zone of rows. Stage 538 draws a film anew when a ring's lightness has moved by `HELD_LIGHT` (1/200, half a unit of L*):
a film darkening at the 10x clock passes that some ten times a second. At each, every kept beam that crossed the zone is
traced again, and every body whose rays reach the beaker has its "look" (SET z) signed anew. A film turns no ray: only its
colour changed, but the record cannot tell that from a drop of dew that does.

## 3. Left out of the content tag, tried

A film's darkness (each ring's covered, stop and mean stop) taken into its tag only as whether it is there. On the CPU's
frames of `data/plays/soot.json` (Stage 538's: a beaker over a yellow flame three minutes) against main's, 32,400 pixels a
mark: 305 to 355 not the same bits, 19 to 36 over 1 on the eye metric, 1 or 2 visible, the worst 17.6 at the beaker's foot.
The lean pass reads a film at every frame (a pixel's key holds a layer's stop: `l.solid`), but a traced beam's colour takes
the film's stop when it is traced: kept, it keeps the soot as it was. Dropped.

## 4. Held to 1/100 of lightness, tried

`HELD_LIGHT` for a film doubled: the beaker's tag moved in 3 frames of 60 at the fit and 3 of 96 at 6x; traced again
at 6x 240 a frame (off 200, on 288), corrections at the fit 424. Half the extra work: by that, some 15.5 ms at 6x. The
soot play against main's: 204 to 303 not the same bits, 3 to 26 over 1, none visible, the worst 5.8. Pixels past 1 are a
change of the picture (the user's look); half of a gain that leaves 6x far over 8.33 ms. Dropped.

## 5. Lessons

- **A land moves the branch; the project's extension stays.** `make land` fast-forwards the branch to the train's merge.
  The Godot project kept the extension built before, while the census, `pass_times.py` and the plays were the merge's: at
  mixtures' 6x the GPU stopped ("timeout waiting for fence", every frame 2 s, five runs in a row) until `make native`.
  Told to the inbox for the dev cycle's backlog: a GPU run could refuse an extension older than its tree's native source.
- A tree of another commit runs its own `tools/census.py` and `pass_times.py` (which refuse another tree's project), built
  with `PICTURES=0` and `JOBS_EXT=6` (godot-cpp from the shared ccache): some 4 minutes a tree.
- `chem_tool study retrace --play` reads its file from the repository, and wants `--experiment` too.

## 6. Open, for a later attempt

**A film re-coloured, not traced again.** The fix that keeps the picture to the bit where nothing moved:

- A kept beam records the films it crossed (the coat's body, its ring's band, the path's slant: what `coat_crystals`'s
  film branch reads), not their stop; the colouring pass multiplies the film's transmission as it is now, as Stage 167's
  re-colour reads a set's rows as they are now.
- A film's change then signs its colour (as `colour_tag` does), not its content: no zone of rows, no "look" moved for the
  bodies behind it. A coat of drops or crystals, which turns rays, stays as it is.
- The lean pass's key (`q.key`'s `l.solid`) takes a film's part out, its colour read every frame already.
- Held by the pass's digest (class A where no film is on the bench) and the soot play against the truth (O4's eye metric).

Expected, from §2: mixtures at the fit 6 to 2.6 ms, at 6x 19 to 12 (still over 8.33: Stage 573's boil left there), and
any bench over a yellow flame at a fast clock by the same mechanism (only mixtures measured).
