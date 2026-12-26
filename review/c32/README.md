# C-32: a pour into a little dilute base fails P1 since Stage 692 (a carrier branch: not to be landed)

    cd review/c32 && ../../native/build-core/chem_tool run pour_into_base.session.json --quiet

On main since 00ffaa706a (Merge Stage 692, 2026-12-24 16:26 UTC), exit 1:

    chem_tool: command 0 {"all":true,"do":"pour","from":"a","to":"b"}: an invariant failed: P1: step 24: cell 6 is not at the equilibrium of neutralisation: affinity 13982.7 J/mol, still 13851.8 after 372 quanta

At 81209f8864 (Merge Stage 1202) and at its parent: exit 0. Between the two on main's first parent there is only Stage
1214, which changes nothing under native/ or data/. Built and replayed by Critic, 2026-12-26; the review ledger's C-32.
One lead, unexplained: the binary of the Stage 830 branch (built 12-25 11:23, holding main to Stage 1343) passes it.
