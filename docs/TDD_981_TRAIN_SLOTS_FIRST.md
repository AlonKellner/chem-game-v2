# TDD 981: the train's slots asked first, its waits said, main's build kept over tooling lands

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 14:52)

- The ledger said conductor_down: no line since 14:35:59. The conductor was alive.
- It waited for slots to build main's tree in land/main-parts, queued behind two sessions' times records (780's and 924's, about 6 and 9 min).
- Twenty signed stages waited on it.
- main-parts was built again after each tooling land, though no file chem_tool is built from had moved.

| Phase | What | Test |
|---|---|---|
| 1 | slots: SLOTS_TRAIN=1 (land.records_env, every records step of the train): its ticket "1-..." goes ahead of every waiting ticket but the user's own "0-..." (SLOTS_FIRST). It goes not ahead of what runs, nor past the cap. | slots --self-test: ticket order the user's, the train's, then by time |
| 2 | land.records_run: a slots line ("waiting for", "starts on") from the step's stderr is written to the train's log as it comes. main_tool says when it makes main's build. Quiet means dead again. | land self-test; a records_run with a slots line logs it and still returns its output |
| 3 | main_tool keeps main's build in its worktree (.main-tool-built, the tip it was made at) where main moved by none but tools/ (not catalogue_names.py), docs/, .github/, bench/, .claude/ and the root's Markdown. Else `make core` as before. | train self_test_981: kept over a tooling move, made over a kernel move |
