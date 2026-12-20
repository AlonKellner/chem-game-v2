# TDD 609: every question for the user asked of the inbox first (Stage 609)

**In short:** sessions ask the inbox before they ask the user, for every question, not only sign-offs. No behaviour of
the lab changes, and no record does.

T-DEV; the user's request, 2026-12-20, to the inbox session.

## 1. What was found

The user, 2026-12-20: "Sometimes they ask me questions before they got an answer from you, and then they're stuck until
I answer. Make sure they always first get your impression/opinion/approval or whatever, and only then come to me with
the questions. This should be true for all questions, not just signoffs."

Stage 599 sent only sign-offs to the inbox. CLAUDE.md said "a question that is not a sign-off is still asked of the
user in the session", so every other question went to the user directly:
- a design choice;
- which of several options;
- whether to proceed.

Such a session then waited on the user, though the inbox could often have answered it at once. Two examples:
- Dense's soap model (Stage 605) was asked of the user directly.
- Smooth's SM1 record (Stage 588) was asked of the user directly.

## 2. What changed

- **`tools/inbox.py`.** A request has a kind: `signoff` (as before) or `question` (`make ask KIND=question`).
  - A question's verdicts are `answered` (the inbox's answer, on the user's behalf) and `escalated` (the user's).
  - A sign-off's verdicts stay `signed`, `rejected` and `escalated`. Each kind refuses the other's verdicts.
  - `make ask-wait ID=n` on a question:
    - exits 0 with the answer;
    - exits 4 with the inbox's opinion when the question is the user's: the session asks the user then, with that
      opinion in its question;
    - exits 1 if the question was withdrawn.
  - A question never replaces the branch's open sign-off request, nor the reverse. A session may have several
    questions open.
  - `make inbox` marks a question `QUESTION`. `make inbox-user ... VERDICT=answered` records the user's own answer.
- **CLAUDE.md.** A standing rule: every question for the user is asked of the inbox first, and waited for. Stage
  Workflow step 6 drops "still asked of the user in the session".
- **`docs/WORKFLOW.md`** (the inbox section and "Commands") and the inbox session's charter, `docs/INBOX_SESSION.md`.
- **The sessions running at the time** were told by message the same day, before this stage landed. Until it lands,
  a question goes to the inbox by SendMessage.

## 3. What was checked

- `inbox.py --self-test` (ctest `inbox_self_test`) covers:
  - a question is its own request beside the sign-off's;
  - asking the sign-off again keeps its own request;
  - a question cannot be signed or rejected, and a sign-off cannot be answered;
  - the wait: 3 while open, 0 with the inbox's answer, 4 with its opinion when the question is the user's;
  - the user's own answer is recorded;
  - an unknown kind is refused.
- The commit gate.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 609.1 | `inbox.py`: a question's kind, its verdicts and its wait; its self-test | done |
| 609.2 | CLAUDE.md, WORKFLOW.md, the charter | done |
| 609.3 | the running sessions told (by message, before the land) | done |

## 5. Open

- Nothing enforces the rule: a session that ignores CLAUDE.md can still ask the user directly. A `PreToolUse` hook on
  AskUserQuestion that looks for the session's answered or escalated question would enforce it. That changes the
  harness's settings, so it is left for the user to ask for.
