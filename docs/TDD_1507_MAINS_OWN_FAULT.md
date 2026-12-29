# Stage 1507: a quick check that main fails too is said to be main's

Tooling; no behaviour, no record, no limit moves. Watch, reading Stage 1477: where main itself fails a quick check, every branch's ask was
refused with "mend, commit, push", for a fault that is not the branch's.

On 2026-12-25 it was about to happen: `references` warned of an entry without refs until 2026-12-26 01:00 UTC and failed on it after, and
main held one (Stage 1465's; found at 23:15, cited by Stage 1504).

- **`quick_checks.mains`**: the checks that fail on a commit merged with main are run again on main's own tip, those alone. Each that fails
  there too is said so: "on main too: main's fault, not yours. Tell Watch, and ask again once main is mended", without the mend.
- **The gate is still not asked**: it runs on the merge with main, and would fail on the same check. `QUICK_CHECKS=0` asks all the same.
- **The cost** falls on a refused ask alone: one more checkout, and the checks that failed.

Test: `quick_checks_self_test` holds a fault of the branch's, one of both, and one of neither.

A limit (Watch): where main fails a check and the branch adds a fault of its own to the same check, both are said to be main's. The
branch learns of its own once main is mended; the gate is refused either way.
