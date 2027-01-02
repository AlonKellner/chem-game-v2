# Stage 1976: puzzle 15a, less above it

**Why.** The user's list of ideas of 2027-01-02, number 14, "Boil it without heat". Its new thing: the air over water holds it back from boiling, and boiling takes heat, from the water
itself when nothing else gives it.

**What changes.** The bench `less_above_it`, its catalogue row after "Where the number waits", its steps and text. The screen's numbers after it move up by one. No line of the lab
changes: the bell jar and its pump are Stage 101's, in a puzzle for the first time.

## The bench

30 g of water at 45 °C in a 50 mL beaker, and a bell jar with its stopcock and pump. No ice, no burner. **Asked:** the water below 8 °C, with at least 25 g of it left (the way leaves 27.8 g, 11 % to spare; 26 g, as first asked, left under the 8 % PZ2 wants).

| What is done | the water |
|---|---|
| left on the bench, 1 h; 4 h | 24.5 °C; 20.1 °C |
| under the shut jar, no pump, 1 h | 32.9 °C |
| pumped with the stopcock open, 5 min | 43.4 °C |
| the jar shut and pumped, 1 min | 24 °C |
| 3 min | 15 °C |
| 280 s | 8.0 °C, 27.9 g left: won |
| 10 min | -4.1 °C, 27.1 g left: still won |

## Two changes from the design

**No dish of salt.** The design asked for salt dried under 50 °C; an open dish dries by itself when one waits, so it needed a second goal on the boiling. Water colder than its room is that
goal by itself: with nothing cold on the bench only the boiling takes the heat.

**Its place.** The design had it after "Pure water" (56), among the solids two waters make. It stands after 15 instead, in "Ice, water and steam", a section that had one puzzle and says
that water boils at 100 °C.

## Tests

`test_less_above_it_1976.cpp`: waiting on the bench and under the shut jar; the stopcock open; the way, looked at every 20 s. PZ1 plays the solution.

## Played by hand

Year1, 2027-01-02, `tools/play.py --hand`: the cup stood in the bell jar by its menu, the jar's stopcock shut and its pump started in the details panel (a right-click on the jar opens it): below 8 C at 4 min 50 s of the
lab's clock, all at 1x, 27.9 g of water left. Solved without a fault. The pump and the stopcock are found only in that panel or on the jar itself, not in the jar's hover card ("take; settings").

## Not covered

No one but its maker has played it. Water below 0 °C here stays liquid until something starts the ice (the lab's supercooling), so the cup at ten minutes is not seen to freeze.
