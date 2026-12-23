# TDD 847: a weak acid carries its hydrogen ions to a dissolving surface

Behaviour: records move (Stage 597: land first, approve after). GAME_SPEC §7, Surface law, "Carried as what it is bound in
too".

## Why

The engine evaluation's validation case (magnesium in 0.105 M acetic acid) showed the engine letting only the free hydrogen
ions, 1.4 mM, reach a dissolving magnesium surface: `surface_steps` carries the driver, H+, at its free concentration.
Olander's (1960) weak-partner enhancement, `carried_as` (Stage 563, iodine as triiodide), was shut off twice for this
reaction: it ran only for an uncharged carried species, and only where the solid dissolves whole (here Mg2+ is a dissolved
product).

Across the film each side is at the acid's equilibrium. At the metal the hydrogen ions are near nothing, so the acid comes
apart there; the undissociated acid carries hydrogen ions by its own diffusion. King and Cathcart (1937) found the rates
of magnesium in acids follow the acids' diffusion, not their strength.

## What changes

1. **The guards lifted** (`native/core/src/rate_surface.cpp`, `carried_as`). Any species carried alone (`fellows == 1`),
   charged or not, to any surface, whatever else the reaction makes. Kept: a partner reaction of three terms binding the
   carried one to one (carbonic acid's, four terms with water, stays out; so does ammonium's, written with hydroxide and
   water). New: a partner whose binder or bound form the surface reaction itself makes or uses is skipped.
2. **Each form at its own Sherwood number.** The transport is `(Sh_c D_c + sum_b Sh_b D_b w_b f_b) / d * gap / nu`, `w_b`
   Olander's `L K / ((1 + K c)(1 + K c_eq))`. Stirred, Sano's `Sc^(1/3)` makes the bound form's share `(D_b / D_c)^(2/3)` of the
   carried's; at rest (Sh 2 each) the linear ratio, as before. `Sherwood` (`sim.hpp`) holds a film's correlation, `Sh = still +
   scale (nu / D)^power` on a length `across`; `surface_steps(..., film)` takes one in place of the stirring's (Sano's: 2,
   0.4 (eps d^4 / nu^3)^(1/4), 1/3, the grain).
3. **A slow binding counts by less.** Linearised about the equilibrium, with the bound form passing the surface untouched
   and the bulk side at equilibrium, the deviation `u = B - B_eq(A)` obeys `u'' = u / lambda^2`, `lambda^2 = D_b / (kappa (1 +
   m))`, `kappa = k_off + k_on A_surface` the relaxation at the surface, `m = s D_b / D_c` the equilibrium excess. Integrating
   the conserved total flux over the film:

       J = (D_c + s D_b) dA / [delta (1 + m tanh(Ha) / Ha)],   Ha = delta / lambda

   so the excess over the carried alone is `m (1 - t) / (1 + m t)`, `t = tanh(Ha) / Ha`: Olander's at `Ha -> infinity`, none at
   `Ha -> 0`. Smith, Meldon and Colton (1973) give a membrane's of this form. `delta = d / Sh_b`. `k_on` is the meeting rate,
   `binding_rate`: Smoluchowski's `4 pi N_A (D_1 + D_2) R`, Debye's `R = r_c / (e^(r_c / R0) - 1)` for the charges,
   `R0 = BINDING_DISTANCE` 0.5 nm. `k_off = k_on / K`.

## Ammonium: fast enough?

NH4+ -> NH3 + H+: Eigen (1964) measured k_off about 24 s^-1 (k_on 4.3e10 M^-1 s^-1, pKa 9.25). `binding_rate` gives k_on
4.39e10 and k_off 24.7. The film's residence `delta^2 / D` (D 1.96e-9 m^2/s) against it:

| Film | delta | delta^2 / D | Damkohler k tau | Ha (m = 0) |
|---|---|---|---|---|
| 1 mm grain, stirred (0.1 W/kg, Sh about 60) | 16 um | 0.13 s | 3.2 | 1.8 |
| King and Cathcart's cylinder | 50 um | 1.3 s | 32 | 5.6 |
| 1 mm grain at rest | 0.5 mm | 128 s | 3150 | 56 |

