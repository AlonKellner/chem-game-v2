# TDD 376: alum's crystals held to what a hand's pour leaves (Stage 376)

Main's known failure `lab_tests.alum_lab.3` ("experiment alum: followed with its own gestures, strict, ..."): the
crystals held, 6.90 g, under the case's floor of 80 % of the foil's 8.791 g (7.03 g). Main's train let it past as a
known failure since 7a837ee94; its window would close at 12:00 UTC on 2026-12-10, after which every train fails on it.
Dev asked this session to take it (2026-12-09).

**Bit:** a finding alone, in the end. Stage 341 (landed f5a58d90e) changed the same check to its own floor, 75 %, for
its own model (its crystals 77 % of the foil's alum); main's full gate passes the case since. This stage's 70 % was
taken out at its merge with main: no code, test, record or session changes. It lands the cause below.

| Phase | What | Status |
|---|---|---|
| 376.1 | The cause: the suspects, then the record | Done |
| 376.2 | The case's floor, with its reason | Superseded by Stage 341's (75 %) |
| 376.3 | The user's sign-off (2026-12-09); the land | Done |

## 1. The cause

- **Not the suspects' code.** The conductor named Stages 349, 344, 348 and 351. With 351's kernel change (the only
  code in that window a lab reads) undone on today's main, the case fails bit for bit the same: 6.900659676825462 g.
- **The record it starts from.** The case plays on from the last point of alum's golden record
  (`bench/verify/alum.points.jsonl`, Stage 299). From the record before Stage 340, on today's main, it passes: 7.97 g of
  crystals. Stage 340 (a hand's miss keyed on its own count, not the world's steps) drew every hand's amount anew once,
  and re-recorded alum with the user's approval (2026-12-08).
- **What the new draw did.** At step 6 the hand pours the sulfuric acid some 1.8 g of its water over the old draw (a
  hand misses by up to a tenth, Stage 50): the beaker's hydrogen sulfate 1.6 g where it was 0.5, its pH 2.3 where it was
  2.9. More acid and water keep more alum in the cold liquor: 6.70 g of crystals at the ice bath where 7.93 g came
  before. The record's report: 7.12 g collected, a yield of 81 % (93 % before). A student who pours over gets less; the
  chemistry is right.
- Why it was not seen at 340's land: the case runs 85 s, in the long tier; main's verification is what runs it.

## 2. The floor (superseded)

What this stage held, before Stage 341 landed its own: `test_alum_lab.cpp`: the crystals held to 70 % of the foil's yield (6.15 g), not 80 %: a hand's tenth over on its acid
must pass. 80 % held only while the record's draw poured short. The other checks are as they were: the balance weighs
the crystals and the liquor's salts dried on them, the water driven off, x = 12 within 0.4, the report holds.

## Open

- Each hand's amount is a draw: an experiment whose result leans on a pour's excess (here the acid) moves by more than
  its record's resolution with each re-draw. A guide that warns of an acid poured over (and a person who pours again)
  would be the experiment's own answer; not this stage.
