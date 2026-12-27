# TDD 1541: the signs past the first seconds

GAME_SPEC §13.24, §18 RS3. Follow-up of Stage 1531 (`docs/TDD_1531_TRUTHFUL_SIGNS.md`, its "Open" row), found by a builder
of Stage 1488 and reported by the Inbox: after about 8 lab seconds of chalk in acid a sign still joined two processes, and
chalk in acetic acid took H+ and made OH- in one sign.

## What was false (before, on main 0dbe5475ac)

Measured on 24 benches of chalk in hydrochloric or acetic acid (0.005, 0.02, 0.1 mol of acid; 1, 3, 6, 18 g of chalk; 100 g
of water) read at 0.5, 2, 6, 8, 20 and 40 s: 107 readings of 144 held a sign with H+ and OH- on opposite sides. Examples
(the equations as written then):

| bench | before |
|---|---|
| chalk in acetic acid, 0.5 s | `3 CaCO3(s) + 4 H+(aq) -> 3 CO2(g) + 3 Ca2+(aq) + H2O(l) + 2 OH-(aq)` |
| the same, the acid's own sign | `3 CH3COOH(aq) + OH-(aq) -> 3 CH3COO-(aq) + H2O(l) + 2 H+(aq)` |
| chalk in acetic acid, 2 to 20 s | `1 HCO3-(aq) + 4.4 CaCO3(s) + 6.77 H+(aq) -> 5.4 CO2(aq) + 4.4 Ca2+(aq) + 2.36 H2O(l) + 3.04 OH-(aq)` |
| chalk in hydrochloric acid, the tail after the acid is gone (2 to 40 s) | `2 HCO3-(aq) + H+(aq) -> 2 CO2(aq) + H2O(l) + OH-(aq)`, `2 Ca(HCO3)2(aq) + 2 HCl(aq) -> 4 CO2(aq) + 2 H2O(l) + Ca(OH)2(aq) + CaCl2(aq)` |
| puzzle 4's bench, 0.5 s | `7 CO2(g) + H2O(l) + 6 OH-(aq) -> 7 HCO3-(aq) + H+(aq)` |

I could not make the report's `2 HCO3-(aq) + 45 CO2(aq) + Ca2+(aq) -> 46 CO2(g) + CaCO3(s) + H2O(l)` (+953 kJ/mol) appear
on any of these benches (nor on the 64 puzzles at 8 and 20 s); the fault it shows, a dissolved species used up in one
phase and made in another in one sign (a degassing joined to a reaction through the steady CO2(aq)), is covered by the
phase-change rule below and by an RS3 clause with its self-test, which fires on that very equation.

## The cause

1. **The water-ions reaction was shared by weight.** `signs_of` first groups the reactions that join by a species other
   than a hub (H2O, H+, OH-). The reaction changing the hubs alone (H+ + OH- <-> H2O, `neutralisation`) was then added to
   every group in proportion to how much of H+ or OH- it made that the pool took up (`weight`). Chalk's group makes OH-
   (CO3 2- + H2O -> HCO3- + OH-) and needs the water reaction to eat it; the acid's own group (CH3COOH -> CH3COO- + H+)
   makes H+ and so was given a share too: "CH3COOH + OH- -> CH3COO- + H2O + 2 H+", while chalk was left with
   "4 H+ ... 2 OH-". The shares came from weights, not from what each group needed, so every group that was given some got
   some of each ion's contradiction.
2. **Phase changes joined by a steady intermediate.** The build-up rule joins reactions through a species whose made and
   used are within `BUILD_UP_SHARE` (1/2) of each other. CO2(aq) between the carbonic acid and the gas is such a species;
   with a reservoir of dissolved CO2 degassing beside a small reaction that also makes some, the degassing joins the
   reaction and the group's net holds CO2(aq) used up and CO2(g) made. The rule itself (a half) is right for what it was
   made for (chalk in acid, CO2 made then leaving: one process, `CaCO3(s) + 2 HCl(aq) -> CO2(g) + ...`, kept); what was
   missing is a check on the joined whole.
3. **A formed acid or base was written with a spectator.** Once the water-ions reaction no longer sits in every sign, a
   sign that forms H+ (`CO2(aq) + H2O -> HCO3- + H+`) was written by pairing H+ with the vessel's most plentiful anion:
   `Ca(HCO3)2(aq) + H2CO3(aq)` where the anion was CO3 2-.

## The rules (general; no species named in the code)

- **The water-ions reaction takes only what cancels.** A group that holds H+ on one side and OH- on the other (the two
  processes of an acid and a base joined) takes from the water-ions reaction just the amount of the surplus ion (so the
  surplus ion is cancelled): for the pool's direction m > 0 (water forming) the larger of the group's H+ and OH- nets;
  for m < 0 (water splitting) the smaller. A group with both ions on one side, or one only, takes nothing. If the groups
  ask more than passes, each is given the same fraction. What is left is a sign of its own (`H+(aq) + OH-(aq) -> H2O(l)`,
  told only where it passes `TOLD_SHARE` and a micromole a lab minute like any sign), never folded into another sign.
