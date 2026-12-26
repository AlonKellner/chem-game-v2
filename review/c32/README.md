# C-32: a pour into a little dilute base fails P1 (a carrier branch: not to be landed)

    cd review/c32 && ../../native/build-core/chem_tool run pour_into_base.session.json --quiet

On main at 00ffaa706a and after, exit 1:

    chem_tool: command 0 {"all":true,"do":"pour","from":"a","to":"b"}: an invariant failed: P1: step 24: cell 6 is not at the equilibrium of neutralisation: affinity 13982.7 J/mol, still 13851.8 after 372 quanta

CORRECTED 2026-12-26: this is NOT a regression of Stage 692, as this file first said. This one recipe passes on builds
before 00ffaa706a (Merge Stage 692) and fails from it on, but Chem scaled the poured flask's contents in 33 steps within
2 %: a build of main from before 692 (2026-12-24 12:32) fails the same P1 at 0.9948 of the recipe and passes at 1.0. The
fault shows at about one recipe in 33 and is older than 2026-12-24; a bisect by one recipe found the stage that moved it,
not the one that made it. It is the kernel's settling, Chem's; the review ledger's C-32 (and C-33, T1 by 1e-9 J/K at one
recipe in five of the same pour). Chem's cases and sweep script: ~/Library/Caches/chem-game-v2/review/chem_c32/.
