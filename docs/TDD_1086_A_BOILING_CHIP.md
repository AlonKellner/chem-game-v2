# Stage 1086: a boiling chip at hand (T-MISHAP-9, R-MISHAP-1)

The user, 2026-12-23 (inbox request 693): since Stage 924's round floors the demo's flask, boiled before, bumps as it
boils again (five times: `test_ui.cpp`'s demo held its events to bumps "until a boiling chip is in the lab"). A porous
chip, its pores' air the sites a boil starts from (Stage 802), is now at hand on the demo's bench and the lab's, and the
demo drops two in before its flask boils again.

## What it is

- `data/benches/lab.json` and `data/benches/demo.json`: an item `chips`, a small beaker of two boiling chips, 0.1 g each
  of quartz (Stage 802's stand-in for a porous chip, as `test_bump.cpp`'s chips: some 4 mm across at quartz's 2.65
  g/cm3). Its numbers are the bench's design (`data/sources.json`, "what the demo starts with").
- The tutorial (`data/tutorials/demo.json`): Stage 3 opens with "Two boiling chips": the chips set out, then tipped into
  the flask ("tip in the quartz"), why told (a flask boiled before has its pits flooded; a fresh chip's air starts its
  bubbles; once boiled and cooled a chip is spent). After the liquor is poured off, "Pick out the chips": the flask tipped into the chips' beaker, its quartz alone (Stage
  513's tip of one solid), as a chemist takes them out with tongs; left in, the crystals fail their 99.9 % purity goal.
  Handing the chips in fails the run, as the jar's does.
- The pair's tips (`lab::actions`, Stage 738): a chip for every solid in the carried vessel, where it was the first three.
  The demo's flask, boiled down past the tutorial's 12 g, holds its crystals as three hydrates (penta-, tri- and
  monohydrate) and its chips: quartz, the fourth, could not be tipped out. The ring widens where its chips meet (Stage
  738), so a fourth or fifth chip takes its place about the flask.
- No kernel code changes: Stage 802's `solids_fresh` already takes any solid brought since the liquid last boiled
  and cooled as fresh sites, and spends them as it cools after a boil.

## Tests (written first)

- `test_ui.cpp`, "ui: the three stages of the demo, played with the pointer alone (Stage 9)": the chips tipped in at
  Stage 3's start (0.2 g of quartz in the flask), and no event at all at its end where Stage 924 allowed bumps.
- `test_actions.cpp`, "what a pair can do: a vessel of four solids offers a tip of each ...": its four tips.
- `test_tutorial.cpp`: the tutorial played by its own gestures completes, its new step with them.

## Records

The demo's tutorial is the demo experiment: its golden record moves (a step more, its flask not bumping), and the demo's
records with it. Listed below once made.

## Known wrong after it

- The chip is quartz in name: the flask's readout names it so, and a real chip is porous alumina, silicon carbide or
  pumice. Its one property here is its pores' air (Stage 802's simplification).
