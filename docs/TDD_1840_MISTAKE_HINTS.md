# Stage 1840: ten puzzles say when a mistake has lost them (mistake hints, first half)

**Why:** a player who loses the chalk goes on for minutes with a bench that cannot be won. The card "The bench is spoilt" (Stage 1209) says what was
lost, asks the next question and offers "start again" or "go on". Four puzzles had it. The Judge's answer 2249: the ten likeliest first, and "count what can
be made again: a card that says spoilt over a puzzle still to be won is worse than none".

| puzzle | the card comes when | so because |
|---|---|---|
| The top layer first (`pour_apart`) | a cup holds over 26 g of water and over 1 mmol (Stage 1929: 1.4) of chloride | the acid's own water is 20 g: under 45 g of clean water is left |
| No room for water (`no_room`) | a cup holds over 26.5 g of water and over 0.5 mmol (Stage 1929: 0.7) of chloride | under 64 g of clean water is left |
| The wrong one kept (`wrong_kept`) | under 2.9 g of salt is dry, in all | both jars were wetted |
| Pink wash (`pink_washed`) | under 5 g of the pink salt is left | it never comes back pink |
| Keep the pink (`pink_saved`) | under 5.5 g of the pink salt is left | the same |
| Acid for the chalk (`chalk_with_acid`) | under 0.98 g of chalk is left | its gas is gone |
| (taken back by Stage 1929: it can still be won) Two piles, one acid (`spend_the_acid`) | pile 2 holds under 0.9 g of chalk, pile 1 is wet, and no cup holds chalk | wet chalk is not tipped over |
| (taken back by Stage 1929: it can still be won) Fill the balloon, keep it full (`balloon_full`) | under 0.39 g of chalk is left and the balloon is under 100 mL, for a minute | 0.39 g gives under 100 mL of gas |
| Salt from two that bite (`salt_from_two`) | under 35.8 mmol of chloride is left, dissolved and as salt | 2.1 g of salt needs 35.9 |
| Rust, whole and clean (`rust_clean`) | under 0.45 g of rust and under 0.05 g of chalk is left | with chalk left, the rust may come down again |

Where the sum is over all the vessels it must hold for 30 s, so that what is in the air between two vessels is not taken for lost.

## Each way back was played

- **Where a crystal starts** (`first_crystal`) was on the list and has no card. With the spoonful of grains dissolved in the warm cup, the ice bath and stirring bring
  2.2 g of saltpetre after about 45 min: its first goal is met with no seed. `rust_clean` takes its place. Its explanation says the water then "stays clear until
  the ice is gone, and then it is warm enough to hold all its saltpetre": not so here, with the spoonful dissolved in it. Told to the Judge.
- **Two piles, one acid**: the acid on the pile to keep leaves 0.10 g of chalk, and is still won: the other pile's chalk, dry, is tipped over and the spent liquid
  takes the salt. So the card waits until the other pile is wet too.
- **The wrong one kept**: the wetted jars would dry in the room at about 0.7 mg a minute, 12 mL in some twelve days of the lab's clock. That is counted as lost.
- **Salt from two that bite**: its first hint says to boil "a little" of the acid. Two millilitres are no harm; over 4 mL of the 40 lose it.

## What is new in the lab

A spoil with no `item` already read a substance's grams over the level (Stage 1783), Storage left out. For a spoil Storage counts. `"item": "any"` asks whether some one vessel meets all the
terms (acid and water met, in whichever cup). A spoil's term may name
its own `"item"` (the balloon; pile 1 beside pile 2); a goal's may not, and is refused.

## Tests

`test_mistakehints_1840.cpp`: each mistake brings its card; no solution of a puzzle that declares a mistake does, all of them played; the ways back stay silent;
Storage; a save; what is refused; the card by hand.

passes on base: mistake hints: a bench that can still be won says nothing: the acid on the pile to keep, while the other pile is dry and its chalk can be tipped over; one jar of two wetted; one try of each (Stage 1840): main says nothing of any mistake on these benches; the case holds that the new cards stay silent there, and that the way back is won.
