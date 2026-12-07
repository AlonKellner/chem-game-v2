# TDD 253: What a re-keyed frame of the close-up costs, three ways not to cut it, and two fixes (Stage 253)

GAME_SPEC §12.3 (kept beams; the corners shared), §13 (the cabinet's pictures). The roadmap's T-GPU-4 (Le Chatelier's
bath seen close: the frames where what lies in a tube or in the bath changes, left by Stage 248). Stage 248 left "a
beam's tracing on one lane, some 37 ms at a re-key"; this stage measured that cost first, and the user chose each
next step from what was measured (2026-12-06). It closes small, at the user's choice: "Close 253 small".

**The picture does not move.** The per-pixel source changes only by a study knob that the build leaves out
(`LAB_TWICE`). Every digest, record and session is as it was.

## 1. What a re-keyed frame's full pass costs

`LAB_TWICE=k` (the host's `OPTICS_TWICE_ASKED`): a part of the full pass runs twice, and the second result is kept only
where it never can be. A part's cost is then the frame's time with it doubled, less the frame's time without. GPU, M3
Pro, the close mark of `data/plays/tubes.json` ungoverned at the floor's budget (`wip/stage-253/twice.sh`, 360 frames;
"re-keyed": the ~40 frames whose corner pass traces more than 2 ms):

| bit | the part doubled | re-keyed frames' full pass (ms) | every other frame's (ms) |
|---|---|---|---|
| (none) | | 35.0 | 7.2 |
| 1 | the beam's trace (`beam_trace` in `beam_means`) | 41.5 (+6.5) | 7.2 |
| 2 | a beam cut by an edge | 35.3 | 7.2 |
| 4 | `shown` | 35.1 | 7.2 |
| 8 | `path_of` | 34.8 | 7.1 |
| 16 | the fixed estimate, its walls found afresh | 65.7 (+30.7) | 20.7 |
| 128 | the fixed estimate, its walls read from the record | 50.7 (+15.7) | 14.2 |
| 32 | the kept record written | 35.0 | 7.2 |
| 64 | the kept record read | 35.4 | 7.4 |
| 256 | the parts pass's band (`beam_band`, a job) | 36.1 | 7.6, its parts pass +6 |

At a re-key the full pass lists some 7,900 pixels (some 1,700 otherwise). Of its 35 ms the beams' tracing is about 6.
The fixed estimate is about 15 ms of colour steps (`PROXY_POINTS` bands), plus up to 15 more where its walls are
found afresh, not read from the record. The record and the pixel's own reading cost nothing measurable. The pass is
throughput-bound: 163k band steps on a re-keyed frame against 42k on others.

## 2. Three ways measured, none built

Each was chosen by the user from what was measured. Each kept the picture value for value.

- **The fixed estimate across lanes, then the step split** (the fixed estimate's 8 band parts put apart as the parts
  pass's jobs, Stage 221's way). It would not pay. The parts pass reads a band no faster than the full pass (about
  0.25 µs a step there against 0.1), and the re-keyed frames are bound by their steps' count, not by one lane's
  length (`wip/stage-253/twice7.txt`).
- **Skip unchanged re-reads.** A pixel whose kept beams all hold, at a change of what lies only on rows their rays do
  not pass, would keep its estimate. Built and reverted (`wip/stage-253/unread.patch`). It never fired: those pixels
  are already the lean pass's, and the key's `ids.y` hashes what lies in each body, so it moves at every such change.
- **The rows a beam's rays meet, kept body by body** (4 bodies a beam, 2 a shared corner, the corrections' too;
  `wip/stage-253/per_body_rows.patch`). Built, O12 extended with a self-test, then reverted. On a run made
  deterministic (§3), 4 of some 200 beams traced at the bath's changes were clear body by body, and none was held:
  their rays cross the bath's own changed rows (the bath met on rows 670 to 877, its change on 672.6 to 685.3). The
  two studies that promised it were wrong. The first hook took a row in the body's own frame, without its place on
  the screen (100%). The second ran on frames that differ from run to run (64%, §3).
  It also showed that a beam's later branch (Stage 169) keeps the light it brings from beyond its own body, and that
  light reads what lies in the bodies it meets there on any row. A beam held body by body must then not be held
  through any change of those bodies: O12 caught one, a 10⁻⁴ difference in `bbeyond0`.

## 3. Two fixes

- **The close-up's test of Stage 248 runs on its frames' clock** (`test_rekey.cpp`, the tube case: `ui->set_clock`).
  `view_moving()` reads the screen's clock, quiet `VIEW_QUIET_MS` after the view last changed, so the play's `rest`
  and the test's wait for a still view lasted a number of frames that depended on the machine. The lab then met the
  bath's changes in 1 to 7 of the 40 frames (`lab_tests.rekey.2` failed `changes >= 2` under load, peer 0a). Now it
  is 4 frames, 376 traced of 9,608 read, at every run.
- **A cabinet picture leaves the screen's scene as it was** (`ui_notebook.cpp`, `capture_one`). A supply's picture is
  composed into the screen's own scene, with the whole room's view and the supply alone. The next scene of the screen
  was then told from the picture's. Every body was new to it (`content_was` -1), so on the GPU every kept beam was
  traced again, and a change of what lay in a body between the two was lost. The screen's scene, its flat bodies and
  the view it was made at are now put back once the picture's scene is taken. `test_supplies.cpp` ("a supply's picture
  leaves the screen's scene as it was"): of two supplies, one captured, the other is told from the screen's last scene
  (its content as it was, not -1). It fails without the fix.

## 4. Phases

| phase | what | result |
|---|---|---|
| 1 | `LAB_TWICE` (bits 1 to 256), the close mark on the GPU | §1 |
| 2 | the fixed estimate across lanes; the step split | not built: §2 |
| 3 | skip unchanged re-reads | built, never fired, reverted |
| 4 | rows body by body: studied, built (O12 + self-test) | measured futile, reverted |
| 5 | the tube test on its frames' clock; a picture leaves the screen's scene | §3 |

## 5. Open

- **A later branch's light from beyond is kept as light** (Stage 169's `bbeyond0/1`). A beam held by Stage 248's
  rows, through a change of what lies in a body its branch meets beyond its own body, on rows its rays do not pass,
  keeps that light as it was. In the close-up this did not happen (O12 held). Per body it did, at a 10⁻⁴ difference.
- **The parts pass costs about 11 ms on every frame of the close-up** (some 20,000 jobs a frame), against about 3 ms
  that the re-keyed frames add to the mean frame of 38 ms. That is where the close-up's mean is. The lean pass's
  refactor (peer 69's L1) comes first.
- Any study that plays a play with `rest`, or waits for `view_moving()`, needs a frame clock, or its frames differ from
  run to run.
