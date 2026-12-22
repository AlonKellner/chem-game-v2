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
| Its splash | 1e-4 of the stream's kinetic power heard as noise under 4 kHz: what rings the column (a bubble's narrow ring hardly excites a resonance away from its own pitch) | (a) |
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
| Samples for the user's ear | done |
| Sign-off | open |

## The samples

`~/Library/Caches/chem-game-v2/evidence/sound/pour/` (`make_scenes.py` makes the key frames; `chem_tool sound`):
`beaker.wav` (a 250 mL beaker filled to its brim at 25 mL/s), `cylinder.wav` (a 100 mL cylinder at 12 mL/s),
`drips.wav` (a burette's drops, 3 a second, into a conical flask). The first renders carried no rising pitch: the
bubbles' rings near 1.4 kHz outweighed a column rung by them alone (its pitch level with the spectrum's median).
With the splash's noise (1e-4 of the stream's power) and the column's ring at eight times the sum, the column's
pitch stands 5 to 20 dB over the median in the beaker, 1 to 12 dB in the cylinder (its Q of 30 a narrow line), rising
as it fills (`colcheck.py`).
