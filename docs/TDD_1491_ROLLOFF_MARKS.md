# Stage 1491: the roll-off's flame marks at their limits

Session Torch. Sections 1 to 8 are the plan, written on main at 5e6c022252 before any number was read (every figure
in them quoted from an earlier stage's TDD or a test's comment); the user's answer (q1552) follows them, then the
build (section 9), read on main at f740eabc7.

## 1. Goal

QA's known-wrong flame marks that waited on the display's highlight roll-off pass at their existing limits, now that
Stage 1275 built it (`docs/TDD_1275_FLAME_EDGES.md`: BT.2446-1 Method C's shoulder, Bezold-Brücke, and whitening C,
applied after the spectrum, before the gamut, in `optics_pixel`'s `displayed` and `lab::optics_display_light`). No limit
is widened. Where a mark would have to move from the light's truth (linear sRGB, `optics_truth`, or a spectrum) to the
displayed picture, the user decides that before any number is read (the Inbox's rule); where it can pass on the image it
reads today, it does so with no question.

## 2. The user's decisions

| Date | Request | The user's word |
|---|---|---|
| 2026-12-24 | 1193 (Stage 1222) | "C approved. Keep the limit (half of Na pixels within the display), mark the point known wrong (not widened); a soft highlight roll-off for emitted light in its own stage, built with the Bezold-Bruecke stage so records move once." The question had said the core "clips to a flat orange" and offered the roll-off as the fix. |
| 2026-12-24 | 1217 (Stage 1222) | "(1). Line depth from the cited flame geometry and photometer feed (no fit to any salt colour) plus Voigt wings ... K visible lilac; K colour ~0.06 off Meyerriecks marked known wrong with the limit kept; the other salts re-checked against their 1195 limits." The option read: "K becomes a visible lilac at 1 % ... while 'K shows' passes". |
| 2026-12-24 | 1250 (Stage 1222 signed) | "The flame colors look good, and I am up for landing this." The seven marks known wrong as recommended: "(4) Na's drop 1.76 -> 40.3 room whites (limit under 10: real 0.1 M sodium is that bright); (5) Stage 82's Na pixel red ... and (6) Stage 90's ... (both the display's limit, the roll-off's); (7) K's flame name 'red' -> 'purplish red'", with "4-6 are the roll-off stage's to close". |
| 2026-12-24 | 1259 (Stage 1275, by the Inbox) | A: the display stage first (q1193's roll-off, Bezold-Brücke, glare), then the salt's glow across the hot gas. |
| 2026-12-24 | 1267 (Stage 1275, escalated, the user's blind look) | C, whitening (BT.2446-1 6.1.8) for every light: past 1000 room whites a light is the display's white, a grey. |
| 2026-12-25 | via the Inbox (Stage 1475's registry) | "recommendations approved: known wrong until the highlight roll-off stage (request 1193 C)" for every flame_salt_brightness row; potassium_lilac_faint "kept, 'potassium's lilac too faint beside the burner's blue (Stage 1195)'", with a follow-up to Torch to reconcile it with q1217. |
| 2026-12-25 | via the Inbox | This stage: the marks to pass at their existing limits, now that the roll-off exists. |

## 3. The marks (flame_salt_brightness)

The registry is Stage 1475's `native/tests/known_wrongs.json`, not on main yet (branch stage-1475 at 2567410a9f, which
does not hold Stage 1275). Line numbers are main's at 5e6c022252.

| Mark | Its words (comment; assertion) | Reads today | Do the words mean the display? | Proposed | Why (one line) |
|---|---|---|---|---|---|
| `test_exposure.cpp:122` (Stage 90's sodium pixel, exposure 1) | "the flame, brighter than the display at either: its red the display's brightest, its hue orange-yellow both ways"; "its red shown 0.984 at both"; `WARN(flame1[0] == Approx(1.0).epsilon(0.01))` | the display (`optics_pixel`: exposure, `optics_display_light`, gamut, sRGB) | yes: "the display's brightest", "shown" | the display, as now; made a CHECK if today's main reads it within 1 % | no move, so no question: TDD_1275 §2.4.1 read red 1.000 with whitening on its tip ("the warning closes there"); the comment's "0.976 and 0.974" predates C |
| `test_exposure.cpp:123` (the same, exposure 0.25) | as above; `WARN(flame_half[0] == Approx(1.0).epsilon(0.01))` | the display | yes | the display; kept known wrong, its reason the shoulder, until none | the shoulder (q1193 C) shows any light under 1000 room whites below the display's white, so "the display's brightest" cannot hold at 0.25 on the display (TDD_1275: 0.975), and the truth has no display's brightest to read |
| `test_flame.cpp` "a sodium flame is drawn yellow" (was the WARN near 226-233) | now: "shown ... through the display's Bezold-Bruecke, whitening and shoulder first, as the screen shows it ... shown the display's white, a grey"; `CHECK(with[0] == Approx(1.0).epsilon(0.01))`, green and blue over 0.9 | the display (`optics_display_light`, `gamut_map`) | yes | nothing: closed by Stage 1275 | the WARN became CHECKs in 1275 under the user's C (q1267); Stage 1475's row (its words "shown 0.965", from before 1275) is stale and goes at 1475's merge with main |
| `test_flame_brightness.cpp:175` (a drop's glow) | "a thermal line no brighter than a black body over its own width's few Doppler widths; ... at the feed's depth its Voigt wings make it 40 room whites"; `WARN(luminance_of(g) < 10.0)` | the light itself: the glow spectrum's luminance in room whites (no picture) | no: a physical claim | the truth, as now; kept known wrong, its "until" changed from the roll-off to none | the roll-off is display-only and cannot move a spectrum's luminance (TDD_1275 §2.3: "not the display's: unmoved"); q1250's "4-6 are the roll-off stage's to close" was wrong for (4), and q1250 itself says real 0.1 M sodium is that bright |
| `test_flame_brightness.cpp:242` (sodium within the display) | title "most of a sodium flame within the display"; "of its pixels (a hundredth of its most or more), at least half within the display (the truth's brightest channel, plain flame and wall with it, under the display's white)"; "its core is at the display's brightest, scaled pixel by pixel, and drawn as one flat orange"; `WARN(within * 2 >= seen)` | the truth (`optics_truth`, max channel < 1) | yes in its words ("within the display", "drawn as one flat orange") and in q1193; the comment's definition is the truth's | the display: each pixel's truth at the shot's exposure through `optics_display_light` and `gamut_map`, 8-bit; within = shown brightest channel under 255; "at least half" kept | q1193 named the roll-off as this limit's fix, and only the display has a white to be within; on the truth no rule moves it (0 of 2632 since the feed's depth: the core 1.5 room whites, its red some 3) |

Caveat for (242), told in the question: "within" on the display measures the roll-off (a pixel reaches the display's
white only past about 1000 room whites at its exposure), not how shaded the core looks; TDD_1275's registry text says
the core is "shaded by about 1 L* across its decades and nearly flat", which is the user's eye to judge.

Out of this stage (the roll-off does not touch them): `flame_band_ratios` (a light's u'v', the truth) and
`flame_zone_step_split` (a model's step split; T-BURN-14).

## 4. Potassium against q1217

- **The user's choice** (q1217, 12-24): "K visible lilac"; the option chosen: "K becomes a visible lilac at 1 % ...
  while 'K shows' passes", K's own colour ~0.06 off known wrong.
- **The game**: Stage 1222 measured K 0.0160 off the plain flame (0.0076 at 1195), and its TDD table judged "potassium
  shows (off the plain flame) ... (floor 0.005) ... yes"; its look: "at 1 % its flame is a lavender beside the plain
  flame's blue, plainly told apart blind". The user signed it (q1250). The game names K's flame from its metals' glow
  alone (`ui_a11y.cpp`, the burner's blue left out): "purplish red", a consequence of K's colour being off, approved
  known wrong in q1250 (7).
- **The test** (`test_flame_colours.cpp:365`, unchanged since Stage 1195's 734ca01177): title "its lilac, off the plain
  flame by more than the limit, known wrong"; "known wrong: off the plain flame by 0.008 alone (its light too faint beside
  the burner's blue to show its lilac)"; `CHECK_MESSAGE(!(shows > LIGHT_LIMIT), "potassium's lilac shows now: take it off
  the known-wrong list")` with LIGHT_LIMIT 0.02, and `CHECK(shows > 0.005)`. It holds that the lilac does not show.
- **Verdict**: the test is out of step with the user's choice; the game follows it. The test holds two limits of its own:
  0.02 (Stage 1195's "shows", its colour tolerance reused) and 0.005 (its floor, which 1222 called "shows"). q1217's
  option said "'K shows' passes" at a K 0.009 off the plain flame, which only the 0.005 floor gives. The 12-25 Inbox
  approval kept 1195's words, so the user's two words disagree and the user chooses: (a) "K shows" held at the floor
  0.005 (the not-showing check dropped), or (b) held at 0.02 (positive, known wrong until K is brighter). Recommended
  (a). K's value on today's main (after Stage 1296's free atoms, K 0.85, and 1346) is not read until the user answers.
- `potassium_flame_feed_depth` (K's colour 0.074 off; its name) is the user's chosen known wrong (q1217, q1250): kept.

## 5. Planned tests (limits unchanged)

| Test | Change | Limit |
|---|---|---|
| `test_exposure.cpp:122` | WARN to CHECK if today's main reads it within (no question) | red 1 within 1 % |
| `test_exposure.cpp:123` | per the answer: kept WARN, its comment the shoulder's reason | red 1 within 1 % |
| `test_flame_brightness.cpp:175` | per the answer: kept WARN, its "until" none | under 10 room whites |
| `test_flame_brightness.cpp:242` | per the answer: the count on the displayed picture (the Shot keeps the room's level and the display path), the truth's count still printed; CHECK if it holds | at least half |
| `test_flame_colours.cpp:365` | per the answer: (a) `CHECK(shows > 0.005)` alone, title and comment the user's; (b) `WARN(shows > 0.02)` | 0.005 or 0.02 |
| comments | stale figures mended (exposure's "0.976 and 0.974", K's "0.008") | |

Each through `make check LSF=...`; `data/simplifications.json`'s flame_salt_brightness known-wrong text and its
`until`s in Stage 1475's registry (if landed; else the rows' words handed to its owner).

## 6. Records

No game behaviour changes: no digest, golden or picture record moves. Generated text moves: GAME_SPEC §20 from
`data/simplifications.json` (`tools/simplifications.py --write`), and known_wrongs.json rows. Should the user ask for a
display rule changed instead (none proposed), pictures would move and it would be its own stage.

## 7. Open questions

1. Stage 1475 (the registry) is not on main and does not hold Stage 1275: its `test_flame.cpp` row and the exposure
   row's "0.984" are stale; whoever merges 1475 with main drops the first and mends the second.
2. Whether "within the display" on the displayed picture (under 255) is the user's meaning, or whether a measure of the
   core's shading is wanted (a new limit, its own question).

## 8. The question for the user (make ask KIND=question)

SUMMARY: Stage 1491 (Torch): which picture each roll-off flame mark is judged on, asked before any number is read; and potassium's lilac against q1217

QUESTION: Moving a mark from the light's truth to the displayed picture changes how it is judged, so it is yours first. Limits stay.
(1) exposure:123 'its red the display's brightest' (Stage 90's sodium pixel, exposure 0.25; red 1 within 1 %): reads the display already. Your shoulder (q1193 C) shows any light under 1000 room whites below white, so neither picture can pass. Proposal: known wrong for good (reason: the shoulder). Its twin at exposure 1 (line 122) passes with whitening and becomes a check.
(2) flame_brightness:175 'a thermal line no brighter than a black body over its own width's few Doppler widths' (glow < 10 room whites): reads the light itself, no picture; the roll-off cannot touch it, as q1250 assumed. Proposal: known wrong, until none (q1250: real 0.1 M sodium is that bright).
(3) flame_brightness:242 'most of a sodium flame within the display' (your q1193 limit, half its pixels; 'drawn as one flat orange'): counts the truth's pixels under 1, which no display rule moves. Proposal: count the displayed picture (1275's rules, gamut, 8 bits), within = under 255; half kept. You named the roll-off its fix in q1193; only the display has a white to be within.
(4) Potassium: in q1217 you chose 'K visible lilac', 'K shows' passing; 1222 showed it lavender at 1 % (0.016 off the plain flame, its 0.005 floor) and you signed (q1250). The test still says Stage 1195's 'too faint beside the burner's blue', not showing below 0.02: the test is out of step, not the game. Choose (a) hold 'K shows' at the test's 0.005 floor, or (b) at 0.02, known wrong. Recommendation (a). K's name 'purplish red' (its light alone) stays known wrong per q1250.

## The user's answer (q1552, 2026-12-25 ~23:30 UTC: "Recommendations approved")

Every limit unchanged.
1. exposure:123 — known wrong for good, the highlight shoulder (q1193 C) its reason.
2. flame_brightness:175 — known wrong, kept (q1250: a real 0.1 M sodium flame is that bright).
3. flame_brightness:242 — counts the displayed picture (Stage 1275's rules, the gamut, 8 bits; within = under 255),
   half kept.
4. (a) "K shows" held at the test's 0.005 floor: potassium_lilac_faint becomes a check; K's name "purplish red"
   stays known wrong (potassium_flame_feed_depth).
exposure:122 and flame:228 become checks, as found. The known-wrongs registry (Stage 1475) takes the rows: each row
whose WARN this stage turns into a check is dropped in the same commit, its KNOWN WRONG comment with it
(`make known-wrongs CHECK=1`).

### The registry's rows (Inbox, 2026-12-26: Stage 1475 is signed and queued)

native/tests/known_wrongs.json is kept in step with q1552 in the same commits (`make known-wrongs CHECK=1`). Each
decision field quotes "the user, 2026-12-25 (via the Inbox): recommendations approved: ...".
- flame_salt_brightness (test_exposure.cpp:123): stays, its reason changed from "until the highlight roll-off" to
  "known wrong for good, the display's shoulder its reason". exposure:122 becomes a CHECK (the lint says whether the
  row's words change).
- flame_brightness:175: stays, "known wrong, kept" (q1250's reason).
- flame_brightness:242: its row goes; the mark counts the displayed picture and becomes a CHECK.
- potassium_lilac_faint: its row goes; "K shows" becomes a CHECK at the 0.005 floor.
- potassium_flame_feed_depth (K's name "purplish red"): stays.

## 9. The build (main merged at f740eabc7)

Read once, after the tests were written to q1552 (`make check LSF=test_exposure.cpp,test_flame_brightness.cpp,
test_flame_colours.cpp`, this machine; 7.8 min, past the five, so the next run of these goes to the runners):

| Mark | Now | Its limit | Reading | |
|---|---|---|---|---|
| exposure:122, Stage 90's pixel at exposure 1, red | CHECK | 1 within 1 % | 1.000 (0.994, 0.987) | holds |
| exposure:123, the same at 0.25, red | WARN | 1 within 1 % | 0.996 (0.686, 0.021) | **within its limit**: see below |
| flame_brightness:175, a drop's glow | WARN, kept | under 10 room whites | 39.9 | known wrong, kept |
| flame_brightness:242, sodium within the display | CHECK, on the picture as shown | at least half | 2632 of 2632 (0 in its truth) | holds |
| test_flame_colours "K shows", off the plain flame | CHECK | over 0.005 | 0.0147 | holds |
| K's colour, both pairs; K's name | WARN, kept | 0.002; "red" | 0.073; "purplish red" | known wrong, kept (q1217, q1250) |

- **exposure:123 passes at its limit.** The plan (section 3) and the question said the shoulder cannot give it; that was
  Stage 1275's 0.975, read on its own tip before Stage 1275 merged main (Stage 1296's free atoms) and before its
  whitening's fix (the signed cube root, TDD_1275 §2.4.1). On today's main its red is 0.996. The user's "known wrong
  for good" was asked on the wrong premise, so the mark is left a WARN, its comment saying so, until Torch's word: a
  CHECK at the same limit is the natural next step, and needs no new limit.
- **flame_brightness:242 holds by every pixel.** As the plan's caveat said, on the displayed picture a pixel reaches the
  display's white only past about 1000 room whites at its exposure, and a lit sodium flame is some 33 at its middle: the
  count now measures the roll-off, not how shaded the core looks (TDD_1275: about 1 L* across it). That is the user's
  eye to judge, at the next look.
- Potassium: 0.0147 off the plain flame (1222's 0.0160, less by Stage 1296's free atoms), over the floor by three times.

### 9.1 The registry (Stage 1475)

`native/tests/known_wrongs.json` is Stage 1475's, and 1475 is not on main: it was taken out of the train at 01:00 on
12-26 ("four rows owed for 779, which rides the same train: they follow once 779 is on main"). This stage is not
stacked on it. Its edits are kept ready on the branch `stage-1491-registry` (this stage merged with stage-1475, the
registry kept in step with q1552, `make known-wrongs CHECK=1` passing there), for whichever of the two lands second:
- flame_salt_brightness, test_exposure.cpp: kept; until none; decided "the user, 2026-12-25 (via the Inbox):
  recommendations approved: known wrong for good, the display's shoulder its reason (request 1552)".
- flame_salt_brightness, test_flame_brightness.cpp (a drop's glow): kept; until none; decided "... recommendations
  approved: known wrong, kept: a real 0.1 M sodium flame is that bright (requests 1250, 1552)".
- flame_salt_brightness, test_flame_brightness.cpp (sodium within the display): dropped (a CHECK now).
- potassium_lilac_faint: dropped (a CHECK now).
- potassium_flame_feed_depth (K's colour, its name): unchanged.

### 9.2 Records

No game behaviour changes: no digest, golden, picture, pace or points record moves, and none goes to the approvals list.
Generated text moved: GAME_SPEC §20 (`tools/simplifications.py --write`, `flame_salt_brightness`'s known-wrong part).
