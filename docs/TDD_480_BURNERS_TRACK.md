# TDD 480: the burners and torches track written down (Stage 480)

The user, 2026-12-14: "I want to start the torch/burner track, making flames look better, and making torches and
burners more realistic and extensive. Plan the stages." They approved the plan the same day. This stage writes the
track into the roadmap set (`docs/roadmap/BURNERS.md` §6 to §8, `ROADMAP.md`'s T-BURN, `REQUIREMENTS.md`'s R-BURN-1
to R-BURN-4 and source U9). It is docs only: no code, data, digest, record or session moves.

## 1. The ask and the decisions

The plan was approved with its defaults for the four questions it asked (`BURNERS.md` §7):

| # | Decision |
|---|---|
| 1 | The looks first (converged flames, measured spectra), then the Bunsen that burns its gas |
| 2 | The Bunsen that burns moves the Bunsen benches' records; today's reservoir stays as a knob's ideal limit |
| 3 | A flame lighting what is around it is in this track, late |
| 4 | Glass working (a wing-top, softening, bending, sealing) is a track of its own, T-GLASS |

## 2. How the plan was made

- **The code read** (read-only): the flame's solver and its ladders (`lab/flame_field.hpp`,
  `native/game/src/flame_field.cpp`, `chem_flamegen`), a flame's light (`lab/flame.hpp`, `data/flame.json`,
  `data/optics/media.json`), the lab's burners (`lab.cpp`: the Bunsen, the spirit burner, a lamp, an oven), GAME_SPEC
  §12.5 and §20.
- **The flame stages' Open items** gathered (TDD 82, 124, 159, 313, 314, 319, 320, 336, 380): they are
  `BURNERS.md` §6.1, and most of them are stages of the track.
- **The finding that shaped the order:** the lab's Bunsen is a reservoir at 1927 C through 0.25 W/K times its valve.
  It burns nothing, so gas and air apart, a flame's limits, other fuels and torches all stand on a Bunsen that burns
  its gas (T-BURN-3), and that stage moves the 30 Bunsen benches' records once, before gas and air are parted.
- **The labels.** The ideas' T-BURN-1 to T-BURN-5 of 2026-12-08 are renumbered by the approved order, T-BURN-0 to
  T-BURN-13 (`ROADMAP.md` names where each old one went); TDD 336's two pointers to the cache now name T-BURN-0.
  T-GEN-7 (combustion as a role) names the two stages that list fuels.
- **A peer's stage:** Stage 479 (alum's crucible over the burner, open) touches the burner's heat; T-BURN-3 starts
  after it lands.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 1 | The survey, the plan, the user's approval | done (2026-12-14) |
| 2 | `BURNERS.md` §6 to §8; `ROADMAP.md` T-BURN; `REQUIREMENTS.md` R-BURN-1 to 4, U9; the roadmap's README; TDD 336's pointers; CHANGELOG | done |
| 3 | The commit gate; the user's sign-off; the land | |
