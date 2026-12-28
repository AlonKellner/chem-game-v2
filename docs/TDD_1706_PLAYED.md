# Stage 1706: what landed is played within three days

Tooling. The user, 2026-12-28 15:12:08Z: "Playtest: Recommendation approved. I also want a weekly full Playtest of all puzzles, including hand gestures, and one
end to end run through all puzzles." As the Judge passed it on: every landed change a player can meet is played within three days, or an alarm in the
ledger names the stage; never a condition for landing; when unsure whether a stage counts, count it; an alarm too when a weekly round is over 8 days old;
counting starts on 2026-12-29.

## The rule (`tools/plays.py`, `make plays`)

- **Which landings count.** Those whose merge changed a file of the game's own, by `tools/landing_kind.py`'s list of files. The subject's words ("no
  behaviour") do not take one out: when unsure it counts. For one that no player can meet, Playtest keeps `RESULT=unseen` with the reason.
- **A play** is kept by the stage's number, the player, the result and the main it was played on, which must have the stage in it. `failed` needs a note and
  counts as played: what was found goes its own way. A stage landed again is owed again.
- **The week's rounds.** (1) Every puzzle of `data/puzzles.json` played by hand gestures (`HAND=1`), each on its own date, so a round can be spread over
  the sittings; a puzzle added is owed at once within the round. (2) A run through all puzzles in order that came to the end of the last (`RUN=1
  RESULT=passed`); one that stopped is kept and does not count. The first alarm of either can come on 2027-01-06.
- **The alarms** are two rows of the error ledger, Playtest's: `not_played`, which names the stages, and `round_owed`. Nothing in the gate, the ask or the land reads them.

The plays stand in the shared cache (`plays/plays.jsonl`), beside the ledger, and not in the repository as Stage 1438's gestures do: a play costs no landing.
The gestures' own list (`make gestures`) goes on as it was.

## Tests

`plays_self_test`, on a repository of its own: which merges count; nothing late at 3 days and the stages named after; ten wrong records that keep nothing; a
failed play counts; a stage landed again is owed; the rounds at 7.9 and 8.1 days, by hand and not, a run that stopped; a file that cannot be read is an error and
not an empty one. `errors_self_test`: both rows fire and close.
