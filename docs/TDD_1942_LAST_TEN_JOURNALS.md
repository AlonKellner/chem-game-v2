# TDD 1942: the last ten games' journals stay

The user, 2027-01-02T09:20:14Z, "Recommendations approved", of the question: "The game keeps the journals of the last ten games on this Mac without asking, and deletes the older ones. They never leave this computer." The
evening before, a fault was seen in play and the game closed without Keep: its journal was gone. Until now the user's choice of 2026-12-05 stood, that one is kept only with their approval.

**What changes** (GAME_SPEC §13.9, "The last ten games'").

- Discard, at the close or for a game that ended without the question, puts the journal in `user://journals/recent/` and no longer deletes it. The newest ten stay there.
- Keep does as before. What is kept stands in `user://journals/`, so it is never counted among the ten nor removed.
- The question is still asked, since Keep puts a game in the replays' list. The line under it says both.

**Chosen.**

- A player who set "never kept" in the settings has none: that is their own answer, given before.
- A game in which nothing was done leaves none, as before, so it takes no place among the ten.
- Only files with the game's own names are counted and removed: what a person put in the folder stays.
- The ten are in no list on the screen. One is opened by hand: `chem_tool replay FILE`, or moved up a folder it is in the replays' list.

Nothing of the lab, its records or its journals' content changes.

Tests: `test_host_smoke.gd`, `test_the_last_ten_games_journals_stay_without_asking_beside_the_kept_ones` (ten there, an eleventh game discarded: the oldest gone, the kept one and a note untouched, in no list; "never" adds none).
