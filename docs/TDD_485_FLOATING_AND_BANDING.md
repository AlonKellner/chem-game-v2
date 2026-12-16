# Stage 485: floating and banding (T-SEP-11)

`docs/roadmap/SEPARATION.md` T-SEP-11; GAME_SPEC §6 A settling suspension, Floating and banding; R-SEP-3, R-SEP-6.

The user's choices (2026-12-14):

- **Float + band + column:**
  - light fine grains rise by Stage 316's law, mirrored, so a cream gathers at the surface;
  - each set of grains, and each lump, rests at its isopycnic layer;
  - floating lumps are drawn where they float;
  - the year-1 experiment `density_column`.

  A sol's atmosphere (the Brownian counter-flux, year 3 `atmosphere`) is left to a later stage.
- **Plastic beads:** PP, HDPE, PS, nylon 6,6, PMMA and PET, with sourced densities; a few large beads each, so lumps.
- **Layers of NaCl solutions,** tinted so the bands are seen.

Built on Stages 473 and 476 (the sediment kept as strata, each stratum's own solids), merged once they land. A
stratum's stack is given a base (Solid's suggestion, 2026-12-14): 0 on the floor, the liquid under an interface, the
liquid less the cream's own under the surface.

## Phases

| Phase | What | Status |
|---|---|---|
| 485.1 | Spec (GAME_SPEC §6 Floating and banding, §18 FL1); the plastics' data and sources | Done |
| 485.2 | The rising set: Kynch's zones mirrored for grains lighter than their liquid; saved | Done |
| 485.3 | Each set at its band: its bed at its isopycnic interface, its law reading the liquid it crosses; FL1; a draw by height reads both sets | Done |
| 485.4 | The picture: a cream under the surface, lumps where they float, a bed on its interface; the floor's strata the floor's alone | Done |
| 485.5 | `density_column` (year 1): its bench, tutorial, golden record; `rests_ml`, a solid's mark | Done |
| 485.6 | Records, docs, the user's look | Done; the user's look found the boundaries drawn off the beds (§3), fixed; signed off 2026-12-15 |

## 1. What there was

- **The game's settling (Stage 316, `Lab::Impl::settle`):**
  - It holds one zone set a vessel, for its sinking solids only. A solid lighter than the column's mean liquid is
    skipped ("what floats is no part of what settles"), so a fine light powder never rises.
  - It is counted in `suspended`'s denominator as lying.
- **The kernel (`Simulation::stratify`):**
  - It moves a solid at once into the layer whose liquid is lighter than it while the one under it is denser. In
    layered liquids a solid already rests at its interface, in cells.
  - In one layer, a floating solid and the liquid share the cell.
- **The picture** draws every solid on the floor (TDD 71's Open: ice).

## 2. Data

`docs/DATA_SOURCES.md` "Floating and banding (Stage 485)".

**The plastics' densities** are each chosen within the RSC's, AmesWeb's and LibreTexts' ranges.

**Their heat capacities** come from the ATHAS data bank:
- Gaur and Wunderlich's recommended tables at 298.15 K.
- The crystallinity of HDPE and PP is design.

**Their formation terms** are 0: no reaction names them, as a wall's.

## 3. What was built

- **The rising set** (`Item::rise_*`, saved since 485): Stage 316's zones, mirrored. Its heights run from the
  surface down; its bed is the cream. `suspended` is both sets' held-up share. A set out powder lies in its cream.
- **Bands** (`Lab::Impl::band_of`): each solid's band is the first liquid it cannot cross, judged against the liquid
  of the layer the kernel holds it in. A set's heights are shifted by the bulk past its band (`beyond_m3`); its law
  reads the liquid of its region alone.
- **FL1** (`chem::check_FL1`, §18): a column's solids lie at their bands. Its self-test sets beads in the wrong
  layers (`native/tests/test_floating.cpp`).
- **A layer split shares no solids by halves.** Stage 63's split in two (a steep step, Stage 444's field) moved half
  of everything, a sediment too; it now moves half the liquid and sends the solids where they lie. Found by FL1:
  water over 20 % salt split its salt layer every step and left half the PET over the lower half.
