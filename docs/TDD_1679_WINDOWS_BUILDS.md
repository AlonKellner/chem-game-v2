# TDD 1679: the Windows build made again

Main's Windows build of the Godot host failed at c8b08ac93 (run 52175683226, the six-hourly platforms' run):
`chem_lab.cpp:1424: unused parameter 'now_usec'`, an error there. Stage 1653 reads the load average once a second and left the
whole of that block out on Windows, which has no `getloadavg`; the block was the parameter's only use.

| What | Where |
|---|---|
| The once-a-second block stands on every platform; on Windows it says the load is unknown (-1), as it was | `native/hosts/godot/chem_lab.cpp`, `note_frame` |

Nothing a player sees changes, on any platform. Held by the build itself: no gate builds on Windows before a land (the user's
rule for the gates' cost), the platforms' run does every six hours. This stage's branch was built there by hand before its ask.
