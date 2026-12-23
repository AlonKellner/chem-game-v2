# TDD 881: foam (Stage 881)

T-MISHAP-4, R-MISHAP-1 (`docs/roadmap/`): a mishap with consequences after the boil-over (Stage 768). A soap in a boiling
liquid holds its steam's bubbles up as a foam on it; a strong soapy water boiled hard foams over its brim long before
its water alone would boil over. Warned of before it boils, as it nears its brim, and as it foams over; never refused
(the user's standing rule). GAME_SPEC §11 "Foam"; `src/lab_boilover.cpp`, `lab/bubbles.hpp` (`foam_lifetime_s`,
`foam_gas_share`), `chem/emulsion.hpp` (`film_of`).

**Status: built** (the design the inbox answered for the user, q516, A, §2).

| Phase | What | Status |
|---|---|---|
| 881.1 | The design question with a picture (inbox q516) | A (2026-12-23) |
| 881.2 | The sources: the foam's half-life and gas share (`data/boiling.json`'s `foam`), gated; the steps past them a row (`foam_from_a_lifetime`) | Done |
| 881.3 | The lab: the foam fed by the steam, collapsing, beside the swell, over the brim by the kernel's overflow; saved; the notices | Done |
| 881.4 | The screen: the top of the swollen contents as deep as the foam, white | Done |
| 881.5 | Every experiment: none boils a soap (the records) | See §4 |

## 1. What there was

Stage 605 put a soap in the game (sodium dodecyl sulfate, its CMC with its counter-ions and its temperature, its
tension at an oil's boundary, the films between two drops); it acted only where water meets an oil. Stage 768 swelled a
boiling liquid with its own vapour, its overflow down Stage 264's way. Nothing held a boiling liquid's bubbles up over
its surface.

## 2. The design (the inbox for the user, q516: A)

A foam as a second swell beside 768's: its volume grows toward the steam's flow times its lifetime and collapses at that
rate when the steam stops; what passes the brim runs down the outside as a boil-over, warned of before (768's warning
reads it); drawn white; sodium dodecyl sulfate only, starch and proteins later rows. The inbox's terms: each number gated
at its own source's conditions; every step beyond them a named row; nothing fitted to a wanted foam-over; the foam-over
picture shown at the sign-off.

**One change from the question, found as it was built**: the question took Bikerman's foaminess Σ from a foam column's
point (0.05 mM SDS, about 19 s). That paper's SDS is all a frother's (0.05 mM and less, under its CMC by a hundred and
more), and scaling it to the CMC would make Σ some 3000 s, a number no source holds. With a first order collapse, Σ (the
steady foam's volume over its gas's flow) *is* the lifetime, so one sourced number, the half-life, gives both how fast
the foam builds and how much stands: Σ is not a number of its own. The column paper is read and cited, and gates
nothing (`docs/DATA_SOURCES.md`, Foam).

## 3. The model

- **Its lifetime**: Thakore et al. 2021's half-life of a 1 wt% SDS foam at 100 °C (their Fig. 4A, 100 psi, their lowest
  pressure, read off the plot: 6.0 min) over ln 2: 519 s; times the soap's share of its CMC in that water (Stage 605's
  `cmc_mol_m3`: its counter-ions', its temperature's), all of it past the CMC; no soap, no foam.
- **Its growth**: `foam → Q τ + (foam − Q τ) e^(−dt/τ)`, Q the steam rising out of its surface (the step's, as the swell
  reads it), τ its lifetime. With no steam it collapses at e^(−dt/τ).
- **Its room**: its gas (0.95 of it) takes room on the swollen liquid under the brim's hold; its films are its liquid's,
  already counted. What has no room passes the brim: the swell gains its liquid's share (0.05 of it), which the kernel's
  overflow lets go down the outside, and the foam keeps what has room. Mass is the kernel's: conserved as a boil-over's.
- **State**: `Item::foam` (saved; not in the digest, as the swell): it collapses in its own time.
- **Notices** (never refused): before it boils, "heated this hard, the beaker foams over once it boils: it holds 150 mL,
  and its soap's foam runs over however little it held" (or "and foams over past N mL"); its foam within 1 cm of its brim,
  "the foam on the boiling beaker is 0.6 cm from its brim"; foaming over, the event "foamed over" and the notice "the
  beaker foamed over at 41.5 s".
- **Seen**: the top of the swollen contents as deep as the foam is a haze of the bubbles' scatterer (albedo 1), as wide as
  everything (Stage 159's plume, its foot the foam's): 3 × 0.95 / (4 r) of cross-section a cm³ at the scatterer's
  efficiency, r half a millimetre (a design: opaque in a few millimetres whatever it is).

What a strong soapy beaker does (the look's pictures, `~/Library/Caches/chem-game-v2/evidence/stage-881/`): 150 mL of 35
mM SDS at 95 °C in a 250 mL beaker on a half-open flame, beside one of water alone. As its surface comes to boil (23 s)
its foam rises some 200 cm³ a second (the steam it lets out), fills the 100 mL over its liquid in under a second and
runs over its brim and down its outside; the foam that runs over takes its liquid's 0.05 with it, some 10 mL a second, so
it has foamed itself dry 20 s on. The water beside it swells a little and bubbles. A trace of soap (0.005 mM, a
four-thousandth of its CMC at 100 °C) holds a lifetime of 0.13 s: a cap of some 30 mL on a gentle flame, gone within
seconds of its flame's going out. Under the CMC the lifetime is a straight line in the soap (a row): 0.05 mM already
foams over on a half-open flame (1.3 s of some 200 cm³ a second).

## 4. Records

No shipped experiment boils a soap or starch (the soap bench has no heater; extraction's and triiodide's starch are not
heated), so nothing foams and no record moves. `make records`' remote run (GitHub's runners, merged with main) gave
heating_curve's ice water 4.4 times its resolution off main's record and four others within theirs; on this branch's own
build, main's records of all five hold (`verify_golden.heating_curve`, `.boyle`, `.henry`, `.siphon`, `.syringes`), so
main's are kept: a soap-less vessel's foam is nought and its swell the same to the bit. The tests (`native/tests/game/test_foam.cpp`): the source's numbers; a 1
wt% beaker on a full flame warned of, foaming over, conserved; water alone holding none; a trace of soap holding a cap
that collapses at its lifetime with the flame off; a foaming beaker saved and loaded.

## 5. Not yet

`data/simplifications.json`, `foam_from_a_lifetime`: the room's pressure's own lifetime (Thakore's lowest is 100 psi,
and their half-life rises with pressure), steam condensing in the foam, a lifetime under the CMC that is not a straight
line, a foam's drainage and coarsening up it, foam that runs over as a foam (its gas with it), the CMC's parabola carried
past 40 °C (20 mM at 100 °C; a preprint's fit to 80 °C gives 15), other soaps, starch and proteins.