- **A phase change is its own process where joining it makes one species used and made in two phases.** After the joining,
  a joined whole holding a formula consumed in one phase and formed in another has its phase-change reactions (all terms
  one formula) taken out as signs of their own; a phase change that carries what the others make (chalk's CO2, made in
  the water and leaving, net CO2(aq) nought) stays joined as before.
- **A formed acid or base is ions** (`lab_signs.cpp`, like a dissolving solid): a sign with H+ or OH- on its right side is
  written in ions, never as a formula unit with a spectator (`H2O(l) -> H+(aq) + OH-(aq)`). What is taken up (HCl eaten by
  chalk, NaOH neutralised) is a reagent the vessel holds and is written as before (`HCl(aq) + NaOH(aq) -> H2O(l) +
  NaCl(aq)`, `test_predict.cpp`).
- **RS3 gains two clauses** (`lab::check_RS3`): (1) H+ and OH- never on opposite sides of one equation (an acid's process
  and a base's joined); (2) a species (formula) on both sides in two phases is a phase change joined to a reaction, unless
  the sign is the phase change alone (one term each side). Both read the ionic and the molecular text.

Not chosen: joining phase changes never (chalk's `... -> CO2(g)` would split into `... -> CO2(aq)` and `CO2(aq) ->
CO2(g)` for every fizzing, changing every test of 1165 and 1531 and the secret log's rows for no gain in truth); sharing
the water-ions reaction by weight with a limit (it keeps giving a share to the acid's group).

## After

The same 24 benches at the same six times: 0 of 144 readings fail RS1 or RS3. The test's 18 benches (1, 6, 18 g) at five
times (90 readings) and 64 puzzle benches at 0.5, 2, 6, 8 and 20 s: none fails; the worst coefficient is 2.

| bench | after |
|---|---|
| chalk in acetic acid | `CaCO3(s) + 2 HCH3COO(aq) -> CO2(g) + Ca(CH3COO)2(aq) + H2O(l)` (ionic `CaCO3(s) + 2 H+(aq) -> CO2(g) + Ca2+(aq) + H2O(l)`) and `CH3COOH(aq) -> CH3COO-(aq) + H+(aq)`: no OH- in either |
| chalk in hydrochloric acid, the tail | `CO2(aq) -> CO2(g)`, `Ca(HCO3)2(aq) + 2 HCl(aq) -> 2 CO2(aq) + 2 H2O(l) + CaCl2(aq)`, `HCO3-(aq) + Ca2+(aq) + OH-(aq) -> CaCO3(s) + H2O(l)`, `H2O(l) -> H+(aq) + OH-(aq)` |

Each is one true reaction (the tail's last is the water's own splitting, the precipitation the equilibrium's other way).

## Person-paced screen

The badge slots of a vessel follow its signs; chalk in hydrochloric acid has the same one sign for its first seconds, so
`test_reaction_signs_screen.cpp`'s person-paced chalk case holds without a change (run in the one remote check). In the
acetic acid and the tail the signs are now more (the water's splitting is its own sign where told), each followed by the
largest-overlap badge rule of 1531 (RS2).

## Tests (`test_sign_truth.cpp`, lab_tests)

| What | Test |
|---|---|
| chalk in HCl and acetic acid, 0.005/0.02/0.1 mol, 1/6/18 g, at 0.5, 2, 6, 8, 20 s: RS1 and RS3 hold (90 readings) | first new |
| chalk in acetic acid: `CaCO3(s) + 2 H+` and `CH3COOH -> CH3COO- + H+`, no OH- in any ionic sign | second |
| RS3's two clauses fire on `3 CaCO3 + 4 H+ ... 2 OH-`, on the reverse, and on `11 CO2(aq) ... 12 CO2(g)`; they pass the alone phase change and the water's ions meeting | third |
| every puzzle bench at 0.5, 2, 6, 8, 20 s: RS1, RS3, no coefficient over 12, no acid made where the bench has none | fourth |

The first and fourth failed on main first (the first: the same fault as the 107 readings above; the self-test's clauses did not exist).
`said()` now also prints each sign's ionic form and reactions. 1531's tests are as they were.

## Left out

- `CaCO3(s) + 2 HCH3COO(aq)`: an acid paired with a carboxylate is written H-first (`HCH3COO`), where the table's
  species is `CH3COOH`. The equation is true; its spelling is a cosmetic of `salt_text`, its own stage: Stage 1633 (`docs/TDD_1633_ACID_SPELLING.md`).
- The report's 45/46 equation was not reproduced (see above).

## Records

No save, digest or export holds a sign (as 1531). Goldens moved: none found by reading; the gate decides.
