# TDD 833: make records makes the digests on the runners

Tooling only: no behaviour of the lab and no record moves.

## Why (the user, q371 A, relayed by the inbox; Flow's 21:45 measure)

801 made `make verify-record` run on GitHub's runners by default. But `make records`, the chain a behaviour stage runs, still
forced it to LOCAL=only: in the hour to 21:45 verify-record took 1.02 slot-hours of the Mac's 10 slots, the second
largest user after the lab-tests build.

A parted experiment's points (bench/verify/parts.json: alum, solubility) are placed by the CPU's share and stay the
Mac's (801 refuses them from a runner).

| Phase | What | Test |
|---|---|---|
| 1 | `make records`: verify-record as RECORDS_REMOTE says (the runners), LOCAL=only on this Mac as before | `make -n records` |
| 2 | Then, for the stage's own experiments that are parted (`records_scope.py own --parted`), verify-record here with ID= (their points) | `make -n records`; records_scope --self-test |
| 3 | verify-record takes ID=a,b on both sides | `make -n verify-record ID=alum` |
