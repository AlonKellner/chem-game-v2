# TDD 688: a model as the beginner (Stage 688)

**In short:** `tools/beginner.py EXPERIMENT` gives a tutorial to a weak model that knows nothing of the game, and reports apart
what it could not do and what it did not understand. Its first run, on `fizz`, stopped at a sentence: "Click 10x on the clock".

No behaviour of the lab changes, no picture and no record.

The user (2026-12-21): "give the game to a weak AI agent (i.e, Sonnet or Haiku) and see if they run into issues". It runs on
the user's own plan. The play itself is Stage 686's.

## 1. The player knows only the screen

| What | How |
|---|---|
| Apart from every session | a run of Claude Code of its own (`-p`), in an empty folder, that ends by itself |
| No tool but the game's | `--tools ""`, `--strict-mcp-config` and one server, `beginner.py --serve`, with one tool, `play`: one to five lines |
| No settings, skills, memory or CLAUDE.md | `--restricted`, `--disable-slash-commands`, `CLAUDE_CODE_DISABLE_*`; its own system prompt; no `CLAUDE*` or `ANTHROPIC*` variable of the session that started it |
| Checked, not trusted | it is asked first what it knows and which tools it has. Another tool or server, or a word of this project in its answer: it does not play |

Asked so on 2026-12-21, `claude-haiku-5-5` said that it knew nothing of the project or its makers and had one tool. That first
request held about 1,540 tokens in all.

## 2. Its limits

By hand only: no make, gate or schedule starts it. One at a time (a lock). It ends at thirty actions and fifteen for each of the
tutorial's steps, a million tokens, $0.50 at the API's prices or half an hour (`--actions`, `--tokens`, `--dollars`); where one
line came twenty times running (a `wait` whose answer changes does not count); and at once where the plan's limit gives a
warning.
Every experiment is run only once the user has seen what it would take.

## 3. The first run (`fizz`, 2026-12-21)

| | |
|---|---|
| Steps passed | 2 of 3 |
| Actions | 150, all it had |
| Tokens | 239,963, of them 214,412 re-read from the cache |
| Time | 43 s |
| At the API's prices | $0.009 |
| The plan's weekly share | 63 % before and after |

It read "Click 10x on the clock to hurry it" as "click ten times" and clicked the card's line about the clock some hundred times.

| Whose | What | Then |
|---|---|---|
| The text screen's | the clock's slider did not say that it can be set | its line says so, with `click speed:60` |
| The text screen's | the card's note on the clock was named "the clock" | "about the clock" |
| The text screen's | a click on words was not answered, and the lab's own time changed the checks beside it | "Those are words to read: a click on them does nothing." |
| The game's | the slider has thirteen marks and no numbers: "10x" is written nowhere on the screen | told to the inbox, for the screen's Controls/HUD work |

It filed no `report` line, so its closing words are kept with the reports.

## 4. The second and third runs (2026-12-21, after those fixes; inbox questions 142 and 144)

| | `fizz` | `buffer` |
|---|---|---|
| Steps passed | 3 of 3 | 1 of 12 |
| Actions | 7 | 20 |
| Tokens | 59,852 | 84,554 |
| Time | 13 s | 17 s |

`buffer`'s second step says "Click the volumetric flask to pick it up", and it reported: "no item named flask appears on the bench".
The flask is the item `buffer`, and the element tree called every piece of glassware "vessel". Who sees the screen sees its shape;
a player by text, or a blind player with a screen reader, was told nothing.

- **The element tree names a vessel's glassware** ("buffer, volumetric flask"; `about::key_of`).
- **`right-click NAME`** does what `right NAME` does: the cards say "right-click", and the `fizz` run tried it.
- **Told to the inbox:** `fizz`'s last card reads "the balloon's gas, at most: most 204.11 mL".

## Phases

| Phase | Status |
|---|---|
| The run apart, asked first what it knows | done: `beginner_self_test`, and asked once with nothing played |
| The first run, `fizz` | done (section 3) |
| The text screen's faults of the three runs | @@ |
| `fizz` again and `buffer` | done (section 4) |
| `buffer` with the glassware named | @@ |
| The gate | @@ |
