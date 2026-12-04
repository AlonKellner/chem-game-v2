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

- **The commands, listed once** (`LAB_COMMANDS` in `lab_impl.hpp`): each command's name, its handler and its marks.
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
- **A refusal as a reason** (`lab/reasons.hpp`): an id (`"no_item"`), its values by name (`{"id": "flask"}`) and
  one English template (`there is no item "{id}"`) from which its text is made. `why` keeps its text, so the
  screen, the C API and every test that searches it see what they saw. The lab keeps the last refused command's
  reason (`Lab::refusal()`) for the analytics.
  - The templates are one table (`reasons.cpp`); a test renders each with values named and finds no `{` left.
  - Each handler's refusals become reasons as it moves. A refusal made by a helper several commands share becomes a
    reason in the same pass. What is left as text (outside the commands' paths: a bench's loader, a save's) is
    named in Open.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 180.0 | This document; GAME_SPEC §13's command and refusal lines | Done |
| 180.1 | The list, the handlers cut out of the chain, `run` by lookup; the trash's and the wait's marks; Stage 143's variants from the list, the test both ways | Done: 56 handlers for the 70 names (two call another\'s: `pour` ends as `tip`, `untube` as `tube`); 840 lab and session tests as before |
| 180.2 | Reasons: `reasons.hpp`, the templates' table, `Lab::refusal()`; every handler's refusals as reasons; the tests | To do |
| 180.3 | ARCHITECTURE, CHANGELOG, the roadmap's T-LAB-2 row; the gate; the pre-land; the user's sign-off | To do |

## Open

- The digest from the records by revision: Stage 181.
