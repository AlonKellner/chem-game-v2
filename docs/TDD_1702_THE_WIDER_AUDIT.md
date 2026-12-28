# Stage 1702: the daily audit looks at everything that makes landings

Tooling only; no behaviour of the game. The Judge's order of 2026-12-28. The user's words (`user_words.md`, 2026-12-28T14:03:50Z):
"I want to expand the scope of the audit, to be a general efficiency audit. It should dive into our processes, the quality of stages
and the issues or fixes which rise from them, the reviews, but also the open sessions, the structure of our setup, the automations,
prompts, stages themselves, the CI, the host machine, the playtests, even itself as an audit and anything else which affects our
efficiency and increases the expected amount of weekly non-fix game landings."

It goes on from `docs/TDD_1632_REVIEW_AUDIT.md`. BLIND and COMPARE (landed stages looked at) are as they were, and so are Fable's freedom
and the rule that an audit changes nothing by itself.

## What is built

| Phase | What | Where |
|---|---|---|
| 1 | The prompt: twelve areas looked at shortly each day, a figure each; one group looked at deeply; the earlier decisions judged | `tools/review/audit_v2.md` |
| 2 | Whose turn the deep look is | `review_audit.deep` |
| 3 | The records of the whole setup, as figures | `tools/audit_records.py` |
| 4 | A decision keeps its expected gain and the figure that should move; a later audit is shown both | `review_audit.built` |
| 5 | What is the user's alone, a longer list | `review_audit.USERS_OWN` |

## The deep look

Twelve areas with one deep look a day cannot each be reached in 7 days. They stand in six groups: stages (their quality, the fixes that
follow, which are chosen), reviews (and the audit itself), sessions (and prompts), setup (processes, structure, automations), machines
(CI, this Mac), playtests. Fable picks the group freely, until those that wait need every day left; then the message names those that
cannot wait. The test plays 200 runs of 60 days, with a favourite picked whenever it may be: none ever waited more than 7 days. A day whose
audit failed is a day lost: the group that is late is then named first.

## The records

All are made from what is kept already, in about 3 s: the fixes that name each game landing (14 days), the planner's report (dollars,
context, compactions, fresh starts), the trains' full gates (runner-minutes by kind of job), the tests that fail most, this machine's
waits and refusals, the error ledger by kind, Playtest's findings among the sign-offs, the sizes of the prompts. No transcript, and
nothing of `evaluation/sealed`: the tool names each place it reads. An e-mail address and the user's names are taken out of these tables and of
the logs copied beside them. A table that cannot be made is named as missing, with why, and the audit goes on.

Not kept by anything yet, and said so to the auditor: CI's minutes outside the trains' gates since 2026-12-24, what a playtest tried without a
finding, this Mac's load over time, what a fresh start lost, the user's own time.

`fixes.tsv` is the least there were: it counts the fixes that name the stage in their title or their document's head.

## A decision and its gain

A decision says its gain in landings a week and which figure of the scorecard should move. The stage that builds it says so in its
document's head, by the name the request gives it: "audit 2026-12-29, decision 1". A later audit is given each one: the stages that
name it, the expected gain, the figure on the day and now, and answers whether the gain came. The decisions of the first two audits have
no such name; they are shown with every stage of their request, and said to be so. One decision of an audit is built at a time: the
request says it, the Judge holds it; no tool refuses a second.

## What it costs

At most $25 at list price a day (about 3 % of a week's use over seven days), by the Judge's order; it was about $15. The next audit has
$15, its own last word, of which $10 is now kept for the areas and decisions ($5 before), so it looks at fewer landed stages; what it asks for the
one after counts.

## What is the user's alone

A decision goes to the user at once where the auditor says so, or where its own words name `required.json`, `CLAUDE.md`, settings,
permissions, hooks, releases, git history, money, or a test loosened or dropped. The words are matched broadly: one matched for nothing costs the
Judge a look.

## Tests

`python3 -I tools/review_audit.py --self-test` (ctest `review_audit_self_test`): the audit whole with an auditor played by the test, the
budget's bounds, the deep look's 200 runs, a decision found by its name and by its request, no figure made up of an empty card, each table from
a record of its own, a broken record and an address.
