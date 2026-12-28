# TDD 1684: a pair's halves are walked again

Main's walk for what changes at once (SM1) crashed on three experiments, `combustion_ideal`, `freezing_ideal` and
`thermometer_ideal`: the ones that show a real lab beside its ideal one. `chem_tool smooth freezing_ideal` ended with a
segmentation fault at its first look. The walk's check said "no walk to read" and was red, among many other red rows, so
nobody saw that these benches were not watched at all. Found by Watch in the exit codes of walk 52168371311; the two walks
before it had the same.

## The cause

Stage 1466 gave the walk the ids of the items on the screen, to know their indicator lamps. `SmoothScreen::things` asked the
half that is walked for its lab. Two replays side by side have a lab each; a pair's halves are faces of one screen and have
none, so a null pointer was read. Only the walker calls `things`: no player met this.

## The mend

`SmoothScreen::things` (`native/game/src/smooth_screen.cpp`): the half's own lab where two replays stand side by side, else
the screen's lab, its items and its ideal lab's.

## Test

`test_smooth_screen.cpp`, "a pair's halves are walked with their items' ids known (Stage 1684)": each of the three benches,
each half: every item of both labs is among the ids once, and four frames are walked. Without the mend it crashes.
Stage 545's test of the halves read their pictures alone, so it passed.

## Not in this stage

- The rows these three walks find now: they are read from main's next walk and go to their owners, as any other.
- Eight other experiments' walks are cut by their time limit (in the ledger).
