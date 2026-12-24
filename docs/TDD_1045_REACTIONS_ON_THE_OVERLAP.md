# TDD 1045: Reactions run where the reactants meet: on a front's overlap, on a cell's profile

GAME_SPEC §6, §7. On Stage 909 (a front is an age on its link) and Stage 1041 (a field-ordered cell keeps a profile). **Built (2026-12-23): "Built" below; what stands before it is the design as it went.**

The user (2026-12-23, through the inbox): "If a single cell with profiles is simulated as if it's homogeneous it's wrong. When there's a real
material gradient, I want it estimated by having two cells and some overlap between them, and the reactions are on that overlap, so a
non-diffused layer reacts slower than extremely diffused layers which are almost fully mixed."

## The measure, written before it was run

`tools/research/overlap_reference.cpp`: A above (A0), B below (B0), a flat front of age t, both layers deep against it, A + B -> products at rate
k a^m b^n. The number compared is the amount reacted per area, N, from the front's making to t. Three ways:

- **Reference**: the reaction-diffusion equations on a fine graded grid. It counts only if (a) halving grid and steps moves N by under 1 %;
  (b) it is within 2 % of the closed form at the slow end (tau = 0.01) and of the instant front's (Danckwerts's moving front) at tau = 1e5.
- **Today**: two cells, 909's flux between them, each cell reacting at its mean.
- **Overlap**: the slow rate S = k times the integral of a^m b^n over the undepleted error-function profiles (m = n = 1: k A0 B0 sqrt((Da + Db) t / pi));
  the fast rate F, the instant front's flux; the two in series, 1/R = 1/S^p + 1/F^p to the 1/p. p = 1 and p = 2 are both tried and both reported.

