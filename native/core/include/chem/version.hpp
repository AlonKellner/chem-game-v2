#pragma once

namespace chem {

// GAME_SPEC.md's version (CHANGELOG.md): the behaviour this build implements.
inline constexpr const char *SPEC_VERSION = "0.23.0";

// (Stage 1225, GAME_SPEC §4.1 "A model"; docs/roadmap/MODELS.md §4, §5) the engine's version, MAJOR.MINOR: the laws'
// forms, the tables' formats and the interfaces a model fills. It moves apart from the build's (above) and from a
// model's. A stage moves it by saying so here, in its TDD and in its CHANGELOG entry; test_model_identity.cpp holds
// the numbers, so a change is deliberate:
// - MINOR when the engine adds a field an old model need not have, adds an interface or an implementation, or
//   changes a law's form inside the interfaces so that readings move;
// - MAJOR (MINOR back to 0) only when an assumption (MODELS.md §3.1) or an interface changes: a field an old model
//   lacks becomes required, a field's meaning changes, an interface's call changes.
// An engine reads a model whose MAJOR is its own and whose MINOR is its own or less (chemdata::engine_reads).
inline constexpr int ENGINE_MAJOR = 1;
inline constexpr int ENGINE_MINOR = 0;
inline constexpr const char *ENGINE_VERSION = "1.0"; // (the two above, written)

// (Stage 1225) the official model's identity: the SHA-256 of the files its tables are read from (data/, as
// chem_datagen read them: lab::files_sha256), embedded by chem_datagen. 64 lowercase hex digits.
const char *builtin_model_sha256();

} // namespace chem
