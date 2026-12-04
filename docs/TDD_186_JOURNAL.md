# TDD 186: The lab journal and its replay (Stage 186)

The roadmap's T-EXP-3 (`docs/roadmap/EXPORTS_AND_REPLAY.md` §2; R-EXP-2). A record of everything done to a lab, kept
as it is played, that replays to the same state bit for bit, headless. **No behaviour changes:** a lab without a
journal is as it was; a journal changes nothing in the lab it records (every digest and record as it was).

## 1. What was there

- **Sessions are scripts** (`data/sessions/*.json`, D4): commands given at once, each followed by its digest. What a
  player does on the screen is not a session: its steps fall where the frames fall, and the screen replaces its lab
  (opening, a reset, an experiment chosen, a supply copy taken back). Nothing of a played session was kept.
- **What makes an exact replay possible was in place:**
  - nothing nondeterministic reaches the lab (§2.1 of the roadmap's document);
  - the screen's frames take whole steps, so the steps are the same however the frames fall (D1);
  - a save continues exactly as the lab it was taken of (D2);
  - every command is an entry, a refusal an id (Stage 180), and the digest is made from the declared state (Stage 181).

## 2. Design

### 2.1 What is recorded, and where

**At the lab.** A `lab::Journal` set on one lab (`Lab::set_journal`; not state: a copy, a save and a lab loaded from
one have none, so a scratch copy or a trial is silent with no special case) is told by the lab of:

| Call | Record | Replayed as |
|---|---|---|
| `Lab::command` | `cmd`: the command as given, whether it ran, its reason's id where refused, the digest after | the same command; its outcome, reason and digest compared |
| `Lab::run`, whole steps | `run`: the ticks run and the longest step. Runs one after another at one `longest`, nothing between, are one record | `run(ticks, {longest, whole})`: the steps are a function of the state and `longest` alone, so the merged run ends where the last did (D1) |
| `Lab::run`, steps cut to the ticks | `run` with what was asked: the ticks, the most steps, whether a ring stops it | the same call; the ticks run compared |
| `Lab::advance` | `adv`: the steps that ran | `advance(steps)` |
| `Lab::set_step_ticks`, `set_guide_limits` | `pace`, `guide` (tools' settings: not state, but they choose the steps) | the same setting |
| a run or advance that failed | `fail`: the reason (an invariant failed on a checked step; the lab takes nothing more) | the replay's lab takes nothing more until the next `open` |

**At the screen.** A screen that records (`Ui::record`) sets its journal on its lab and on every lab that replaces
it, at the one place a replacement passes (`Ui::Impl::Held`): an `open` record holds the new lab's whole save, why
it was replaced (`open`, `load`, `reset`, `choose`, `rollback`) and its digest. So a rollback of a supply copy, which
rewinds the clock (the roadmap's open question 7), is recorded as what it is: the lab replaced by an earlier one.

**Checkpoints.** Every five minutes of the screen's clock, between frames, a `checkpoint` record holds the lab's
save and digest: where a replay seeks from, and a check of everything a digest leaves out (where things stand, the
notebook). Every journal ends, when it is taken whole, with a `mark` (the digest, and the SHA-256 of the save).

### 2.2 Format: `chem-journal/1`

JSON lines. The first is the header; each other is a record, its kind in `"r"`. Both are declared in
`lab/schema.hpp` (`chem-journal/1`, `chem-journal-record`) and printed in `data/schema/`, as every format is (§13.8).

```
{"format":"chem-journal/1","build":"chem-game-v2 0.186.0","tables":"<hash>","host":"godot","arch":"arm64"}
{"r":"open","why":"open","save":"<chem-save/2 text>","digest":"<sha256>"}
{"r":"cmd","do":{"do":"move","item":"flask","to":"square:4,8"},"ok":true,"digest":"<sha256>"}
{"r":"run","ticks":2000000,"longest":1000000}
{"r":"cmd","do":{...},"ok":false,"reason":"place_occupied","digest":"<sha256>"}
{"r":"checkpoint","save":"<text>","digest":"<sha256>"}
{"r":"mark","digest":"<sha256>","save_sha256":"<sha256>"}
```

- **The save is a string**, its bytes kept, so a checkpoint is checked byte for byte (its SHA-256).
- **Not compressed** in this stage: a journal is a few hundred kilobytes a checkpoint (a save is 230 to 330 KB on
  the shipped benches); the submission bundle (T-EXP-5) compresses it whole.
- **The screen layer** (input, frames' seconds, the screen's settings) is T-EXP-4's, with the visual replay.

### 2.3 The replay

- `lab::Replay::open(text)`: the header checked (its format; its tables this build's); the records read.
- `step()`, `step_to(n)`: the next record, or every record to the n-th, applied to the replay's lab and compared:
  a command's outcome, reason and digest; a run's ticks; an `open`'s digest after its save is loaded; a checkpoint's
  save byte for byte; a mark's digest and save.
- `seek(ticks)`: from the last `open` or checkpoint at or before that clock, then forward.
- `verify()`: every record; on a difference, the first record that differs (its line) and the checkpoint before it.
- **Checked or not:** a replay runs unchecked by default, as the screen's frames run all but their first step; with
  `checking`, every step against every invariant.
- `chem_tool replay FILE [--to N] [--check] [--save OUT]`: exit 0 when every record is reproduced, 1 at the first
  difference (named), 2 when the file is not a journal of this build.

### 2.4 D5

**D5: a journal replays to its marks.** Every record a journal holds is reproduced by replaying it: each command's
outcome, reason and digest, each run's ticks, each `open`'s, checkpoint's and mark's digest and save. Its self-test:
a journal with one run a tick too long, and one with a digit of a command changed, each found at that record. Held by
`lab_tests` on a play recorded through the screen (`data/plays/cost.json`: a bench set up, a bottle carried, poured
by hand, stirred, run at 600x) and on the demo's session, and by `chem_tool replay` in a ctest.

**Across builds** a replay is advisory (the roadmap's §2.4): a change of the steps (the kernel's next stage, or a
hand's pour, keyed by the world's step) changes what a journal replays to. A journal names its build; `chem_tool
replay` says so when it is another's.

### 2.5 The host

- **C API:** `cg_ui_record(ui, host)` starts the journal (its header, and the lab as it stands); `cg_ui_take_journal`
  gives the text written since the last take.
- **Godot:** the host records from its first frame, into `user://journals/<time>.jsonl`, appending what each frame
  wrote and flushing at each checkpoint. Local only, not sent anywhere (the roadmap's §6).

## 3. Costs

- A command's digest: about 2 to 3 ms on the shipped benches (Stage 181's form). Measured on a recorded play (below).
- A checkpoint's save: 7 to 9 ms, once every five minutes.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 186.1 | `lab::Journal` and its records at the lab; `Lab::set_journal`; the formats declared | |
| 186.2 | `lab::Replay`; D5 and its self-test; the demo's session and a recorded play replayed | |
| 186.3 | The screen records: `Ui::record`, replacements at `Held`, checkpoints | |
| 186.4 | `chem_tool replay`, its ctest; the C API; the Godot host's journals | |
| 186.5 | GAME_SPEC §13.9 and §18 (D5), ARCHITECTURE, CHANGELOG, the roadmap's rows; the gate; the pre-land; the user's sign-off | |

## Open
