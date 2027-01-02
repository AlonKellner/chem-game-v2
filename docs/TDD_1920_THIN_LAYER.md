# TDD 1920: a layer thinner than a pixel

**Parked, not to land (2027-01-02).** It does not cure the row it was made for: `triiodide` 4 still changes at once by 24.8 with
it, and 6 as before. There the plane between two layers moves by a 64th of a pixel, and five rows of pixels under it change at
once: the light's way through the funnel, the tracer's (handed to Screen). What it does mend is the pour's first frame.

Main's SM1 walk (run 53114484005): `triiodide` 4 by 24.2 on the eye, in one frame, as iodine in cyclohexane is poured onto water.

**Cause.** A layer's top is drawn as a flat plane, and the colour of a pixel is the layer's its row of the screen meets. The oil
is dark through a tenth of a millimetre, and comes in over 0.3 s. While it was thinner than a pixel no row met it; then, at a
64th of a pixel more, one did, and all of that row was dark at once. Before that, its very first trace was drawn as all the
liquid that climbs the glass over the level.

**Now.** The layer on top, while thinner than a pixel, is drawn a pixel thick, as what is under it with as much of it in that as
it is of the pixel (`optics_scene.cpp`, a column's bands). At its first trace it is as what is under it, and it darkens as it
comes, wherever the rows fall. From a pixel on it is drawn as before.

**What it costs.** For that time the top of what is under it is drawn up to a pixel lower than it is.

**Tried and dropped.** Easing the layers' colours (the thin layer between is clear water), and the surface's shape (it hardly
changes): no less at once. Counting what climbs the glass in the layer: its first trace was right, the row was not (24.5, 23.2).

**Not changed.** The lab: no digest, no reading.

Tests: `test_parted_layer_1920.cpp`: the pour's first frame; `triiodide` walked from before the pour into step 4.
