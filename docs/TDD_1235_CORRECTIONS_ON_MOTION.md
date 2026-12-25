# TDD 1235: frames over 120 Hz's 8.3 ms are band corrections traced on motion (open)

Speed's 120 Hz item (the inbox, q1196 C: the census's worst, syringes and siphon, first). Docs only: no behaviour, no
record moves. The inbox, q1204: written down as an open renderer item; hard renderer work stays deferred.

## Measured (2026-12-24, main of ~17:30; `tools/pass_times.py`, each pass ended and waited for, a hidden window)

The plays: each experiment's census play cut to 60 s (`census.play_of(id, 60)`); the logs:
`~/Library/Caches/chem-game-v2/evidence/census-1235/`. The census (main e5de22631) had their frames over 8.3 ms at
syringes 30 %, siphon 29 %, with the CPU's parts of those frames about 1.7 ms: the GPU's.

| mark (median frame, ms) | screen | corners | lean | full | apart | meter | sum | jobs a frame |
|---|---|---|---|---|---|---|---|---|
| syringes, acting | 1.49 | 0.17 | 0.85 | 0.34 | 0.64 | 0.55 | 6.41 | 23,246 (mean) |
| syringes, waiting | 1.37 | 0.17 | 0.70 | 1.13 | 2.43 | 0.53 | 6.48 | 31,024 |
| siphon, acting | 3.01 | 0.18 | 0.91 | 0.29 | 0.17 | 0.80 | 5.42 | 10,938 |
| siphon, waiting | 1.18 | 0.19 | 0.85 | 1.41 | 6.06 | 0.57 | 10.25 | 49,091 |

- **The cause.** The "apart" passes (Stage 221: a kept beam's band corrections, each a job, then the finishing pass)
  cost in step with their jobs (correlation 1.00 frame by frame, about 0.1 ms per 1,000 jobs). While siphon is
  waited on, its liquid moves: the lean pass lists some 2,500 pixels a frame for the full pass, about 1,070 are pending
  with some 57 correction jobs each (median 61,684 jobs, the top tenth 96,000): 6 ms. Its vessel's rectangle (145,041
  px) is re-traced every frame; while a person acts, the same rectangle makes no jobs (median 0).
- **Siphon acting**: the screen pass 3.0 ms (1.1 to 1.5 elsewhere), not looked into further.
- No plain bug: corrections apart are always on, and the jobs are the method's answer to beams that moved.

## Open, for a later attempt

- **C, the general fix** (the inbox: to be proposed to Screen as a stage set): re-trace only the pixels whose beams
  cross what moved (a level, a stream), not the vessel's whole rectangle; most of siphon's 1,070 pending pixels a
  frame see liquid that moved by less than its resolution.
- **B**: fewer band corrections a pixel while the lab runs on (waiting): cheaper at once, but the picture in motion
  changes, so a look by the user.
- To measure either: `pass_times.py --play` on the same 60 s plays, `--with` a knob; the apart column and the jobs.
