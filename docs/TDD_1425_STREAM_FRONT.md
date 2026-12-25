# Stage 1425: a pour's stream comes down and lands without a leap (sulfate's step 15, SM1)

## The request

Main's smooth walk (SM1) has a row in sulfate's step 15 ("Until it has run through", after step 14's "The rest of the
solid"): at 111.2917 s of the screen's time (the lab's 172.505389 s, bisected to 2 ns) the stream into the crucible goes
from faint to bright at once (by 7.4, one tile at (1056, 672)). Stage 1354 found it is not a layer's (its TDD, Open);
Watch made it this session's stage (2026-12-25). A new SM1 row is made smooth in its stage, never recorded.

## Found so far

1. **A bit's front leapt to its landing** (mended here). Drawn at a frame's clock behind the lab's step (`its_ahead < 0`),
   Stage 264's rule had a bit's front landed the moment the lab landed it, a leap of up to twice the time the frame is
   behind (at 1/60 s behind, 3334 times the lab's pace for an instant). `lab::stream::front_seconds`: within the time the
   frame is behind, the front comes down the rest of its way at twice the lab's pace and lands as the lab lands it; ahead
   or level, as before. Test: `stream: a bit's front comes down to where it lands without a leap ... (Stage 1425)`
   (failed first on today's rule, holds at 2 on the mend).
2. **The row is not that leap**: walked on the mend, it stands as it was. Probed frame by frame (a throwaway branch):
   the beaker's stream at the moment is a SOLID aloft bit (the rest of the solid tipped), begun some 0.02 s before it,
   not at the lip, its rate steady (0.376 mL/s); the full-length faint stream in the walk's picture is not this bit.

## Ruled out

- A layer flip (Stage 1354: stream and glass share a layer throughout).
- The stream body's own vectors (nothing moves over 4 % across the frames the moment lies between).
- The form from the lip's live rate against the bit's own (the bit is not at the lip).
- The front's landing leap (item 1: mended, the row stands).

## Candidates (read from the code, 2026-12-25; ranked)

1. **The tip held back while what was poured before is aloft** (`ui_compose.cpp` ~3450): `tipped_out` draws a tip only
   while the vessel has nothing aloft (`v.aloft.empty()`), its clock running from when the tip was seen. With the "pour it
   all" liquid's tail still falling, the powder's stream waits until the lab lands that tail (a single tick,
   `lab_pouring.cpp` ~3508), then appears at once at the age it has reached, at full length if that is past `falls_s`.
   The liquid's stream and the powder's share the body name `<id>~stream`: one body seen going from faint to bright.
   Mend: the tip's bit added to a copy of `v.aloft` rather than waiting for it to be empty, so the powder's stream
   begins at age 0 beside the liquid's.
2. **A powder body given all of its source's grains** (`of_powder`): its haze is the grains over the body's own volume,
   whatever share of them is in it: a new body, a merge, or the source's solids changing in a lab step brightens the whole.
3. **A liquid stream's haze switched on** (`hazy`) when the vessel's suspended solids or solid pour rate go above nought,
   its share of the solids (its volume over the vessel's liquid) growing without bound as the liquid runs out.

**The one experiment that tells them apart:** in the walk's own play, from 111.20 to 111.30 s, each frame: the beaker's
`aloft.size()` and each bit's kind (solid, liquid); whether `tipped_out` returned a bit, and its age when it first did;
the haze (`MORE.x`) and grain count of every `~stream`/`~tail` body. `aloft` going 1 to 0 at 111.2917 with the age at
0.1 s or more: candidate 1; a haze jump with `aloft` unchanged: 2 or 3.

## Records

No lab record moves (the screen's composition only).
