# TDD 536: melting ice drawn as it was until it has moved visibly

Stage 536 (GAME_SPEC §12.3 "Drawn as it was until it moves visibly", §18 O43, O12; R-GPU-5, R-GPU-1). The heaviest view
left after Stage 528: two tubes standing in the freezing point's ice bath, seen close.

| Phase | What | Status |
|---|---|---|
| 536.1 | The view timed pass by pass, and why it never settles (§1) | Done |
| 536.2 | A bed seen through held as a liquid's surface is (§2) | Done |
| 536.3 | A melt traced again only where the bed's cone is inside the glass (§3) | Done |
| 536.4 | The pictures against the truth (§4); the A/B (§5); the tests (§6) | Done |
| 536.5 | The user's look and sign-off | Signed off (2026-12-16) |

## 1. Why it never settles

`data/plays/nested.json`, the bath at six times the fit, held still for two seconds: 34 ms a frame (M3 Pro, governed), from
the first frame to the last. The rays' limits (Stage 484) are all on. By pass (each waited for): the full pass 33 ms of 47,
58,000 pixels listed a frame.

On the CPU (`chem_tool study retrace`, the view held 8 s, every 12th pixel across and down): 383 to 547 beams traced again a
frame, as many in the last second as in the fourth. Why: the rows of what the bath holds have changed. Its water's surface is
drawn anew in 4 of 60 steps of the lab. **Its ice is drawn anew in 30 of 60**: it melts, and its heap's drawn height and foot
pass a 64th of a pixel (Stage 431's grain) every second step. At each, every ray through the bath is traced again.

Stage 496 holds a liquid's colours and surface until they have moved visibly. It did not hold what lies on the floor; and
only since Stage 490 is ice seen through, so that rays go through it.

## 2. The ice held

A bed seen through is drawn as it was until some part of it has moved a 16th of a pixel from where it is *drawn*: its level
and its pile as a ray meets them, its top, its foot and what lies level under it as it is read; all of them or none. It is
Stage 496's rule and its limit for a liquid's surface, where the vessel stands and is seen as it was. The bed and its
liquid's surface are held apart from each other, since they move apart.

An opaque heap keeps Stage 431's 64th. Not looked into here.

## 3. Where a melt is traced again

What changed of a body is told as a span of its rows, and a ray that passes none of them keeps its record (Stage 33, 174).
A bed's span ran from its top all the way down, for two reasons:

- A bed seen through is no sediment to a ray (Stage 490), but the numbers of where its sediment lies were compared all the
  same. Their change, with no sediment before or after, was read as one that came from nowhere: no lower end.
- A heap's change was taken to reach its foot.

Neither is so. The numbers are read by nothing where the bed is seen through, and are no longer compared there. And under
the height where the bed's cone comes to the glass, the line of sight through it is the glass's own
(`bed_depth`: the lesser of the two), wherever the cone's top is. So the span ends there.

| Beams traced again a frame, the view held (every 12th pixel) | 2 s | the next 2 s |
|---|---|---|
| As before | 473 | 383 |
| The ice held (§2) | 136 | 106 |
| and its span (§3) | 71 | 65 |

## 4. The pictures

**Seen close**, the beams kept are the beams traced afresh at every frame, to the bit (`study pass`, single precision, as the
GPU has it: the same digest).

**At the fit**, where pixels are refined over many frames, when a history starts again tells in the picture. Against the truth
(the bath and its tubes, every third pixel, 12,000; the pixels where the two runs differ by over 1 on the eye metric):

| After | Nearer the truth: this stage | before it | From the truth in all: this stage | before it | Visibly off: this stage | before it |
|---|---|---|---|---|---|---|
| 2 s | 693 | 127 | 1,207 | 2,642 | 0 | 19 |
| 4 s | 723 | 132 | 1,180 | 2,594 | 0 | 28 |

The picture is nearer the truth, by half: its pixels' refining was started again at every second step, and never finished.

## 5. The A/B

On main as merged (653a5864c: Stages 530, 485 and 534) with Stage 528: this stage's tree against the same tree with main's
`optics_scene.cpp`, each a whole project with its pictures built ahead; M3 Pro, the governor on, unwaited frames, turn
about, two runs each. A frame's mean in ms:

| `nested.json` | Before | Over 8.34 ms | Over 16.7 | This stage | Over 8.34 | Over 16.7 |
|---|---|---|---|---|---|---|
| settled, at the fit | 6.31, 6.34 | 42, 40 of 250 | 1, 2 | 4.66, 4.72 | 32, 31 | 1 |
| the zoom | 3.95, 4.38 | 1 of 16 | 1 | 2.07, 2.16 | 0 | 0 |
| **seen close, held** | **30.22, 31.77** | 217, 232 of 250 | 205 | **12.72, 13.10** | 127, 142 | 58 |
| the bench whole | 3.91, 5.43 | 0, 2 of 60 | 0 | 3.41, 3.55 | 0 | 0 |
| the bath carried | 4.19, 4.56 | 0 of 60 | 0 | 4.18, 4.38 | 0 | 0 |
| set down | 3.46, 4.86 | 4, 17 of 250 | 2, 5 | 2.95, 3.05 | 5, 3 | 2 |

The demo's play (`cost.json`: settled, carried, poured, stirred) is as it was: carried 4.2 to 4.7 ms, poured 5.2 to 5.3, stirred 5.3 to 5.4 on both.

## 6. Tests

`test_rekey.cpp`:

- Crushed ice in its meltwater melted by 1/100,000 a step for 1,200 steps: O43 holds at each, and it is drawn anew 120 times
  for the 400 it was.
- O43 fires on a bed drawn 0.07 of a pixel off, in what is read and in what a ray meets.
- A melt traces 1,084 beams again of the 3,078 of the first frame (2,800 without §3), and O12 holds after each.

`check_O43` holds every vessel's bed seen through, with its colours and surface.

## 7. Open

- **Seen close, the view is still over 8.33 ms on average.** What is left comes in bursts: at each visible melt, the beams
  that cross the cone are traced in four turns (Stage 464), four frames of 26
  to 34 ms each, about every 19 frames; between them a frame is 6 to 10 ms. Turns as many as the frame bears would level
  them.
- **An opaque heap** is held to a 64th (Stage 431). Whether a 16th is as little seen there was not looked into.
