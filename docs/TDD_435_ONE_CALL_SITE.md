# TDD 435: the walls' tracing written out once (Stage 435)

The user, 2026-12-12: "perhaps there are ways to improved the shader compile times significantly". After TDD 430 §6
("What is left of the cold compile": BEAMS_GROUPS and BEAMS, 83 and 70 s side by side).

GAME_SPEC §12.3. **In short:** no behaviour of the lab changes, so every digest, record and session stays as it was. Two
functions of the per-pixel source call what they call from one place, not eight and two. The beams' passes write out
half as much, and every pass compiles cold in about half the time.

## 1. What was found (`tools/pass_compile.py --table BEAMS_GROUPS`, `--callers`)

Metal compiles a pass with every function inlined (SPIRV-Cross), so each call site of a function is a copy of it and
of all it calls. In BEAMS_GROUPS:

- `beam_wall` (the wall under a piece of a beam's footprint) was written out 32 times, and with what it calls that was
  56 % of the pass (515,968 of 923,967 instructions written out).
- `beam_fan` (the wall under a beam's whole footprint, at a step of a band) called it from eight places: one for a
  beam that is a line (`form == 2`), one for the corners' quad (`fan_quad`), six for the footprint's pieces. Its
  caller, `wall_step`, is inlined four times (`beam_band_by`, under `beam_band` and `beam_read`).
- `beam_wall` called `swept_wall` from two places: a footprint with no height, and each row of one with height. So
  `swept_wall`, and `face_span`, `wall_at`, `face_edge`... under it, 64 times.

## 2. The design

- **`beam_fan`'s pieces as one loop.** Each piece's edges, corners and taper are chosen by its index, and one call of
  `beam_wall` reads it; each piece's reading is kept (`read[6]`) and summed by the same expressions as before, in the
  same order. A line, or the corners' quad, is one piece.
- **`beam_wall`'s flat footprint by its rows' call.** A footprint with no height is its loop's one row, its arguments
  the same as before (the corners' means, `beam_profile(top)`); its reading is returned as it was.
- `swept_wall` is written out 4 times in each beams' pass, not 64, and once in each corrections' pass, not 16.

## 3. What was measured

### The passes' size (`tools/pass_budget.json`, written out)

| Pass | main | Stage 435 |
|---|---|---|
| BEAMS | 868,452 | 387,508 (−55 %) |
| BEAMS_GROUPS | 923,967 | 443,023 (−52 %) |
| CORRECT | 394,244 | 274,008 (−30 %) |
| CORRECT_GROUPS | 449,758 | 329,522 (−27 %) |
| All fourteen | 4,271,823 | 3,069,279 (−28 %) |

### The cold compile on the M3 Pro (`make compile-cost BASE=origin/main`, twice)

The change is in the per-pixel source alone, so `--base` (main's source in this tree's host) compares it. Each run
compiles this tree's source, then main's; a machine at a load of 6 to 7.

| Pass | main (two runs) | Stage 435 (two runs) |
|---|---|---|
| BEAMS_GROUPS | 103.0, 110.0 s | 44.8, 50.7 s |
| BEAMS | 92.5, 94.3 s | 31.1, 34.2 s |
| SCREEN | 35.6, 33.7 s | 31.5, 32.1 s |
| RELAY | 29.2, 25.6 s | 26.3, 27.7 s |
| CORRECT_GROUPS | 28.8, 27.4 s | 16.2, 15.7 s |
| CORRECT | 18.8, 17.3 s | 13.1, 14.1 s |
| The other eight | 34.5, 29.0 s | 26.9, 30.8 s |
| **Summed** | **342, 337 s** | **190, 205 s** |
| **All, on the clock** | **103, 110 s** | **55, 60 s** |

- **Every pass is ready in about half the time:** 103 to 110 → 55 to 60 s on the clock, 337 to 342 → 190 to 205 s
  summed. BEAMS is a third of what it was, BEAMS_GROUPS less than half.
- What sets the clock now is BEAMS_GROUPS, beside SCREEN and RELAY (about 30 s each).

### The CPU's frames (`make pass-ab BASE=origin/main WHOLE=1`)

- In double precision, the same bits at every mark: 228 marks of 13 plays.
- In single precision, bench's infrared mark moves (97 pixels, the worst 1.72 on the eye metric, none visible), as it
  does from run to run (TDD 430 §3, TDD 431); every other mark is the same bits.
- The CPU's work: 1.0001 of main's in double, 1.0011 in single.

### On the GPU

- **The frame's cost** (`make pass-times BASE=origin/main`, the cost play, three turns about): every mark's passes the
  same as main's within a few percent (settled 5.46 → 5.63 ms, pour 16.46 → 16.30, rest 48.99 → 50.05, stir 21.71 →
  21.55, fast 8.39 → 7.93, infrared 4.06 → 3.78), the turns' ranges overlapping or a few percent apart. `restart`'s
  14 frames vary by turn (9.2 to 27 ms on both sides).
- **The pictures** (`make screenshots`, O4): the same as main's at every shot, the same pixels within one or two on
  the eye metric. Main fails O4 itself at nine of the fifteen shots (§6).

## 4. Phases

| Phase | What | State |
|---|---|---|
| 435.1 | `beam_fan`'s pieces one loop; `beam_wall`'s flat footprint by its rows' call; the budgets | built |
| 435.2 | Measured: the passes' size, the cold compile, the CPU's frames, the GPU's frames and pictures | built |
| 435.3 | The user's look (2026-12-12: "Approved, land and proceed") | done |

## 5. Tests

- ctest `shader_compiles` and `shader_budget`: the budgets written again (§3).
- The CPU's frames are the same bits as main's in double precision (`make pass-ab`): O8, O35 and every pass test
  hold what they held.

## 6. Open

- What is left: BEAMS_GROUPS (45 to 51 s), then SCREEN and RELAY (about 30 s each), on four threads. The next tables
  to read: `pass_compile.py --table BEAMS_GROUPS` and `--table SCREEN` on this source.
- **Main's `make screenshots` fails O4** (12-12, at 76535230): from `3_pour_panel` on, 1 to 6 pixels of the flask
  over the burner visibly off the truth, the worst 9 to 12 on the eye metric (around (700-780, 520-670)); this stage's
  pictures are the same. Not this stage's: it fails so already at 73e28e6b (Stage 407's land; Stage 316's baseline), and with
  431's heap hold off it is the same to the pixel (FPS). Which land brought it is not yet known (the screenshots are
  a GPU check, not CI's).
