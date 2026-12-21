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

## 5. The fourth run: `buffer` with the glassware named (2026-12-21)

8 of 12 steps, 56 actions, 361,443 tokens, 52 s. What stopped it is the game's and the tutorial's, seen again by replaying its lines:

- Step 6 begins "Pick up the pipette and click a free square". It clicked the square without picking the pipette up, so the
  pipette stayed on the flask. The step passed all the same: its checks ask for the mark and the stirring alone.
- Step 9 pours from that flask. The game refuses: "'buffer' has 'pipette' on it or under it: take it away first".
- The guided tutorial then refuses to let the pipette be set down ("Not now"). With "strict" off it goes.

The text screen's part, mended: the second "Not now" was on the screen and not told, its words being the last one's. A thing put
down and refused is now answered each time.

It wrote its reports in its closing words and filed none by the `report` line; both are kept.

## 6. What the plays found of the game and its tutorials

| Where | What |
|---|---|
| The clock's slider | thirteen marks and no numbers, while some thirty steps say "click 10x (or 60x) on the clock" |
| `buffer`, steps 6 and 9 | a pipette left on the flask passes step 6 and stops step 9 for good |
| `fizz`, step 2 | nothing on the screen said to it that the balloon is on the flask |
| `fizz`, the last card | "the balloon's gas, at most: most 204.11 mL" |
| `buffer`, step 1 | "Type it" names no field |
| A vessel carried over a crucible or a funnel that stands in a flask | a right click does nothing, while the cards of some 36 steps in 8 tutorials say "right-click the crucible" (or the funnel); a left click opens the menu. `pours_into` asks that the target stand on the bench itself. Found by hand, playing by text |

## 7. What comes next

The user (2026-12-21): "I don't want to try tutorials, let's try puzzles once they are actually ready." No more tutorials are
played by a model. The tool waits for the first puzzles. What all 93 tutorials would have taken, for the record:

1,120 steps. Fitted to `fizz` (3 steps, 60,000 tokens) and `buffer` (8 steps, 361,000), a play's tokens grow faster than its steps,
as it reads its own talk again each time: some 110 million in all if every play went to its end, 50 million at `buffer`'s 45,000 a
step. Many will stop sooner. $1.50 to $5 at the API's prices, and about two hours one after another. The plan's weekly share read
63 % before the first play and after the last, 750,000 tokens later, so what part of it they would take cannot be told yet.

## Phases

| Phase | Status |
|---|---|
| The run apart, asked first what it knows | done: `beginner_self_test`, and asked once with nothing played |
| The first run, `fizz` | done (section 3) |
| The text screen's faults of the four runs | mended, 2026-12-21: its cases pass (the text player's, the element tree's and the screen's, 88) |
| `fizz` again and `buffer` | done (section 4) |
| `buffer` with the glassware named | done (section 5): the game stopped it |
| The gate | ok, 2026-12-21: 721 entries run, 86 s; 643 left to main's verification |
