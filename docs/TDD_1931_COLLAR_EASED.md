# TDD 1931: a flame's air comes as its gas does

Main's SM1 walk (run 53114484005): `demo` 15 by 91.5 on the eye, in one frame, as the burner's collar is clicked open.

**Cause.** A flame is drawn by its gas, its air and its temperature. Stage 588 brings its gas to the lab's over 0.25 s of the
lab's clock, and Stage 1014 its temperature; its air was the lab's at once. So a click on the collar took a sooty yellow flame to
blue in a frame. Of a Meker burner or a cartridge's the gas was at once too: Stage 588 eased the valve, and those are drawn by
their own share of it (`flame_valve`).

**Now.** The air, and the gas of every make, come to the lab's as the level does (`flame_shown`, `ui_compose.cpp`). Coming from
none, a flame has the lab's air. The light its metals lend it is weighed by the flame as it is drawn.

**Not changed.** The lab: its heat and its soot are by its own air. No digest, no reading.

Test: `test_collar_eased_1931.cpp`, the collar clicked open at a person's pace, the picture in the frame of the click.