Ammonium's dissociation is not too slow to count: Da > 1 in every film the lab makes. In stirred films it is not
instantaneous either, since a large excess `m` divides by `1 + m t`. No cut-off was needed. The criterion is the continuous
factor above, and it applies to every partner: acetic acid (k_off 1.3e6 s^-1, Ha some 10^3, under 1 % off Olander's) and
hydrogen sulfate (1.2e9 s^-1). Ammonium itself is still out, by its written form (`ammonium_deprotonation`, NH4+ + OH- ->
NH3 + H2O, four terms): magnesium in ammonium chloride does not yet fizz faster for it. Counting it would mean composing that
equilibrium with water's ionisation, which is a stage of its own.

## The gate (`native/tests/test_measured.cpp`, Stage 847)

At the source's own conditions, in the kernel at the surface law's level: the lab's stirrer cannot turn a cylinder. A
21.34 g grain of magnesium is in the acid at 25 C, with the film Eisenberg, Tobias and Wilke's (1954) for a rotating
cylinder, `Sh = 0.0791 Re^0.70 Sc^0.356`, 1.9 cm across, its surface at 2000 cm/min (Re 7100). The acid's unit rate
constant is k = 2 t / C.

| Acid | King and Cathcart, cm/min | The model | Gated within | Before |
|---|---|---|---|---|
| 0.0597 M acetic | 0.186, 0.177, 0.182 | **0.1758** (-3.4 %) | 15 % | 0.0102 (free ions alone) |
| 0.050 M hydrochloric | 0.497 | 0.5855 (+18 %) | 25 % | the same, to the bit |

Hydrochloric's 18 % is the hydrogen ion's own diffusion (9.31e-9), its chloride's pull on it not counted. It is unchanged
by this stage. Also gated: `binding_rate` against Eigen's measured rates, H+ with acetate 7.4e10 (4.5e10), ammonia 4.4e10
(4.3e10), hydroxide 1.0e11 (1.4e11).

The case itself (Jones 1972, Table 33) was not read. King and Cathcart's values come through Jones's Tables 52 and 57,
"adjusted to a cylinder speed of 340 r.p.m.", read by a helper told to report only their columns.

## What moved

RECORDS

## Phases

| Phase | What | Test |
|---|---|---|
| 1 | `carried_as` for any species carried alone; each form's Sherwood number; `Sherwood`, `binding_rate`; the slow-binding factor | `make check TC='*Stage 23)*,*Stage 57)*,*magnesium*'` green |
| 2 | The gate: King and Cathcart's cylinder in acetic and hydrochloric acid; the meeting rates against Eigen's | `measured: magnesium dissolves in a weak acid ... (Stage 847)` |
| 3 | The records made again | `make records` |
| 4 | Docs: GAME_SPEC §7, DATA_SOURCES "A weak acid carries its hydrogen ions", ARCHITECTURE, CHANGELOG | |

## Sources

- C. V. King and W. H. Cathcart, J. Am. Chem. Soc. 59, 63 (1937), doi 10.1021/ja01280a015, through A. L. Jones, *A Study of
  the Rate of Dissolution of Magnesium in Acids* (PhD thesis, Royal Holloway, 1972), Tables 52 and 57.
- D. R. Olander, AIChE J. 6, 233 (1960).
- M. Eisenberg, C. W. Tobias and C. R. Wilke, J. Electrochem. Soc. 101, 306 (1954).
- K. Sano, N. Yamaguchi and T. Adachi, J. Chem. Eng. Japan 7, 255 (1974).
- K. A. Smith, J. H. Meldon and C. K. Colton, AIChE J. 19, 102 (1973).
- M. Eigen, Angew. Chem. Int. Ed. 3, 1 (1964); P. Debye, Trans. Electrochem. Soc. 82, 265 (1942).
