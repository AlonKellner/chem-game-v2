# TDD 1373: a sink under the tap

GAME_SPEC §13 water tap; the tap track's first stage (T1), the inbox's answers to its design (q1372). The user's words:
"a sink under the tap catching excess liquid", a vessel with a drain, a general mechanism, conservation held.

## What it is

Every water tap has its sink, one item with it: set in the bench under its spout, 6 squares (20 cm) along it about the
spout and 30 cm deep front to back (a 1000 mL beaker stands in it, 10.5 cm across, with a hand beside it).

- **What lands in it**: whatever would land on the floor over its span (`Impl::puddle_at` asks `Impl::sink_at` first):
  the tap's stream with nothing under it, a vessel standing in it running over, a spill there. One way in, every caller of
  the floor's.
- **Its drain**: an outlet's law (Stage 52): Torricelli's through a sharp-edged orifice (0.61) of a 38 mm waste, under
  its water's depth over its floor; into a cell of its own, what has gone down its drain, counted. A full tap's 100 mL a
  second stands about a millimetre deep (65 mL in it), so it never fills.
- **Its film**: what its floor keeps wet, 0.05 mm (about 3 mL), does not run to the drain; it dries as a puddle does.
- **As a puddle**: its cells are made as a puddle's are (open to the room, with the tap's first step on the bench), its
  heat to the room's as a puddle's to the plate over its floor, and it evaporates by the puddles' own law
  (`set_puddles`, its water a film over its floor as wide as a round of the floor's area).
- **Saved**: `sink`, `drain`, `sink_vapour` on the tap's item (a save from before it has none: its water on the floor).
- **Read**: `ItemView::sink_ml`, `drained_ml`; the tap's readout says both; its rim is drawn set in the bench (T3 draws
  the tap facing the player).

## What was found on the way

A stream landing in a cell that only ever gains water fails T2 (the world's entropy fell by 1.56e-9 J/K against a
tolerance of 1.27e-9): the same with the sink's cells built at the bench's making or made as a puddle's, with or without
heat to the room, and whatever its drain did. A puddle evaporates; the sink at first did not. With its evaporation the
check holds. (Stage 1378: the deficit is the tap's main's, a 90 L cell whose entropy T2 takes as a difference of two
numbers of about 3.5e5 J/K; water moved between cells at one temperature makes too little entropy to cover its rounding
unless something else does, a fall or an evaporation: a tap open 2 to 5 % over a dry beaker fails it too. Told to Chem.) Its film: with the drain taking all,
evaporation took the last water from a sink holding salt (X2: a dissolved species and no liquid).

## Tests

| test | what it holds |
|---|---|
| `test_tap_sink.cpp` "with nothing under the spout…" | 10 s full open: under 150 mL stands in the sink, over 800 mL down the drain; shut, under 5 mL left; none on the floor; the main's loss is the sink's and the drain's |
| `test_tap_sink.cpp` "a beaker left filling in the sink…" | 500 mL into a 250 mL beaker: it runs over into the sink, not onto the floor; the main's loss all in the beaker, the sink and the drain |
| `test_tap_sink.cpp` "what is spilt away from the sink…" | a beaker run over away from the sink is on the floor, the drain unchanged |
| `test_tap_sink.cpp` "saved while it drains…" | the loaded lab goes on as the one not saved, the digest equal |
| `test_water_tap.cpp` (Stage 1164's) | its overflow now into the sink (was onto the floor); the rest unchanged |

## Records

No experiment has a tap; no record moves. The save's schema gains three optional fields (`make schema`).
