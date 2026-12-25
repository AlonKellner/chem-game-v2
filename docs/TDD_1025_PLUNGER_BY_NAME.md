# Stage 1025: the text player sets a plunger by its play's own name

Playtest, through the inbox, 2026-12-23: henry's step 7 wants the CO2's plunger at 65 mL. A text player could reach only
57 or 86 mL by the bench's squares, and `plunger:co2@65`, the name the tutorial's own play uses
(`{"drag": ["plunger:co2", "plunger:co2@65"]}`), was refused. So no text player could finish henry.

## Why it was refused

`TextPlayer::point` takes a name with a setting (`valve:burner@0.5`) when the tree holds a slider of the same family.
A syringe's plunger is in the tree as `plunger:co2`, with no `@`, so its family never matched, although `Ui::locate`
finds `plunger:co2@65` (Stage 79).

## What

- A setting is taken for a slider the tree names without one: `plunger:co2@65` for `plunger:co2`.
- `look` says it on the plunger's line: `(drag plunger:co2 to plunger:co2@65 sets it at 65 mL)`. `help` says it too.
- Test (`test_text_player.cpp`): henry opened as `chem_tool play` opens it. The help and the look say it, and a plunger
  not there is refused. Then the bench is freed and the plunger locked, as henry's own steps do it: in strict mode step 1
  holds the bench still, and a free plunger floats back on its gas. `drag plunger:co2 to plunger:co2@65` then leaves it
  between 61 and 69 mL. Every text player test passes.

The text player alone: no experiment's run, record or pace goes through it. No behaviour of the lab changes and no record
moves.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The setting by a slider's bare name, said in look and help; test | done |
| 2 | Sign-off (the inbox), land PRIORITY=1 | |
