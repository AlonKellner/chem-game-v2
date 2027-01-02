# TDD 1962: a film bends light by its depth

GAME_SPEC §12.3 ("A thin film seen"), `SM1`.

**What was wrong.** heating_curve's step 5 jumped by 8.3 in its first frame. The ice jar holds 1.4 uL of melt beside 109 mL of ice, 0.4 um
over its floor, and the lab's first tick freezes it. Any liquid at all was drawn with water's index, so the glass floor was wet in one frame
and dry in the next.

**Now.** `film_share` (`optics_scene.cpp`): the share of its refraction a liquid bends by, by its depth over an upright vessel's floor: none to
0.78 um (the longest wavelength seen: a ray does not turn in less), all from 7.8 um, a smoothstep between, in 64ths so that a slowly drying film
keeps its pixels. It is applied as a falling drop's share is (`OpticsBody::bends`, Stage 1190).

**Design, not measured.** The upper end, ten wavelengths, is chosen. A real film between the two shows interference colours: not modelled.

**Left as it was.** An empty vessel, a tube's slugs, one upside down, a metal. The lab: no digest, no reading.

Test: `test_sm1_rows.cpp`, heating_curve's step 5 walked.
