# TDD 890: iron rusts in water that holds oxygen

**Draft: the metal's half built, iron(II)'s not.** On Stage 830's dissolved oxygen. Inbox request 430 gives the metal's rate.

## 1. The metal: 2 Fe + O2 + 2 H2O -> 2 Fe2+ + 4 OH-

- The kernel's surface law with dissolved oxygen its driver, first order. No new kernel law.
- Its surface rate: NISTIR 90-4266 (Escalante, Oka and Bertocci 1990), Fig. 15, p. 29: 7.6 to 10 uA/cm2 in still aerated NaCl solution at
  23 C. By 4 F a reaction: 1.97e-7 to 2.59e-7 mol/(m2 s).
- The law puts the surface in series with transport, not the lesser of the two: half where they are equal.
- To be said in `simplifications.json`: no temperature dependence known; no effect of salt; a surface months old; the gate is at the
  conditions the constant came from, so it checks the carry-over and is no independent validation.

## 2. Iron(II) in solution: 4 Fe2+ + O2 + 10 H2O -> 4 Fe(OH)3 + 8 H+

Request 532 (A) takes the sum below. Request 430 took -d[Fe(II)]/dt = k [Fe(II)][O2][OH-]^2 with the constants of Pham and Waite 2008 (*Geochim. Cosmochim. Acta* 72, 3616), Table 5
(25 C, 0.1 M NaCl). **Table 5 does not follow that law over its own range.** Its apparent constant, 1/(M s):

| pH | 6.0 | 6.5 | 7.0 | 7.5 | 8.0 |
|---|---|---|---|---|---|
| measured | 0.154 | 0.295 | 0.885 | 2.54 | 15.3 |

A hundredfold from pH 6 to 8, where [OH-]^2 gives ten thousand. A constant set at pH 8 would be a hundred times too slow at pH 6.

Their own law (Table 4, p. 3621, read as a picture: the text layer loses the minus signs) sums over iron(II)'s dissolved forms, 25 C, I = 0.1,
log k1 in 1/(M s): Fe2+ -0.9, FeOH+ 1.6, Fe(OH)2 (dissolved) 5.4; the apparent constant is twice that (their note b). In alkaline
water the last leads, which is the [OH-]^2 law. King 1998 there: -6.40, 0.48, 5.58; Santana-Casiano et al. 2004: -2.35, 1.05, 7.24:
the three sets differ by up to 70 times in Fe(OH)2's, and the authors say the approach is hard to apply.

- FeOH+ is in the tables already (`iron_ii_hydroxo_ion`); dissolved Fe(OH)2 is not: its share by the hydrolysis constant the paper uses.
- Its carbonate forms left out (to be said).
- Temperature: Millero, Sotolongo and Izaguirre 1987, 29 +/- 2 kJ/mol (their abstract alone read).
- Held to Table 5 at its own conditions: the constants are the authors' own reading of these same measurements, so this too is a carry-over check.
- **The independent check** (inbox request 532; written 2026-12-23, before any such set was looked for or read): iron(II)'s half life or apparent
  constant from another group's measurements over at least one unit of pH between 6 and 8.5, at their own temperature, salt and
  oxygen, in a solution with little carbonate (the carbonate forms are left out). Held within a factor of 3 at every point they give.
  A point past it is written as known wrong, and neither the limit nor a constant is moved for it.
