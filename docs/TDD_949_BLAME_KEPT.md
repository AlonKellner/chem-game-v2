# TDD 949: the blame of smooth rows keeps what it narrowed

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 09:25)

smooth-blame 51239870993 searched 5 h 40 min on three runners for the lands behind main's 56 SM1 rows, and was stopped at its jobs'
limit. Its summary said "its bisect gave no answer" of 45 of them. The logs had narrowed 17 of its experiments to between 2 and 5
lands. Two faults:

1. The part file was written once, at the end, so a stopped job left none.
2. ammine's walk crashed (signal 11) at every commit it was tried at. Its range never narrowed, stayed the widest, and drew every probe
   next to its middle: twelve in a row in share 1, each walking eight others (alum among them) for the same answer. None of the
   eight was narrowed past 2026-12-22 22:47.

| Phase | What | Test |
|---|---|---|
| 1 | `search` tells what is known after each probe; `bisect` writes its part file then, whole or not at all | smooth_blame_self_test: told once a probe, the first already narrower; the upload step is `if: always()` already |
| 2 | An experiment skipped at `SKIPS_MOST` (3) commits and judged at none is left open, and draws no probe | self-test: 65 commits, one experiment that crashes everywhere: three probes of it, the other placed within nine |
| 3 | A row not placed names the stages left (`among`, up to 12) | self-test |
