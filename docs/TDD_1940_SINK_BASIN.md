# Stage 1940: the sink is a laboratory sink

**Why:** the user, 2027-01-02: "I expect it to have a more realistic full shape than a flat line. Even a simple bowl shape will be fine, but I prefer a real chemistry lab sink shape if you can find specifications for one."
It was a dark line on the bench, and 40 g of salt tipped into it was seen nowhere but in the details.

**The shape.** A specification was found: ChemTops' table of epoxy resin sinks, model D03C, 305 by 203 mm and 147 mm deep inside, its outlet at the centre (`docs/DATA_SOURCES.md`, "A laboratory sink"). Set with its 203 mm along
the bench it is the floor the game's sink has had since Stage 1373 (20 cm by 30), and the same table's outlet is the game's 38 mm. So how the sink drains does not change.

**Where it stands.** What stands under a spout stands on the sink's floor, and that floor is the bench's line. So the basin rises 147 mm round it, cut open at its front. Sunk under the line it would be 4.3 squares deep, where
a puzzle's opening view shows about two, and its labels are there.

**What lies in it.** Its liquid is a puddle at its own depth, as wide as the sink is at its surface, its solids a heap under the spout: a cone at 35 degrees, half of it powder, as a vessel's heap is. 40 g of table salt is about 3 cm high.

**Two benches (the Judge, 2027-01-02).** The tap's own bench (`data/benches/tap.json`) hung six rows over the bench's top, its basin in the air: all of it is set down by six rows, its tutorial and its play with
it. In "Too much salt" the cup starts two squares further left, its labels clear of the sink's wall; its written solution is unchanged.

## Left out

- The table gives no figures for the walls' thickness (10 mm), the lips (22 mm), the round foot (18 mm), the lean of the walls (6.4 mm from rim to foot, 2.5 degrees), the outlet's collar (5 mm over
  the floor, so that the bench's top does not hide it) or the greys: they are this stage's design, after the maker's side view, which has no scale. Only the picture reads them: how much the sink holds
  and how it drains goes by its 203 mm and its depth, as before.
- A heap wider than the level of the floor (over some 350 g of salt) is drawn steeper, not as a level bed.
- A heap is drawn under the spout, wherever over the sink it was poured.
- The bars of the tap and its sink: Stage 1930.

## Tests

- `test_sink_seen_1940.cpp`: the basin's size and place at the glass's scale; the heap's height, and that it is lighter than the sink beside it; the water drawn; an empty sink draws neither.
- `test_label_pairs_1909.cpp`: a cup of salt standing in the sink, under its tap, keeps its name whole (owed since Stage 1909, which landed before a puzzle had such a tap: "Too much salt", Stage 1854).