**Cases**: tau = k C t (C the larger concentration, to the law's order less one) from 0.01 to 1000 by tens; A0 : B0 = 1 : 1 and 1 : 10; Da : Db = 1 : 1 and 3 : 1;
orders (1, 1) and (2, 1).

**Limit**: the overlap's N within 15 % of the reference's at every case. A p that fails is said to fail; p is not tuned between the two, and
the limit is not moved. If neither passes the design says so and offers another closure.

**What is expected, by hand, before the run**: today, for orders (1, 1), is (sqrt Da + sqrt Db) / sqrt(Da + Db) times too fast at the slow end, 1.41 for equal D,
whatever the layers' depth: the dilution cancels, for a cell twice as deep holds half the concentration over twice the room. At the fast end
it is right for equal A0, B0 and D, and too fast otherwise (2.4 times at 1 : 10). For (2, 1) the dilution does not cancel: the deeper the layer, the slower.

## What came out (2026-12-23, the first run; `overlap_reference`)

- **The reference**: halved, it moves by at most 0.01 %; the slow end is within 0.4 % of the closed form. The instant front's 2 % is met in six of the eight cases;
  (2, 1) at 1 : 10 gives 0.980 and 0.971 at tau 1e5. That is looked at below; until then those two cases' fast end is not claimed.
- **Today** is 0.68 to 2.67 of the reference: at the slow end 1.25 to 1.42 too fast at every order; at 1 : 10 and fast, 1.9 to 2.7 too fast; too slow only for
  (2, 1) at 1 : 1 from tau 10 up (0.68 to 0.95). The expectation above was wrong for (2, 1) at the slow end: half of it is the B that
  crosses into A's layer, which does not dilute away.
- **The two series forms fail the 15 %**: p = 1 is off by up to 0.226 (too slow, tau 1 to 10), p = 2 by up to 0.285 (too fast). Neither is tuned.

## The other closure, written before it is run

**The link holds the front's profile**, not two closed forms: each reacting species' amount in P parts of the front's own coordinate, z / (2 sqrt(D t)), which
stretches with the front, so P does not grow with its age. The parts diffuse and react by the reaction's own law; the layers stay two cells.

- **Tried**: P = 16, 32 and 64 over z / (2 sqrt(Dmax t)) from -3 to 3, the age's steps a quarter of a doubling, from 1/1000 of the end's age.
- **Limit**: the same 15 % at every case above. The smallest P that passes is the one offered; if none does, the design says so.
- **Its cost** is timed in the same program: seconds a step for two species and one reaction.
- **The fast end of the two cases above**: the reference at tau 1e6 and 1e7, to see whether it goes to the instant front's as it should.

## What the second measure gave (2026-12-23)

| Way | Off the reference at its worst, 48 cases | The 15 % |
|---|---|---|
| Today, two mixed cells | 0.68 to 2.67 times | fails |
| The closed forms in series, p = 1 / p = 2 | 0.226 / 0.285 | fail |
| The link's profile, 16 / 32 / 64 parts | 0.239 / 0.132 / 0.069 | 16 fails, **32 passes**, 64 passes |

The fast end of (2, 1) at 1 : 10 goes to the instant front's: 0.990 to 0.994 at tau 1e6, 0.997 to 0.998 at 1e7. Timed: 1.4 us a step at 64 parts, two species,
one reaction, a bare power law, on a busy Mac. **Not measured**: fronts as wide as their layers, more than one reaction, products that react on, equilibria.

## The design (proposed)

1. **One reading for both cases.** A cell answers "where in you do these species lie" with parts, each a share of its volume and its concentrations. A mixed
   cell has one part, and its reactions stay bit for bit as they are. A layer beside a front has its bulk and the link's parts on its side; a field-ordered cell
   has 1041's parts. A rated law is summed over the parts, never read at the mean.
2. **The link's profile**: 32 parts of z / (2 sqrt(Dmax t)), t Stage 909's age, only for species of a rated reaction whose reactants lie apart on its two sides.
   It says where in the layers the amounts lie; the layers' own integers stay the only amounts, as Stage 546's fronts do.
3. **Conservation**: what a part reacts goes through `transform` in the layer the part lies in, whole quanta, the remainder carried. Reactant and product are
   moved between the layers by 909's flux alone.
4. **Its end**: when the front reaches as deep as a layer, or `MERGE_BELOW` joins the two, the profile is dropped and the cells react mixed.
5. **Equilibria** (acid under base) are the instant front, and are not solved part by part here: a settle a part would cost far more. The closed form of
   the moving front gives their flux. Its own stage after this one.
6. **Tests**, limits as above: the engine's own front against this reference within 15 %; iodide under persulfate at its sourced k and D; the end not hanging on the
   step's length; an invariant that a link's parts sum to what its layers hold. **Measured before and after** on benches that hold layers with a rated pair.

## The design above is withdrawn; a third closure, written before it is run

The user challenged Stage 1041's 512 shares as cells under another name (Sep, 2026-12-23). The 32 parts above keep their own amounts from step to step, so
the objection holds for them too. What is wanted: a shape of a few numbers, its points worked out when read and holding nothing.

**One number.** Beside 909's age t the link keeps, for each reaction, X: what has reacted in the front, per area.

- The profiles with no reaction, a0(z) and b0(z), are the two error functions at t, each with its own D.
- What is used up at z is x(z): what a closed batch that began at (a0(z), b0(z)) would have used by the same law after one "dose" theta, the same at
  every z. theta is the one that makes the sum of x(z) equal X.
- Then a = a0 - x, b = b0 - x, and the rate is the sum of k a^m b^n; X grows by it.
- **Why this family**: at no dose it is the slow form, exactly. At a full dose x = min(a0, b0), which for equal D is the instant front, exactly (a - b is
  conserved, so it is still the error function). Nothing in it is chosen to fit the reference. For unequal D the full dose is not exact.
- **Tried**: 8, 16 and 32 points over z / (2 sqrt(Dmax t)) from -3 to 3, the steps of the age as before. **Limit**: the same 15 % at all 48 cases; the fewest points that
  pass are offered; if none does, the design says so.

### What it gave (2026-12-23)

| Way | Kept on the link | Worst of the 48 cases | The 15 % |
|---|---|---|---|
| One number, 8 points | X | 0.099 | **passes** |
| One number, 16 points | X | 0.106 | passes |
| One number, 32 points | X | 0.109 | passes |
| 32 parts (withdrawn) | 32 amounts a species | 0.132 | passes |

- 8 points read a little better than 32 by luck: the closure's own error, its points refined, is about 0.11, at Da : Db = 3 : 1 and A0 : B0 = 1 : 10. For equal D the
  refined closure is within 0.042 everywhere, that much at the slow end, where all ways step the age alike.
- **Cost**: 400 us a step at 32 points by this program's plain bisection (50 rounds). 8 points and a Newton step from the last dose should be some 5 to 15 us: an
  estimate, to be timed in the engine before anything is asked to land.
- **Not measured**: two reactions that share a species in one front; products that react on; a front as deep as its layer; equilibria.

## The design (proposed, in place of the one above)

1. A link between two layers keeps, beside Stage 909's age, **X for each rated reaction whose reactants lie apart on its two sides**. No parts are kept.
2. The rate is read at 8 points over the overlap, worked out from the age, X and the two layers' concentrations, and gone when the step is over. Each species'
   error function takes its own D. The points stop at a layer's far face (Sep: a layer thinner than its front).
3. The amounts stay in the two layers' integers alone; what reacts goes through `transform` in the layer its point lies in; 909's flux alone moves amounts across.
4. **The age is an effective one, no clock** (Sep): reset to 0 (a pour, an overturn, stirring), X goes to 0 with it. Where a landing makes the age grow, X stays, capped at what the
   new overlap can have used. A `SETTLED` link has no front: its layers react mixed, as today.
5. A cell with a profile of its own (Stage 1041, its design now with the user) is read through the same call, `parts(cell)`: shares of volume and concentrations at
   the shape's points, which hold nothing. Sep will offer it.
6. Equilibria, and two reactions sharing a species, are later stages, each measured first in this way.

## Accepted (inbox question 888, A, on the user's behalf, 2026-12-23)

Built after Stage 909 lands. It is timed in the engine before a land is asked; more than a few % of a step on a bench with a front goes to the inbox first. Two rated
reactions that share a species in one front stay mixed, listed known wrong. Equilibria (acid under base) are the next stage, measured this way first. Stage 1041's
profiled cells come through the same call once their design is settled.

**The solver** (after the acceptance): Newton in ln dose from the last step's dose, the slope from the same pass over the points. at most 1.1e-09 from the bisection's; 0.57 us a step on the mean, 0.95 at most; 5.0 rounds at most
(the program's bare power law, on a busy Mac; the engine's activities and its transforms come on top).

**8 points, for 4 do not do** (the user, 2026-12-23: layers, cells and profiles minimal, "I just don't want to overcomplicate any of them while being nonrealistic"; the
inbox: keep 8 only if 4 misses the limit). By the same evenly spaced rule 4 points are off by up to 0.451, past the 15 % in 30 of the 48 cases; 8 by 0.099, in none. The
points hold nothing either way: the link keeps the one number.

## Built: the read alone (`chem/overlap.hpp`, 2026-12-23)

**Three reactions are reached**, all that the data holds with a sourced rate in solution: crystal violet's fading, peroxide with iodide, persulfate with iodide. Each is first
order in each of two species, so a dose's use has a closed form and no solver of general orders is built. (2, 1) stays measured above and is not in the engine.

**The share.** A layer reacts at its own law's rate, activities and all, by a share: the mean of the product over the product of the means. No front, no share: 1, exactly.
A front is no wider than its path is (Stage 909: the layers' middles apart), and as the layers grow alike the share goes to 1 with no switch.

**Two numbers, not one.** The design above keeps one X a reaction. In the research program the profiles were given; in the engine they are read back from the two layers' amounts, and that
needs what reacted in each layer. The same test, 24 cases of orders (1, 1) stepped as the engine steps, against the fine grid; the limit of 15 % as set before:

| Kept on the link | The points hold | Worst | The 15 % |
|---|---|---|---|
| Nothing, layers mixed (today) | | 1.424 | fails |
| X | the profile at their middles | 0.216 | fails (2 of 24) |
| X in each layer, one dose | the profile at their middles | 0.204 | fails |
| X | their interval's mean | 0.216 | fails |
| X in each layer, one dose | their interval's mean | 0.097 | passes |
| **X in each layer, a dose each** | **their interval's mean** | **0.057** | **passes** |

What missed was bookkeeping: amounts the points did not account for were read as lying past the front, all through the layer. The points at their middles held 16 % too little of
what the slower species had carried across; one X left each layer's part of it to a guess.

## Built: in the engine (2026-12-23)

`Simulation::read_fronts` reads each young front as the step's reactions begin; `react` takes the law's own extent times the layer's share; what reacted in the front is added to its
link (`Edge::front`), which rides with its age where layers move, and is saved with it.

**The bench**: 100 mL of potassium persulfate at 10 mM over as much potassium iodide at 10 mM, both in 0.5 M sodium nitrate, 20 C, k and D the data's own (`test_front.cpp`).

| | Overlap | The same build, its fronts not read (mixed) |
|---|---|---|
| Reacted in five minutes, of k a0 b0 sqrt((Da + Db) t / pi) integrated (limit 15 %) | **1.024** | 1.349 (fails) |
| Ten minutes at steps of 1 s, of that at 1/60 s (limit 2 %) | 0.994 | 0.999 |
| Ten minutes at steps of 60 s, of that at 1/60 s (limit 15 %) | 0.945 | 0.944 |

**Its cost** on that bench, where the front reacts at every step: 41.03 against 40.95 G instructions, 0.2 % (some 4,000 of 2.3 M a step), each run twice.

**Not mended**: two rated reactions that share a species in one front; equilibria (acid under base); gases; two layers side by side (Stage 112's), and a tube's run and mouths.

## The records

**This stage moves none.** No experiment of the catalogue lays one of these pairs over the other and leaves it: every run that holds a pair (`crystal_violet`, `peroxide`, `iodine_clock`,
`rate`, `rates`, `redox_titration`) is digest for digest that of a build without the stage (Stage 880's, main 65e0c4936 and its range warnings alone); `triiodide` is main's record as it stood.

The full run on the runners parted from main's records in 67 experiments, 14 readings of three beyond their resolution: `antacid`, `copper_cycle` and `boiling_point`, conductivities all, by at
most 0.008 % of the value (78 of a resolution). The build without this stage gives those three the same new records digest for digest: main's were stale. **Those three are made again here**, listed
for the user; the 64 others, within resolution, are left as main has them. Which land moved them was not found: it came after 63c86248b and by 65e0c4936.