- **A draw by height** (Stage 474's) reads both sets at their bands: a pipette under the surface of a creamed
  powder takes the cream.
- **`rests_ml`**, a material measure: the mark a solid rests at, mL of its vessel's contents from its floor; one
  lighter than its layer's liquid at that layer's top. By instruments, read on the vessel's scale or marks as its
  contents' volume is (`read_rests_ml`).
- **`density_column`**: 20 mL each of water and of 10, 20 and 26 % salt, tinted, poured gently densest first in a
  100 mL cylinder; twenty-five 4 mm beads of each plastic tipped in (a layer one bead deep; five of each, as first made,
  stood a pixel high). The beads rest at 85 (PP, HDPE: the surface), 62.6 (PS), 41.7 (nylon), 20.9 (PMMA) and 0 mL
  (PET). Poured at once, not gently, the four mix as they land, and PS floats,
  nylon sinks (a test holds both). The tutorial's checks bracket the marks widely: a hand's "all" is about all
  (17.75 of 20 mL at this seed), and a tipped bead sinks over the next step (its check waits).

- **The strata are the floor's alone** (joined with Stages 473, 476 and 482, landed meanwhile): what floats or lies on
  an interface is no part of a sediment's strata (`Lab::Impl::floored_of`, `Item::off_m3`), nor of the bed a pour's lip
  stands under.
- **A pour takes each solid at its own share** (`Edge::carried_of`, `World::set_drain_carried`; empty, and nothing
  moves, where none is off the floor). One share of every solid had a cream poured off take the sediment under it too:
  polypropylene's cream over copper oxide left 1.9 of its 2 g as the oxide began to run; now none is left.
- **The plastics stand at the end of the species' table.** An older save (`chem-save/1`) names a species by its place.
- **The picture:** the view gives each place a vessel's solids lie at off its floor (`ItemView::Slab`: its span, its
  solids); the scene lays at most four as levels in the body's lie (`SLABS_LIE`), and a ray that comes to one ends there
  as in a sediment, coloured by that slab's solids (`SEDIMENT_SLABS`). The truth, the pass and the flat picture alike.
  What is held up is drawn by height from both sets, each by its part (`rise_held`).
- **A column's boundaries drawn where its liquids' are** (the user's look, 2026-12-15: some beads had one colour on both
  sides, a thin strip of it on one). The lab was right: in the user's save each bed lies on its own boundary. The
  picture placed a band's top by its liquids' volume alone, stretched to fill the vessel, and so left out the beads
  under it and, since Stage 47, what is dissolved: up to some 1 mL of 85 off the beds, which were placed by all that is
  under them. A band's share is now its solution's volume (`LayerView::solution_ml`) and what it holds off the floor
  (`LayerView::off_ml`), and a slab's ends go by the same level. The flat picture's surface counts its solutes too.
  Every column of strong solutions is drawn so, beads or none; no digest moves.
- **A body's block in the shapes is one number** (`SHAPE_BLOCK`, 15 vec4s made 17 for the slabs). Three places of the
  per-pixel source still stepped by 15: a vessel's pixel read another body's vec4s for what had changed behind it, and
  kept rays through it that had moved (O12, found by `test_kept` at the merge). The source uses its constant everywhere,
  held to the lab's as it is compiled.

**A pile its liquid cannot bear** (found by Stage 490's tests on the two merged, after the sign-off). A solid was off its
floor wherever any of its layer's liquid was denser than it, however little: 110 g of crushed ice in a trace of its
meltwater was all a "floating" pile, no bed on its floor. `floored_of` now sums, for each pile a liquid bears, the liquid
that fills the pores of what it sinks to (GAME_SPEC §11 What floats), and with less of it than that down to the floor the
pile is the floor's. Gated: crushed ice in none to 100 g of water stands, in 120 g and more floats (its underside 0.01 mL
up at 120, 80 at 200); nylon over 2 g of brine stands, over 30 g is a band. No digest reads it.

## 4. Two of Stage 316's numbers were wrong

Both move every settling record (the records step brings them to the user):

1. **The fronts moved over the column's floor area** (`column_area`, the inside 1e-3 cm over the floor), not the
   section where each front stands. A 250 mL beaker's rounded foot is half its body's section (18 against 36 cm²):
   its fronts ran half as fast as they should. A conical centrifuge tube's tip is 7.2e-7 m² against its body's
   1.67e-4: 230 times too slow. Now `chem::column_area` at each front's height.
2. **The settling liquid's density** was its liquid's mass over its solvent's volume alone (20 % salt read 1.248,
   not 1.148). Now `chem::liquid_density`.

