# Community: levels, replays and settings

**Requirements:** R-COM-1 to R-COM-5, R-EXP-5 (rewritten), R-ED-2, R-ED-3, R-ED-6 (simplified), R-TEACH-5 to
R-TEACH-7 (moved here) (`REQUIREMENTS.md`).
**Status** (2026-12-21): T-COM-0 to T-COM-5, T-ED-4 and T-ED-5 landed (Stages 231 to 255), with two parts left (§4);
accessibility and deployment in part, localisation open (§6).
**Stage:** 231 (2026-12-06).

## 1. Why: the pivot (2026-12-06)

The roadmap grew a class layer:
- submissions verified by replay;
- an instructor's class panel, with analytics and the class's mistakes;
- seeds per student and per group, merged notebooks, an LMS bundle.

Next on it were two-way grading, attempts, post-lab sets, LTI and a lecture mode. Most of it came from U2 ("the rest
of your ideas were good, so include them").

On 2026-12-06 the user judged it out of hand. The game is to be a community sandbox, with what a community game has:
- replays;
- levels to edit and load, with goals and tutorial-like instructions;
- side-by-side replays and comparisons;
- local feature toggles;
- many players' replays loaded at once, with a way to navigate them;
- nothing tied to a class, such as grading.

**The user's decisions (2026-12-06):**
1. **Retire** the class features already built (Stage 231, T-COM-0).
2. **Keep the lab report** and every one of its writers (Markdown, HTML, LaTeX, Word).
3. **"Toggles" means game settings first** (T-COM-2). The physics knobs (T-KNOB) stay a later track.
4. **Levels are challenges** (§3).
   - Playing a level as published holds its rules; the player cannot change them.
   - To allow more, the player edits the level or a copy of it.
   - Anyone loading a replay can tell whether it was the published challenge or an edited one.

## 2. What is kept from the class era, and its part now

| Feature | Stages | Its part in a community game |
|---|---|---|
| Journal, exact replay (D5), visual replay with seeking (D9), resume points (D7) | 186, 196, 200, 202 | The base of every replay feature |
| Author mode, palette, inspector, unknowns, the tutorial recorder, the text panels | 220, 227, 230, 234, 237, 240 | Editing levels |
| Tutorials, goals, report items (`truth`, `answer`, `predict`, choices) | 13, 41, 54, 55, 203 | A level's instructions and its closing questions |
| Limits (debug, readings by instruments, card values, sensing, speed's most, supplies, `report_truth`) | 214 | **A level's rules.** Held while it is open, strictest wins; on the screen they are called "rules" (GAME_SPEC §13.10) |
| `chem_tool verify`, golden records, strict formats | 143, 198, 199, 203, 204 | Authored levels checked automatically |
| Exports and the lab report, every writer | 145, 205, 206 | A run's numbers and write-up, to share |
| `procedure.hpp`: a run as steps, from its journal, and two runs' edit distance (`procedure_steps`, `procedure_distance`) | 205, 222 (moved in 231) | A replay's chapters; "where two runs part" |
| The analytics' incremental reader (many replays read a little each frame, within the frame's budget) | 218 | The replay library's loader (T-COM-3). Its code went with `lab::analytics` in Stage 231; the pattern is in Stage 218's TDD and history |
| Trust page, each level's time | 223, 229 | How far to trust a level, and how long it takes |

**Retired in Stage 231** (built, then removed; `docs/TDD_231_COMMUNITY_PIVOT.md` §2): submissions and their bundle
(D10), the analytics and the class panel (D11, D13, D15), seeds per student and per group (D12's seed half, D17),
merged notebooks, `beer_assignment` and `beer_group`. Their invariant ids stay in GAME_SPEC §18, marked retired.

**Dropped from the roadmap** (never built): grading, significant-figure checks as grading, attempts, post-lab sets
(T-TEACH-1); LTI (T-EXP-7); the lecture mode (T-TEACH-2), whose "jump to the next event" and "a recorded demo" move
to T-COM-3.

## 3. A level as a challenge

The identity every new track reads.

- **A level's identity** is its id and a SHA-256 over its files as played. The files are the bench, the tutorial,
  and the catalogue entry's rules and seed, each as canonical JSON.
- **The journal records the level's files at each open.** Stage 186's `open` record keeps only the lab's save, and
  the tutorial lives in the catalogue, so another player's replay could not be watched without their files.
  - The new record gains `level: {id, sha256, files}`.
  - A replay then plays on any machine.
  - Its identity says which challenge it was.
- **Playing a published level holds its rules.** The settings' rule switches are shown locked; "edit a copy" opens
  the author mode on a copy.
- **A copy is another level.** It gets a new id under "Yours" and records `from: {id, sha256}`. Any edit changes its
  identity, even rolling another seed.
- **The replay library shows each replay's level as one of:**
  - "the published challenge": the identity matches a level the viewer has;
  - "an edited copy of X";
  - "a level you do not have": still playable, from the files the replay carries.

Rules are not security: any file can be edited. A level edited is another challenge, and its replays say so.

## 4. The tracks

In order. Stage numbers are claimed as each stage starts, and confirmed with the peers (`CLAUDE.md`).

| Stage | Track | What | Builds on | Meets |
|---|---|---|---|---|
| 231 | T-COM-0 | **Retire the class layer** (§2); limits called "rules" on the screen. The roadmap, GAME_SPEC §13.9, §13.10, §18, CLAUDE.md and ARCHITECTURE rewritten. **Done: Stage 231.** | — | (the pivot) |
| 236 | T-COM-1 | **The level as a challenge** (Stage 236, `docs/TDD_236_LEVEL_IDENTITY.md`: the identity in the screen's work, not the journal's `open`, where the files already are): its identity, the journal's `level`, rules held with "edit a copy", `from` on a copy; a replay of an edited level marked. **Done: Stage 236.** | Limits (214), the journal (186), the author mode's "Yours" (220), strict formats (143) | R-COM-1 |
| 238 | T-COM-2 | **Settings** (Stage 238, `docs/TDD_238_SETTINGS.md`): the player's name (in each journal), the frame governor, export formats, the clock's thread and the journals' keeping, kept as chem-settings/1 by the host; graphics quality (R-GPU-1) a later stage. The rule switches apply in the free lab, the player's own levels and open benches (a published level with no tutorial), locked in a published challenge. **Partly: Stage 238; left: graphics quality** (R-GPU-1, on T-GPU-2's tiers)**.** | The host's `settings.json` (205's export formats), the governor (187, 216), the stepper (164), T-COM-1 | R-COM-2; R-GPU-1's switch |
| 243 | T-COM-3 | **The replay library** (Stage 243, `docs/TDD_243_REPLAY_LIBRARY.md`: a level played a row; folders, not single files; read whole at listing, not a little each frame): open a folder or several journals from any players. Listed by player name, level (challenge or copy), length, outcome (goals met, tutorial complete) and rules; sort and filter; open one at a chapter (the procedure's steps); "jump to the next event". A recorded demo is a replay shared. **Partly: Stage 243; left: several journals chosen at once (a folder only).** | The visual replay (200), its seeking (202), the incremental reader's pattern (218), `procedure_steps` (205), T-COM-1 | R-COM-3, R-EXP-5 |
| 250, 255 | T-COM-4 | **Side-by-side replays** (Stage 250, `docs/TDD_250_SIDE_BY_SIDE.md`: from the comparison; in step by the steps both took or by the labs' clocks; Stage 255, `docs/TDD_255_SIDE_PASSES.md`: each screen its own pass at half the pixels, its scene at the pass's scale): two replays across the screen, one transport, synced by the lab's clock or by step (the procedures aligned); each its own optical pass at half the pixels. **Done: Stages 250, 255.** | T-COM-3, `procedure_distance` (222) | R-COM-4, R-EXP-5 |
| 249 | T-COM-5 | **Side-by-side comparisons** (Stage 249, `docs/TDD_249_COMPARISONS.md`: before T-COM-4, engine-free; each run read by playing it once; the steps aligned as rows, the moment on the clock or as a row begins): two runs' notebook plots overlaid, their readings at the same moment, the step where they part (the procedure's edit distance). **Done: Stage 249.** | T-COM-4, the exports (145) | R-COM-5, R-EXP-5 |
| 234, 237, 240 | T-ED-4 | **Goals and instructions authored:** the tutorial recorder (234), the text panels (goals, the report), "test". **Done: Stages 234, 237, 240.** | The author mode (220, 227, 230), `chem_tool verify` (199) | R-ED-2, R-ED-3 |
| 245 | T-ED-5 | **Level packs to load and share**, simplified (§5). **Done: Stage 245.** | T-COM-1, T-ED-2 | R-ED-6 |

- **The player's name** for the replay library comes from the host's settings, in the retired student id's place.
  It is the player's choice, and the journal holds nothing else of them.
- The physics knobs (T-KNOB-1..4) were a track of their own, landed since (Stages 269 to 413, `ROADMAP.md`). A shadow lab
  beside the real one (T-KNOB-3, Stages 300 to 302) is a side by side of its own.

## 5. Packs, simplified (T-ED-5)

- A level pack is a zip of `experiments.json` with its benches and tutorials, and optionally its replays.
- Packs are read from `user://packs/`.
- Each level's identity is §3's; a replay in a pack names the level it played.
- `EDITOR.md` §2.6's fuller design (namespaced ids, migrations, a pack's sources and golden record) is kept as the
  later direction, not this track's scope. Since 2026-12-14 it is `PACKS.md`'s track (T-PACK): a level pack stays a
  pack that holds levels alone.

## 6. Moved here from teaching

Accessibility, localisation and deployment serve any player, not a class. They keep their designs in `TEACHING.md`
§6–§8 and their requirement ids (R-TEACH-5 to R-TEACH-7, stable).

**Labels:** the tracks take community labels; the old ones stay as aliases in `ROADMAP.md`, so a TDD that cites
either is found.

| Label | Formerly | Scope | Design | Meets |
|---|---|---|---|---|
| T-COM-A11Y | T-TEACH-4 | Accessibility: colour readouts, click twins, the semantic tree in the C API, keyboard play, person-paced accessibility tests. **Partly: Stages 262, 273, 278, 288; left: sound by hue, patterns, a colour-vision preview, a typed wavelength.** | `TEACHING.md` §6 | R-TEACH-5 |
| T-COM-L10N | T-TEACH-5 | Localisation: native string tables (refusals already keyed by id, Stage 180), decimal commas, generated names; Spanish. **Open.** | `TEACHING.md` §7 | R-TEACH-6 |
| T-COM-DEPLOY | T-TEACH-6 | Deployment: installers and signing; the no-compute paths tested; a web build at OFF. Stage 239: the desktop packages; Stage 244: OFF; Stage 251: the web build at OFF (artifacts only). **Partly: Stages 239, 244, 251; left: signing (no identities yet; untested), publishing the packages and the page.** | `TEACHING.md` §8 | R-TEACH-7 |
