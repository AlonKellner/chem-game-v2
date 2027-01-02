# Stage 1940: the sink is a laboratory sink

**Why:** the user, 2027-01-02: "I expect it to have a more realistic full shape than a flat line. Even a simple bowl shape will be fine, but I prefer a real chemistry lab sink shape if you can find specifications for one."
It was a dark line on the bench, and 40 g of salt tipped into it was seen nowhere but in the details.

**The shape.** A specification was found: ChemTops' table of epoxy resin sinks, model D03C, 305 by 203 mm and 147 mm deep inside, its outlet at the centre (`docs/DATA_SOURCES.md`, "A laboratory sink"). Set with its 203 mm along
the bench it is the floor the game's sink has had since Stage 1373 (20 cm by 30), and the same table's outlet is the game's 38 mm. So how the sink drains does not change.

**Where it stands.** What stands under a spout stands on the sink's floor, and that floor is the bench's line. So the basin rises 147 mm round it, cut open at its front. Sunk under the line it would be 4.3 squares deep, where
a puzzle's opening view shows about two, and its labels are there.

**One square too low, found on 2027-01-02.** The tap's foot was 12 squares under its top, at the grid's last line, since Stage 1386. Glass is drawn one square over that line, on the bench's top (`STAND`), and the top's plate hides
what is under it. As a flat line on the plate this did not show. As a basin, its lowest 5 cm were hidden on every bench that hangs its tap at row 18, all five puzzles, and what stood in it did not stand on its floor. The tap now
stands on the bench's top, 11 squares under its top.

The five are "Ten times thinner" (`ten_times`), "What nothing takes" (`nothing_takes`), "No helper on the shelf" (`own_helper`), "Rinse, and rinse again" (`small_jug`) and "Too much salt" (`too_much_salt`). Their tap's head, nozzle and lever stay where
they were, and so does every thing on their benches: the foot and the sink alone are a square higher, and with them the place a pour into the sink aims at, and the sink's label.

**Its bottom and its outlet** (the Judge asked that both be seen). The bottom is as thick as the walls and is cut into the bench's top, the outlet a dark hole through it: drawn after the plate, which would hide them. The floor is
not raised instead, as a cup under the tap would then stand over the floor or in it. Its far wall is drawn behind all of its water, which showed the room's wall in its place before.

**What lies in it.** Its liquid is a puddle at its own depth, as wide as the sink is at its surface, its solids a heap under the spout: a cone at 35 degrees, half of it powder, as a vessel's heap is. 40 g of table salt is 2.6 cm high by its volume, and 2.4 is seen.

**Its water was a lens.** A puddle is drawn round at its edge. As deep as the sink, 30 cm, and 2.3 cm high, that round edge bent the light up into the room: the far wall was 0.603 through the water and 0.550 dry, where water can only darken it. The
sink is cut open at its front, so its water is seen through a flat face, which bends nothing that comes straight at it. That this was the cause was tried by bending less and less:

| share of water's bending | the far wall through 2.3 cm of water (dry: 0.5500) | lightest at its surface |
|---|---|---|
| 1 (as a puddle) | 0.6032 | |
| 0.05 | 0.5484 | 0.671 |
| 0.02 | 0.5464 | 0.639 |
| 0.01 | 0.5430 | 0.616 |
| 0.005 | 0.5427 | 0.594 |

It settles at 0.543, 1.3 % under the dry wall: what 30 cm of water takes. It is drawn at 0.01, which is there already and keeps its surface seen; at 0 it has none.

**Two benches (the Judge, 2027-01-02).** The tap's own bench (`data/benches/tap.json`) hung six rows over the bench's top, its basin in the air: all of it is set down by six rows, its tutorial and its play with
it. In "Too much salt" the cup starts two squares further left, its labels clear of the sink's wall; its written solution is unchanged.

## Left out

- The table gives no figures for the walls' thickness (10 mm), the lips (22 mm), the round foot (18 mm), the lean of the walls (6.4 mm from rim to foot, 2.5 degrees), the bottom's
  thickness (the walls') or the greys: they are this stage's design, after the maker's side view, which has no scale. Only the picture reads them: how much the sink holds
  and how it drains goes by its 203 mm and its depth, as before.
- A heap wider than the level of the floor (over some 350 g of salt) is drawn steeper, not as a level bed.
- A heap is drawn under the spout, wherever over the sink it was poured.
- The stream of clear water from the open tap is not seen before the grey pillar, nor in the basin: only a curl at the nozzle is (the still `sink-c-tap-running`). This stage does not change how a stream is drawn.
- Water 2 cm deep does not come about in play: the drain keeps up with a full tap and a poured beaker. The test opens a save in which it stands.
- The bars of the tap and its sink: Stage 1930.

## Tests

- `test_sink_seen_1940.cpp`: the basin's size and place at the glass's scale; the heap's height, and that it is lighter than the sink beside it; the water drawn; an empty sink draws neither; its bottom and outlet given after the bench's top, the outlet darker than the bottom;
  through 2 cm of water its own far wall is seen, no lighter than it is dry, and the water's surface is seen.
- `test_label_pairs_1909.cpp`: a cup of salt standing in the sink, under its tap, keeps its name whole (owed since Stage 1909, which landed before a puzzle had such a tap: "Too much salt", Stage 1854).

passes on base: fit: seen whole, a hand that goes from a small vessel under the tap to its bar by the straight way keeps the bar, and a press on it fills (Stage 1669): only the two places its beakers are put at moved, six rows down with the tap's bench; what it checks is as it was.

passes on base: tap stand: the tap's experiment by the keys: its big beaker filled to 500 by its marks, taken up a second and a half on and carried away, gets no more than its line (Stage 1412): only the square its keys start from moved, six rows down with the tap's bench; what it checks is as it was.

passes on base: label pairs: a cup of salt under a tap keeps its name whole (Stage 1940): a check owed since Stage 1909, that the new sink round the cup does not cut its name; main has no basin there to cut it.
