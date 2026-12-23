# TDD 910: the long experiments held after a land that changes the simulation

Tooling only: no behaviour of the lab and no record moves. No limit changes, only when it is held.

## Why (Watch, 2026-12-23 05:27; the inbox's request 555; Gate's three points)

`battery` cost 3.07 times its record on main from 00:36 (Stages 697 and 704, one train). It was found at about 05:20: the long
experiments' instructions are held once a day (Stage 678), GitHub's runners count none. The last hold before that was 24.7 h and
32 lands back, and finding the land took a person's half hour with builds that happened to lie about.

| Phase | What | Test |
|---|---|---|
| 1 | a land that changes `MOVERS` (the kernel, the tables' reader, the lab's `lab*.cpp`) makes the hold due: the Mac quiet, two hours after the last hold at the soonest; six hours after that land whether it is quiet or not | `pace_daily.py --self-test`: due at two hours and not a second before; not without such a land; not while busy, until six hours |
| 2 | a slowdown not known before with several lands to blame: the dearer experiments alone held at the middle land, by halves (`narrowed`, six at most, none begun after 90 min; Dev) | eight lands, each in turn the first dearer: found in three holds; one that cannot be told ends it with those left |
| 3 | the alarm waits for the halving, two hours at most, and names what is left | self-test: quiet while it runs, told if the run died |

A forced hold on a busy Mac may raise the alarm: the hold counts instructions, the same within 0.3 % under any load (Stage 676);
battery gave 3.50 to 3.52 on five builds with the machine at load 25.

Several experiments made dearer by different lands: the first of those lands is named, the others by the hold after its fix.

## Tried on battery's own case

The nine lands of the train of 00:36 (704, 652, 742, 706, 697, 702, 782, 768, 725), `held_at` and `narrowed` as built: 697
dearer, 742 dearer, 652 dearer, 704 dearer: 704 blamed, in four holds. Sep found the same by switches in the code (Stage 909).
