# Stage 734: chemsim's lab folders, settings and completion (T-HEAD-5)

T-HEAD-5, R-HEAD-1; the surface approved in `docs/TDD_710_CHEMSIM_COMMANDS.md` (q195: lab folders, JSON with comments
for the settings). No behaviour of the lab and no record moves.

## What

- **Lab folders** (`folder.cpp`): `chemsim init [DIR] [--template NAME]` writes `chemsim.json` (comments saying the
  order of settings) and `benches/`, `scripts/`, `saves/`, `runs/`. Templates: `empty`, `demo` (the data's demo bench
  and session), `pressure` (the same of the pressure session), `titration` (the titration bench and a script in
  words). A folder is found from the working directory up (`lab_folder`).
- **A run in a lab folder** (without `--out`) keeps its outputs in `runs/<date>-<time>-<script>/`: the notebook in each
  format, `final.save.json`, `log.txt` (each command with the lab's clock, a refusal, the summary) and `run.json`, with
  `inputs` (the script's and the bench's FNV-1a hashes, the data). Stdout is as outside one. Outside a lab folder
  nothing is written that was not asked for.
- `chemsim runs [--json]`: the folder's runs, newest first (exit, commands, the lab's time, digest).
- `chemsim new bench FILE [--template NAME]`, `new script FILE [--bench FILE]` (a script in words naming its bench by a
  path from the script's folder).
- **Settings** `data` (`--data`) and `notebook` (`--format`). Order: a flag, then `CHEMSIM_DATA` / `CHEMSIM_NOTEBOOK`,
  then the lab folder's `chemsim.json` (a relative `data` folder is the lab folder's), then the user's
  (`$XDG_CONFIG_HOME/chemsim/config.json`, `~/.config/...`; `--config FILE` in its place), then the built-in default.
  Applied before a verb runs, to the options that verb takes (`data` not to a `run --from`: a save holds its lab on the
  build's data). `chemsim config list [--json]` (each value and where it came from), `get`, `set`, `unset` (the lab
  folder's file, or `--user` the user's), `path`, `edit` (`$VISUAL`, `$EDITOR`, else vi).
- `chemsim completion bash|zsh|fish` from the verbs' own table (zsh through `bashcompinit`); `chemsim data check DIR`.
- The templates are the data's own files, built in at configure (`CHEMSIM_TEMPLATE_FILES`, `chemsim_templates.inc`):
  the binary reads no repository.

## Left out, said

- A `distillation` template (TDD 710 named one): the data has no distillation bench yet; `pressure` stands in.
- `--threads` and its setting: chemsim runs the lab as the C API does; no thread count is offered yet.
- `config set` writes the file again as plain JSON: comments a person wrote in it are not kept.
- `run --every TIME` (a reading of every instrument at an interval) and JSON-to-words: for T-HEAD-6 or after.

## Checks

ctest `chemsim_folder`, `chemsim_config`, `chemsim_completion` (with the 15 before: 18 entries, all passing):
- every template's folder made, each script run in it kept in `runs/` with every file and `run.json`'s inputs, listed by
  `runs` (from a subfolder too) and `runs --json`; the demo template's run has the repository's demo digest; outside a
  lab folder no `runs/`; `new script` names its bench by a relative path and runs; `new bench` is the template's
  bench and passes `check`; refusals (a folder made already, no such template, a file there already);
- the order of settings step by step (the default, the user's, the folder's before it, the environment before both, a
  flag before all, `unset`, `--config FILE` with comments), `config path [--user]`, `data` set and not given to
  `run --from`, refusals; `data check` and its JSON;
- bash's script parses and completes `ru` to `run runs` and `run --fr` to `--from`; zsh's parses (where zsh is);
  fish's names run's `--bench`. Every verb's help example runs (`chemsim_examples`).

## Phases

| Phase | What | State |
|---|---|---|
| 1 | Lab folders, templates, a run's folder, `runs`, `new` | done |
| 2 | Settings and `config`; `data check`; `completion` | done |
| 3 | Tests, docs | done |
| 4 | Sign-off (the inbox) and land (after 718) | |
