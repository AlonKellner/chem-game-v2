# TDD 971: copper oxide's formula by reduction in hydrogen

| Phase | State |
|---|---|
| Apparatus found, tolerances set | done |
| Bench, tutorial, tests | |
| Verify and smooth on the runners | |
| Sign-off | |

## 1. Source and design

RSC Education, "Reduction of copper(II) oxide by hydrogen" (https://rsc.li/3Edk0bv, read 2026-12-23): about 3 g of dry black
copper(II) oxide spread in a boiling tube; hydrogen passed over it and flushed through before any flame; heated by a Bunsen
until it is all pink copper; cooled with the hydrogen still passing; weighed to 0.01 g on a top-pan balance.

What differs, and why:
- The source's hydrogen is a cylinder's; the lab has none. A chemical generator (the RSC's "The composition and formula of water"
  allows "cylinder or chemical generator"): a conical flask of 200 g of granulated zinc, about 5 M hydrochloric acid poured on it,
  a stopper, a delivery tube. The lab's zinc dissolves at pure zinc's measured rate, so the charge is a generator's (a Kipp's),
  not a few grams.
- The source's tube has a hole near its closed end and the excess burns there. The lab's is a test tube, the delivery tube down it
  and its mouth open: the excess goes into the room. No flame of hydrogen is modelled.
- The lab holds no oxidation of hot copper by air, so cooling in the gas is asked and not punished.

## 2. Tolerances, set before any reading of the experiment was taken

The balance is the top-pan balance, readability 0.01 g (`data/instruments.json`, `top_loading`): a reading is within 0.005 g of
what it follows. Every truth is the pupil's own three readings (m1 the empty tube, m2 with the oxide, m3 with the copper).

- A difference of two readings (the oxide, the oxygen lost, the copper): 0.005 + 0.005 = **0.01 g**.
- Cu : O = ((m3 - m1) / 63.546) / ((m2 - m3) / 15.999). From 3.00 g of CuO the nominal copper is 3.00 x 63.546 / 79.545 = 2.397 g and
  oxygen 0.603 g. Relative: 0.01 / 2.397 + 0.01 / 0.603 = 0.0042 + 0.0166 = 0.0208, **0.021 relative**.
- The formula: a choice, CuO.
