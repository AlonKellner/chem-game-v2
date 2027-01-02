# TDD 1962: a film bends light by its depth

GAME_SPEC §12.3 ("A thin film seen"), `SM1`.

**What was wrong.** heating_curve's step 5 jumped by 8.3 in its first frame. The ice jar holds 1.4 uL of melt beside 109 mL of ice, 0.4 um
over its floor, and the lab's first tick freezes it. Any liquid at all was drawn with water's index, so the glass floor was wet in one frame
and dry in the next.

**Now.** `film_share` (`optics_scene.cpp`): the share of its refraction a liquid bends by, by its depth over an upright vessel's floor: none to
0.78 um (the longest wavelength seen: a ray does not turn in less), all from 7.8 um, a smoothstep between, in 64ths so that a slowly drying film
keeps its pixels. It is applied as a falling drop's share is (`OpticsBody::bends`, Stage 1190).

**What lies between grains is no film.** A damp heap is darker by the water in its pores, however little: it keeps the liquid's own index
(`liquid_n`). The first version gave it the film's, and half a damp heap tipped out dried too fast (`test_wet_powders.cpp`, Stage 1753).
How clear a bed is under its liquid's level (Stage 490's `bed_code`) does go by the film's share: that is what turned at the ice jar's floor.

**A test changed.** Stage 1738's law, that a liquid as drawn has an index between those of what it is made of, does not hold of a film as
it stands. It is held at every moment all the same: the index is taken whole again by the share of the film's depth, the share written out
in the test, and that lies within the law; a film that bends nothing has an index of 1; from ten wavelengths the law is as it was. The
scene tells the depth (`OpticsScene::film_cm`): the level it draws is rounded to a 64th of a pixel, 13 um, more than a film is deep. A
film's depth told is never past the surface drawn, and once a pour is over it is what the lab's liquid stands over the floor, to 1e-6 cm.

**Design, not measured.** The upper end, ten wavelengths, is chosen. A real film between the two shows interference colours: not modelled.

**Left as it was.** An empty vessel, a tube's slugs, one upside down, a metal. The lab: no digest, no reading.

Test: `test_sm1_rows.cpp`, heating_curve's step 5 walked.
