# TDD 1256: The rounds of a solve that circle its rest (Stage 1256)

Findings, before any code. GAME_SPEC §8 (the solve). From Stage 830's test of a drying film (2026-12-24).

## 1. The fault

A gram of alum and some 13 mg of its acid liquor, heated toward 447 C. On main 144 to 154 solves of its film, from 57 to
122 C, are given up: "no rest in 64 rounds of the same phases" (`diag`: nine cases, three amounts of liquor by nitrogen,
air and oxygen). Before Stage 1187 the dry shortcut hid them: it took an answer of less entropy than the cell.

`CHEM_EQ_TRACE` shows why. The rounds' slope is an ideal mixture's. At the range's edge the coefficients turn faster
than it says, a full step overshoots, and from round 7 on the rounds go round their rest, 3e5 to 3e6 quanta a step. The
swing Stage 297 mends is of one step against the last; these turn over some six rounds.

## 2. Tried (a prototype, not on this branch's code)

Where the rounds come no nearer in N rounds, at most half the step, then a quarter, an eighth. With N = 8 a case that
gave up 154 gives up 10, another 27 of 146; but in air and oxygen the count stays near 168, and N = 6 or 12 do little.
Not a rule yet: how it depends on N says the cause wants a better slope at the edge, not a smaller step.

## 3. What a solve that rests says of the film

In the case solved best the film does not dry at 350 s, as on main. The alum melts in its own water near 137 C, the film
stays at the range's edge to some 240 C, and at 900 s and 272 C 284 quanta of water are left of 7e6. So main's "dry at
341 to 360 s" may be what the solves given up leave behind and no measure of the film. Not settled: which of the two
states has the more entropy at 127 C, where main's film goes dry.

## 4. Next

- the two states' entropy at 127 C;
- the coefficients' own slope in the round's system at the edge (`excess` has its derivatives for the potentials);
- then the test's limits, asked of the user before they are changed.
