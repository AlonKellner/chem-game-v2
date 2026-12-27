# Stage 1620: a loosened test blocks, whatever the reason

Tooling only, the review gate (Stages 1591, 1619). The Inbox, 2026-12-27, on 1619's ask: "In a WHOLE review too, a widened limit, a
dropped check, a skipped case or a record made again to pass is a blocker whatever reason is given"; what clears it is the user's own
recorded word, cited in the ask, after which the Inbox overrides.

Until now a stage's first review passed such a change where a reason was given (prompt v1 and v2: "with no reason given").

- **The list of judged places is given in every review** (`judging`, 1619: in re-reviews alone), and one the reviewer calls less strict
  is a blocker set by the tool (`weighed`), whatever verdict the reviewer gives. The last 24 stages have 0 to 8 such places, 13 none.
- **Where a whole review cannot tell**, a major finding names the place: there is nothing more to read, and whoever signs sees it.
- **`prompt_v3.md`**: "whatever reason is given". A record made again because the stage changes what is recorded, listed as such in its
  TDD, is not one made again to pass: CLAUDE.md's rule for records stands. v2 stays as it is, for the reviews made under it.
- Long places are cut to 40 lines of 400 letters in the list; the diff has them whole.

Test: `review_gate.py --self-test`: a first review of a stage that widens a limit and says why, the reviewer's own verdict a pass, is a
block that both locks refuse; the Inbox's override, with its reason, clears it.
