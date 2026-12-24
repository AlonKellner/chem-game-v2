# TDD 1175: the pace hold plays again

Tooling only: no behaviour of the lab and no record moves.

Stage 1159 keeps each experiment's seconds as a hold plays it, by `time.time()`, in a file that does not import `time`: from
its land (2026-12-24 10:12) every `make pace-hold`, a branch's, a land's or main's own, ended in a `NameError`
(`tools/check_pace.py`, `played`; main's at a023798f0, `verify/holds.log`). Its self-test held the arithmetic of the slots and
never played.

`time` is imported, and the self-test plays two experiments by a tool that answers at once: it fails without the import.
