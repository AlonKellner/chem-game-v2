# TDD 994: a branch is matched whole in the approvals' lists

Tooling only: no behaviour of the lab and no record moves.

## Why (Flow in Stage 988's ask, the Inbox, 2026-12-23 16:10)

`tools/inbox.py --self-test` ran past 200 s, on main too. Its `context` took the approvals' lists whose maker's name held the
asking branch's name anywhere in it. The self-test asks from a branch called stage-9, which stands in stage-914, stage-924 and
every other stage of the 900s: 83 of this Mac's 131 lists, each attributed and ranked through git. CI has no such lists, so
its entry (`inbox_self_test`) stayed green. A sign-off asked from a stage of one or two digits would have shown other stages' lists.

| Phase | What | Test |
|---|---|---|
| 1 | `listed_by`: a list is a branch's where its branch is that one, or its maker's name holds it whole (`stage-648, on the train` is stage-648's; `stage-924` is not stage-9's) | `inbox.py --self-test`; red with the old match |
| 2 | The self-test's approvals are its own folder (`CHEM_APPROVALS`), never the machine's | the same, 6 s on a full Mac |
