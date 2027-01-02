# Stage 1906: what one step of the lab moves, drawn smoothly

Three rows of main's SM1 walks (GAME_SPEC §12.8: nothing on the bench changes at once) that were handed to Stages 1738 and 1746: `solution_heat` step 12,
`prepare` step 10 and `yield` step 15. None was made by those stages' own drawing: they moved the moment at which a lab's step is seen.

At 60 times the clock one step of the lab is half a second of its time. What a stirrer does in half a second is a jump on the screen.

## What was found

| Row | On main | Cause |
|---|---|---|
| `prepare` 10, the fill to the mark | 11.3 over 5 tiles | the vortex's share is kept between steps by its stirrer alone; a flask filled at once was drawn until its next step with the vortex of half the liquid: 13 cm deep in its neck, for 7.5 |
| `prepare` 10, the stirring | 16.1 | each step turns the vortex up by a visible part |
| `solution_heat` 12 | 9.3, 58.5, 12.8 | the same; the powder's pile taken up in one step; the last crumb of it, 2 mm high, gone in one step with the vortex over it dropping into its place; and the water made bluer by each step, by 1 to 4 % of the light through 3 cm, where only 4 % and over was eased; and how much powder stands in the lowest 64th of the water, which the pile's edge crosses: 0.86 of the mean to 0.01 in a step |
| `yield` 15, the tip | 73.3 over 3 tiles | copper oxide tipped out is drawn on its way; under a ten-thousandth of a mL of copper sulfate then dries out of the beaker's last film, and the heap took that trace's lay, then its size |

## What is done

- **The vortex** (`lab_pouring.cpp`, `free_vortex`): its kept share is reckoned again once the liquid it was reckoned for has changed by a fiftieth.
- **Drawn on its way** (`ui_compose.cpp`, `gap_left`): a vortex, what is held up, and the last of a heap that goes follow the lab's by the screen's clock.
  The cube root of what is left of the way goes at one pace, the whole of it in 0.3 s. A pile's height goes as that root, so its last is not gone in a
  frame; and a gap opened again at each step closes as one, where a smoothstep begun again at each would crawl.
- **A colour turned by steps** (`tint_share`): from 1 % of the light a step it follows, what is left of its way going by the same share in each moment. Once
  4 % or more changes at once it goes by its smoothstep as before.
- **What is held up, by height** (`by_height`): follows in the same way, from a step that moves one of its 64 samples by a sixteenth of the mean.
- **A heap tipped out** keeps its own lay beside whatever comes out of the vessel since.

Nothing of the lab's state or its readings changes but the vortex's share after a large change of liquid.

## Left out

- A test for a split side's liquid new at its end (Stage 758; question 1956). This stage changes nothing that draws a split vessel, and no row of a walk
  shows it. It stays a debt of Watch's.
