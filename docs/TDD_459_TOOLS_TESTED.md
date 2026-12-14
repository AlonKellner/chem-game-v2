# TDD 459: the commit gate runs the tool entries of a branch that changed the tooling (Stage 459)

The user, 2026-12-14: "Go ahead with 1 and 3". Item 3 was the commit gate leaving the very entry that failed to CI.

T-DEV. **In short:** no behaviour of the lab changes.
- A branch that changed the tooling runs every entry of a tool's script in its commit gate, whatever the budget.
- A landed stage's number can no longer be claimed again from its old worktree.

## 1. What was found

- **Stage 456's first land failed its own CI gate** on `merge_drivers`. Its local commit gate had passed, and had
  never run the entry.
  - The gate runs what fits its budget of 30 s on the machine's cores, the cheapest first, and leaves the rest to CI
    ("659 to run, 317 within the budget").
  - `merge_drivers` copies the merge drivers into a scratch repository, and 456 had added one. The entry's command
    names only its own script, so nothing tied it to the change.
  - The cost: a failed CI gate, the branch out of the queue, and a round trip of some 25 minutes. 14 of 100 stage
    gates failed in two days, 8 runner-hours.
- **The tool entries are cheap.** In `build-core`, 66 entries run a script of `tools/`:
  - some 92 s of CPU in all, none over 30 s (`gate_queue` 27 s, `pictures_store` 12 s, `data_sources_self_test` 12 s,
    `train_self_test` 8 s);
  - some 15 to 20 s of the gate's wall time on six cores.
- **A landed number claimed again.** From 456's old worktree, detached at main, `make claim` claimed 456 (Stage 453's
  rule). `taken_in_repo` kept the first holder it found for a number, the branch, and 453's rule then discounted the
  branch.

## 2. The design

- **`gate_cache.tooling_changed()`**: the tooling's files the branch changed since it left main, its edits and new
  files too.
  - The tooling: `tools/`, `.gitattributes`, the Makefile, `gates.sh`, `.github/`, `native/CMakeLists.txt`.
  - "Left main" is the newer of the merge bases with `main` and `origin/main`: a clone's `main` can stand behind.
- **`tools_first`**: where the tooling changed, the run's tool entries (`is_tool_entry`: a command that runs a `.py`
  or `.sh` of `tools/`) are taken out of the budget and run whatever it is, each no costlier than
  `GATE_TOOL_MOST_S` (60 s; 0: never). The rest are chosen by the budget as before. The gate says it:
  "the branch changed the tooling (...): its N tool entries run whatever the budget".
  - The result cache still skips one that passed at its key.
- **`peers.taken_in_repo`** reads main's history and TDDs first (main's and origin's). A landed number is held as
  landed whatever branch or worktree holds it too, and a worktree's own-branch rule never frees it.

## 3. What was measured

- **On this branch:** `tooling_changed()` names `tools/gate_cache.py` and `tools/test_gate_cache.py`. Before the
  newer merge base, it named 456's files too, merged on `origin/main`, with the clone's `main` behind it.
- **From 456's old worktree:** `make claim` answers "Stage 456 is taken: main's history".

## 4. Tests

- **`gate_cache_fingerprint` (`tools/test_gate_cache.py`):**
  - `is_tool_entry` on a shell's script, python's, a test binary's and a `sh -c` entry;
  - `tools_first`: the tool entries first and none over the most, with the tooling changed; as before where it is
    not; never with the most 0.
- **`peers_self_test`:** a landed number whose branch is still there reads as landed, and stays held after
  `own_held`.

### The first land

- **The branch's own CI gate failed** on `peers_self_test`. A runner's checkout is shallow: main's history there
  lacks "Stage 300", and the number reads as held by its TDD. That is landed too, so the check takes either.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 459.1 | `tooling_changed`, `tools_first` in the budget's selection; peers' landed number first | built |
| 459.2 | The user's look | signed off (2026-12-14) |
