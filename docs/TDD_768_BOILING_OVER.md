# TDD 768: a boil-over (Stage 768)

T-MISHAP-2, R-MISHAP-1 (`docs/roadmap/`): the second mishap with consequences. A boiling liquid holds its own rising
vapour and swells; a narrow vessel heated hard swells past its brim and boils over, down Stage 264's way. Warned of
before it boils, as it nears its brim, and as it boils over; never refused (the user's standing rule). GAME_SPEC §11
"Boiling over", §6 Overflow, §18 V1, V2; `src/lab_boilover.cpp`, `lab/bubbles.hpp` (`vapour_share`, `drift`).

**Status: built** (the design the inbox answered for the user, q222, A in all four, §2).

| Phase | What | Status |
|---|---|---|
| 768.1 | The design question with pictures (the swell by drift flux, the three causes) (inbox q222) | A in all four (2026-12-22) |
| 768.2 | The kernel: `CellMeta::swell`, its setter; the overflow holds less by it; V1, V2 and L1 with it | Done |
| 768.3 | The drift flux (`data/boiling.json`'s `drift_flux`, sourced), the vapour a joule boils off | Done |
| 768.4 | The lab: the swell walked up a vessel's inside, built over a bubble's rise, saved; the coat made by it; the notices | Done |
| 768.5 | The screen: the liquid drawn swollen, its bubbles to its swollen surface | Done |
| 768.6 | Every experiment: none boils over (the records) | See §4 |

## 1. What there was

Boiling's bubbles (Stage 45) are a view: a floor's heat split between convection and Rohsenow's boiling, bubbles of
Fritz's size rising at their terminal speed and condensing in a cooler bulk; nothing in the world changes by them.
Nothing lifted a boiling liquid's level, and a vessel overflowed only by what it held (Stage 264's brim, its coat and
rivulet down the outside, the floor's puddles).

## 2. The design (the inbox for the user, q222: A in all four)

1. **What makes it boil over**: every boiling liquid swells with its own vapour, by drift flux (Zuber and Findlay: the
   vapour's share `a = j / (1.2 j + v)`, bubbles drifting at 0.24 m/s, a slug in a narrow tube at 0.35 sqrt(g D)). At
   100 W a test tube swells 2.4 times, a flask's neck 1.4, a 250 mL beaker 1.09: a test tube over a Bunsen boils over,
   a beaker of water at its mark never does. Bumping (T-MISHAP-3) and foam (T-MISHAP-4) later rows.
2. **Where it goes**: past the brim, Stage 264's way down the outside, into the floor's puddles, its heat with it (a
   cold glass it runs over may crack by Stage 714's law).
3. **Warnings, never refusal**: before it boils ("heated this hard, the tube boils over once it boils"), live ("1 cm
   from its brim"), and the event ("boiled over at 12.5 s").
4. **The guard**: no shipped experiment boils over (the records hold it: §4).

## 3. What was built

- **The kernel** (§6 Overflow): `CellMeta::swell` (m³, at least nought, finite: `World::set_swell`), set before each
  step as the brim is. A rigid open cell holds `volume + brim - swell` (a column, its column's volume and its top's
  brim less its top's swell); what is past it spills to its own spill as before. V2 and L1 hold it to that; V1 lets a
  cell stand under-full of gas by its swell (the vapour's room, left by what the swell spilled, fills with gas the next
  step). `test_brim.cpp`: a swell of 8 mL over 105 mL in a 100 mL cell with a 5 mL brim spills 8 mL more, every
  invariant held; V2 fires on a trace swollen more than it stepped with.
- **The drift flux** (`lab/bubbles.hpp`): `vapour_share(j, bore, T)` and `drift(bore, T)`, the faster of Harmathy's
  bubbly drift and a slug's (data/boiling.json's `drift_flux`: c0 1.2, bubbly 1.53, slug 0.35; DATA_SOURCES "Boiling over
  (Stage 768)"), and `steam_per_joule(T)`, what a joule boils off at the room's pressure.
- **The swell** (`Lab::Impl::swell_liquids`, at a step's end, from the step's flows): a vessel whose water boils (its
  floor's bubbles, `bubbles::boil`). Its vapour: the floor's bubbles' steam, and as far as they reach toward its surface
  all the heat its glass passes into it (a test tube takes most of a flame through its wall: its floor's alone left
  the tube swelling by 0.0006 mL). Walked up its inside from its floor, 64 slices, each holding its volume less the
  vapour's share at its bore, the vapour up as far as the bubbles reach: where the liquid is all placed, the swollen
  level; the room taken less the liquid, the swell. Past the brim, the liquid left over is what runs over. It swells
  toward that over a bubble's rise up its column (its depth over its drift), not at once: the first build took the
  walk's swell at once, and a tube whose bubbles first reached its surface dumped 5.9 mL in one step (SM1).
- **Saved**: the swell (a loaded lab boils over as the one not saved; not digested, a reading of its boiling), and
  whether it was warned before, near its brim, boiled over. Set on its cell before the next step (`set_swells`, before
  `set_brims`, whose coat is made as the swollen liquid comes to the brim).
- **The notices**: before it boils, the heat its glass passes into it now boiled off once it boils: if that would swell
  past its brim, "heated this hard, the tube boils over once it boils: it holds 12 mL, and boils over past 7 mL" (the
  most it could hold so heated, by halving). Boiling, within 1 cm of its brim: "the boiling tube is 0.6 cm from its
  brim" (again once 2 cm below). Over its brim's hold: the event "boiled over" and the danger notice.
- **Seen**: `ItemView::swell_ml`; the liquid drawn as its liquid and its swell would stand together (the scene's,
  the coat's and the lying's), its bubbles to its swollen surface.

Tests (`test_boilover.cpp`): the drift flux at its sources' conditions; a test tube of 12 mL of water at 60 °C on a
full flame warned of, then boiling over at 67 s down its outside, all conserved; a 250 mL beaker of 200 mL to its
mark on a full flame never boils over and is warned of nothing; a boiling tube saved and loaded swells as the one not
saved.

## 4. Every experiment

The records (`make records`, 2026-12-22, on main to Stage 798): one experiment moved, dumas. The first records found its
bath boiling over in its tutorial's own steps (7.1 g over its brim at 938 s, five dangers): 750 mL in a 1000 mL beaker
with the 250 mL flask stood in it is about 90 mL under its brim, and at half a valve it swells about 12%. Real, not
false (a bath that full slops over), but a tutorial must not lead to a danger. Two findings:

- **One notice a boil-over** (the five were the build's): how far under its brim it stood was read from its own
  liquid's level, not counting the flask stood in it, so it seemed 2 cm clear each step after it ran over, and its
  notice came again. Now from the room left over its liquid (its cell's, less what stands in it) across its mouth.
- **dumas's bath** (the inbox for the user, q367: A): 650 mL in the 1000 mL beaker left the flask's top out of the bath,
  its vapour condensing there (the molar mass 91 against 58, its tolerance 14.5): the method needs the flask as deep.
  So 1300 mL in a 2000 mL beaker, the flask as deep and 5 cm under its brim, filled from the hot tap at 60 C (a
  building's hot water stored at 60 C, at least 50 C at a tap: HSE L8) so that it boils as soon: dumas's session 2218 s
  of lab time (2333 before), its answer 45.51 (45.53).
- **Into the taller bath at a hand's pace** (the stage's gate, `smooth_screen.20`, Stage 647's): the flask held over
  the 2000 mL beaker's mouth has 4 cm more to go down than over the 1000 mL's, in the same 0.15 s, and the bath's level
  rose 1.0 cm of its 3.0 in one frame (a quarter the most). A vessel held over another and put into it now goes down
  at 25 cm/s (`INTO_CM_S`, a hand lowering glass into a liquid; a choice), never faster than in HAND_S: the most in a
  frame 0.2 cm. The screen alone: no record moves.

No other experiment's record moved: none boils over, none comes within a centimetre of its brim.

## 5. Records and cost

- dumas: its bath's readings (1300 g, 60 C at the start, its dissolved air and steam with it), the flask's vapour at
  98.0 C (96.6) when the liquid has gone, the unknown's 7.39 g (7.37); the answer 45.51 (45.53). `data/times.json`:
  dumas about 28 min. alum's and solubility's points in their last figures.
- Cost: the swell is read only where a vessel is over 60 C or swollen (a floor boils under a bulk below its boiling
  point); under, only its warning before it boils, a quarter of a lab-second at a time. Every experiment holds its pace
  (`data/pace.json` unchanged).
- The look (`build/boil/boil_play.json`, the evidence's pictures): the qualitative bench's first test tube with 13 mL of
  its dilute acid on a full flame: warned at 7.3 s, boiling at 125 s, boiled over at 135.9 s (13.9 to 9.6 mL).
