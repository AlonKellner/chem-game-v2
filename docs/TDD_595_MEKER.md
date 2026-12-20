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
| 595.5 | Records, docs, the look | records none moved; signed off by the user (inbox request 8) |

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

A hole's box, tiled, is cut to its light. The solver's box reaches wherever any channel passes 1 % of its own most;
a premixed hole's trace of soot (a ten-billionth of its mantle's light) drifts up past its cone, and its rung at 0.6
of its valve came out 21 mm tall where its neighbours are 2-5 mm. A ladder read between such boxes changed its light
by 3-4 % of its most in a four-hundredth of its valve (`flame: a parameter's sweep`, its limit 2 %). Tiled, a channel
counts only where it holds 1 % of the brightest channel's light, its top a tenth over its last such row (a floor's
rung keeps its floor as its top). The sweep's test skips a channel with under a millionth of the brightest's light
(the Meker's soot): a step in nothing is nothing to see.

## 4. The screen

Its foot, its barrel (14 px) and its head as wide as its grid at the flame's own scale (`flame_px_m`), all of
`burner_metal`; its flame over the head. The cabinet's supplies hold one (`meker_burner`); its readout row says its
grid; its about text says what it is and how it is used.

## 5. Results

From `test_meker.cpp` (its MESSAGEs):

| | Meker | Bunsen |
|---|---|---|
| holes in its head | 97, in 11 columns (5, 7, 9, 11 x 5, 9, 7, 5), the outermost at 13 mm | one bore, 13 mm |
| its flame wide open, drawn | 28.2 mm wide, 3.2 mm tall (one hole's cone worked out: 2.9 mm) | 14.3 mm wide, 220 mm tall |
| its last column's cones against its middle's | 0.41 (its holes' share 5/11 = 0.45) | |
| its middle's hot gas, tiled | 0.0319 m of path (one disc of its head: 0.032) | |
| wide open on the gas main | 2000 mL/min, 1086 W, its flame 1862 C | |
| an empty porcelain crucible, a minute over it | 285 C | 294 C |

Its flame is its head's width and one hole's height, its cones side by side and even across its head by their chord.
Open or shut its collar, at a twentieth of its valve or wide open, it never strikes back (its holes narrower than
methane's quenching distance).

A crucible heats over it about as fast as over a Bunsen: its flame stands at the Bunsen's temperature (§1: Meker's
catalogue has it 200 C hotter, Labomoderne's sheet the same), and its holes, half its head's area, meet a crucible
as one wide jet (their strain its head's, lower than a Bunsen's; the more of the crucible reached makes up for it).
What it gives a crucible is an even heat across its foot (§7).

## 6. Records

None moved: no bench, session or experiment has a Meker; the Bunsen's, the cartridge's and the spirit burners' rungs
are as they were (its 110 rungs, three ladders with floors, new to the store: run/stage-595/0980f7be1). The branch's
CI gate passed on ef4e1223a.

## 7. Open

- Its flame's temperature: the Bunsen's (the sources disagree). A crucible over it heats as fast as over a Bunsen
  (§5). Were Meker's catalogue taken (all its air premixed, no cooler mantle: 1640-1775 C against a Bunsen's
  1450-1570), its flame would stand some 200 C hotter and heat a crucible faster. The user, 2026-12-20 (inbox request 8): keep the
  Bunsen's; no hotter-flame stage for now.
- With its collar shut its holes' flames are diffusion flames, tiled as its premixed cones are: a real Meker's would
  merge into one lazy flame taller than one hole's. A Meker is used open.
- Its blow-off is its head's: a hole's own lip does not hold its cone (its wall gradient wide open, some 4,600 /s, is
  over the Bunsen's line); its neighbours and its grid do.
