# TDD 152: A cell's equilibrium as one solve (Stage 152)

The redesign's T-CORE-5 (`docs/roadmap/REDESIGN.md` §2, §4; R-CORE-1, R-CORE-3): the solver, alone. It finds a
cell's fast equilibrium as one problem, in what the cell's fast reactions conserve (Stage 150's components), and is
held to what the step's settling finds today. It is not put in the step: that is T-CORE-6.

This document has two parts: **the model as the code has it** (what the solver must reproduce), read from main at
70eeefcfd, and **the solver's design**.

## Part 1: the model as coded

Notation: `n_i` in mol (quanta × 1e-12); energy in J (quanta × 1e-9); `T0` = 298.15 K; `R` = 8.314462618;
`P°` = `P_STANDARD` = 1e5 Pa; `P_room` = `CellMeta::room` (101325 Pa unless the bench says); `S_K` = 1/0.018015 =
55.5093 mol of water a kg. File and line as at 70eeefcfd.

### 1.1 A species' standard potential

One form for every phase (`thermo.cpp:2886`, `:2594`; the same pieces in `enthalpy_at` `:534` and `entropy` `:2542`):

    mu°_i(T) = hf_i + cp_i (T - T0) - T [s0_i + cp_i ln(T / T0)]

- `hf`, `s0` and a constant `cp` a species (`species.hpp:190-193`). There is no heat capacity that varies.
- Standard states: a gas at 1 bar; a solute at 1 mol/kg; a liquid and a solid pure.
- **Under pressure**, in a sealed or pressed cell only (`potential_over`, `thermo.cpp:1987-1995`), with
  `p = P - P_room`: a solid `+ v_i p`; a liquid or solute `+ v_i(T) (p - kappa_g(T) p^2 / 2)`; a gas and a wall
  nothing. An open cell's `p` is 0: the condensed data count as at the room's pressure.
- A wall (glass, latex, foam, porcelain) is in the cell's enthalpy and heat capacity, takes no room, is in no mixture,
  has entropy `s0 + cp ln(T/T0)` and never reacts.

### 1.2 Activities

`mu_i = mu°_i + R T ln a_i` (+ the pressure term). `log_activity` (`thermo.cpp:1311-1361`) on a `Mix` (`mix_of`,
`:1227-1254`), whose sums are: `gas` (all gas); `liquid` (every liquid species, unweighted); `solvent` (the liquids
that dissolve, each times its `solvent_weight` = its molar mass over water's, 1 for water); `particles[j]`;
`dissolved` (all particles).

| Kind | ln a | Absent or undefined |
|---|---|---|
| Gas | `ln((n_i / N_gas) P / P°)`; P the room's (open), the sealed model's, or the layer's | absent where it or the gas is nought |
| Solid | 0, always, at nought too | never |
| Liquid | `ln x_i` (`x_i = n_i / N_liquid`; exactly 0 where it is all the liquid), and where it dissolves and there is solvent `- w_i (dissolved / solvent) + w_i solvent_excess`, and `+ liquid_ln_gamma` where the liquids mix non-ideally | no liquid in the cell: 0, or -inf where something is dissolved; other liquid but not this: absent |
| Aqueous | `sum_j count_j [ln m_j + ln gamma_j]`, `m_j = particles[j] / solvent × S_K` (per kg of the dissolving liquids, weighted) | no solvent: undefined; a particle at nought: absent |

- Every aqueous species that is not retired is one particle, once. Retired formula units are made their ions when set
  (`world.cpp:325-334`). In practice a species is a particle.
- `solvent_excess = (F - sum_j m_j ln gamma_j) / S_K` (`thermo.cpp:1076`). So a dissolving liquid's term is
  `-w_i phi sum(m) / S_K`: the dilution in its linear form, not the logarithm of a mole fraction.
- **Ionic strength** `I = ½ sum m_j z_j^2`; `Z = sum m_j |z_j|` (`thermo.cpp:1011`).
- **Pitzer** (`thermo.cpp:978-1077`), `F = G_ex / (w R T)` per kg:

      F = -A_phi (4 I / b) ln(1 + b sqrt(I)) + sum_pairs m_c m_a (2 B_ca + Z C_ca)
      B_ca = beta0 + beta1 g(alpha1 sqrt(I)) + beta2 g(alpha2 sqrt(I)),   g(x) = 2 [1 - (1 + x) e^-x] / x^2
      B'   = (beta1 h(alpha1 sqrt(I)) + beta2 h(alpha2 sqrt(I))) / I,     h = e^-x - g
      C_ca = Cphi / (2 sqrt(z_c |z_a|))
      ln gamma_j = sum_{pairs with j} m_other (2 B + Z C) + (f' + sum 2 m_c m_a B') z_j^2 / 2 + (sum m_c m_a C) |z_j|
      f' = -A_phi [(4 / b) ln(1 + b sqrt(I)) + 2 sqrt(I) / (1 + b sqrt(I))]

  `A_phi` = 0.392 and `b` = 1.2 at every temperature. Terms there: beta0, beta1, beta2, Cphi, alpha1, alpha2. Not
  there: theta, psi, lambda, any neutral with an ion. At `I` = 0 the excess is skipped. `g` and `h` by series under
  `x` = 1e-3.
- **NRTL** (`thermo.cpp:603-630`, `:909-974`) over the cell's liquid species (8 at most), `x` over liquids alone,
  `G_ij = exp(-alpha tau_ij)`, parameters at every temperature, a pair not listed `tau` = 0:

      ln gamma_i = sum_k x_k tau_ki G_ki / sum_k x_k G_ki
                 + sum_j [x_j G_ij / sum_k x_k G_kj] (tau_ij - sum_m x_m tau_mj G_mj / sum_k x_k G_kj)

- **The flash** (`thermo.cpp:646-906`), only where a listed pair `splits`: Michelsen's Q over the phases' shares;
  with more than one phase left each liquid's `liquid_ln_gamma_i = ln a_i(the largest phase) - ln z_i`. What is
  dissolved is in the whole of `solvent`, not a phase.
- **Born** (`thermo.cpp:1091-1205`), only with a dissolving liquid other than water: an ion's
  `ln gamma_j += BORN z_j^2 / r_j (1/eps - 1/eps_w)`; a liquid's
  `liquid_ln_gamma_k -= BORN (sum_j particles_j z_j^2 / r_j) (d eps / d n_k) / eps^2`; `eps` the mixture's at 20 °C.
- **The one Gibbs function these come from** (inferred from their consistency), an open cell, `S_w = sum w_l n_l`:

      G / RT = sum_i n_i mu°_i / RT + sum_g n_g ln(y_g P / P°) + N_liq sum x ln x + N_liq gE_NRTL(x)
             + sum_j N_j (ln m_j - 1) + (S_w / S_K) F(m) + G_Born / RT

### 1.3 A reaction's affinity

`A = -sum nu_i mu_i`, J/mol, positive forward (`thermo.cpp:2569-2574`, `:2884-2900`). A made species absent: +inf;
a consumed one absent: -inf; both: 0; an undefined one: no affinity.

**The probe at an extent re-solves the temperature (and pressure) from the energy** (`AffinityProbe::at`,
`thermo.cpp:2789-2902`), so the equilibrium the step finds is at the cell's held quantity, not at a temperature:

| Cell | Held | So what is greatest |
|---|---|---|
| Open | H at P_room: `T(x) = T0 + [C (T - T0) - x dHf] / (C + x dCp)` | entropy at (H, P) |
| Sealed | `E = U + P_room V` at V: the `Sealed` model solved | entropy at (E, V) |
| Pressed, no cushion | `E + over × taken` at P | entropy at (H_P, P) |
| Pressed, a cushion | the layer's and the cushion's energy together | entropy with an isentropic cushion, gamma 5/3 |

`affinity()` and `affinities()` (`thermo.cpp:2581-2638`) take a temperature given: the joint solve's.

### 1.4 Energy and temperature

- **Open** (`thermo.cpp:515-519`): `E = H = sum n_i [hf_i + cp_i (T - T0)]`, so `T = T0 + (E - sum n hf) / sum n cp`.
- **Sealed** (`Sealed::at`, `thermo.cpp:113-177`), `V_g = by[g] e_g(T)` a liquid group (solutes with water),
  `A = V - V_s - sum V_g`, `B = sum V_g kappa_g`:
  - `P` the root not below nought of `B P^2 + (A - B P_room) P - n_gas R T = 0`; with no `B`, `n_gas R T / A`;
  - `V_free = max(A + B p, 0)`;
  - `E = sum n hf + sum n cp (T - T0) - n_gas R T + P_room V_free + sum V_g kappa_g p^2 / 2
        - T sum V_g' (p - kappa_g p^2 / 2) + T sum V_g kappa_g' p^2 / 2`;
  - `T` by Newton on `E` (`:182-224`, 64 rounds at most, bracketed).
- **Pressed** (`Pressed::at`, `thermo.cpp:257-277`; the cushion `:312-325`; `layer_state` `:397-417`):
  `H(T) = sum n hf + C (T - T0) + V_s over + sum_g by_g [e q - T (e' q - e kappa' over^2 / 2)]`,
  `q = over - kappa over^2 / 2`; `V(T) = V_s + sum by_g e (1 - kappa over) + n_gas R T / P`; a cushion `c` grows by
  `c [1 - (p0 / P)^(1/gamma)]` and takes `W(P)`.
- **Open and rigid** (`fill`, `sim.cpp:2276-2379`): after settling at (H, P_room), gas is let out at the cell's own
  mix and temperature, or drawn at its parent's (a quadratic for how much), up to eight rounds with the settling
  (`sim.cpp:2627-2655`); short of gas it is `starved`.
- **Sealed together** (`equalize`, `sim.cpp:2572-2625`): a bisection on the share of one's gas that goes to the other.
- **Entropy** as T2 has it (`thermo.cpp:2526-2564`):

      S = sum_{n_i > 0} n_i [s0_i + cp_i ln(T / T0) - R ln a_i] - sum_g by_g [e_g' (p - kappa_g p^2 / 2) - e_g kappa_g' p^2 / 2]

  T2 (`invariants.cpp:1055-1069`): over the cells a step changed, `sum (S_after - S_before) >= -(1e-9 + 4e-16 sum |S|)`.

### 1.5 Volumes

A solid's molar volume is the table's. A liquid's is its 25 °C one times `e(T) = rho(T0) / rho(T)` (Kell's form,
`thermo.cpp:1418-1454`), a solute's its apparent one (it may be under nought) times water's `e`, each
`× (1 - kappa p)` under pressure. `fill_of` (`thermo.cpp:1365-1413`): condensed `V_s + sum by_g e_g(T)`; gas
`n R T / P_room` open.

### 1.6 What gates an equilibrium today

- **`feasible_extent`** (`thermo.cpp:1950-1960`): the least of `amount / |nu|` over what is consumed.
- **`reach`** (`sim.cpp:57-132`): the largest whole extent whose affinity has not passed nought. A gas or a solute
  cannot be used up (its affinity goes to -inf); a solid can; a pure liquid with nothing dissolved can.
- **`stands`** (`thermo.cpp:2235-2253`): a reaction among dissolved species and liquids alone, one dissolved at
  least, with `I` over 20: frozen in the settling, the joint solve and P1.
- **`within_range`** (`thermo.cpp:2289-2313`): an extent stops where `I` would pass 20, a linear bound:
  `room = 20 L - K D`, `c = K dD - 20 dL` a quantum, `K = S_K / 2`, `D = sum z^2 particles`, `L` all liquids.
- **A solid that appears** from nought gets its grains by its grain size, outside the primitives
  (`sim.cpp:1958-1977`).
- **The joint solve** (`sim.cpp:2019-2265`): 16 reactions at most whose every species is there; at the cell's
  temperature (not its energy); a species leaves at under 64 quanta and half its start; applied reaction by reaction
  only down its own affinity.
- **T1** (`invariants.cpp:1000-1023`): every transform in the ledger is down its affinity at the state it met.
- **P1** (`invariants.cpp:1304-1392`): no fast reaction of a cell can still go by `species_count + 1` quanta.

### 1.7 Water's ionisation, twice

- **The table's**, the reaction `neutralisation` from `species.json`: `dG°` = 79941.4 J/mol, pKw 14.0051 at 25 °C.
  The state: every affinity, the settling, P1, T1.
- **`SolutionDef`'s** (`solutions.json:78`, `water_ionisation`, `thermo.cpp:2013-2022`): `g` = 79.885 kJ/mol, pKw
  13.9952. The readers: `ph()` (`thermo.cpp:2065`), and `ion_terms` and `conductivity` (`:2141-2152`), which the
  circuit reads (`circuit.cpp:290`). Their water activity leaves out the liquid's weight, its mole fraction and the
  mixing terms.

### 1.8 What determinism rests on

- `chem::exp`, `chem::log`, `chem::pow`, `chem::cbrt` (the core's own); `std::sqrt` (correctly rounded by IEEE 754).
- Sums over species ascending; particles ascending; pairs in the table's order.
- Functions other code reads and that stay as they are: `thermal_state`, `entropy`, `gas_excess` and `fill_of`,
  `AffinityProbe::at(0)`'s sign (T1), `feasible_extent`, `stands`, `within_range`, `cell_mixtures` (P1).

### 1.9 Where the code is not of one mind

1. **Two molalities.** A solution law's rate takes `amount / (every liquid × 0.018015)` (`sim.cpp:172-183`); the
   activities take the dissolving liquids, weighted (`thermo.cpp:2348-2351`).
2. **`within_range`'s liquid** is every liquid, unweighted; `I` and `stands` take `solvent`.
3. **Gases are at 1 bar, condensed data at the room's pressure**, with no term between. The affinity and the entropy
   agree in this.
4. **Two ionisation constants** (§1.7), 0.0099 in pKw apart.
5. **The joint solve is at a temperature**, the settling at an energy. Its comment says a solid's reactions are the
   settling's alone; the code takes a solid while it is there. It has no `within_range`.
6. **GAME_SPEC §8 says sixteen rounds**; the code takes 1024.
7. `sealed_ratio` gives infinity where gas has no room (`thermo.cpp:1973`); the sealed probe does not ask.
8. `Sealed` gives where its expanding volume is over nought, `Pressed` where it is not nought; `potential_over`
   always takes `kappa`.
9. A gas or solute is never used up; a solid and a pure liquid are.
10. GAME_SPEC §4.6 writes the liquid's term as `-phi n_particles / n_liquid`; the code's is `w_i dissolved / solvent`.
11. `fill`'s quadratic keeps the condensed volume at the temperature before.

## Part 2: the solver

### 2.1 The problem

For a cell of amounts `n0` (whole), energy `E` and its standing, among the species its fast reactions can make of
what it holds: the amounts `n >= 0` and temperature at which the entropy of §1.4 is greatest, with

- **the components kept**: `C n = C n0` (`components_of` the reactions that can go: Stage 150);
- **the held quantity kept** (§1.3's table);
- **what gates an equilibrium kept** (§1.6): a reaction that `stands` is no reaction; `I` stays within 20.

At that point every reaction that can go has affinity 0, and a species that is not there could not be made.

### 2.2 The unknowns

In the potentials of the components, not the extents of the reactions:

- `lambda_j`, a potential a component: a species' potential there is `sum_j lambda_j C_ji`. A species of a mixture
  then has its amount from its activity: a trace costs nothing and is never under nought;
- the amount of each mixture that is there (the gas; the liquid) and of each solid that is there;
- the temperature (and for a sealed or pressed cell its pressure, by §1.4's own models).

The residuals: each component's balance; each mixture's closure (its shares sum to one); each solid's saturation;
the held quantity. Newton on them, the slope the ideal mixture's (`C diag(n) C^T` and its borders, symmetric and
positive: factored in a fixed order, no pivot chosen), the activity coefficients taken from the last round as the
joint solve takes them today. A phase is there or not by the sign of its saturation, a decision the spec allows (§3).

### 2.3 What it gives

- the amounts in real numbers, the temperature and the pressure;
- whether it converged, in how many rounds, and its residuals (a cell it cannot solve is told, never guessed);
- the slopes other solves want: `dT/dH`, `dV/dP`, each potential's by each component (T-CORE-9, T-CORE-10);
- deterministic: the same from the same state, with no state of its own kept between calls.

### 2.4 What it is held to

- **The corpus** (T-CORE-1): every scene's cells as the settling left them. Solved from the state before, the
  solver's amounts agree with the settled whole amounts within the rounding the lattice allows, standing by standing.
  Stage 132's three cases of a dependent reaction set are among them.
- **`native/tests/test_measured.cpp`**: the model at each source's conditions, through the solver.
- **Its properties, over random states**: every reaction that can go at affinity 0 by the code's own
  `AffinityProbe`; the components and the held quantity kept; the entropy not under the start's; the phase rule.
- **The same bits** run to run.

### 2.5 Order of work

1. The corpus's harvest (T-CORE-1; after Stage 132 has landed, which holds `pace.cpp`).
2. The open cell with a gas, a liquid, what is dissolved and solids, ideal first, then with the activity models read
   through the code's own `Mix`.
3. The sealed cell, the pressed layer, the open rigid cell's draw.
4. The slopes.

`thermo.cpp` is not reshaped until Stage 132 has landed (it holds changes there).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 152.1 | The model as coded, read and written down (Part 1) | Done |
| 152.2 | The solver's design (Part 2) | Done |
| 152.3 | The open cell: a gas, a liquid, what is dissolved and solids; mixtures and solids that form | Done: within three quanta of the settling on ten cells made by hand (Measured) |
| 152.4 | The corpus's open cells: the rest's measure in quanta, the activity model's range, the entropy's order | Done: 1,420 of 1,429 |
| 152.5 | GAME_SPEC §8, `CLAUDE.md`, `docs/ARCHITECTURE.md`, CHANGELOG | Done |
| 152.6 | The commit gate, the pre-land, the user's sign-off; the roadmap's row marked | Done: signed off 2026-12-03 ("Approved, land 152 and proceed") |

Left to stages of their own: the sealed cell, the pressed layer and the open rigid cell's draw (the corpus has 124
sealed and 4 pressed); the slopes other solves want; the solve in the step (T-CORE-6).

## Measured

**The open cell's solve beside the step's settling** (`equilibrium: an open cell's solve agrees with the step's
settling`; main at 1c1c573ac with this branch): each cell built at a temperature, solved alone by
`equilibrium_open`, and settled by `Simulation::equilibrate`. The largest difference of any species' amount between
the two, in quanta, and the temperatures:

| Cell | Reactions live (independent), components | Rounds | Largest difference | Temperature, solve against settling |
|---|---|---|---|---|
| Water under air | 2 (2), 2 | 5 | 0.29 quanta | 298.0751151850 K, 298.0751151851 |
| Carbon dioxide over water | 5 (5), 3 | 12 | 0.88 | 298.1700996016, 298.1700996015 |
| Ammonia over water, at 45 °C | 4 (4), 3 | 13 | 0.51 | 318.2669484815, 318.2669484815 |
| Sulfuric acid met by sodium hydroxide | 3 (3), 3 | 21 | 1.20 | 300.0015897087, 300.0015897086 |
| Copper sulfate met by a base (the hydroxide comes down from nought) | 9 (7), 4 | 29 | 1.04 | 298.6625808812, 298.6625808813 |

- At the solve's answer the largest affinity left is 1e-11 of RT and the largest component's imbalance 1e-13 of the
  reacting matter.
- The amounts are of the order of 1e13 quanta: the two agree to a part in 1e13, with the activity models as they
  are (the solve reads the step's own, `detail::activities`).
- **From the cell as the settling left it** the solve is at rest in 2 or 3 rounds and moves no amount by more than
  1.2 quanta: what a step will mostly ask of it.
- **The rounds from far off** (21 where an acid meets a base, 29 where the hydroxide comes down) are a species' fall
  by 26 powers of e at no more than 2 a round. A sum that is a trace (what is dissolved, where nothing was) grows as
  a trace may: before that rule the first three cells took 78, 109 and 115 rounds.

**A mixture that is not there** (`equilibrium: a mixture that is not there forms where it would`): its species are
carried dormant, as a solid that is not there is, and join when it would form: a liquid in a dry cell where one would
stand pure past its saturation, a gas in a cell that holds none where the gases that could be there would together
press harder than the cell's pressure.

| Cell | Rounds | Largest difference | Temperature, solve against settling |
|---|---|---|---|
| Water alone at 380 K: 1.2 % of it boils | 23 | 1.38 quanta | 373.5855103529 K, 373.5855103529 |
| Water alone at 350 K: none does | 4 | 0.51 | 349.9999952667, 349.9999952668 |
| Steam in nitrogen from 330 K: 3.7 % comes down as water | 22 | 2.84 | 354.5733608240, 354.5733608226 |
| Steam in nitrogen at 400 K: none does | 1 | 0 | 400, 400 |
| Steam and carbon dioxide from 320 K: water comes down and takes some of the gas, as carbonic acid and its ions | 30 | 0.64 | 361.9887591038, 361.9887591040 |

**The corpus's open cells** (`equilibrium: the corpus's open cells`; Stage 149's 1,429 open settlings, each solved
from the cell the settling met and compared with the cell it left):

| | Cells |
|---|---|
| Solved | 1,420 of 1,429 |
| Within 2 quanta of what the settling left, every species | 943 |
| Within 10 | 1,110 |
| The solve's entropy over the settling's by more than 1e-9 J/K | 395 (the most 2.0e-3 J/K) |
| The solve's entropy under the settling's by more than 1e-9 J/K | 221, none by more than 5.9e-9 J/K (the rounding of the solve's amounts to whole ones) |
| Held at the edge of the activity model's range (apart: the settling's rule there is another) | 6 |
| Rounds a cell | 7.4 on average, 38 the most |

**The settling often leaves a cell short of its balance, and the solve does not.** Where the two differ by more
than a few quanta, the solve's state is the one of more entropy at the same matter and energy, by the step's own
measure (`entropy`, what T2 holds). The settling takes a reaction at a time to its last whole quantum, and a way
between two species there is much of that passes through one there is a quantum of, or none, moves a quantum a
round:
- `yield`, step 10: 183,171 quanta of the copper hydroxo ion stand untouched in a strong base where the balance
  holds 0.13 (they come down as the hydroxide and go on as the tetrahydroxo ion), the way through a free copper ion
  of which there is one quantum;
- `carbonate_curve`, step 2: carbon dioxide stands over a carbonate solution, its bicarbonate at 745,436 quanta
  where the balance holds 6,270,651, the way through a hydrogen ion of which there is none.

Agreement is worse where the joint solve took part (310 of 516 cells with no solid within 2 quanta) than where the
sweep alone did (345 of 399). This is what Stage 132's survey met from outside as scenes held to the least step by
"a solid that grows or goes through a refilled solute" and "an ion at a titration's end point": the fast equilibria
themselves creep. With the solve in the step a cell is at its balance each step, and readings in such scenes will
move by more than a last digit: T-CORE-6's to show.

**The 9 it does not solve:** 3 have a round with no answer (`combustion`: ethanol alone as the liquid); 5 find no
rest in 200 rounds (`demo`'s boil-down, a `ksp` solution, oil over a solution, the pressure session's last wait); 1
has no activity for an ion (a `ksp` solution drying). Each a case to learn, listed under Open.

**The activity model's range** (GAME_SPEC §10; `within_range`): the ionic strength by every liquid, 20 mol/kg at most,
is a bound with a multiplier of its own, taken up as soon as a round crosses it and let go where it would pull the
other way. Five cells whose liquid goes with its ions still in it (the capillary's threads, `separate`, `ammine`)
were unsolved without it. Where it holds a cell (`bounded`), some reaction that could still go stands, and the
settling's own rule there is another (a reaction at a time is stopped at the edge, and one already past it is not
held): the entropy's order is not asked of those six.

**When a cell is at rest.** A full step that moves nothing by a fiftieth of a quantum (a small amount's step counted
as if it were of ten thousand quanta: its share to a part in a million). Where an amount hangs on a small difference
of large ones (the steam of a cell at its boiling point, by its enthalpy) the steps stop falling at a share of a
quantum, and two rounds no better than the best are rest. With a share of the matter as the measure, as at first,
four cells at their boiling point found no rest in 200 rounds.

**Found on the way:**
- a component none of whose species takes part yet (the charge, where nothing is dissolved) has no balance to
  write: its row is its potential set to nought, no one's yet;
- a liquid that forms starts at a quantum, and what dissolves in it at a billionth of one, so that it starts dilute;
- a trace falls by thirty powers of e in a round at most.

With the conserved sums as Stage 150 gives them, two balances that both hold the solvent are
the same row to the last digit, and a round's system has no answer. The sums are put, each round, in the basis of
the species there is most of (`in_basis`: each of them in one sum alone).

## Open

- **The 9 corpus cells it does not solve** (Measured): a state on the edge of a mixture forming or going, where the
  rounds go back and forth; a liquid that is not water alone; a solvent of two liquids with next to no water.
- **What the corpus's comparison can hold.** A line's "after" is what one call of the settling left, not the cell's
  balance, so "the same as the settling" holds only where the settling got there. The oracle that holds everywhere
  is the entropy's order, and the code's own affinities at the solve's state.
- **Several gases forming together.** The solve lets a gas form where the gases that could be there would together
  reach the cell's pressure; the settling tries each reaction alone, so two gases that only together reach it (steam
  and carbon dioxide out of a warm solution) form in the solve and not in the settling. A difference to show when the
  solve is put in the step (T-CORE-6); no test holds it yet.
- **A mixture that goes** (a liquid boiled dry, the last of a gas) is not taken out: its species stay as traces.
- **A cell already past the range when it is met** is brought back to its edge by the solve; the settling leaves it
  there and freezes its reactions among dissolved species (`stands`). Not reconciled.
- **Its speed is not looked at**: the basis is found again every round, and a species that falls far takes a round for
  every two powers of e.

- **Which of §1.9's points the solver keeps and which it ends** is decided where it is put in the step (T-CORE-6),
  each with its readings: the two ionisation constants (4) and the joint solve's temperature (5) end by
  construction; the two molalities (1) are a rate's, not the solver's.
- **The basis the potentials are in**: Stage 150's conserved sums, or a cell's own master species. Not decided.
