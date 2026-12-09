# TDD 355: a branch that moves while its train runs no longer stops the land (Stage 355)

The user, 2026-12-09: "There seem to be a lot of dev friction in general, try to analyze it and think of ways to
improve the dev cycle" (with this stage approved: "Please do").

**In short:** tooling only. Every digest, record and session stays as it was.

## 1. What was found

On 2026-12-09 the train b2de79a21 (Stages 349 and 344) passed CI's full gate at 10:53, then landed nothing:

```
10:53:27 train: the train b2de79a21: CI ok https://github.com/AlonKellner/chem-game-v2/actions/runs/48275093316
10:53:37 train: not landed: the push was refused: ... Updates were rejected because a pushed branch tip is behind its remote
```

- The conductor read the queue at 09:31:41, stage-344 at e7750d733, and spent until 09:49 putting the train together
  (merges, records checked). At 09:32:19 the session pushed stage-344 at 49729c318, a merge of main, and queued it
  again (GitHub's activity for the branch; `queue.log`).
- The land pushes main and each branch at its merge in one atomic push. stage-344's merge did not contain the remote's
  newer tip, so the branch's push was refused, and with it main's and 349's.
- The conductor made the train again: 349, 344 and 348 landed at 11:32, about 40 minutes and a second full gate later.
- Had the push gone through, the land's `dequeued(q.items, names)` would have taken stage-344 out of the queue by
  name, and its newer tip would have been lost silently.

## 2. The design

- **Before the push, each carried branch's remote tip is read** (`remote_heads`: one `git ls-remote`).
- **A branch is held back** (`held_back`) when its remote is neither the tip the train took nor contained in its merge
  (`contains_commit`: `merge-base --is-ancestor`, after fetching that commit if it is not local).
- **The push carries main and every other branch.** It is still atomic, with main leased at its tip as before and
  each pushed branch leased at the remote tip just read, so a branch that moves between the read and the push still
  refuses the push (the train is made again, as before).
- **After the land** (`settle`):
  - **Queued again at another tip** (`queued_again`): it stays in the queue. Its outcome is "queued", with
    `train_partly` ("e7750d733 landed in main at …; 49729c318 waits for the next train"), which the newer
    `make land`'s wait prints, and it keeps waiting.
  - **Only pushed again:** it leaves the queue as "landed", with a hint that its newer commits did not land, printed
    by `make land`.
  - Every other branch lands as before.
- A new queueing clears `train_partly`.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 355.1 | `remote_heads`, `held_back`, `contains_commit`, `queued_again`; `land_train`'s `held` and leases; `settle`'s two cases; the wait's lines | built |
| 355.2 | The user's sign-off | |

## 4. Tests

`tools/train.py --self-test` (`self_test_355`, ctest `train_self_test`):

- **The rules:**
  - Nothing held when every remote is the train's tip.
  - A moved remote held.
  - A remote contained in its merge not held.
  - A branch not on the remote not held.
  - `queued_again` finds a newer tip and nothing else.
- **On a scratch remote** (a bare repository and its clone): two branches merged into a train, then one pushed again.
  `land_train` lands main, stage-1 at its merge, and leaves stage-2 as its session pushed it. It reports stage-2 as
  held and brings the main checkout to the train.

## 5. Open

- A branch that moves between the read and the push still refuses the push (its lease). The window is a second, and
  the train is made again, as before.
