# TDD 643: a CI job's partial checkout holds what its scripts import (Stage 643)

**In short:** Stage 626 made `tools/commit_gate.py` import `tools/ci.py` (the shared GitHub reader). stage.yml's
`decide` job checked out `tools/commit_gate.py` alone (`sparse-checkout`). Since 626 landed, every branch's commit gate
on CI failed in `decide` with `ModuleNotFoundError: No module named 'ci'` (found by Mod; stage-633's run 50670808073).
The job now checks out `tools`, as remote.yml's and gate.yml's partial checkouts do. A new ctest entry,
`workflow_imports`, fails when any job's partial checkout lacks a script it runs or a module of tools/ that script
imports.

No behaviour of the lab changes, and no record does.

The Inbox's ask (2026-12-20, urgent): "add tools/ci.py (and anything else commit_gate imports) to that
sparse-checkout, and land it with PRIORITY=1. Add a check that fails when the decide job's checkout misses an import of
commit_gate.py, so this can't recur."

## 1. What changes

- **stage.yml's `decide`**: `sparse-checkout: tools` (was `tools/commit_gate.py`, cone mode off). commit_gate imports
  ci, and ci imports `commit_gate`, `gate_cache`, `impact`, `remote` and `flame_fields` in its functions: the whole
  directory, not a list to keep.
- **`tools/workflow_imports.py`** (ctest `workflow_imports`, keyed by `.github/workflows` and `tools`; and
  `workflow_imports_self_test`): for each job of every workflow with a `sparse-checkout`, every `tools/X.py` it names,
  and the modules of tools/ each imports at any depth (a function's import too), must be in its checkout.

## 2. Verification

| Phase | What | Result |
|---|---|---|
| 1 | the check on main's workflows | fails: stage.yml's decide lacks ci.py, flame_fields.py, gate_cache.py, impact.py, remote.py |
| 2 | the check after the fix | ok |
| 3 | self-test: the 626 break named (a function's import, and its import); a whole checkout, a listed one, a directory: pass | ok |
| 4 | `commit_gate.py decide` run in a tree holding `tools/` alone (as the job's checkout) | `go=false` (main holds it), no import error |
| 5 | `make gate SKIP_GODOT=1` | ok (936 entries) |
