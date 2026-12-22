# TDD 716: what a stream brings drawn as a streak where it lands (Stage 716)

GAME_SPEC §11 (What it brings, where it lands), §18 SM1, §20. The blend time's third part (T-SEP-15), the inbox's
question 197, answered on the user's behalf (2026-12-22): "C. A now: the streak drawn from where the arrival landed,
fading over 697's blend time (stirred, or driven by the arrival's own landing power), in closed form, with no digest
moved. Keep the SM1 time-series test, and show the starch blue and the indicator pink at the sign-off; the user judges
the look. B becomes a roadmap row beside T-SEP-16": T-SEP-17, a kernel-held unmixed share (the user prefers the
simulationist way everywhere).

## 1. What is drawn

What a stream brings mixes in the lab at once by its own landing (Stage 51; Stage 697's TDD §3: a rule landing it as a
layer was tried and changed nothing). The screen draws it before it has:

- **Where**: a cone about the vessel's axis from the surface to the floor, the stream's width at the surface (its flow
  over its speed, as it last landed), widening as a round jet whose flux grows by what it entrains. Ricou and
  Spalding's Q / Q0 = 1 + 0.32 x / d0 (the kernel's `jet_entrains`, Stage 51) with a top-hat jet's momentum held
  (Q = π b² u, M = π b² u²) gives b = Q / √(π M): its radius grows 0.16 of the way down. No new number.
- **How much**: in the cone the stream's share of what is there is 1 / (1 + 0.32 d / d0) at d cm down, as the running
  jet carries it. What has landed and is yet to blend fades as Stage 697's law has a blend: 1 − 0.05^(t / θ) blended
  after t s of the lab's, θ by the stirrer as it turns or by the landing's own power (its kinetic energy a second, the
  stream's width as the stirrer's), the shorter. Under what the running jet holds, its share is that much less all
  down the cone (a drop's; a stream's as it fades). Each landing comes in over `ARRIVE_S` (Stage 666's 0.3 s).
- **Its colour**: the kernel's. `Lab::mixed` mixes the stream's liquid (the cell it leaves from) and the liquid it lands
  in (its top's) at the stream's shares 1, 1/4, 1/16, 1/64, 1/256 (`STREAK_SHARES`), takes each to its balance by the
  solve that settles a cell (`Simulation::speciation`, Stage 161) at the liquid's temperature, and gives each as a
  layer; it changes nothing (the digest and the stamp held, tested). The shader draws a place by the two mixes about
  its share, by their absorbances (an absorbance is linear in what absorbs); a share under the last's as the last at
  its share of it. The mixes are taken again each half second of the screen's clock while a streak is drawn.
- **Read** as a split vessel's other side is (Stage 112): by the cone's share of the ray's chord through the liquid,
  each taken as a circle's about the axis. A split vessel draws none.

So a base's drop is pink where it lands in an acid with phenolphthalein, and gone as the flask blends it, while the
flask as a whole stays acid (its readings are the whole vessel's, q176 A).

## 2. Closed form

What has landed is held as one amount at a lab's second, and each landing still coming in apart; between two of the
lab's steps the amount at any frame is that amount times 0.05^(Δt / θ), plus each landing's smoothstep share of its
volume times its own fade. A step folds what has come in into the amount, at the step's θ; a change of θ (the stirrer
started) changes its rate from there, never its value. A load, or a clock set back, clears it.

## 3. Measured

`test_streak.cpp`, a flask of 60 mL of dilute sulfuric acid (0.2 mmol) with phenolphthalein, short of its end point,
under a burette of 0.1 M base, stirred: the burette opened half a second (0.087 mL landed, stream 1.4 mm, θ 8.2 s
stirred, 18.9 s by its landing):

| | pink (red and blue over green, its liquid's most) |
|---|---|
| before | 0.131 |
| at the most | 0.405 |
| 15 s after | 0.131 (as before) |

SM1: no frame changed the liquid's colours by more than 0.13 of the 0.58 the streak's coming and going changed them
(every frame of the first two seconds; the fade after is a closed form of the lab's time).

## 4. Phases

| Phase | What | State |
|---|---|---|
| 716.1 | The lab: what lands counted, its blend times, `Lab::mixed` | done |
| 716.2 | The screen: the streak's closed form, the scene's set, the shader's cone | done |
| 716.3 | Tests (the lab's count and mixes; the streak's look and SM1); docs | done |
| 716.4 | The gate, the walk of the titrations, the look (the starch's blue, the indicator's pink), the sign-off | in progress |
