# TDD 257: The lab off the C library's math: the same bits on the Mac, Linux and wasm (Stage 257)

R-CORE-3 ("the same bits on arm64, x86-64 and wasm, on one thread and on several"). Stage 254's probe found that
every build's readings were within their instruments' resolution of the Mac's but its bits were the Mac's nowhere,
and why: the lab called the C library's transcendental functions (about 230 calls), and Apple's, glibc's and musl's
differ in their last bits. The user's choice (2026-12-06): land the check (254), then take the lab off libm in a stage
of its own, the readings that moved brought for approval with the re-records.

**A change of behaviour in the last bits**: every digest moves (the Mac's too), every reading within its instrument's
resolution. Every session, golden record and pinned digest is made again (the tables below).

## The design

- **`chem::portable`** (`chem/math.hpp`, `core/src/math.cpp`): the C library's functions with the C library's
  meaning in every domain, from the core's own kernels (fdlibm's exp, log, sin, cos, atan, atan2; Stages 2, 95) and
  the exact `sqrt`, `floor`, `fmod`: `exp`, `expm1`, `log`, `log10`, `pow`, `cbrt`, `hypot`, `sin`, `cos`, `tan`,
  `asin`, `acos`, `atan`, `atan2`, `tanh`.
  - `pow`: a whole power up to 64 by squaring (a rounding a multiply: within 8 ulp of the C library's at 9), a
    square root at 1/2, else `exp(p log x)` (a few ulps times `p ln x`, as the core's own); a negative base to a
    whole power, a zero, an infinity, a NaN as C's.
  - `cbrt`: `exp(log x / 3)` and one Newton step (within an ulp; 27 to 3 exactly); a negative's the negative's.
  - `log10`: `log x / ln 10`, exact at every power of ten a double holds (1e-22 to 1e22).
  - `sin`, `cos`, `tan` past 8e5 rad: reduced by `fmod(x, 2 pi)` first (the core's own return NaN there).
  - `asin`, `acos` through `atan2`; `tan` as `sin / cos`; `tanh` through `expm1`; `expm1` by Kahan's
    `(u - 1) x / log u`; `hypot` scaled.
  - **The core keeps its own** (`chem::pow`, `chem::cbrt` give 0 at x <= 0, which its laws read).
- **The lab through them**: every `std::` transcendental call in `native/game` (231 in 32 files), but for the
  renderer's files (`optics_*`, `colour`, `prism_demo`: what they compute is pixels, never the lab's state, a reading
  or a command). The screen's files are in: their geometry decides what a gesture hits, so what command a screen's
  replay sends. `control.cpp`'s loop: `e^(-i w theta)` as a cosine and a sine, `|z|` through `hypot` (`std::abs` of a
  complex is the C library's `hypot`).
- **`chem_glassgen`** compiles the core's math with `glassware.cpp`: the glassware table is the same on every
  machine that builds (Stage 254 found the Linux-built page's table different from the Mac's in 27,794 numbers).
- **ctest `lab_no_libm`**: `tools/check_no_libm.cmake` over `native/game`, the renderer's files excluded
  (`CHEM_EXCLUDE`); its pattern widened for the core's too (`asin`, `acos`, `atan`, `atan2`, the hyperbolic ones,
  `hypot`, `erf`, the gammas, and their `f` forms).
- **The probe holds bits** (`determinism.yml`, `tools/ci/sessions_vs_records.sh`): a drift within resolution, once a
  warning, is an error; the digests' entries (`demo_record`, `pressure_session`, `session_record`,
  `lab_tests.state.*`) held on Linux too. It still never blocks a land.

## Evidence

**The probe on the branch** (`determinism.yml` run 47694247605, the sessions re-recorded on the Mac): Linux x64 and
wasm32, demo and pressure, one thread and four: **the same, digest for digest**.

**The Mac's sessions against their records before** (every reading within its instrument's resolution):

| session | readings moved | the most, of a resolution |
|---|---|---|
| demo | 560 | 0.000199 |
| pressure | 143 | 2.37e-05 |

**The step's cost** (`chem_tool bench`, instructions a step, before and after): demo 2,520,973 to 2,628,455 (+4.3 %),
pressure 1,657,678 to 1,687,805 (+1.8 %). The gate warns past 10 %.

## Bits the lab amplifies

Two golden records moved beyond their resolution in the first full run (macOS runners, run 47695638853), and
`pace_ammine` took 35 % more steps. Bisected by putting files, then functions, then lines back on libm:

