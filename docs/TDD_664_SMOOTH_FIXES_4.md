# Stage 664: SM1 fixes, part 4: a flame's heat and a cloud's source (R-SMOOTH-1; GAME_SPEC §11, §12.5, §13.20, §18 SM1)

The next of Stage 588's rows ("left", its §2). The user ended this work here on 2026-12-21, for the screen's tracks: what is
mended lands, the rest is listed in §3 as open.

## 1. What changed

- **A flame's heat fades with its light** (GAME_SPEC §12.5 "A flame comes and goes"). Stage 588 faded a flame's light over
  0.25 s, but not the shimmer over it: the plume's bending came whole in the frame the flame was lit, and went whole in the
  frame its fading light ended. The heat it is drawn to release and its own hot gas's refractivity now go by the same
  fade (`flame_bodies`). Fading the heat alone left the hot gas in the flame's box, still a step as it was shut.
- **A flame's fade starts where it is first seen lit** (GAME_SPEC §12.5). `rate` 10: a monitor lights its burner again within
  a step of the lab. The fade counted the lab's time since the flame was last drawn, and none of a burner's time while it was
  out is its fade's: in the frame it was first seen lit it came a quarter lit (by 5.6, six tiles, in a frame of half a
  nanosecond). Lit or put out since it was last drawn, the flame now goes from there (`FlameShown::shows`). The walk of
  §2's first commit still found the row: the shimmer was not its cause.
- **A cloud settles** (GAME_SPEC §11 "Steam over a mouth"). A burner's hot gas keeps the fog over a boil from forming.
  Shut, that gas was gone in one lab step and the whole cloud stood there in the next frame (`specific_heat` 15 and 16,
  "the screen's own", 320 tiles). The cloud's picture is what its source sends at rest, so a source that changes at once
  now takes as long to show as its gas takes to rise through its cloud: `cloud::Settle`, `SETTLE_S` = 1.4 s of the
  lab's clock, the source going in a line from what it was to what it is. The time is the plume's own (`Rise::rise_s`
  through a boil's cloud, 1.396 s), and a test holds it there. A source that changes slower than that is drawn as it is.
- **Each half of a side by side has its own** (GAME_SPEC §13.20). The two labs are composed one after the other by one
  screen, and shared its memory of how each burner's flame and each mouth's cloud were last drawn, so each half's went
  on from the other's. Main has this fault for flames since Stage 588; the gate found it here (`lab_tests.shadow.13`,
  the halves' scenes against each lab's own). `flame_fields`, `flames_shown` and `cloud_fields` are now a face's
  (`Face`, `swap_face`).
- **The walk names what drew a found body** (`chem_tool smooth`): its item and its role (`bath/steam`), where it said
  only "body 11". The records' names do not change.

The lab is as it was: only the drawing eases, so no digest and no record of a session moves.

## 2. What it was held to

| Check | Result |
|---|---|
| Tests | the shimmer lit and shut, its bend over a lattice of points, and lit after the lab has run on undrawn (`test_smooth_screen.cpp`: none in its first frame, 23.1 without the change); a burner shut under a boil, a frame half as long half the change, and a slow change drawn as it is (`test_steam_cloud.cpp`); the halves' scenes (`test_shadow.cpp`, Stage 301's) |
| SM1, the 25 experiments with a burner, before the fade's start (run/stage-664/7f56f4f94) | no row of its own; `specific_heat` 15 and 16 gone; `rate` 10 stands (5.6, as on main); 12 rows main's own, each the same as on main without 664 (Stage 671's walk) |
| `rate` walked here after it | step 10 gone |
| SM1, the 25 again after it (run/stage-664/66799c3ca) | no new or worse row of 664's own. Gone: `rate` 10, `dumas` 12, `specific_heat` 15 and 16 (`rate`'s and `dumas`' records made again without them). New or worse, and the same in a walk of those five without f3b04acdd (run/stage-664/128131877), so main's, come with the merge of Stage 671 (main's Stages 644, 653, 655, 661, 685): `mixtures` 11 the bath (15.9, new; the ethanol's 21 gone), `alum` 4 and 5 the bath (16.3, 15, new), `alum` 18 the crucible (19.1, was 10.2), `quota` 6 the beaker (53.5, was 18.8), `specific_heat` 6 the cup (11.3, was 5.2): not written into the records here, told to the Inbox |
| The gate | passed at each commit (f3b04acdd the last) |

## 3. Open

Rows that stand in `bench/smooth/`, with what is known of each. None is worked on now. A stage that adds a row still mends it.

| Rows | What it is | Whose |
|---|---|---|
| `freezing_point` 12 | stirring lifts 42 % of the ice within one 0.8 s step of the lab (168 s in) | the step's guide (T-GEN's F7) |
| `rate` 9 (stirred, 95.5) | looks like the same cause; not probed | the same, if so |
| `specific_heat` 2, 6 | a liquid poured is at its new level at once | the pours' stage (Sep) |
| `specific_heat` 10, 15 (the cup) | a solid tipped in is there at once | a family of its own |
| `heating_curve` 10 (ice, up to 20.9) | crushed ice re-forming; not attributed | open |
| `iodine_clock` 8, 11 to 14 | the clocks' colour turning; not classified | open |
| `extraction` 38, 46 | a pipette emptied into a flask; not classified | open |
| `mixtures` 11, `alum` 4, 5 (the bath); `alum` 18; `quota` 6; `specific_heat` 6 (worse) | come with main's merge (§2), not 664's | the stage of main's that made them (Inbox) |
| `partial_molar_volume` 4 | gone on main already: its record's row is stale | taken out as its record is next made |

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The walk names its bodies; the rows pictured | done |
| 2 | The shimmer, the cloud, a face's own memory; their tests | done |
| 3 | The walk of the 25, the docs, the gate | done |
| 4 | The sign-off, the land (after Stage 671) | |
