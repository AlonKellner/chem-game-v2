# TDD 595: a Meker burner (T-BURN-9)

R-BURN-4; GAME_SPEC §13 (The Meker burner), §12.5 (A grid of small flames); docs/DATA_SOURCES.md "The Meker burner
(Stage 595)". The track's text (docs/roadmap/BURNERS.md): many small inner cones over a grid, short, hot and even
across its mouth, for a crucible's ignition; its fields from one small cone solved and repeated over the grid, its
mantle merged.

| Phase | What | Status |
|---|---|---|
| 595.1 | The sources: the grid, the head, the gas, the quenching distance | read (§1) |
| 595.2 | The lab: a Meker on the gas main, never striking back | done (§2); `test_meker.cpp` |
| 595.3 | Its flame: one hole's solved, tiled over its head as the ladders load | done (§3); 22 rung columns on the runners |
| 595.4 | The screen: its foot, barrel and head; the cabinet, the readout, the about text | done (§4) |
| 595.5 | Records, docs, the look | |

## 1. The sources

Read by a research agent and checked (the files kept while the stage ran):

- **Meker's own catalogue** (Paris, 1933; the Conservatoire national des arts et metiers' digital library): its grid of
  square holes 2 mm across between nickel strips 0.6 mm thick (a pitch of 2.6 mm); its gas premixed with all the air it
  needs; a grid so fine stops a strike back "practically", a finer one makes it impossible; its hottest a few mm over the
  grid, what is heated held 8 to 10 mm over it; a thermocouple over its grid 1,640 to 1,775 C, a Bunsen's 1,450 to 1,570.
- **Labomoderne's price list** (2024): a Meker's head 32 mm across, natural gas 120 L/h, "1,500 C" (its Bunsen's
  "1,520 C"). Bochem's Meker-Fisher: a 30 mm head, 0.5 to 3 kW.
- **NACA Report 1300** (1959), Table XXXII: methane's stoichiometric mixture in air passes no slit under 0.100 in (2.54
  mm); a tube's critical diameter 1.25 times a slit's.

Not taken: a hotter flame. The catalogue's thermocouple and the maker's figure disagree, and neither is the lab's
measure (the burnt gas's temperature, its fuel's adiabatic flame less what it radiates: a Bunsen's).

## 2. The lab

`make: "meker"` (a bench item of kind `burner`): the Bunsen's record (its limits, its barrel, its soot, its exhaust)
with the Meker's gas (2000 mL/min wide open), its primary air all its gas needs (1.0 of the stoichiometric, its collar
open), and its bore its head, 32 mm: its holes light one another, so it holds as one mouth, and its burnt gas leaves
the whole head (its heat to what stands over it, §7, by that). It strikes back where its holes are as wide as its gas's
quenching distance or wider (`back_scale` 1, the Bunsen's line); its 2 mm are under 2.54, so never (`back_scale` 0). It
blows off on the Bunsen's line by its head's wall gradient: wide open some 110 /s, far under it.

It stands on the gas main as a Bunsen does: any make with no can is fed from the main (`lab.cpp`); its view gives no
can's readings. Saved as a cartridge's make is (`gas_make`, since 565).

## 3. Its flame

One hole's flame is solved at build as a cartridge burner's is: a "field" object `meker` with a `fuel` (methane), a
2 mm bore, 20.6186 mL/min (the head's 2000 over its 97 holes), its primary air 1.0, a cartridge's ladders, floors and
sides. Its rungs are keyed by their own reads alone, so no other rung was solved again: 22 columns on the runners.

As the ladders load, every rung of a kind with a `grid` (its floors' and its sides' too) is made its head's
(`flame_field::tiled`):

- **Its holes**: a square lattice at its pitch, a hole at its middle, each hole whose square lies wholly within its
  head: 97 in 32 mm, in 11 columns (5, 7, 9, 11, 11, 11, 11, 11, 9, 7, 5) (`Grid::columns`: how far from the middle, how many).
- **Its cones** are apart: a line of sight at x crosses the column of n_k holes at x_k and meets n_k cones, each at
  x - x_k from its own axis: `Σ n_k c(x - x_k)`.
- **Its mantle, soot and hot gas** merge as they rise. Summed, they would count the same gas many times over where the
  holes' plumes overlap; so each height's sum is held to one gas over the whole head as bright as one hole's flame at its
  middle: of that height's columns, the top hat that holds as much (radius a = 2 A / (pi c(0)), its light c(0) / 2a, A
  the columns over the width), over a disc of the head's farthest column's radius plus a.
- **Its box**: the head's half width (its farthest column and a hole's flame), a hole's flame's height.
- **Drawn still**: its many flames puff out of step with one another, so their harmonics are none, and its flicker
  is its head's (1.5 / sqrt(D)).
- **Its soot under a floor** is one gas, as much as one hole's flame holds over its own share of the head.

Its light is a Bunsen's unit of column (Stage 565's look of a make): its columns are what differ.

## 4. The screen

Its foot, its barrel (14 px) and its head as wide as its grid at the flame's own scale (`flame_px_m`), all of
`burner_metal`; its flame over the head. The cabinet's supplies hold one (`meker_burner`); its readout row says its
grid; its about text says what it is and how it is used.

## 5. Results

(to come: its flame's size, its crucible's heating against a Bunsen's)

## 6. Records

## 7. Open

- With its collar shut its holes' flames are diffusion flames, tiled as its premixed cones are: a real Meker's would
  merge into one lazy flame taller than one hole's. A Meker is used open.
- Its blow-off is its head's: a hole's own lip does not hold its cone (its wall gradient wide open, some 4,600 /s, is
  over the Bunsen's line); its neighbours and its grid do.
