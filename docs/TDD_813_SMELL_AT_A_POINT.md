# TDD 813: the smell at a point (Stage 813; T-SMELL-6)

GAME_SPEC §12.5 (A mouth's gas at a point), §18 (SM-R1, SM-N1, SM-M1 to SM-M3), §20 (`gas_share_mean_plume`,
`smell_mixture_rule`); `docs/roadmap/SMELL.md` T-SMELL-6 and decision 32; R-SMELL-2, R-SMELL-7.

Decision 32 (agreed with the burners session, 2026-12-21): "The concentration at a point is read, not derived: the plume
design brings one reader, the share of a mouth's gas at a bench point (and its mean over a disc), each gas there the
room's fraction plus that share of the mouth's excess, for every gas whether it is seen or not." No such reader existed;
this stage builds it (the plumes' session's own) and the smell on it.

Question 395 (the inbox, on the user's behalf, 2026-12-22): **A in all three** ("simulationist: the reading follows the
gas, never the picture"): (1) a weak mouth's gas, too slow to rise or sink, disperses in the room's eddies, sourced, and
is refined by T-PLUME-3; (2) a heavy gas's pool is counted, keeping its amount and composition, decaying as it spreads;
(3) the gas at the mouth's height (§6's layer). "The parity test against tools/smell mixture.py is the gate."

## 1. Phases

| Phase | What | Where |
|---|---|---|
| 1 | The mixture's rule in C++, held to mixture.py's numbers; the checks | `lab/smell.hpp`, `src/smell.cpp`; `test_smell_point.cpp` |
| 2 | The plumes' reader: a mouth's share (its mean plume, the room's dispersal), a pool's, their sum over mouths and over a disc | `lab/gas_share.hpp`, `src/gas_share.cpp`; data/shimmer.json `reader` |
| 3 | What it reads: the gas at the mouth's height; the pool's own gas | `cloud::Source::Gas::x_top` (lab_views.cpp), `shimmer::Pool::sent_m3` |
| 4 | The screen's: each open mouth placed as the last frame drew it; `Ui::gases_at`, `Ui::smell_at` | `ui_compose.cpp`, `ui.cpp` |
| 5 | Docs, the ask | — |

## 2. What it does

**The share.** A mouth sending Q m³/s of its gas (`shimmer::Mouth::out_m3_s`): the larger of its mean plume's share
(Heskestad's plume of its heat less its weight as heat, the share a conserved scalar carried as its heat: on its axis Q
over the flux π w0 r² b² / (r² + b²), r the temperature's 1/e radius, b the speed's; a Gaussian across; faded where its
speed is under the room's draughts) and the room's dispersal: a point source in a still room's eddies, Q / (Q + 4π K r)
(its own gas at its mouth), times exp(-r / L), L = (K / ACH)^½, brought to nought at 4 L by (1 - t²)².
K = 0.0019 m²/s at 0.17 air changes an hour: Cheng et al. 2011's stillest room (L = 6.3 m). A heavy gas sinks from its
foot to the bench (a held vessel's); on the bench its pool holds its mouth's gas (`sent_m3`, gained as what lands is,
lost as its weight is), its share to its edge and falling over its depth above and beyond.

**The gases there.** Each species: the room's air's fraction plus every mouth's share times its excess (its fraction at
its mouth's height less the room's), a pool's with what it held as it landed; clamped to [0, 1]. A disc: the mean of
its centre and six points at two thirds of its radius.

**The smell.** mixture.py term for term: a compound's intensity, detection (1 / (1 + oav^-2)) times growth (Hill, 0.3,
half at oav 1000); weights intensity^1.5; pleasantness the intensity-weighted mean; intensity the 3-norm, at most one;
an odourless gas (no row, or a threshold of none) not a term. Irritation only as a row's flag: the table has no
irritation thresholds.

## 3. Tests

- `test_smell_point.cpp`: intensity at five odour activity values and a three-part mixture equal mixture.py's (to 1e-13,
  computed there 2026-12-22); SM-N1, SM-M3 (and their self-tests); SM-M1 and monotone, jump-free growth with an amount.
- `test_gas_share.cpp`: the near field at Cheng's distances (0.25 to 5 m); SM-R1 bit for bit with nothing sent (and its
  self-test); a warm mouth's plume over the dispersal and without a step up or across it; a pool's share; overlapping
  mouths clamped; on a real bench, an open beaker of acetone smelled over it (its vapour 1.3e-5, about 13 ppm, intensity 0.14, at 10.2 cm over the beaker's located point), less
  the further, SM-M2 over a 400-pixel walk (and its self-test), SM-N1 on a bench with nothing odorous.

## 4. Records

Nothing a picture or the state reads changed: `x_top` is not in the cloud's key, `sent_m3` is read by no picture; no
record moves.

## 5. Left

T-SMELL-7 (the cursor, its disc from the zoom, the panel), T-SMELL-8 (the overlay); a tipped vessel's and a tube's gas
placed (counted now only in the room's mean); T-PLUME-3 the dispersal's rates.

**Near the mouth (the inbox, at the sign-off, request 644).** Acetone's share up the beaker's axis (40 g in a 250 mL
beaker, 2 s settled), by height over its located point: 42 ppm at 0, 255 at 2 cm, a peak of 763 ppm at 2.5 cm (its
mouth), 153 at 3, 37 at 5, 13 at 10, 6 at 20 cm. Close over an open acetone beaker people measure hundreds of ppm: the
reader's 763 at the mouth and 255 just under it are of that order, so it is not listed as known wrong. Its fall is
steep (a twentieth 2.5 cm over the mouth): the plume's Gaussian over a weak mouth's slow rise; T-SMELL-7, which shows it
under the cursor, faces it with the user's look.
