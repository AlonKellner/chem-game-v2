# TDD 1137: triiodide's liquids flash once a round

The inbox (2026-12-24): triiodide is the dearest short experiment, and with ksp it is cut at the smooth walk's 75-minute
limit, so its jumps go unseen; make them cheaper, triiodide first.

## Where its time went

Triiodide's pace (`chem_tool pace triiodide`, main 544477266) under the system's sampler, 90 s of it: 61 % in the flash
of liquids that will not mix (`excess_nrtl.cpp`'s `flash`, GAME_SPEC §10, Stage 99), asked by every probe of a cell's
affinities (`affinities` -> `mix_at` -> `excess::complete` -> NRTL's `at_kelvin`). Counted over the whole run: 9.18 M
flashes, 98.1 M rounds (most of 5 to 16), 197 M Newton steps on Michelsen's Q and 454 M trials of a step's length,
each trial Q's sums again; the last eight mixtures kept (Stage 571) answered 41 % of the asks.

Within a round the candidates' gammas stand, yet each Newton step and each trial of its length made exp(-ln gamma) of
every candidate and species again (Q's E_i, the slope), and the Hessian made exp(-ln gamma^p - ln gamma^r) again.

## The change

- `flash` makes `inv[p][i] = exp(-ln gamma^p_i)` and `inv2[p][r][i] = exp(-ln gamma^p_i - ln gamma^r_i)` once, as the
  round's gammas are made; Q, its slope, its Hessian and the candidates' compositions read them. The same calls of
  `chem::exp` on the same arguments, in the same expressions: the same bits.
- `flash_kept` keeps the last 32 mixtures (was 8): a hit is the bits of the species and composition compared, so what
  it returns is what the flash would. Hits 5.82 M -> 6.75 M.

## Measured (this Mac, instructions)

| | before | after |
|---|---|---|
| work_most (1x) | 267.6 G | 188.6 G |
| work_all (1x) | 515.8 G | 377.4 G |
| work_most (100x) | 266.8 G | 187.9 G |
| work_all (100x) | 434.4 G | 311.9 G |

Bit for bit: `chem_tool verify triiodide extraction separating_funnel oil_and_water emulsion torricelli mercury --record`
with the build before and after: the twelve records the same, byte for byte.

## Records

No digest moves. Triiodide's pace record made again (`make pace-work ONLY=triiodide`, the Mac's), lower.

## Left

Each trial of a step's length still takes a log a species (Q's sum, at the trial's shares): not to be kept without
changing the bits. 51,786 flashes ran their 400 rounds without meeting 1e-14: a better iteration (a warm start, or
Newton's on the compositions) would move digests, so it is a stage of its own, asked first. ksp has no liquids that
split: its cost is elsewhere, profiled next.
