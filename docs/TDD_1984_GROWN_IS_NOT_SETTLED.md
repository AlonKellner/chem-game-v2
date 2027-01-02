# Stage 1984: crystals grown on the floor are not haze

`lab_tests.nickel_jumps.1` (the user's bottle of a nickel salt boiled down, Stage 1413) failed on main from run 53305067019 (e39c5e859): two jumps, 1.66 s and
1.86 s into its play, over 10 tiles. Stage 1818 passes it (run 53322622075), Stage 1906 fails it (run 53322623612): it came with Stage 1906.

**The cause** (a trace of every frame). Since Stage 1906 what a liquid holds up is drawn on its way to the lab's over 0.3 s, by the *share* of the solids that
is up. In this bottle new crystals grow on the floor. What is up stays 0.0024 to 0.0027 mL, and its share falls from 0.51 to 0.16, as the whole grows from 0.005
to 0.014 mL. Nothing settled; but the share was eased as a settling is, and for a third of a second a part of what had just grown was drawn as haze. With this
easing alone switched off no jump is found; with any other of Stage 1906's switched off they stay.

| What | Was | Is |
|---|---|---|
| what was up (`hold_up`, `ui_compose.cpp`) | its share of the solids then | that amount, as a share of the solids now, where they grew since (`there_before`) |
| whether a step took up or let down a visible part (`picked_up`) | the two shares compared | the same |
| what lies meanwhile, where the solids grew | as it lay before, scaled | as the lab has it now |

Where the solids did not grow (a stirring, a settling, a pour) all is as it was. Only what is drawn changes: no reading, no record.

## Tests

`test_nickel_jumps.cpp`, both cases, as they were: the first fails on main and passes here. Beside it `test_flip_1710.cpp` (a stirred powder poured off, a second
pour before the first's end) and `entropy`'s first crystals (Stage 1943) pass.
