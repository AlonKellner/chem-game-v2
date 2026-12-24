# TDD 1238: a land's hold goes before other builds

`make land` holds a signed branch's pace on this Mac (Stage 682) before it is queued, as only the Mac counts instructions: a build
of `chem_tool`, then the short experiments. Both waited for slots by when they asked, behind every session's builds and tests.

On 2026-12-24 at 17:59 ten slots were held and eleven runs waited. Lands stood among them by their turn: 693's hold had waited some
17 minutes before it began (701 and 1165 wait for 693), 1191's build, which mends main's failure, 10 minutes and still waiting,
1213's 15 and plumes-p6's 12.

Now a land's hold asks with `SLOTS_LAND=1`: its ticket goes after the user's (Stage 792) and the train's (Stages 981, 1129), and
ahead of every other waiting run. It takes no slot from what runs, does not pass the cap, and holds as long as it did; lands go
among themselves by when they asked. What waits behind it waits those few minutes longer. A hold run for an ask (`make pace-hold`
by hand) keeps its place. `LAND_SLOTS_FIRST=0`: as before.

Self-tests: `tools/slots.py --self-test` (the order of tickets), `tools/land.py self-test` (the environment).
