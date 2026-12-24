# Stage 1152: a flame's names, and a burner not yet burning

Playtest's question 1073 (the flames tutorial, main 0ee99898c).

## 1. The readout before the clock runs

**Cause.** A strict tutorial's clock stands while its step asks for a gesture (Stage 41), so a burner opened in the
flames tutorial's first steps is never stepped: its zone stands at the room's 20 C, and the readout said "flame 20 C".
The picture, the viewer and the flame test draw and read the flame at its burner's reference temperature already. The
same held in a paused free lab, and for a spirit burner a match was struck at ("lit: its flame 20 C").

**Mend.** The readout says what the lab holds. `ItemView::unburnt`: the burner's zone burned nothing over the lab's last
step. A burner lit and unburnt says "lit, not yet burning: it burns as the clock runs", and its valve and air; no
temperature. No special case of the tutorial, and no temperature the lab has not reached. A burner whose gas is not
burned at all (knob H11 off) is as it was.

**Not chosen.** Letting the tutorial's clock run in those steps (a change to what every experiment's tutorial does, and to
the sessions' records), or setting the zone hot when the valve opens (a cell's state changes by the kernel alone).

## 2. The flame colours' names

**The spectra** (the metals' glow at 1927 C, `flame::glow`, as the game draws it):

| Flame | x, y | Was (ISCC-NBS at L* 70) | Is (Kelly's lights) |
|---|---|---|---|
| sodium | 0.570, 0.429 (589 nm) | orange | orange |
| lithium | 0.732, 0.268 (670.8 nm) | yellowish pink | red |
| potassium | 0.687, 0.245 | pink | red |
| calcium | 0.555, 0.377 | yellowish pink | reddish orange |
| strontium | 0.625, 0.302 | yellowish pink | red |
| barium | 0.155, 0.662 | yellowish green | green |
| copper | 0.198, 0.738 (just past the green boundary) | yellowish green | yellowish green |

**Cause.** The rendering was right, the name rule wrong. Stage 1047 named a flame by a surface's names (ISCC-NBS) after
bringing its light to a lightness of 70. No surface of lithium's chromaticity is that light, and the nearest to a red
made that light is a pink.

**Mend.** A light is named by its chromaticity, by the names made for lights: Kelly 1943 (`docs/DATA_SOURCES.md`, "Names
of lights"). Sodium's D lines are "orange" there (586 to 596 nm; yellow ends near 580), so for sodium the card was
changed: "A blazing yellow-orange". Lithium's and strontium's cards say "crimson red", calcium's "brick red, an
orange-red", the mixture's "yellow-orange".

**Not changed.** Potassium's flame is told "red", its metal's light alone; on the screen it is the burner's blue with a
hint of lilac, as its card says.

## Tests

| Test (`native/tests/game/test_flame_names.cpp`) | Holds |
|---|---|
| each salt's flame is named as a light of its chromaticity is | the table above |
| the flames tutorial's cards name ... as the screen does | the cards' words |
| the flames tutorial's first steps at a person's pace (person-paced) | no "flame 20 C" after step 1; "lit, not yet burning" |
| once the lab has stepped ... | unburnt before, a temperature after, both burners |
| measured: a light of each of Kelly's dominant wavelengths is named its hue | Table 1's nineteen |

`FLAME_SHOTS=DIR make check LSF=test_flame_names.cpp` writes each flame as a picture.

## Records

No state of the lab changes. See the CHANGELOG.
