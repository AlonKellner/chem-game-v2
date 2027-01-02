# TDD 1967: the room drawn flat leaves an open panel whole

While the optical passes compile, and where none can run, the lab paints the room flat (Stages 244, 349). That drawing came after the
panels' own ground and knew nothing of them: the bench's grey front, and any glass beside a panel, lay over an open Supplies or Storage,
whose words then stood on grey. The passes leave an open panel to the screen (`in_panels`); the flat room now does too.

`paint_flat` cuts what each body of the room painted at an open panel (`flat_cut`, `src/ui_flat.cpp`), where the panel is drawn, sliding too.
What stands in a panel (`PANEL_BIT`) and what is in hand (layer 1) are not cut. A rectangle leaves up to four rectangles, a line up to two
lines, a polygon its parts beside, over and under. A picture (a screen's) has no part of it drawn alone: what of it is left is the
dark glass its screen has with no picture. The details, the tables and the clock's menu are painted after the room, so they stood whole already; the
test looks at them too.

A body wholly under a panel still counts as painted (`flat_painted`, read by O38): it is seen when the panel shuts, as with the passes.

**A faint vapour is clear** (the inbox, 2027-01-02). The cup of oil in "One cup short" stood white to its rim: the iodine in the oil gives a vapour
that takes next to no light, and the flat room painted any gas that takes some as a body 88 % opaque of the colour the light has through it. It is
now a veil (`veil_code`) as opaque as the light it takes, so a deep violet stands as the wall is seen through it and a faint one is clear.

Test: `test_flat_panels_1967.cpp`: each of the five panels opened by a hand, with no pass, and with the rays' passes or the groups' not
compiled; nothing of the room lies over it. A second case: no pale body covers a cup of that puzzle.
