# Stage 725: pouring heard

T-SOUND-1, R-SOUND-1; GAME_SPEC §13.22. After Stage 715, the sound path and the fizz. The user on q203's sketch:
"Pouring sounds pretty good, will it be procedural for the target vessel and the current volume in it as it
changes?" The inbox: yes, made at runtime from the receiver and its level every frame.

## Design

| What | How | Kind |
| --- | --- | --- |
| A stream landing | Bin's plunging-jet air, Qa/Qw = k Fr^a (h/d)^b, as bubbles of 0.25–2.5 mm by a power law; each rings at Minnaert's pitch (Stage 715) | (a) runtime |
| Its speed and fall | from the lab's own: the speed the stream left at (`Aloft::cm_s`), falling 1 cm over the receiver's brim and down its open column | (a) |
| Drops | a burette's or a lip's drops (`drips_ml_s / drop_ml` a second): a bubble of half the drop's radius in six drops of ten, nearly regular | (a) |
| A vessel's column | the open air over its liquid (its glassware's height less its level), a quarter-wave resonator, f = c / 4 (L + 0.61 a), Q = π/(ka)² in [0.5, 30]; every sound of the vessel through it, none stoppered | (a) |
| The receiver | `ItemView::lands_into`, whatever pours (a held vessel's lip, a burette's or funnel's tip) | (a) |

The mixer sums each vessel's voices into its own slot; its column's resonator (a two-pole band-pass) rings that sum;
then it is panned. A vessel gone rings out and its slot is used again. AU1 holds: a rung-out resonator is set to exact
zero.

## Checks

- `test_sound.cpp`: the column's quarter wave and Q; Bin's air at one point and none under the inception speed; a
  pour heard and falling to exact silence; drops one by one; a bench's burette heard as a stream, as drips, silent
  shut (Stage 725). Stage 715's eleven unchanged.
- No record moves: the sound reads the view and writes nothing back.

## Open

- Bin's constants are as commonly quoted, not checked against the review (no copy could be fetched): calibrated.
- The column's Q is clamped at 30: a narrow glass's resonance is sharper than its mouth's radiation alone allows for.
  The wall's and the liquid's losses would lower it.
- A stream's own splash at the surface is heard only through its bubbles.

## Phases

| Phase | State |
| --- | --- |
| The mixer: jets, drops, a vessel's column | done |
| The scene from the view: the receiver and its level | done |
| Samples for the user's ear | open |
| Sign-off | open |
