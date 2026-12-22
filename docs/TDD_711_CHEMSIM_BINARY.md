# Stage 711: chemsim, the lab from a shell: its first verbs (T-HEAD-2)

**Stage:** 711 (2026-12-22; R-HEAD-1, T-HEAD-2). The surface is Stage 710's (`docs/TDD_710_CHEMSIM_COMMANDS.md`, inbox
question 195), this stage stacked on it. Begun before the user's answer, as the inbox said (the surface approved since, q195): none of 710's choices
touches it. No behaviour of the lab and no record moves: a new binary on the C API.

## What it does

`chemsim` (`native/hosts/chemsim/chemsim.cpp`; `make chemsim`, then `native/build-core/chemsim`):

| Verb | What |
|---|---|
| `run SCRIPT` | a `chem-session/1` script played on its bench (or `--bench FILE`), on the built-in data (or `--data DIR`, a table set); stdout one thing: the notebook in `--format json\|csv\|wide` (csv the default), or its digest alone (`--digest`), or one `chemsim-run/1` document with the notebook in it (`--json`); `--out DIR`: `notebook.json`, `notebook.csv`, `notebook-wide.csv`, `final.save.json`, `run.json`; `--save FILE`: the lab as it ended |
| `check FILE...` | each file held to the format it names (`lab::schema`, as the loaders hold it), the refusal with its key; `--json`: `chemsim-check/1` |
| `species [QUERY]` | id, formula, phase, charge, molar mass; `--json`: `chemsim-species/1` |
| `reactions [QUERY]` | id and equation; `--json`: `chemsim-reactions/1` |
| `version` | the build, the C API's version, the data's counts (`--data DIR`: the set's too, its hash); `--json` |
| `help [VERB]` | the verbs, or one's usage, options and example; `VERB --help` the same |

Global: `-C DIR`, `-q` (nothing on stderr but errors), `-v` (each command on stderr with the lab's clock), `--no-color`
(accepted; nothing is coloured yet). An option a verb does not take is refused (exit 2), naming `chemsim help VERB`.

**Exit codes:** 0 done; 1 the lab refused a command (its index, its JSON and the lab's reason said); 2 a usage or file
error; 3 a conservation law moved (which: each element, the energy, the charge); 130 interrupted. 3 is the inbox's
change to 710's §2 (q195: a broken law is the engine's fault, not the command's); the user approved 710 with it
(q195, "chemsim as recommended"). The first ^C stops the run after the command it is in, writes `--save` where it stood, and exits 130;
a second stops it at once.

**How it runs a script:** the lab's checks off (`cg_lab_set_checking(lab, 0)`), as `chem_tool bench` runs: the same
digests as checked (D1, Stage 64), at its speed (the demo in 3.4 s); the conservation laws are compared at the end from
the lab's report (`conserved.unchanged`), as `chem_tool run` compares them. A script is held to its format before the
lab opens (exit 2), as `chem_tool run` holds it.

**Its name** is the build variable `CHEMSIM_NAME` (710 §7.4): the target `chemsim`, its file and every message the
name the build gives.

## Evidence

- ctest `chemsim_help`, `_version`, `_species`, `_reactions`, `_check`, `_run`, `_run_out`, `_exits`, `_examples`
  (`native/tests/headless/chemsim.sh`, the binary run as a person runs it, its stdout, stderr and exit code): 9 of 9 pass
  in 1.5 s. `chemsim_examples` runs every verb's help example as written, from the repository's root.
- The same lab as `chem_tool`'s: `chemsim run data/sessions/pressure.json --digest` gives its record's last digest
  (`bench/sessions/pressure.jsonl`, held by `chemsim_run`); the demo's (`612caa83...`) its record's too (by hand).
- ^C by hand (a timed signal would make a flaky test): the demo interrupted at 1 s stopped after command 14 of 29 at
  975.8 s of the lab's time, exit 130, its `--save` a `chem-save/2` that `chemsim check` holds.
- `-C DIR`, `--data data` (the repository's data read as a table set) and `--json` give the same digest as the plain run.

## Left for later stages (as 710 §6 orders them)

- The text commands, `step`, `read`, `show`, `export`, `diff`, `run --from SAVE` and `--until`: T-HEAD-3. `shell`:
  T-HEAD-4. Lab folders, `runs`, `new`, `config`, `completion`, `data check`, `--config`, `--threads`: T-HEAD-5.
- Each species' and reaction's source and a reaction's rate law: the C API gives neither for the built-in data
  (`chem_tool tables --provenance` reads the repository's `data/`); a C API addition for T-HEAD-3 or 5.
- `chem-notebook/1` and `chemsim-*` have no JSON Schema, so `check` does not know them; the schemas come with T-HEAD-6's
  manual.
- Progress on stderr past 2 s: with T-HEAD-3's long runs (`--until`).
- Exit 3 is not provoked by a test: no script breaks a law. A corrupted save run with `--from` (T-HEAD-3) can provoke it.

## Phases

| Phase | Status |
|---|---|
| The binary, its verbs, its tests | done |
| Docs (CHANGELOG, ARCHITECTURE, WORKFLOW) | done |
| Sign-off (inbox) | to ask |
