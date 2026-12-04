# TDD 180: Commands as entries (Stage 180)

The roadmap's T-LAB-2, its first part (`docs/roadmap/REDESIGN.md` §4, T-LAB; R-LAB-1, R-EXP-5's grouping by reason,
R-TEACH-6's string tables). **Bit:** every digest stays, every printed schema stays, and so does every refusal's text.
The second part, the digest made from the records by revision, is Stage 181.

## 1. What was there

- **One chain.** `Lab::Impl::run` (`native/game/src/lab_commands.cpp`, about 2,580 lines) was an `if (what == ...)`
  chain over the 70 commands of Stage 143's table:
  - 58 top-level branches; some names split across two branches (`wait_until` with or without `rings`, `pour` and
    then `pour || tip`), others in one branch for two names (`sense`/`unsense`, `wire`/`unwire`...);
  - every handler written inline, but `circuit_command`;
  - an unknown name refused at the chain's end.
- **A command's name was written many times.** Stage 143's table (`schema_tables.cpp`), the chain, the trash's
  allow-list (nine names, `run`'s head), `Lab::command`'s check for a wait, and the screen's and the plays' uses.
  TDD 143's Open: a command added to the chain and not to the table is caught only when first given.
- **A refusal was text.** 509 `why = ...` sites in `native/game/src`, 321 of them on the commands' paths: 198
  splice values in, 32 choose by a ternary. No id: the analytics' "refused commands, grouped by reason"
  (`EXPORTS_AND_REPLAY.md` §4) and a string table by message id (`TEACHING.md` §7, T-TEACH-5) had nothing to key
  on. The core's own refusals (`chem::Refusal`) are already an enum, rendered by `refusal_text`.

## 2. The user's choices (2026-12-04)

| Question | Choice |
|---|---|
| T-LAB-2's staging | **Two stages:** commands as entries with each handler's refusals as ids (180, Bit); the digest from the records by revision (181, every digest made again once). |
| What a refusal's id renders to | **English only, today's text exactly.** A second language is a table later (T-TEACH-5); REDESIGN's open question 20 stays open. |

## 3. Design

- **The commands, listed once** (`COMMANDS` in `lab_commands.cpp`): each command's name, its handler and its marks.
  - A handler is a member of `Lab::Impl` (`cmd_wait`, `cmd_take`...), its body the chain's branch as it was. Names
    that shared a branch share a handler; a name that was split across two branches is one handler with its own
    test of the form it was given.
  - The marks: whether it may name what is in the trash (the allow-list), whether it is a wait (what
    `Lab::command` asks of a wait). They replace those lists.
  - `run` finds the entry by name (a sorted table) and calls it; an unknown name is refused as before.
- **Stage 143's table held to the same list.** The command format's variants and the list name the same commands in
  the same order (`lab::command_names()`; lab_tests `schema`), so a command without a declared shape, or a shape no
  command has, fails a test (closing TDD 143's Open). The variants keep their own list because a shape may serve two
  names (`unlead` is `lead`'s). The printed schemas do not change.
- **A refusal as a reason** (`lab/reasons.hpp`, `src/reasons.cpp`):
  - **The call.** Each site is `why = refuse("id", "words with {named} values", {{"named", value}})`. The words
    are the English its text is made from, kept at its site beside the code that refuses. `say` makes the text
    (`{{` and `}}` a brace of the words), the very text the site made before.
  - **The id.** Made from the words (their first meaningful words: `no_species` for `there is no species "{species}"`, `trash_restore_first` for `"{id}" is in the trash: restore it first`), so
    the same refusal given at several places is one reason: what the analytics group by. An id with two sets of
    words, or a name without its value, fails `tools/check_lab_reasons.py` (ctest `lab_reasons`, with a self-test).
  - **What the lab keeps.** `Lab::command` forgets the thread's last reason as it begins and keeps the one that made
    a refused command's text (`Lab::refusal()`: its id, values and words); a refusal still made as text is kept as
    `unnamed`, its text its value.
  - **Made by a converter, checked by the tests.** Every refusal on the commands' paths that is a concatenation of
    words and values, or a choice between two (`a ? ... : ...`), was rewritten mechanically: 314 sites, 277
    reasons. Their text is the same byte for byte, so every test that searches a refusal's text (55) and the screen
    see what they saw. The schema's refusals are one reason (`command_format`) with the check's words its value.
  - (First designed as one table of templates, `reasons.cpp`. At their sites the words stay beside the code that
    refuses, and the lint keeps an id to one set of words, which a table would have done.)

## Phases

| Phase | Topic | Status |
|---|---|---|
| 180.0 | This document; GAME_SPEC §13's command and refusal lines | Done |
| 180.1 | The list, the handlers cut out of the chain, `run` by lookup; the trash's and the wait's marks; Stage 143's variants from the list, the test both ways | Done: 56 handlers for the 70 names (two call another\'s: `pour` ends as `tip`, `untube` as `tube`); 840 lab and session tests as before |
| 180.2 | Reasons: `reasons.hpp`, the templates' table, `Lab::refusal()`; every handler's refusals as reasons; the tests | Done: 314 refusals as 277 reasons; `Lab::refusal()`; ctest `lab_reasons`; `test_reasons.cpp` |
| 180.3 | ARCHITECTURE, CHANGELOG, the roadmap's T-LAB-2 row; the gate; the pre-land; the user's sign-off | Done: "Approved, land 180 and proceed" (2026-12-04) |

## Open

- **Refusals left as text** (14; `Lab::refusal()` keeps them `unnamed`): those made by `text_of`'s formats (a limit
  of characters, a tubing's lengths, a bore's range), the core's `refusal_text` spliced in, and a few that pass on
  another's text. Each wants its number as a value in the reason's words, a form of its own.
- **A reason in two ids:** where the same words were given their value under two names (`{id}` at one site, `{item}`
  at another), the converter made two ids (`trash_restore_first`, `trash_restore_first_2`). Naming the values alike
  makes them one.
- **Refusals off the commands' paths** (a bench's loader, a save's, the screen's own messages) are text as before.

- The digest from the records by revision: Stage 181.
