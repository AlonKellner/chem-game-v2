# TDD 626: one reader asks GitHub for every session (Stage 626)

**In short:** every question this machine's tools ask GitHub goes through one reader, `tools/ci.py`'s `gh()`.
- **A shared cache.** A read (`gh api` GET, `run list`, `run view`) is answered from a cache that every session
  shares, for 20 s (`CI_READS_TTL_S`).
- **A shared backoff.** When GitHub answers that its rate limit is reached, every session backs off: 60 s at first,
  doubled up to 15 minutes.
- **The conductor first.** Near the limit (30 questions in the last minute from this machine, `CI_READS_SOFT`) and
  during a backoff, any other caller is answered from the cache however old, or waits. The conductor is always asked.

`remote.py wait` now asks once a minute with one jobs list, where before it asked three times every 15 s, and it asks
again later, not sooner, when GitHub does not answer. No behaviour of the lab changes, and no record does.

Asked by the Inbox on the user's behalf (2026-12-20), ahead of backlog item 2.

## 1. What was found

From 14:55 UTC on 2026-12-20, GitHub refused this account's Actions questions: "HTTP 403: API rate limit exceeded
for user ID …". At the same time `gh api rate_limit` read 113 of 5,000 used in the hour, so the hourly quota was
not the cause. It was GitHub's secondary limit, which counts questions a minute across the whole account. The conductor
reads CI through the same account, so while the limit held the trains read CI as offline.

What `ps` showed asking in loops at about 15:00 (sent to the Inbox; it asked the sessions to stop):

| Asker | Questions | A minute |
|---|---|---|
| `remote.py wait` (stage-588: two runs in turn, up to 4 h, retried 8 times; stage-623; this session's) | the run (`runs?head_sha`), then the jobs list twice (`progress`, `early_logs`), every 15 s | 12 each |
| `land.py land` (stage-605, stage-610) | the pre-land's check runs every 30 s, through `ci.py preland` | 2 to 4 each |
| the conductor (`train.py conduct`) | a tip's verdict at most once every 60 s, the jobs of a running train every 60 s | 1 to 3 |
| one-off `gh run download`, a session's watch with `gh run list` every 10 minutes | | < 1 |

Also: `ci.repo()` asked GitHub for the repository's name (`gh repo view`, a GraphQL question) on **every** read that
named it. That doubled every read `ci.py` made.

`train.py --self-test` asked GitHub for run 5 of the real repository on every run (`train_failures` →
`ci.run_failures`, unstubbed). That run does not exist, so it was a question wasted on every gate.

## 2. The fix

`tools/ci.py`:
- **`gh()`, the one reader.** Every tool on this machine asks GitHub through it: `remote.py`, `land.py` (through `ci.py
  preland`), `train.py` (including `queued_runs`), `commit_gate.gh_api` and `verify_main.refresh`.
  - **The cache.** A read's answer is kept in `~/Library/Caches/chem-game-v2/ci_reads/<sha1 of its args>.answer`. A
    lock per question makes one session ask while the others wait for its answer. Answers younger than
    `CI_READS_TTL_S` (20 s) are served from the cache. A mutation (`run cancel`, `run rerun`, `workflow run`, `api -X`,
    fields) is always asked.
  - **The backoff.** A refusal that names the rate limit (or HTTP 429) writes `backoff.json`. It lasts 60 s, doubles
    while refusals keep coming, and is capped at 15 minutes. The first answer after it clears it.
  - **The order.** During a backoff, a caller that is not the conductor gets the cache's answer however old, or is
    refused as offline. Near the limit (`CI_READS_SOFT` = 30 questions asked in the last minute by this machine), it
    gets the old answer, or waits up to 30 s and then asks. The conductor (`CI_PRIORITY=1`, set by `train.py conduct`
    for itself and every tool it starts) is always asked.
  - **The log.** Every question goes in `reads.jsonl` (who, asked, cached, stale, refused, limited); the log and the
    answers are kept for two hours. `make ci-reads [MINUTES=]` (`ci.py reads`) prints who asked how much.
  - **Off where nothing is shared:** on GitHub's runners (`GITHUB_ACTIONS`) and with `CI_READS=0`.
- **`repo()`** reads `GITHUB_REPOSITORY` or origin's address, and asks GitHub only when neither gives a name. It asks
  once per process.
- **`ci.py gh ARGS...`** runs `gh ARGS` through the reader. A session's own watch or loop asks GitHub here.
- **`no_github()`**: a self-test asks GitHub nothing. It sets `CI_NO_GITHUB=1`, which every tool the self-test
  starts inherits, and a temporary reader folder. Used by the self-tests of `ci.py`, `train.py`, `remote.py` and
  `land.py`.

`tools/remote.py`:
- **`wait` polls once a minute** (`POLL_S`, was 15 s) and reads the run's jobs once per poll. `progress` and
  `early_logs` share that list, and a failed job's log is read through `gh()`.
- **GitHub not answering:** `wait` says so and asks again after twice as long, at most 10 minutes. Before, the `ci.Offline`
  it raised ended the wait.
- **`branch_gate`** polls every 60 s (`GATE_POLL_S`, was 30).

## 3. What was checked

- `ci.py --self-test`, with `self_test_626`:
  - a read is asked once within its time to live, again past it, and again when `fresh`;
  - a mutation is asked every time;
  - a rate-limit refusal serves the old answer and starts a 60 s backoff;
  - during the backoff, a caller that is not the conductor is answered from the cache or refused, and the conductor
    is asked;
  - a second refusal doubles the backoff;
  - the backoff ends and is cleared after it runs out;
  - a 404 starts no backoff;
  - near the limit, a caller that is not the conductor waits 30 s at most, or is served the old answer;
  - the census counts each kind;
  - `CI_READS=0` asks every time;
  - `repo_of_url` reads https and ssh addresses.
- The self-tests of `train.py`, `remote.py`, `land.py`, `verify_main.py` and `commit_gate.py` pass, and none asks
  GitHub or touches the machine's reader folder (checked by removing the folder and running them all).
- Live, at 15:02 with the limit still in force: the first `ci.py result` was refused by GitHub ("limited", a 60 s
  backoff written). The second was refused at once without asking GitHub ("refused"). `ci.py reads` showed both.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 626.1 | One reader (`ci.gh`): the shared cache, the backoff, the conductor first, the log and `make ci-reads` | done |
| 626.2 | `remote.py wait`: once a minute, one jobs list, a longer pause when GitHub does not answer | done |
| 626.3 | `repo()` without a question; self-tests ask GitHub nothing | done |
| later | `impact.py`'s map fetch and `package.py` still run `gh` themselves (once an hour at most; by hand) | open |
