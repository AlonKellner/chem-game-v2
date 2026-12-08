# TDD 300: the shadow lab, part 1: the pair and the toggle (T-KNOB-3)

GAME_SPEC §13.20, §18 D32. The first of three stages of the theory-against-reality view (the roadmap's T-KNOB-3,
R-KNOB-5, R-KNOB-6): Stage 300 the pair and the toggle, Stage 301 side by side, Stage 302 the experiments.

The user's words (2026-12-08): "go with the live shadow lab, measure the gaps first. The shadow lab should have two
modes: Toggle, where a toggle switches between visualizing the realistic lab and the ideal lab; Side by side, where the
two views are in perfect sync, if an action is applied at one side it should be applied in the other side as well. The
cursor position in one side becomes the cursor position in the other side." The plan, approved as proposed: 300 the
pair, one input, toggle mode, the journal carrying the pair, a new invariant, a refusal in one lab only said on its own
screen; 301 side by side live; 302 the experiments, with an exhaust knob.

**A lab that is no pair behaves as before.** No command, run, save or digest changes unless a `shadow` makes a pair or a
bench declares one: every session and golden record is the same, digest for digest.

## 1. The gaps, measured first

Each experiment was played strictly, as `chem_tool verify` plays it: once as it is, and once under a preset (the bench's
`knobs` set to the preset's). The figures below are the readings of the report.

| Experiment | Real | Ideal | What makes the gap |
|---|---|---|---|
| combustion (ethanol's heat by a spirit burner under a can) | 17.6 % of 1367 kJ/mol | 71.7 % (`no_losses` or `textbook`) | the exhaust's heat and its water's (the rest of the 28 %: Stage 302's exhaust knob) |
| freezing_point (water cooled in ice and salt) | supercools to −4.41 °C | −3.01 °C (`no_losses`); `textbook` freezes at 0 °C, so its tutorial's "still liquid below −3 C" fails | nucleation's barrier (K3) |
| seed (supersaturated acetate) | holds until seeded | crystallises at once (K3): its tutorial fails | nucleation's barrier |
| thermometer (a thermometer's lag) | 101 s to within 0.1 K | 0 s (`textbook`: H8) | the bulb's capacity |
| specific_heat (a metal in a cup) | cup's peak 37.36 °C (ΔT 17.4 K), c 0.9355 J/(g K) | 40.16 °C (ΔT 20.2 K), c 0.9308 (truth 0.897) | the cup's losses while the metal falls in |
| calorimeter (a cup) | 29.34 °C | 29.39 °C | about 0.5 % |
| neutralisation | 29.79 °C | 29.93 °C | small |
| solution_heat | 34.29 °C | 34.72 °C | small |

The showcases are combustion (a fourfold gap), freezing and seed (a phenomenon there or not), and the thermometer (a lag
against none). The calorimeters' gaps are small, because a cup is a good calorimeter. Stage 302 builds those three.
The `isothermal` preset breaks several tutorials: their steps wait for a temperature that never changes.

## 2. What this stage adds

- **The pair is the lab's own** (`Lab::ideal`, `Lab::ideal_refusal`, `Lab::shadow_made`; `lab/shadow.hpp`;
  `src/lab_shadow.cpp`). The command `shadow {preset?, knobs?}` makes the ideal lab: a copy of the lab as it stands
  (Stage 188's copy), with no pair of its own, its knobs set as `preset` and `knob` set them. Another `shadow` makes it
  again from here, and `shadow {off: true}` ends it. A bench's `"shadow"` begins as a pair once its setup has run.
- **One input** (`Lab::command`). Every command the real lab is given, its ideal lab is given after it, the same text,
  each lab with its own verdict. Three kinds are not given to it:
  - a wait (`WAITS`: `wait`, `wait_until`): its clock follows instead;
  - `shadow` itself;
  - a command addressed by `"lab": "real" | "ideal"`: the knob commands, `knob` and `preset`, take this key.
- **One clock** (`Impl::pair_clock`). After every command and run, the lab behind runs to the other's clock, its last
  step cut there. The frame's run is the real lab's (its budget, its rings, its whole steps), and the ideal lab
  follows tick for tick. A command that took one lab to a step boundary takes the other to the same tick.
- **Saved, copied, digested and journalled as one.**
  - The bench record's `shadow` holds how the ideal lab was made and its save, or its digest in the digest; it is
    written only where there is a pair (since 300).
  - `Shadow`'s copy constructor copies the ideal lab.
  - The journal needs nothing of its own: each command and run it replays goes through the pair.
- **The toggle** (`src/ui_shadow.cpp`).
  - The room's top left holds "real | ideal" (`shadow:real`, `shadow:ideal`), keyed as any button and grouped with
    the view's.
  - What the screen draws, reads, pours by hand and says in the readout comes from the shown lab (`Impl::seen`).
  - A gesture goes on as the shown lab took it; each lab's refusal is kept and said on its own screen (`act`,
    `message_hidden`).
  - The screen's work holds `ideal_shown`.
- **The settings' presets.** Each preset gets an "ideal" button: pressed, it makes the pair with that preset; pressed
  again on the pair's own preset, it ends it. While a pair stands, the knobs' rows set the shown lab's knobs alone. The
  ideal lab's knobs are no rule, so they can be set in a published level too. A reset makes the pair again.
- **D32** (`lab::check_D32` over `PairTrace`): one clock, and one input (the commands the real lab passed to its ideal
  lab against those the ideal lab was given). A pair that fails it is broken, as any invariant failure is.

## 3. Decisions

- **The pair lives in the lab, not the screen.** Two screens fed the same pointer would each compute their gestures
  against their own lab, and would part as soon as the two labs differed (a vessel burst in one only). They would also
  double every overlay and menu, and each would need its own journal. One screen with a pair inside the lab gives
  every gesture once, against the lab drawn, and the journal, replays, resume points, copies and `chem_tool` carry the
  pair with no code of their own.
- **One clock, not one step.** Each lab chooses its steps (§3), so the same time gives different steps. Holding them to
  the same steps would take each to the other's shortest. A `wait_until` ends at a condition that holds at different
  times in the two labs, so a wait is the real lab's, and its ideal lab follows by the clock.
- **The real lab steps as it would alone.** A command's guide is reset only where the lab's own digest moved. The ideal
  lab's digest is held aside there (a `shadow` once reset the real lab's guide, and the lab with a pair ended differed
  from one never paired). The test: a lab paired, run, and ended is the same lab, save for save, as one never paired.
  There is one exception: where the ideal lab's command takes it to a step boundary that the real lab's does not
  reach, the real lab runs to the same tick (D32 asks one clock).