- **Ammine's ethanol pour** (step 7, "type 20 and click pour"): 1.2 g less (the bottle 184.468 g against 183.241 g)
  from one call, `contents.cpp`'s `reach_of = hypot(vessel.diameter, vessel.height) + 1.0`: the length a tilted
  liquid's surface line is sampled over (384 points; the longest run inside kept, then bisected). One ulp moves every
  sample point, and which run is the longest tipped. With `hypot` correctly rounded, the pour is the Mac's again
  (Apple's `hypot` gives the correctly rounded value for that bottle), and `pace_ammine` passes.
- **What is left is chaos, not a mistake**: alum's "alum heated" (the report) is 1.013 g with every file on libm,
  0.962 g with every file portable, 1.033 g and 1.090 g with either half of the physics files portable. Any last
  bit anywhere moves it by several percent: the crystals' growth and the heating "until its water is gone" amplify
  it. Ammine's pour "to the mark" (step 26, 1.8 g of water) and its crystals' drying on the suction (step 20, the
  crucible's residue) the same. Before this stage it went unseen: these records were checked on the Mac alone
  (`tools/ci/mac_only.txt`), whose libm never changed.

## The golden records re-made

Every experiment's golden record re-made on the Mac (`make verify-record APPROVED=1`, 2026-12-06; 102 files): every
reading within its resolution but alum's and ammine's, beyond it, **approved by the user (2026-12-06)**. The most
moved of each, against the record before (macOS runners, run_stage-257_f36b799e4):

| experiment | step | reading | before | after | resolutions |
|---|---|---|---|---|---|
| ammine | 26, the dilution "to the mark" | water poured, g | 45.421 | 47.188 | 177 |
| ammine | 20, dried on the suction | the crucible's conductivity, uS/cm | 2675 | 4118 | 70 |
| ammine | 20 | the crucible's pH | 6.078 | 5.771 | 31 |
| ammine | 21-25 | the bath's ice, g | 319.391 | 319.473 | 8.2 |
| alum | 26, the dish heated | the dish, C | 501.41 | 506.96 | 55 |
| alum | 28-29 | the bath's ice, g | 31.440 | 31.602 | 16 |
| alum | the report | "the alum heated" truth, g | 1.0135 | 0.9625 | 5.1 |

alum: 2081 readings moved, ammine 5167; the chaos above, not a mistake (alum's report 0.962 to 1.090 g by which files
are portable alone).

**Every entry on Linux's runners** against the re-made records (run_stage-257_d6219babb, `make remote-check AREA=all
OS=linux`: the sessions, every golden record, the pinned digests, the tables'): all passed but
`chem_tests.math.7`, which held `chem::portable` to the platform's own C library with Apple's bounds; glibc's `cbrt`
and `tanh` are further from the truth than Apple's (3 and 4 ulps from ours), so the bound is ours and the library's
together, per platform. **`tools/ci/mac_only.txt` emptied**: the Mac's share runs on Linux in every gate again
(Stage 263 took macOS off CI).

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `chem::portable`, its tests (within ulps of libm, its edges as C's, pinned bits) | done |
| 2 | the lab through it; `chem_glassgen` with it; ctest `lab_no_libm` | done |
| 3 | the sessions re-recorded; the probe on Linux and wasm: the same bits | done |
| 4 | every golden record and pinned digest re-made, the readings that moved | done: alum and ammine approved by the user |
| 5 | the probe strict; `tools/ci/mac_only.txt`'s entries back on Linux | done |
| 6 | the commit gate; the pre-land; the land | done: signed off by the user, 2026-12-06 |

## Tests

- `test_math.cpp`: "the portable functions agree with the C library within a few units in the last place", "mean what
  the C library's mean at their edges" (signs, zeros, infinities, NaNs; every power of ten's `log10`), "values are
  pinned, bit for bit" (CI's Linux runners hold the pins).
- ctest `lab_no_libm`.
- The probe (above).

## Open

- **The lab's sensitivity to its last bits** (above): a sampled surface line (`contents.cpp`, its 384 points), the
  alum's crystals and its heating until dry, ammine's pour to the mark and its drying. The same bits everywhere
  (this stage) make each run reproducible, not robust: a later change anywhere can move these outcomes by percents.
  A stage of its own: what each amplifies, and making the outcome a smooth function of its inputs.

## Notes

- `make pass-ab BASE=<a commit before 257>` reports "another" picture for a reason that is not the shader: the
  glassware's shapes and the lab's state moved by bits, so the study's scenes did (chem-game-v2-69's note).
