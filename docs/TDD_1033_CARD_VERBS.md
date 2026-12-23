# TDD 1033: the cards' verbs match the lab's gestures (Stage 1033)

Playtests on main 33f545248 found wording on the tutorials' cards that the lab does not answer. GAME_SPEC §13,
"Gestures": "Dragging is for wires, sensing, sliders and the selection's rectangle: a drag over an item moves nothing."
An item is carried: a click picks it up, the next puts it down. No behaviour of the kernel or the lab changes.

| Phase | What | Done |
|---|---|---|
| 1 | "Drag" rewritten on the cards, and the rule's test | yes |
| 2 | The other wording faults, water in the free lab | yes |
| 3 | The titration's tap row in mL | no: lab code (below) |
| 4 | henry, step 2: the syringe's temperature shown and said | yes |
| 5 | Sign-off | |

## Faults

1. **"Drag" on an item.** 67 cards of 19 tutorials now say "pick up X, then click Y", or "right-click Y" where the
   card's play uses the pour menu (pour, tip in, stand, gentle): the button the card names is the one its players
   press (§13.2, "The button the card names"). Sliders (valve, tap, menu, wavelength, power), a plunger's handle, the
   viewer's probe (pressed and dragged: §13), parts out of Supplies, ports and a condenser's outlet keep "drag".
2. **magnesium_oxide, step 6.** "The burner under it" now says: pick up the burner and click the crucible.
3. **copper_cycle.** Step 7 named "the dish of magnesium" (the magnesium stands in `mg`, "magnesium powder"; "dish" is
   the empty weighing dish). The checks "the acid in (now 100.05 mL)" show what is left in the bottle: they now read
   "acid left in the bottle" and "hydrochloric acid left in the bottle". Conditions unchanged.
4. **free_lab had no water.** It shared `benches/lab.json` with the demo. A new item there would move the demo's
   state and records, so free_lab has its own `benches/free_lab.json`: that bench and a 500 mL bottle of 450 g of
   water, in Supplies (its id `water_bottle`: `water` is a goal's, and the copy taken out would be named `water2`). A test holds the two equal but for the bottle and the note.
5. **buffer.** Step 12 and the report said the water starts at pH 7; water open to the air reads near 6 (its carbon
   dioxide). The text now says so.

6. **henry, step 2** passed after 41 min 55 s of lab time with nothing saying why: its one check also wants the
   syringe at 19.8 to 20.2 C, which it warms back to slowly (19.51 C at 6 min), while the row showed the plunger's mL
   alone. The check is now two rows with the same conditions, the second showing the temperature, and the card says to
   click 60x and wait for the room's 20 C. No condition's value moves.

## Not fixed: the tap's check row says mL

"the tap open (now 0.00 mL)" while the panel says %. The row's figure is made by `lab::shown`
(`native/game/src/conditions.cpp`): `tap` has no format of its own there and falls to the `fixed(what)` millilitres.
No card's words can change it, and this stage changes no lab code. The fix is one line, `tap` as `%` in `shown`; it
reaches every tutorial that checks a tap.

## The rule (`native/tests/game/test_card_verbs.cpp`)

In every `data/tutorials/*.json`, for each step whose `play` carries a thing (a `drag` gesture from an `item:`, to
wherever): every "drag" in its title, text and why names `slider`, `valve`, `tap`, `handle` or `wavelength` within the
next three words of the same clause (ended by `.`, `,`, `;` or `:`). Steps whose plays carry nothing are not looked at.
