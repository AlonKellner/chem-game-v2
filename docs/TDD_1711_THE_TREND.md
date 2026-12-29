# Stage 1711: the daily audit explains the efficiency's trend

Tools only. Owner: Watch, by the Judge's order of 2026-12-28 on the user's word of 18:39:30Z: "It seems like our efficiency is slowly
dropping. Make sure that this information is available for the daily audit. The goal of the audit is to try and explain these kinds of
trend, suggest strategies to deal with them, and then track the effects of the strategies on the efficiency over time. The goal of the
audit is to make use more efficient and land more stages each week. If we find out the cause for the drop in efficiency, we might be able
to mitigate it somehow, and increase our expected landings."

## What the audit is given (`tools/audit_trend.py`, in its message and in AUDIT/)

- `trend.tsv`, by UTC day: usage, landings by kind (`tools/landing_kind.py`), landings per 1 %, the median hours from the first ask to the
  land, times asked, how many were mended by a later fix that names them, and dollars at list price: the sessions', and of those what was
  spent in sessions that landed nothing that day; reviews; the Judge's, Front's and Watch's, each and together. The last is much the same
  each day, so its share of a landing rises when fewer land: the table says so, that the effect is not taken for the cause. Last, all the
  dollars in 1 % of usage: landings per 1 % are that over the dollars a landing takes, so a fall is parted between the two. From 12-25 to
  12-27 it fell 1.83 times: a landing took 1.44 times the dollars, and 1 % held 1.27 times fewer. Why the second is not known. Then over the 24 h before every fourth hour, with the week's non-fix game landings as
  they were to be expected then, by the hourly monitor's own rule, and the monitor's own numbers, which have the fixes in them.
- `strategies.tsv`: each strategy, when it began, its figure before (as long as it has run, one day at the least and three at the most)
  and since, the main figure too, the landings each rests on, and what else began within a day of it.

The hourly monitor keeps its last 200 readings, so each audit copies the new ones to `reviews/usage.jsonl`. A day's dollars are made once
and kept in `reviews/trend_days.jsonl`: an audit reads the sessions' records three days back only.

## What counts as a strategy

A landed stage that says it builds an audit's decision enters by itself. What the Judge or the user changes is told by one command:
`make strategy WHAT='...' [BEGAN='2026-12-26 18:44'] [FIGURE=...] [BY='the user']`, and `ENDED=1` with the same words when it is over. The
figures are eight; without one it is non-fix game landings per 1 % of usage.

## What the audit must answer

`trend`: what the figures show, five causes at most, how sure of each (`the figures show it`, `likely`, `a guess`) and what would separate
it from the others. `strategies`: moved, did not move, or cannot tell, with the reason. The prompt (`tools/review/audit_v3.md`) says that
changes begun together cannot be told apart by a curve, and must be named. Both are in the request the Judge gets.

## The hourly line

"(N game)" counted fixes. It says "game with fixes" and gives the non-fix number beside it. No limit or alarm of it is changed. The
Inbox's own copy is the Judge's file; the same change was given to the Judge as a patch.

## What no record holds

A session's dollars for one stage's rework apart from its other work meanwhile, and for stages not landed: told to the audit in its
MISSING list. Who wrote a stage is kept since 2026-12-26, so the days before have no "landed nothing" figure. Usage is read in whole per
cents, and under 2 % no landings per 1 % are told.

## Tests

`python3 -I tools/review_audit.py --self-test` (ctest `review_audit_self_test`), `trended`: each figure by hand on records made up for it, a
reset inside the readings, the forecast's two ceilings, a strategy before and since and what began with it, an end by its words and by
wrong ones, readings the monitor has forgotten, a day's dollars kept once, and no figure where the records do not reach.
