# TDD 450: a held reaction cuts the step by a quarter at most

GAME_SPEC §3 (the guide), §19 (the pace, R-CORE-1: 100x in every experiment). Stage 438 left alum's floor Open: the
second ethanol wash, dried on the suction flask, ran at some 36x where 100x was asked.

## 1. What held alum's drying

Alum's step 19 ("Dry on the suction") at 100x: 39 steps a sample where its cap is 5 or 6. A trace of the guide
(`CHEM_GUIDE_TRACE=1`, its second part) shows a sawtooth of nine steps:

| Step | What the crucible's alum crystallization did | The guide after |
|---|---|---|
| 0.27 s | reached its share: took 11,121 quanta | 0.53 s |
| 0.53 s | reached its share: took 23,563 | 1.07 s |
| 1.07 s | **used up** the film's aluminium: asked 185,795,391, took 42,556 | **1/240 s** |
| 1/240 s, 1/120, … | grows by twice a step | 0.27 s, eight steps on |

Stage 125's held rule cut the guide by what the reaction took over what it asked: `h × took/asked / 0.8`. Here that
share is 2.3e-4, so the cut reached the guide's floor (1/240 s) at once.

The film at that point (the golden record's second point) is 0.62 g of acid liquor:
- potassium ion 0.034 g;
- sulfate and hydrogen sulfate ions 0.074 g;
- aluminium ion 0.003 g;
- a speck of foil, 0.002 g, still dissolving.

Over 6.8 g of crystals, the aluminium is what runs out: the crystals take it as fast as the foil and the drying
supply it. What the crucible took a second, by the step's length:

| Step (s) | 0.033 | 0.067 | 0.133 | 0.27 | 0.53 | 1.07 |
|---|---|---|---|---|---|---|
| Quanta a second | 81k | 67k | 51k | 42k | 44k | 40k |

From 0.13 s up it is about the same. A shorter step buys nothing but the steps: the reaction is held by its supply,
not by its step. (The shortest steps take more because they follow a long one: the pool it left is taken first.)

## 2. The rule

A held reaction cuts the guide by its share, as before, but by a quarter of the step at most. This is the bound the
guide's own rule keeps (`follow_guide`: twice at most, a quarter at least, of what a step changed). A reaction that
needs a much shorter step reaches it in a few steps, a quarter each. A reaction held by its supply loses at most
three quarters of its step, and grows back in two.

The other exemptions are kept: one that took nothing (Stage 132), one under GUIDE_QUANTA (Stage 175), and a liquid's
trace (Stage 256).

## 3. Records

Every experiment's strict run, against its golden record on the runners
(`make remote CMD='... verify {item} --modes strict --check bench/verify' ITEMS=@experiments`):

| Experiment | Its readings | The most moved |
|---|---|---|
| alum | 966 moved, every one within its resolution | 0.247 of its resolution |
| precipitate | 69 moved, every one within its resolution | 0.005 of its resolution |
| every other | the same digest | — |

Both records are made again (CLAUDE.md, step 4: within resolution).

Alum's pace (`chem_tool pace alum -v --part 2`, its step 19):

| | Steps a sample at 100x's cap | Lab s a CPU s |
|---|---|---|
| Before | 39 | about 100 (36x) |
| After | 17 | about 245 (88x) |

The pace record (`data/pace.json`, made again by `make records`): alum's samples at 100x's cap take 12,338 steps
where they took 14,857 (its four parts' 7,619, 1,397, 2,782 and 3,059; now 7,591, 1,419, 973 and 2,355). The parts
begin at other points now (their points are placed by the CPU's time), so a part's own steps compare loosely: the
third, which holds the drying, went 2,782 to 973, its most in a sample 39 to 21. At the 10x cap the steps are as they
were (26,920; 26,863): there a step is a sixth of a second at most, under where the film is used up.

## 4. Tests

The guard is alum's pace record (`data/pace.json`, its parts; ctest `pace_alum*`). Each part's steps are held to
within a tenth of the record, so the old cut would fail it.

The readings are held by the golden records (`verify_golden.*`): alum's within its resolution of the old.

A small bench was tried as a `test_guided.cpp` case: a filter crucible on its suction flask, its crystals wet with
water, with ethanol, and with the film's own ions and a speck of foil at 14 °C. None of them reached the held
regime: the film dissolved crystals, or dried, before anything was used up. Alum's case comes about only after half
an hour of the experiment's own drying.

## 5. Phases

| Phase | What | State |
|---|---|---|
| P1 | The trace: the held rule's sawtooth, the crucible's take a second | done |
| P2 | The quarter bound; every golden record on the runners | done |
| P3 | Records: alum's and precipitate's (within resolution), alum's pace | done |
| P4 | Docs: GAME_SPEC §3, CHANGELOG, ARCHITECTURE | done |
| P5 | The user's look and sign-off | waiting |

## 6. Open

- The drying cake reads somewhat differently at long steps than at short ones. On a small bench (the film's ions, a
  speck of foil), its water was 0.004 g off after two minutes, and its temperature 0.4 K. That is evaporation cooling
  read over a long step, and it was the same before this stage (the held rule is not reached there).