With the first, copper hydroxide in a 15 mL tube left on the bench (Stage 468's test) no longer stays held up past
90 s: its flocs, near their gel share, form a network through 9.5 of its 10 mL in some 15 s, which packs slowly. The
test now holds the beds (the spun one's 0.08 mL, the standing one's over 5 mL), not `suspended`.

## 5. Records

Every experiment's strict run against its golden record (on the runners at cba50a835, then made again on the Mac at
d82c9f608, the two agreeing): the demo session within resolution, seven experiments with a reading beyond its
resolution, each approved by the user (2026-12-15), and the rest within it (the most 0.254 of one, `quota`'s funnel)
or the same digest for digest. `density_column`'s record is new. No share moved past its record (`shares pending`:
none). The seven:

| Experiment | Most, in resolutions | The reading | Recorded | Now | Why |
|---|---|---|---|---|---|
| alum | 91.1 | step 19, bath ice (g) | 71.44 | 72.35 | its crushed ice, fine crystals, rises as a set: stirred, some is held up |
| freezing_point | 30.7 | step 14, bath ice (g) | 28.86 | 28.55 | the same |
| separate | 9.54 | step 7, flask water (g) | 40.66 | 40.56 | its fronts over their own section |
| heating_curve | 6.2 | step 12, the cubes (C) | 13.94 | 13.32 | its crushed ice rising as a set |
| freezing_ideal | 2.3 | step 8, bath water (g) | 57.82 | 57.85 | the settling liquid's own density |
| precipitate | 1.85 | step 6, beaker water (g) | 70.75 | 70.74 | its fronts over their own section |
| settle_or_spin | 1.79 | step 9, tube B's copper hydroxide (g) | 0.177 | 0.195 | the same: more of it under the tip's slab |

Measured and dropped: pieces over 2 mm taken as lumps whatever their count. It held freezing_point's bath to 2.85
resolutions, but alum's and heating_curve's ice is the kernel's fine crystals (208 million in heating_curve's
beaker once it has melted and frozen again), which it leaves as they are.

A stirred slurry of more solid than its liquid can carry, crushed ice in its meltwater, held all its ice up: what
a cloud past its network's share costs to lift is nought (its hindered speed is). No stirring now holds up more than
its liquid carries under that share (`settle_set`'s `most`): freezing_point's move 541 resolutions before it.

### On the merge with main (Stages 490, 497, 500, 507, 518)

Main had moved the same ice baths meanwhile (TDD 490, "Records"). Every experiment was checked on the merged build against both
sides' records, and a reading beyond its resolution of **both** is this merge's own. Three experiments have some, approved
by the user (2026-12-16); ammine, freezing_ideal and thermometer are main's within resolution, the rest within or the same:

| Experiment | The reading | Stage 485 alone | Main | Merged | Why |
|---|---|---|---|---|---|
| alum | step 19, bath ice (g) | 72.35 | 73.56 | 71.14 | the crucible's drying ends 92 s later than in Stage 485 alone |
| heating_curve | step 12, the beaker as its last ice goes (C) | 0.68 | 6.14 | 4.85 | both stages' own moves, Stage 490's melting and this one's floating, read at a passing moment |
| freezing_point | step 13, bath ice (g) | 55.60 | 55.76 | 55.56 | the same two, in its bath |

What they report stands: alum's yield 79.94 %, ice's heat of melting 332.34 J/g, the freezing point -1.953 C.

Alum's is no chaos: its room nudged by 1e-9 K and 2e-9 K, the bath's ice is the same within 0.001 g. But each stage that
touched the crucible moved it somewhere new (72.05, 74.04, 71.44, 71.96 and 73.56 g on main since Stage 427), which says
the drying's length hangs on something discrete. Open.

## Open
- What alum's drying (step 19) hangs on: its length moves by some 1 % with every stage that touches the crucible (§5).

- A sol's atmosphere (the Brownian counter-flux of fine grains); year 3 `atmosphere`.
- A script's `pour` (an amount, decanted) leaves a cream behind, as it does every solid.
- A slab is level and as wide as its vessel: a few beads that would not cover a layer are drawn as a thin one.
- A bath's floor takes what floats on it as a bed for its heat (`lab_vessels.cpp`), as before this stage.
- A band inside one layer's profile (a self-formed CsCl gradient's isopycnic band): T-SEP-10.
