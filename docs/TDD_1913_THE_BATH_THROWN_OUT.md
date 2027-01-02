# Stage 1913: the ice bath thrown out (`reported:1798253644`)

The record of `ammine` read an ice bath after a wait that ends on a crossing: the crucible back at 19.5 C (step 23). It nears the room's 20 C slowly, and at 60x the
wait ends on a whole second, in which the bath melts. So 1e-4 K moved the end by a second, and the ice by 2.7 of its resolution, as reported. A stage
that did nothing could be blamed for it (1456 was).

## 1. Measured

The lesson played with its room at 20 C and at 20 C plus and less 1e-4 K; the most any reading moves, in resolutions:

| | + 1e-4 K | - 1e-4 K |
|---|---|---|
| as it was | 0.29, the bath's ice | **1.17**, the bath's ice; the next reading 0.1 |
| the bath thrown out | 0.24, ethanol's conductivity | 0.02 |

The ice was the only reading that could pass its resolution. No tolerance is changed.

## 2. The mend

The bath has no work after the crystals are grown (step 11, "Out of the bath"), and stood melting to the end, 370 g of ice to 292. The step now has it thrown out
too: "The ice bath is done with: carry it to the trash, at the foot of Supplies." What is in the trash is frozen (Stage 61) and nothing reads it. Storage was
tried first: what is there goes on melting.

It is the same step, so every later step keeps its number.

## 3. What a tutorial can ask

A check's `place` may be "trash", and a strict step's drag may end there. Neither could be written before.

## 4. Tests

`test_thrown_out_1913.cpp`: a strict step takes its thing to the trash, no other thing, and not to Storage; the lesson throws the bath out and nothing after it asks for it.

## 5. The record

`ammine`'s is made again: the bath's readings are gone from step 11 on. Of the others none moves by more than 0.78 of its resolution (the conductivity of the ethanol). Its time at a person's pace is 686.5 s, 677.1 before: one thing more to carry, and a
sentence more to read.
