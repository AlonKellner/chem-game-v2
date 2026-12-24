# TDD 1197: a branch queued at an older commit than its owner pushed

A train takes a branch at the tip it was queued at. Where its owner has pushed since, the newer commits do not ride, and nothing
said so but a line of `train.log`.

**What happened**, 2026-12-24, twice in an hour. 1177 was queued at the commit before "its sessions made again": its train
a0c86728b carried the old session records and could not pass, with 1151 and 1188 on it (25 min of a full gate). 1174 was queued at
12:16's commit, its branch at 12:45's: the conductor could not ask its gate ("origin/stage-1174 is at ..., not ...: push it, then
ask"). Both were seen by reading logs.

**Now** the error ledger has a row, `queued_behind` (`tools/errors.py`: `pushed_past`, `of_behind`): a queued tip that is an
ancestor of origin's tip of its branch, whose files differ, five minutes after the newer commit. Its owner is told within the
ledger's round. None for a sign-off's empty commit, a branch made anew, or one whose newer tip is not fetched yet.

**Not done:** the queue following its owner's push by itself. What was signed is the queued tip; whether later commits ride on
that signature is a choice for the inbox, not the ledger's.

Self-test: the row at an hour, none at a minute; a repository's own refs, one case each.