- **"lab" only on the knob commands.** A knob is a lab's own; every other command is the gesture's, for both labs.
- **An ideal lab that fails an invariant is said, not fatal to the real one.** It takes no more commands (as any lab),
  and the pair is held to nothing more.
- **A pair is not a bench rule.** "Ideal" does not write the screen's bench: the level's identity stays as it was. A
  reset gives the same `shadow` again (journalled) rather than reading it from the bench.

## 4. Records

- No session, golden record or digest moved: `make sessions-check` and `make verify-check` (local, `LOCAL=only`, the
  macOS rule).
- The formats changed by addition: `chem-bench/2`'s `shadow`, the command `shadow`, `knob`'s and `preset`'s `lab`,
  `chem-save/2`'s `shadow`, and `chem-screen/1`'s `ideal_shown` (`make schema`).

## 5. Phases

| Phase | What | State |
|---|---|---|
| 1 | The gaps measured (§1) | done |
| 2 | GAME_SPEC §13.20 and D32 | done |
| 3 | The pair in the lab: `shadow`, the mirror, `pair_clock`, the save, the copy, the digest; tests (`test_shadow.cpp`: D32's self-test, the clock through frames and waits, addressed knobs, refusals, save, copy and replay) | done |
| 4 | The toggle, the settings' presets, the reset, the keyboard; tests | done |
| 5 | Docs, records checked, the gate, the pre-land | done |
| 6 | The user's look | open |

## 6. Open

- Side by side (Stage 301): two half screens, the cursor mirrored, the readings beside each other, the notebook's two
  curves. The governor's budget for each half wants checking with `make pass-times GOVERNED=1`.
- The tutorial reading the ideal lab (`ideal:` in a condition), and reports that read both (Stage 302).
