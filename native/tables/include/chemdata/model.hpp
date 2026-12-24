#pragma once

#include "chemdata/tables.hpp"

#include <memory>
#include <string>
#include <string_view>
#include <vector>

// A model (GAME_SPEC §4.1 "A model"; docs/roadmap/MODELS.md §8, §9; Stage 1207, docs/TDD_1207_MODEL_SWITCH.md): the
// data a lab runs on, named and versioned. The official model is the build's own (data/ as chem_datagen embeds it);
// another is the official's files with its declared patches applied as they are read, so a lab opens on it in play
// (lab::tables_of, Stage 478) with no rebuild. A model's manifest is "chem-model/1" (data/models/<id>/model.json):
// {"format", "note"?, "id", "version" (a date and a counter, "2026.12.24.1"), "engine" (Stage 1225: the least engine it
// needs, "MAJOR.MINOR"), "hash"? (Stage 1225: its identity when it was made, lab::manifest_sha256), "title", "summary",
// "base", "patches": [{"at", "from", "to", "why"}]}. The smallest form of the packs' patches (T-PACK-3): a path, a
// value, why.
namespace chemdata {

// A declared change to one number of the base's files: where (`at`: the file, then its keys; an array of objects keyed
// by each one's id, symbol, name or half, as data/sources.json's patterns are), what the base holds there (`from`),
// what the model holds (`to`), and why.
struct Patch {
	std::string at;
	double from = 0.0, to = 0.0;
	std::string why;
};

struct Model {
	std::string id, version, title;
	std::string engine; // (Stage 1225) the least engine it needs, "MAJOR.MINOR" (chemdata::engine_reads)
	std::string hash; // (Stage 1225) the identity its manifest records ("": none recorded)
	std::string identity; // (Stage 1225) its files' SHA-256 as they are read (the reader's: lab::manifest_sha256)
	std::string summary; // what it changes, in words ("official 2026.12.24.1 with aluminium's heat capacity +20 %")
	std::string base; // "": the build's own data, the official model; else the model it patches (Stage 1207: the official alone)
	std::vector<Patch> patches;
	bool official() const { return base.empty() && patches.empty(); }
};

// (Stage 1207) the official model: the build's tables, opened with no reading. Its version is written here until the
// land writes it (MODELS.md §5). (Stage 1225) Its engine is this engine's; its identity the SHA-256 of the files its
// tables were read from (chem::builtin_model_sha256, made by chem_datagen).
inline constexpr std::string_view OFFICIAL_ID = "official";
inline constexpr std::string_view OFFICIAL_VERSION = "2026.12.24.1";
Model official_model();
// (Stage 1225) the official model as a set names it
ModelName official_name();
// (Stage 1225) a model as a set names it: the engine that reads it (this one), its id, version and identity (its
// files' as read, else as recorded)
ModelName name_of(const Model &model);

// (Stage 1225, MODELS.md §5) whether this engine (chem::ENGINE_MAJOR.ENGINE_MINOR) reads a model needing `engine`
// ("MAJOR.MINOR"): its MAJOR this engine's, its MINOR this engine's or less. Else false, with why ("needs engine 2.0;
// this is 1.0"). A model that fails it is listed with why and cannot be chosen.
bool engine_reads(std::string_view engine, std::string &why);
// (Stage 1225) "MAJOR.MINOR", each a whole number of at most 4 digits: into *major and *minor
bool engine_version(std::string_view text, int *major = nullptr, int *minor = nullptr);

// A manifest read: false, with why, where it is not "chem-model/1", a key is not its own, the id is not lowercase
// letters, digits, _ and -, the version is not a date and a counter, (Stage 1225) the engine is not "MAJOR.MINOR", the
// hash is not 64 lowercase hex digits, the base is not the official model, or a patch is not {"at", "from", "to",
// "why"} with finite numbers. An engine this one does not read is read (engine_reads is the lister's).
bool read_model(std::string_view text, Model &out, std::string &why);

// The base's files with the model's patches applied as they are read: each patched file's JSON with the number at its
// path set to the patch's `to`, its other values and their order as they were. False, with why, where a path names no
// file, nothing in it, or a value that is no number. A patch whose `from` is not what the base holds is applied and
// said in *warnings (another model is warned of, never refused: MODELS.md §10).
bool patched(const Files &base, const Model &model, Files &out, std::string &why, std::vector<std::string> *warnings = nullptr);

// The model's table set: its base's files patched (patched()), read by load_tables. Null, with why, where either refuses.
std::shared_ptr<const TableSet> load_model(const Files &base, const Model &model, std::string &why, std::vector<std::string> *warnings = nullptr);

} // namespace chemdata
