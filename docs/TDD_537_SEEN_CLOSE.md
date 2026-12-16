# Stage 537: every experiment seen close (T-REN-ZOOM-11)

The zoom's stages were built and timed on one bench, Le Chatelier's tubes in their bath. This one zooms into what a person
sees in every experiment, finds the views that miss a 120 Hz display's 8.33 ms, and mends what most of them share. All times
are on the M3 Pro, the governor on unless said.

| Phase | What | Status |
|---|---|---|
| 537.1 | A census of every experiment seen close (`make census CLOSE=1`) | Done (§1) |
| 537.2 | The worst views by pass, and why their beams are traced again | Done (§2) |
| 537.3 | A layered liquid's index runs on by shares of its own | Built (§3) |
| 537.4 | What moved is traced again by tiles, in eight frames at most | Built (§3) |
| 537.5 | A liquid's index drawn as it was until it moves a ray visibly | Built (§3) |
| 537.6 | A pixel's bubbles read in the lanes that reach it | Built (§3) |
| 537.7 | An even part of a column is one band however many layers hold it | Built (§3) |
| 537.8 | Timed again | |
| 537.9 | The user's look | |

## 1. The census

`data/plays/census_close.json`: an experiment opened, its tutorial played at a person's pace for 60 s and on until the person
next waits on the lab, then the view brought from the fit to 2.4 and to 6 times closer about the busiest vessel (the one with
the most vessels standing in it, then the most in it). `tools/census.py --close` plays it for every experiment and ranks them.

80 experiments, the mean frame with the view held, on main with Stage 534:

| View | Median | Worst | Over 8.33 ms | Over 16.7 ms |
|---|---|---|---|---|
| the fit | 3.7 ms | 8.3 | none | none |
| 2.4x | 4.2 ms | 22.7 | 8 | 2 |
| 6x | 6.0 ms | 49.4 | 21 | 4 |

The heaviest at 6x (ms): freezing_point 49.4, divider 32.6, freezing_ideal 29.9, boiling_point 22.4, ammine 16.3, mixtures
15.8, mountain 15.1, charles 14.2, dumas 14.0, rate 13.7, alum 13.5, fizz 10.6, lechatelier 10.4. Nearly all stand at the
governor's lowest budget with every limit on the rays in place: it has nothing left to give up.

## 2. What they spend it on

Each pass waited for (`make pass-times`), held at 6x, ms a frame:

| View | screen | corners | lean | full | all |
|---|---|---|---|---|---|
| divider | 1.5 | 0.7 | 9.2 | 24.2 | 37.0 |
| boiling_point | 5.1 | 0.7 | 5.3 | 14.2 | 27.4 |
| mixtures | 12.8 | 2.1 | 8.5 | 7.0 | 33.5 |
| ammine | 1.8 | 1.0 | 4.2 | 9.6 | 18.4 |
| alum | 1.7 | 0.8 | 4.1 | 11.0 | 18.5 |
| mountain | 4.7 | 1.1 | 6.4 | 3.9 | 16.7 |

The full pass traces beams, and traced the same pixels again and again. Why (`chem_tool study retrace`, every twelfth pixel):

- **divider**: two coloured liquids spreading into each other in 11 layers. Its shape changed at 43 of 48 steps, though its index
  moved at three: the *colour's* profile by height was part of what says how its rays bend.
- **boiling_point**: the solution's index moves by its last step (5e-5) at 20 of 48 steps as it boils down.
- **ammine, alum**: their ice baths' beds, Stage 536's.
- **All of them**: every moved pixel was stepped by the lean pass at every frame, then told to wait: 345,000 in the divider, 9 ms.

The screen pass draws a bubbly pixel again at every frame (mixtures' boiling bath, 835,000 pixels).

## 3. The rules (GAME_SPEC §12.3)

- **The index has shares of its own.** A band of a layered liquid runs on into its neighbours' by a share fitted over its
  colour (Stage 455), and since Stage 460 over its colour and its index together. Its index now has its own fit, in its band's
  entry (`BAND_INDEX_RUNS`; `BAND_STRIDE` 8, at most 41 bands), and the shape's tag signs where the bands lie, their indices
  and those shares: not the colour's, nor a held-up cloud's profile, which shares the row.
- **An even part is one band.** The divider's dyed half, of one liquid throughout, is kept in one layer to three from step to
  step as the column's solver splits and joins them, and each time the list of bands was another: 35 shapes in the 48 steps it
  settles at 6x, 44 held at 2.4x. Neighbouring layers whose rows are the same to the bit are now one band; 6 and 6.
- **What moved is traced again by tiles**, as the colouring's turns are (Stage 495): told before its step (`record_waits`),
  at most 4,096 pixels a frame while each has its turn in eight frames (one in four before), and on its turn left to the full pass
  with no lean step, which could only miss. O42 holds it, on the CPU's frames too.
- **A liquid's index is drawn as it was** until a ray through it could land a quarter of a pixel elsewhere (O43).
- **A pixel's bubbles** are read in the lanes of the lattice that reach it, and their mean's logarithms only as far as there are
  bubbles: the same sum, to the bit.
