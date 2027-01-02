# TDD 1899: lines end on things where they are seen

Main's SM1 walk (run 53114484005): the demo's steps 40 and 41 by 30.1 on the eye, one frame each.

**Cause.** The flask, sensed by the demo's monitor, is put back from over the crucible and goes to its place over 0.25 s. The
dashed line to it ended where the flask would stand, there in the first frame. The same of a wire's and a rig's ends. Stage 557
mended this for a meter's leads, a pour's stream and a hose.

Found beside it: a sensing line ended on the item's left or right side by which side of its middle the port was on, so a thing
carried under the port had its line go from one side to the other at once.

**Now.** Every such end is taken where the thing is seen (`seen_now`), and a sensing line's along the item's width by where the
port is over it. A thing at rest beside its port has its line as before; one standing right under its port has it
at the port's own column, not at a side.

**Not changed.** The lab: no digest, no reading.

Test: `test_line_ends_1899.cpp`: a sensed flask carried under its monitor and put down, its line's end followed every frame.

Walked with it (`chem_tool smooth demo@40-41`): SM1 holds.
