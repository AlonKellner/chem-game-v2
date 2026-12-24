# TDD 1204: engines and models written down (Stage 1204)

T-MODEL-0 of a new track, T-MODEL (`docs/roadmap/MODELS.md`). The user asked for it on 2026-12-24. This stage writes the
track into the roadmap set. It is docs only: it changes no behaviour, no code, no data and no record.

## 1. The ask

The user asked for chemistry model versions apart from the launcher's and the engine's: "Engine is about the chemical
laws, and Model is about reproducing experiments and using data". Engines change slowly, with backwards compatibility;
models may change every day; an experiment runs on any model with no rebuild or reinstall; an official model and a dev
model, switched from the running game. The support alone: nothing is published. The same day they drew the line:
"The Model might have code and not just data in it if it fits the separation, the real idea here is that it doesn't
change the assumptions made by the Engine." Their words in full: `MODELS.md` §1.

## 2. What the stage writes

| File | What |
|---|---|
| `docs/roadmap/MODELS.md` | The track: engine and model on the packs' layers and the resolution chain (§2); the engine's assumptions and the check at load (§3); what an engine version promises (§4); the numbering (§5); what saves, journals, levels and records carry (§6); a switch with a bench open (§7); several models in one install, code by registration (§8); the dev model (§9); the stages (§10); four questions (§11) |
| `docs/roadmap/REQUIREMENTS.md` | Source U15; R-MODEL-1 to R-MODEL-5 |
| `docs/roadmap/ROADMAP.md` | T-MODEL-0 to T-MODEL-5; the track among those with no owner |
| `CHANGELOG.md` | its entry |

`docs/ARCHITECTURE.md` is unchanged: the stage adds no directory and no header.

## 3. Decisions recommended

- **The line is the engine's assumptions** (`MODELS.md` §3): conservation through the three primitives, the second
  law, a well-defined state, the same bits, the interfaces, the invariant catalogue, the ideal limits. A model may hold
  code that keeps them, chosen at open by registration (compiled in for the official models; sandboxed wasm, T-PACK-9,
  for one that is not built in). The first stage is data only; the model is not designed as data only.
- **Numbering:** the engine `MAJOR.MINOR`, MAJOR moved only when an assumption or an interface changes; a model a date
  and a counter, its identity a SHA-256 of its files; a model declares the least engine it needs, and an engine reads
  one of its own MAJOR and its own MINOR or less. GAME_SPEC's `0.N.0` stays the build's.
- **Identity by the files' bytes, not the tables' hash:** `cg_tables_hash` is over ids, which the dev model shares with
  the official.
- **Warn, never refuse:** another model, an older engine or a missing species. Two refusals of today become warnings
  at T-MODEL-2 (the journal's of other tables, the save's of a species the tables lack).
- **A switch is a fresh open of the same bench first.** The state carried comes later: a cell's energy is kept and its
  temperature derived, so a changed heat capacity would make it jump at the switch (UX8).
- **Records belong to a model:** the official holds every one, where they are now; another model only its reach.
- **Benches and tutorials are levels, not the model's;** a level names the model it was made with.

## 4. The dev model, checked against the files

Aluminium's heat capacity (`data/species.json`, `aluminium`, `thermo.cp` 24.2 J/mol K, the CRC Handbook's) +20 %, to
29.04. The experiment is `specific_heat`: by its bench's seed (111) the unknown lump is 30 g of aluminium
(`bench/verify/specific_heat.readings.jsonl`: the dish holds `aluminium s`). The cup's highest temperature after the
lump is 36.72 °C from 32.70 °C; the report's specific heat answer 1.016 J/g K against a truth of 0.897. Estimated from
the record's own numbers, on the dev model the rise is some 4.77 K for 4.02 (the highest some 37.47 °C) and the answer
some 1.22. Only `specific_heat` and `alum` hold solid aluminium, and no session does.

**Found:** the tutorial's truth repeats the constant (`"truth": "(24.2 * cup.aluminium.mol + ...)"`), so on the dev
model a correct run would be marked wrong (36 % off, against a 20 % tolerance). T-MODEL-1 gives report expressions the
tables' constants and writes this truth with them.

## 5. What did not move

Nothing of the lab: no file under `native/`, `data/`, `bench/` or `engines/` changes. No digest, record, pace row or
session moves.

## Open

The four questions of `MODELS.md` §11 are the user's: the compatibility rule; a fresh open or the state carried; the
dev model's patch; golden records per model or the official's alone.

## The user's answers (2026-12-24, inbox question 1128)

"Recommendations approved, fresh reopen is seamless enough": the compatibility rule (an engine reads a model of its own
MAJOR and its own MINOR or less), a fresh reopen of the bench at a switch, the dev model as aluminium's heat capacity
+20 % (seen in `specific_heat`), and golden records per model only where a model's patch reaches. T-MODEL-1 builds on them.
