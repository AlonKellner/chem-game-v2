# TDD 668: the golden records run again when the game's code changes (Stage 668)

**In short:** gate_cache keys a script entry by the paths its `reads:` labels name, and by any binary of the tree its
command is given as an argument of its own (Stage 119). Every golden record (`verify_golden.*`), the carry records
(`carry_record`, `carry_record_over`, `carry_torn_without`) and the `chem_tool_*` checks run `chem_tool` inside a
string: `sh -c "\"BUILD/chem_tool\" verify ..."`. Their keys took the labels alone. A land that changed the game's
code and touched no data kept their cached passes, and the records did not judge it. Now a binary of the tree counts
wherever the command names it.

No behaviour of the lab changes, and no record does.

The inbox (2026-12-21): "carry_record's cache is keyed only on data/, bench/carry and tools/carry_record.py, but its
result depends on the screen's drawing code. Main went red unseen after a screen change ... Fix the key so the entry
reaches what its binary reads." And on the wider gap: "about 100 golden records unchecked whenever only game code
changes means a behaviour change can land without its records judging it, against Stage 597's whole rule."

## 1. The gap

- **What it held:** 111 entries of the release tree (the listing at 433820b9f), every one running a binary of the tree
  inside `sh -c`:
  - 100 golden records;
  - the 3 carry entries;
  - `chem_tool_provenance`, `_levels`, `_pack`, `_trust` and `_tables_in_play`;
  - `estimates_holdout`, `shares_drift_pending`;
  - `optics_globals_self_test`.
- **Since when:** Stage 204 (2026-12-05) made the golden records so, under Stage 119's rule; 243 lands from its land to 433820b9f.
- **What ran them all the same:**
  - a land that changed `data/` or `bench/verify` (the `reads:data` label: most behaviour stages re-make a record or
    data);
  - the week's uncached run. The one in the last hundred runs of `verify-main.yml` (12-20) was cancelled.
- **What it missed:** a land that changed only the game's code. Its records' passes stood.
- **What it cost:** `carry_record` failed on main after Stage 588 (13:20) and was found only when Stage 653 changed
  `data/pace.json` and its train ran it (run 50823635509 shows main's tip fails it alike).

## 2. What changes

- **`tools/gate_cache.py`**:
  - **`tree_binaries(args, build)`**: the files of the tree an argument names, whole or inside it (`TREE_PATH`, a path
    under the build dir up to a quote, a space or a shell operator), with the tree's libraries each one links
    (`linked_libs`, read once a run: `LINKED`). Each comes with its binary's hash.
  - **A `reads:` script's key** takes them (it took arguments of their own alone).
  - **One that runs a binary** is keyed by reach as well where the impact map has the entry (as a binary's entry,
    Stage 390): passed at either key, kept at both.
- **What it costs:** every land that changes `chem_tool` runs the records again: the price of Stage 597's rule. The
  impact map does not yet hold these entries (their reach is not mapped). A record mapped by its reach would run only
  where a change reaches its experiment: the next step, if the cost shows in the KPI.

- **Three CPU floors known to be missed** (`tools/check_pace.py`, `CPU_KNOWN`; the inbox, request 123). See §2.1.

### 2.1 What the closed gap showed

This stage's own gate ran the records on this Mac and `hydrate` failed twice, `carbonate` and `solution_heat` once: their
digests and steps as recorded, their speed under half the record's. It is the build, not the load. Builds with and
without Stage 591 (wall profiles), run in turn on one machine (the worst sample at 100x's cap, lab seconds a CPU second):

| Experiment | Recorded | Without 591 | With 591 | With 653 |
|---|---|---|---|---|
| hydrate | 226 | 293 to 330 | 84 to 145 | 124 to 151 |
| carbonate | 138 | 186 to 208 | 72 to 84 | 79 to 85 |
| solution_heat | 136 | 160 to 202 | 97 to 119 | 102 to 127 |

Of nine other experiments, `kc` (0.68 of its speed) and `vapour` (0.72) may be slower too: two runs each under load.
Nothing had said so: the records did not run again for a change of code, and the train and the runners hold the steps
alone (another machine's CPU).

- **Wall owes the fix**, with these three as its measure (decision 1).
- **Until then those three's CPU miss is said and does not fail** (decision 2): `!! pace: hydrate: known, since Stage 591;
  Wall owes the fix: ...`, printed at the gate's end (`gate_cache.pace_said`, `gates.sh`). Their steps and digests fail
  as ever, and so does every other experiment's floor. The fix takes the rows out.
- **Next** (the inbox): the floor in instructions, not CPU time, so that a gate, and the train where a runner can count
  them, catches such a slowdown at its own land.

## 3. Verification

| Phase | What | Result |
|---|---|---|
| 1 | `tools/test_gate_cache.py`: a binary named inside a string is the tree's; given apart, the same; built again, its key moves; none of the tree's, none | pass |
| 2 | every golden record on main's tip, uncached, on a runner (the inbox's (b)) | done: all 100 pass at 433820b9f, 1,414 s summed (run 50828701574); of the entries the gap hid, `carry_record` alone is known to fail (Stage 667) |
| 3 | `check_pace.py --self-test`, `test_gate_cache.py`: a known floor's CPU miss said, its steps' a failure, another experiment's a failure; the lines read from the junit. With the share raised to 5, `verify_golden.hydrate` passed with its lines said and `verify_golden.buffer` failed | pass |
| 4 | `make gate SKIP_GODOT=1` | ok (99 entries, 92 s); `hydrate` alone missed its floor in it, said |
