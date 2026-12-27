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

## The yield: both plays, step by step

The long case's yield check (`held > 0.75 * 8.791`, Stage 341 at 77 %) reads 6.512 g of crystals, 74.1 %, on the
drained play (the balance's 75.02 %). Each step's crystals in the crucible (g; the liquid over them, mL):

| step | main's play | the drained play |
|---|---|---|
| 12 the rest poured in (cold liquor) | 6.581 (21.4) | 6.581 (21.4) |
| 13 until it has run through | 6.499 (6.65) | 6.493 (1.26) |
| 14 washed (10 mL of ethanol) | **6.893** (14.8) | 6.513 (9.9) |
| 17 the second wash run through | 6.893 (6.17) | 6.513 (4.34) |
| 18 dried on the suction | 6.799 (0.10) | 6.501 (0.020) |
| 19 back to the room | 6.788 | 6.506 |

On main the ethanol met 6.6 mL of the mother liquor over the cake and salted 0.39 g of alum out of it onto the cake,
with that liquor's acid: the acid the gram tipped then took to the heat. Drained, that alum stays in the filtrate. Both
plays lose 0.088 g to the first drain, as the cake warms from 3.4 to 5 C in its liquor. Main's 77 % counted the alum
the wash salted out of unwashed liquor; the floor goes to 0.73, the user's word of 2026-12-27 ("Recommendations approved", via the
inbox), the cause in the test's comment.
