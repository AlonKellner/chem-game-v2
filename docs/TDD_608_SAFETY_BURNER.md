# Stage 608: a safety burner (T-BURN-10)

R-BURN-4. GAME_SPEC §13 "The safety burner", §7 "A flame's limits". The user, 2026-12-20 (inbox request 8): "proceed
with your recommendations".

A gas burner's flame-failure device: its gas through a valve a spring keeps shut, a thermocouple's tip in its flame's
foot. Its button pushes the valve open; once the tip is hot enough its magnet holds it; its flame out, the tip cools and
the valve shuts its gas.

| Phase | What | State |
|---|---|---|
| 608.1 | Sources: what holds a valve and what lets it go, how long a code allows | done |
| 608.2 | The tip's heat (`flame.hpp` `Safety`, `tip_w_m2_k`, `tip_after`) | done |
| 608.3 | The lab: fitted to any gas burner, the command `button`, its gas shut while it is shut, saved | done |
| 608.4 | The screen: its button held while the pointer is down, its readout, its thermocouple and button drawn; the cabinet's safety burner | done |
| 608.5 | Records, docs, the look | records none moved; signed off by the user (inbox request 13) |

## 1. The sources

- **CPSC staff's tank-top heater study** (US Consumer Product Safety Commission, Technical Feasibility of a CO
  Shutdown System for Tank-Top Heaters; its incidents to June 2003): the device as it is made (a thermocouple's heat
  in an electromagnet that holds a spring-shut valve open, pushed open by a button at start-up), the rod-and-tube
  thermocouple (a Constantan rod in a cap of Inconel 600 or another alloy, its cold junction 0.8 to 1.2 in from its tip),
  and, measured on a heater's own thermocouple in a dry-well calibrator, the valve engaging with its tip at about 300 to
  525 F and letting go at about 250 F; its voltage peaked some 20 s after heat was applied.
- **Inconel 600**, Special Metals' sheet: density, specific heat, thermal conductivity.
- **The gas code**, CSA B149.1 (as BCcampus's open plumbing textbook gives it): a flame safeguard shuts a main burner's
  gas within 90 s of its flame's failure for a gas lighter than air, 20 s for one heavier.

Read and not used: a maker's laboratory burner manual (Carl Roth's, an electronic burner with an infrared sensor, not
a thermocouple); forum and retail pages (drop-out times of 5 s to 3 min, none sourced). Two chapters of the plumbing
textbook refuse an automated reader; their code's figures are as the search engine's index gives them.

No laboratory safety burner's maker gave a thermocouple's size or its times: the tip's size is a design (§2), and its
times follow from it.

## 2. The tip

A cap 6 mm across, 10 mm of it in the gas over the burner's mouth, its wall 0.5 mm (its heat capacity some 0.36 J/K),
25 mm from its tip to where its tube is at the room's temperature. Its heat:

- from the gas it stands in, by convection about a cylinder: Churchill and Bernstein's forced (in the gas's stream)
  and Churchill and Chu's free, combined as their cubes, air's properties at the film's temperature (`walls::air_at`);
- to the room by its radiation, an oxidised alloy's emissivity of 0.8;
- down its tube by conduction through its wall.

The gas over its mouth: lit, its flame's burnt gas (`flame::burnt`: as hot and as fast as its flame; burning in its
barrel, what the barrel leaves of it); out with its gas flowing, its gas's cold stream at the room's temperature; shut,
still air. Stepped explicitly at a quarter second at most.

## 3. The lab

`safety` true on any burner of the gas main or a can (`Item::SafetyValve`): its gas flows (`gas_of`) only while its
button is held or its magnet holds. Its magnet takes hold while its button is held and its tip is past its engaging
temperature (412.5 F, CPSC's range's mean); it lets go under 250 F. While its valve is shut its flame is out
(`hold_flame`): opened again by its button, its gas goes unburnt into the room until a match is held to it (`light`,
refused while the valve is shut: "hold its button"). The command `button` (`held` true or false); its notices: the
thermocouple holds, the button let go too soon, the valve shuts the gas.

Saved where fitted only (`safety`, `safety_held`, `safety_holds`, `safety_tip_k`): every bench without one saves and
digests as it did.

## 4. The screen

Its readout: under "light" and "blow out", a button held while the pointer is down on it ("hold its button"; held,
"button held"), and a row saying what holds its valve and its thermocouple's temperature. Its picture: a thermocouple
rising beside its body to its mouth's edge, a button on its foot. The cabinet's `safety_burner`, a Bunsen with one,
and its about text.

## 5. Results

From `test_safety.cpp` (its MESSAGEs):

| | |
|---|---|
| a Bunsen's flame wide open | 2028 K, 3.2 m/s; the tip's coefficient 74 W/m^2 K (in still air at 600 K, 16) |
| its valve held after it is lit, from cold | 4 s |
| its tip, lit | some 770 to 790 C (it glows) |
| its flame out: its valve shuts | 63 s in still air; 49 s in its gas's cold stream; 36 s on the bench, blown out wide open |
| a Meker's, a cartridge burner's: held after | 4 s, 3 s |

Within the code's 90 s, its tip's cooling in its own unburnt gas the quicker. Its 4 s to hold is quicker than a
heater's thermocouple took to peak in a dry well (20 s; a heavier tip in a cooler well).

## 6. Records

None moved: no bench, session or experiment fits one, and what is saved of one is saved only where it is fitted.
The commit gate's goldens unchanged.

## 7. Open

- No pilot apart from its flame: a laboratory safety burner's thermocouple stands in its own flame, and its valve shut
  to its least it stays lit. A pilot burner beside a main one (a heater's, an oven's) is not made.
- Its button pressed from the keyboard and the screen reader: Stage 613 (the user, 2026-12-20, inbox request 13).
- The tip's size is a design: a maker's sheet with it, or a measured time to drop out, would hold it.
