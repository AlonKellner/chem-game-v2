# TDD 1085: no black bar at the jump back to the whole bench

GAME_SPEC §12.3 "A view's change resamples the settled pixels"; SM1 (nothing on the bench changes at once). A fault of
the Godot host's resample pass: no record moves (the pass is the GPU's; no digest reads it).

## Why (Watch and the Inbox, 2026-12-23)

Year1's play of the alkaline earths (its first round: a tube zoomed to, then the next tube asked for off the view) showed,
for one frame at the first jump from the zoomed view back to the whole bench, a black bar of 496×26 px above the test
tubes (x 712–1208, y 502–528). `make pass-cost` with `LAB_SHOTS` counted it: 12,896 black pixels, in no other picture.

## What it was

The view went 1× → 1.84× → 3.68× → 7.36× while the tube was zoomed to. As it starts to move, each anchor is folded into
the room's picture at 1× (`whole_seen`, Stage 330, the resample pass's mode 2), every pixel of the anchor's room marked
seen. Eleven frames at 1.84× had not traced every pixel of that view: a band of it was still black (no estimate). At the
jump back to 1× the pass (mode 0) draws, past what the 7.36× anchor holds, the room's picture at 1× wherever it was seen
and is not the bare room (`whole_shown`, `whole_bare`, Stage 621): the black band read as a body a view had shown.

How it was found, each a run of the play:

- The native draw list and the optical scene (the wall's shapes, the rectangles), frame by frame on GitHub's runners:
  nothing black at the bar's place. So the GPU's.
- `LAB_NO_CARRY=1`: the bar as before (not the carry's pass).
- `LAB_RESAMPLE_TINT=1` with black written magenta where the room's picture at 1x gave it and cyan where the bare room
  did: magenta.

## The change

`anchor_traced` (the resample pass's source): a place of the anchor is folded into the room's picture at 1× only where
every pixel it is read from has points (its history's `w`, as `anchor_state` reads it: under one, none). A pixel left out
keeps what the room's picture held there (from an earlier view, or unseen: then the bare room is drawn).

## Tests

| What | Where | On main | Here |
|---|---|---|---|
| The jump's picture shows no more black than the whole bench at rest (play.gd exits 1 where it does: Stage 330's hold) | `data/plays/zoom_back.json`, `make pass-cost PLAY=data/plays/zoom_back.json GODOT="godot --audio-driver Dummy"` (windowed, silent, 600 s limit) | jump_to_whole: 12,896 black pixels (at rest 0): MORE, exit 2 | 0 (at rest 0), exit 0 |
| Year1's whole play (12 pictures) | `make pass-cost PLAY=<Year1's play> LAB_SHOTS=...` | r0_f2: 12,896 black pixels | every picture 0 |

The test is a windowed GPU run, so no gate runs it (CI has no GPU); it is the Mac's, as `pass-cost` is.

## Left out

- The other folds: mode 2 runs at every anchor; any pixel untraced at a view's start was folded the same way and is now
  left out too. Only this play's jump was looked at.
