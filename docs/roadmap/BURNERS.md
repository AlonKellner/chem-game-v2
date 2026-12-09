# Burners and torches: ideas

The user, 2026-12-08, at Stage 336 (a Bunsen at a laboratory burner's gas): "document the ideas for air and gas
controls on burners, and the other burner types ... we might introduce some of them into the game at some point".
These are ideas, not stages: none is approved, and each one's scope is the user's when it is taken. The roadmap's
track is T-BURN (`ROADMAP.md`).

Figures marked *(to source)* are general knowledge, not yet read from a source. Every one must be sourced and held by
a gate test at its source's conditions before it is used (`data/sources.json`, `docs/DATA_SOURCES.md`).

## 1. What the game has

- **A Bunsen** (`kind: burner`). One control, its `valve`, moves its gas and its air together:
  - its gas runs from a fifth of its rating to the whole (Stage 336: 105 L/h of methane through a 13 mm bore);
  - its primary air runs from none to 0.85 of what its gas needs.
  - So it has a small yellow flame and a big blue one, but no big yellow flame and no small blue one.
  - In the lab it is a reservoir at 1927 C through 0.25 W/K times the valve (some 475 W into a cold vessel wide open).
  - Its flame's shape is solved ahead of time on a ladder of the valve (Stages 313, 314, 320, 336).
- **A spirit burner** (Stage 124): a wick, a cap, lit by a match. Its flame follows its burning rate. It has no
  control.
- **A drying oven** (Stage 85): a shelf at a set temperature, no flame.

## 2. A real Bunsen's controls

- **Its gas**: the bench's tap turns it on and roughly sets it. Many burners also have a **needle valve** at their
  base to set it finely (the Tirrill burner, safety burners such as Karl Hecht's).
- **Its air**: a **rotating collar** over holes at the barrel's foot sets the primary air mixed in before it burns. On
  a Tirrill burner the barrel screws up or down instead.
- Gas sets the flame's size; air sets its colour and stiffness, independently:
  - air closed: a tall, sooty, yellow, lazy flame (a diffusion flame), cooler, that blackens what it touches;
  - air open: a roaring blue flame with a sharp inner cone, its hottest zone just above the cone's tip;
  - much gas, little air: a big yellow flame; little gas, much air: a small blue one.
- **Its limits**:
  - **Flashback (strike-back)**: too little gas with the air open, and the flame runs down the barrel and burns at the
    jet inside it, roaring and heating the barrel. It happens where the stream leaves slower than its flame speed.
  - **Lift-off and blow-off**: too much flow, and the flame lifts off the rim and goes out.
  - Both follow from what the game already has: the stream's speed against methane's laminar flame speed (Stage 313's
    `flame_speed`).
- **Safety burners** add a pilot flame and often a push button, or a cutoff that shuts the gas when the flame fails.

## 3. Other burners and torches

| Burner | Controls | Its flame | What it would teach or allow |
|---|---|---|---|
| **Teclu** | gas; a disc that sets the air | a Bunsen's | the Bunsen with separate controls; a look of its own |
| **Tirrill** | a needle valve; the barrel screwed for air | a Bunsen's | the same |
| **Meker (Fisher)** | gas and air | short, hot, evenly blue across its mouth: a grid makes many small inner cones in place of one | strong, even heat for a crucible's ignition; the hottest of the air burners *(to source)* |
| **Safety burner** | a pilot; a button; a flame-failure cutoff | a Bunsen's | what happens when a flame goes out: a plain burner's gas then flows unburnt into the room |
| **Gas cartridge** (butane or propane, e.g. Labogaz) | a gas knob; the air fixed | a Bunsen's, of another fuel | a fuel with its own flame speed, soot, and flame temperature; a cartridge that empties (as the spirit burner's bottle does) |
| **Spirit burner** (in the game) | none; a cap | a small, soft diffusion flame | a wick raised or lowered would be its control |
| **Propane hand torch** | one valve; air drawn in | fast and hot | heat where it is pointed, held in the hand |
| **Oxy-fuel torch** (oxy-propane, oxy-acetylene, oxy-hydrogen; a glassblower's bench torch) | two valves: fuel and pure oxygen | carburizing (little oxygen, sooty), neutral, or oxidizing (much oxygen, short and hissing); some 2800 to 3100 C against a Bunsen's 1500 C *(to source)* | glass working: softening and drawing borosilicate, sealing a tube; an oxygen cylinder as a supply |
| **Wing-top (fishtail) attachment** | a Bunsen's | the flame spread into a wide, flat fan | bending glass tubing evenly (with the tubing of Stages 94 to 102) |
| **Microburner** | a fine needle valve | a tiny flame | small, careful heating |

## 4. What separate gas and air controls would need

- **The lab**:
  - The burner's heat follows its gas (its power) and its air (where its hottest zone stands, and how much a luminous
    flame radiates rather than heats).
  - A sooty flame deposits soot on what it touches (a black film on glass: a behaviour change).
  - Flashback and lift-off as the stream's speed against its flame speed.
- **Its flame's fields**: a grid of gas and air in place of today's one ladder, read bilinearly, a sweep smooth both
  ways (R-LIQ-8).
  - Today's ladder: 8 rungs, each solved free and under four floors, some 5 minutes on this machine.
  - A grid of 6 by 6 would be some 180 rungs, near half an hour.
  - So it wants the generator's output cached by its inputs (its source, its data), shared by every worktree, and
    solved on the runners when it changes. Or a coarser grid where the flame changes slowly.
- **The screen and the commands**:
  - two controls (a valve and an air collar), each by its arrows and typed (accessibility);
  - the commands' formats (`valve` gains its air, or an `air` command);
  - old journals and replays: their one valve read as today's coupled line.
- **Data**, each sourced and gated: burners' ratings, fuels' flame speeds and adiabatic temperatures (propane, butane,
  acetylene, hydrogen), flashback and blow-off limits, soot thresholds, oxy-fuel flames' temperatures.

## 5. A possible order

1. **The Bunsen's air collar** (separate gas and air), with flashback and lift-off: the most teaching for the least
   new kit (a lazy flame or a roaring one by choice; why a flame strikes back).
2. **The Meker burner**: a second air burner, for strong, even heat.
3. **A gas cartridge**: a second fuel, its cartridge emptying.
4. **The safety burner**: a pilot and a flame-failure cutoff, and unburnt gas when a plain flame goes out.
5. **An oxy-fuel torch and a wing-top**: glass working, with the tubing.
