# TDD 1045: Reactions run where the reactants meet: on a front's overlap, on a cell's profile

GAME_SPEC §6, §7. On Stage 909 (a front is an age on its link) and Stage 1041 (a field-ordered cell keeps a profile). **Design; nothing is built.**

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
