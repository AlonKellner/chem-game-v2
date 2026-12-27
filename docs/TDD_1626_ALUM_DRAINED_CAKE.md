# Stage 1626: alum's cake drained before each wash, and dried to what its acid holds

A fix forward of Stage 1345's land (773 carried), found by main's long tier (Watch; run 52069345540, on 7aec7f376):
`lab_tests.alum_lab.4`. Following alum's tutorial, the gram tipped read 1.1176 g (the case allows 0.1 of 1 g), and the
report called the balance's honest water off ("yours is off by"): a player following the tutorial was told they were
wrong.

## What it was

- The tip moved 1.087 g of alum (the dish's 0.5916 g of burnt alum, as alum): the hand's miss, 8.7 % of the 10 % it may
  miss by. The rest, 0.03 g, was the cake's liquor: since Stage 773 a filter keeps its pores' liquor, and a tip takes its
  share of it (`wet_with`), as a damp powder does.
- The report's "water it gave off" is the alum's crystal water (0.4952 g); the balance's 0.503 g held the liquor's water
  too, 0.0078 g over a tolerance of 0.006 g.
- Why the cake held liquor after two ethanol washes: each "until it has run through" waited for 10.5 mL in the crucible,
  some 6.5 mL of liquor over a cake whose pores keep 0.66 mL. Each 10 mL of ethanol mixed with the 6.5 mL and left some
  40 % of the acid (0.023 g of hydrogen sulfate after the two); the drying step then stopped at 0.1 g of water, which the
  check's text says is "what the liquor's acid holds".

## The mend (the tutorial alone)

- The three drains before and after each wash wait for `drained` (Stage 773's condition: the liquid down to what its
  frit and its cake's pores keep), as the step's own text says ("the crystals keep only the liquid in their pores").
  The acid left after the two washes: 0.005 g, not 0.023 g.
- The drying waits for the water to fall under 0.02 g (it was 0.1): what the acid left now holds is some 0.004 g; the
  cake comes to 0.011 g.
- The gram tipped then carries 0.0019 g of the liquor's water (0.0153 g before): under the report's 0.006 g.

The 0.1 of the long case and the report's tolerances are as they were.

## Tests

- New, failing first on main's tutorial (0.0153 g) and passing with the mend (0.0019 g): "experiment alum: its cake
  washed and drained as the tutorial says, the alum tipped from it carries less of the liquor's water than the report
  tells apart (Stage 1626)" (test_alum_lab.cpp), the whole play, some 90 s.
- `alum_lab.4` starts from alum's golden record's last point: its records made again here (`make records`).

## Records

Alum's verify records, pace parts and times are made again: the drains and the drying are longer.

As made: alum's verify records (17 readings), its points (the last at the drained, dried cake), its times. Its pace is
dearer than what it owed: the most steps in a sample 1718 (1520 owed), at 100x all its steps 6761 (6361 owed): the
same carried acid film Stage 773 brought and Stage 1376 owes the fix of, held longer by the drying to 0.02 g. Recorded
as owed (the ceilings as they were), for the inbox to accept or send back.
