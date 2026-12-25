# TDD 1469: every bench is run by chem_tool run to its closing report

Tooling and a test; no behaviour, no limit and no record moves. Watch's proposal after Stage 1446 (QA, 2026-12-25):
`chem_tool run` printed nothing and aborted on any bench that holds a balance, and nobody knew until Critic tried it.

## Measured first

Stage 1446's tree on a runner (run 51848294958): the 118 benches of data/benches, each run for 2 s of simulated time:
none aborted, none printed nothing; 7 s for all of them.

## The test

| What | Where |
|---|---|
| Every bench of data/benches, found in the directory itself (a new bench is in it from its first day), run by `chem_tool run` for 2 s: each must exit 0, print its closing report ("measured after ...") and its totals unchanged ("every element, the mass, the charge and the energy: unchanged") | `tools/run_every_bench.py`, ctest `chem_tool_run_every_bench` |
| Fewer than 100 benches found fails (an empty directory vouches for nothing: Stage 1453) | the same |
| Every bench that fails is named, with its last line, not only the first | the same |
| Self-test: an empty directory fails; antacid (a balance: Stage 1446's fault) and vinegar pass; asking for more benches than there are fails; two broken benches among them fail, both named | ctest `chem_tool_run_every_bench_self_test` |

## Its limit

A wait of 2 s finds what aborts as a bench opens and in its closing report, not what a longer run comes to (a vessel
that boils dry, a reaction that runs late); those are the walks' and the experiments' records.

Stacked on Stage 1446 (the balance's fault mended), which lands first.
