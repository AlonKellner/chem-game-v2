# TDD 1124: asked whether the game should pause when minimised

The user, through the Inbox (2026-12-24), after Stage 1079's sleep: "on minimising, ask 'Should the game pause when
minimised? Yes / No', with a '[ ] Don't ask again' box, the answer saved as a setting (shown and changeable in
settings), so a player always knows whether it's paused." GAME_SPEC §13.23, "Minimised".

## What changes

- chem-settings/1 `minimised`: "ask" (the default, left out of the file), "pause", "run".
- `Ui::minimised(on)` (C API `cg_ui_minimised`), which the Godot host calls where Stage 1079 called `sleep`:
  - minimised, "ask" or "pause": asleep (Stage 1079's doze and sleep); "run": nothing changes, the lab runs on.
  - shown again, where minimising put it to sleep: awake; and, "ask", the card stands (`asking_minimised`).
- The card: "The game paused while it was minimised." / "Should the game pause when minimised?", Yes and No, and a box
  "Don't ask again (settings: "when minimised")". Yes or No closes it; with the box ticked the answer is kept
  ("pause" / "run", `take_settings_changed`), without it nothing is kept and the next minimise asks again. Keys: Y, N,
  the space bar ticks and unticks the box. While it stands it takes every press (the press that answered it and its
  release too) and every key, none recorded (as Stage 200's closing question).
- The settings: a button beside "sleep now", "when minimised: asked / paused / runs on", stepping round the three.

Why ask after, not on, minimising: a minimised window shows nothing, so a question there is never seen; the game
pauses (the safe answer, what Stage 1079 did) and says so as the player comes back, which is when the answer matters.

## Tests (`native/tests/game/test_sleep.cpp`, at a person's pace: `pupil::Pupil`'s clicks by name)

- asked (the default), on a bench whose clock runs (a beaker over a lit burner): minimised, asleep, its clock
  standing; shown again, the card and its three lines drawn; a click on a beaker under it chooses nothing; the box
  ticked and "No" (clicked by name, as a person's): closed, `"minimised":"run"` kept, and the next click on the beaker
  is the bench's; minimised again, the clock runs; shown again, no card.
- "Yes" without the box: closed, nothing kept, and asked again the next time; by keys: the space bar three times (the
  box ticked), Y: `"minimised":"pause"` kept; minimised, asleep; shown again, no card. The settings show "when
  minimised: paused", and step it to "runs on" and "asked" (left out of the file again); then N without the box closes
  it, nothing kept.

## Records

No behaviour of the lab changes; no digest, pace or timing record moves.
