# Stage 573: the slow frames left at 6x (T-REN-ZOOM-16)

After Stage 568 the close views of `make census CLOSE=1` still had four slow at 6x, with the governor on. This stage found why
each one is slow. Every time is on the M3 Pro, the mean of 96 frames held (TDD 449: judged by the mean), on Stage 568 as it
landed (8b0445f4c).

| Phase | What | Status |
|---|---|---|
| 573.1 | Why each is slow | Done (§1) |
| 573.2 | Longer turns for those whose rows changed, tried | Dropped (§2) |
| 573.3 | What next | The user's choice (§3) |

## 1. Why each is slow

| | 2.4x | 6x | frames over 8.33 ms at 6x |
|---|---|---|---|
| freezing_point | 6.3 | 15.0 | 82 of 96 |
| mixtures | 7.8 | 12.2 | 76 |
| fizz | 6.2 | 8.6 | 48 |
| charles | 7.3 | 7.3, worst 21 | 23 |

**The freezing mixture.** Its bath is stirred, and its vortex is a cone 5.2 cm deep in 6.2 cm of brine (GAME_SPEC §6, "A
vortex": its share of the depth, 0.83, from the stirrer's energy; the ice in the brine slows nothing). The cone's sides send
the rays of most of the bath up, past the screen's top, through the tops of the two tubes standing in it. There the ice
grows down 0.2 pixels a frame and the liquid rises 0.06, each past its hold of a 16th of a pixel every frame or two. So
some 220,000 pixels a frame find their rays passed rows that changed (`record_lies`), and are traced again in turns of
eight frames (Stage 537): the full pass 10.5 ms of the frame. The vortex itself redraws every 11 to 14 frames (1.6 pixels
up as the stirrer gains on it, a quarter down), its 490 rows each time.

That is work the picture needs, as far as a beam's record can tell:

- of the beams traced again, 86 % passed the rows that changed by their own span, without the margin of a quarter of their
  span (a margin of one row: 1,166 of a sample's frame to 1,008);
- 77 % flew within the tubes' columns in those rows too (the box of where they flew, Stage 518: 1,166 to 899);
- 85 % come out the same beam (the change under the beam's own tolerance): what they see moved, but less than shows.

**Mixtures**: Stage 570's (its boil).

**Fizz**: its screen pass, 5.4 ms of the frame at 6x (2.2 in Charles's), draws the bubbles every frame; a lab step every 16
frames has what fizzes coloured again over eight, which is its rhythm of eight slow frames and eight quick.

**Charles's flask**: its mean is under 8.33. Its worst frames are its syringe moving up a quarter of a pixel each 52
frames: the whole syringe traced again (`shape`), with the rows its gas changed.

## 2. Longer turns, tried

Pixels whose rows changed allowed to wait 16 and 32 frames for their turn, not eight (`moved_stride`):

| | 6x before | 6x after | over 8.33 |
|---|---|---|---|
| freezing_point | 15.0 | 8.8 | 82 to 29 |
| mixtures | 12.2 | 8.3 | 76 to 32 |
| charles | 7.3, worst 21 | 7.4, worst 14 | 23 to 12 |
| fizz | 8.6 | 8.6 | 48 to 50 |

At 6x the pictures held at the end of each view are as far from Stage 568's as two runs of it are from each other. At 2.4x
the freezing mixture's surface is speckled and streaked: a pixel that waits is not stepped, so one whose history began again
stays at its first few points four times as long. Letting only a pixel with 64 points or more wait longer kept the pictures
and lost every millisecond: the pixels that wait are those young ones, kept young by waiting while the turns take the
rays' budget. Dropped.

## 3. Open: the user's choice

- **The freezing mixture's vortex.** A cone 0.83 of the bath's depth is what the stirrer's energy gives brine with nothing
  in it. Ice in it (a slurry) would slow its turning. That is the lab's physics (GAME_SPEC §6), not the renderer's: a
  smaller vortex would leave most of the bath's rays level, and their cost with them.
- **A record of the bodies a beam met**, so a change in one tube is not a change to every ray near it by row and column:
  it would spare the 15 to 25 % that pass by, not the rest.
- **Fizz's bubbles** drawn in the screen pass at a cost that follows the screen, not what changes.
