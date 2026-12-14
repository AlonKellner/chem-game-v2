# TDD 456: the shares' pending list merged by experiment (Stage 456)

The user, 2026-12-14: "Yes, go ahead with the merge driver".

T-DEV. **In short:** no behaviour of the lab changes. `bench/verify/shares_pending.txt` merges by experiment. An
experiment taken out by either side stays out, so its shares are not measured again on the runners after the next land.

## 1. What was found (Stage 451's after-land read, 451.4)

- **Stage 451's fix held:** the shares' follow-up kept its state. The follow-ups since measured battery twice:
  - after 444's land: needed, since 444 moved battery's golden record (9f134719f to 4b173cced);
  - after 438's land (aff07161b): not needed. Its record was the one 447's train had written its shares in for at
    b2afd2185, emptying the list.
- **The cause.** 438's "main merged" (8d9747cc) brought `battery` back into the list. The list merged by git's union
  (Stage 416), which keeps both sides of a hunk:
  - main had taken battery's line out;
  - the branch had added `bell_jar` beside it;
  - the union kept both.

  Stage 416's own note in `.gitattributes` said "one taken out stays out": the union did not do it.
- **What it cost:** one battery run on the runners, some 9 runner-minutes, after each merge that brings a line back.
  The list also named, for a while, an experiment whose shares were current.

## 2. The design

- **`tools/merge_lines.py`**, the merge driver `pending` (registered by `tools/setup_git.sh`, as the others are). The
  list is read as a line an experiment, the first word its id (as `tools/shares.py pending_ids` reads it). The merge:
  - **ours's lines in their order**, less an id theirs took out that ours left as the base had it;
  - **then theirs's ids** that ours does not hold, where theirs added them or marked them again (its line not the
    base's);
  - an id both took out: out;
  - an id both added: once, ours's line;
  - notes and other lines: ours's.
- **Never a conflict.** A line that differs from the base's is a mark made again (the record moved again on that
  side), and it is kept whichever side took the old one out.

## 3. What was measured

- **438's merge made again** (`git merge-tree` of a55e7259 and 34992297, with this branch's attributes):
  - the list is `bell_jar` alone;
  - the merge as it happened (8d9747cc) kept `battery` and `bell_jar`.

## 4. Tests

- **`merge_lines_self_test`** (a new ctest entry):
  - 438's merge, and the same the other way round (the train merges a branch into main);
  - both added (ours first, an id added by both once);
  - taken out on one side and marked again on the other (kept), each way round;
  - taken out by both (out) and touched by neither (kept);
  - ours's last line with no newline;
  - each through the driver's files as git gives them.

- **`merge_drivers`** (`tools/test_merge_drivers.sh`, git's own merges in a scratch repository): copies
  `merge_lines.py` with the other drivers. A case adds main taking battery out while a branch adds `bell_jar`: after
  the merge the list is `bell_jar` alone. Under git's union the same merge keeps battery (tried by hand).
- **`train_self_test`:** the conductor's cases ask no own gate of GitHub (`LAND_OWN_GATE` off around them).
  - They queue the tree's own HEAD. Stage 447's boarding took the entry out where that commit's gate had failed, and
    the case failed in any tree whose HEAD's gate was red. That was this branch's after the `merge_drivers` failure.

### The first land

- **The branch's own gate failed** (`merge_drivers`: the scratch repository had no `merge_lines.py` to install), and
  Stage 447's rule kept it off the train.
- **The commit gate here had not run the entry.** It runs what fits its budget of 30 s, and leaves the rest to CI's
  gate. Every entry but the lab's and the kernel's was then run here: 115, all passed.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 456.1 | `merge_lines.py`, the driver `pending`, `.gitattributes`; 438's merge made again | built |
| 456.2 | The user's look | signed off (2026-12-14) |

## 6. Open

- **A branch that has not merged main yet** merges with its own `.gitattributes`, the union, until it does. The
  driver is registered for every worktree at the first make on a tree that has it.
