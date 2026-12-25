#pragma once

#include <string>
#include <string_view>

namespace chemdata {
struct ModelName; // chemdata/tables.hpp
}

// A level as a challenge (Stage 236, GAME_SPEC §13.12, docs/TDD_236_LEVEL_IDENTITY.md; the roadmap's T-COM-1): a
// level's identity is its files', and what a replay's level is to whoever watches it.
namespace lab {

// SHA-256 over "chem-level/1\n" and the canonical JSON of {"bench": ..., "tutorial": ...} (the tutorial null where
// there is none): the bench as played (its entry's rules and seed joined) and its tutorial, each JSON text. "" where
// either is not JSON.
std::string level_sha256(std::string_view bench_json, std::string_view tutorial_json);

// (Stage 1225, GAME_SPEC §4.1 "A model"; docs/roadmap/MODELS.md §6) the model a level was made with, as its bench names
// it ({"model": {"id", "version", "hash"?}}, written by the editor); a bench with none, the official model, any version
// (so no level's identity moved, D20). What is said where it opens on another (`on`): "" where it is the same (its
// identity where the bench records one, else its id and version, else its id); warned, never refused
std::string level_model_warning(std::string_view bench_json, const chemdata::ModelName &on);

// what a level is to a viewer (§13.12), from its files and the viewer's catalogue
enum class LevelStanding {
	Free, // no level open: the free lab, the author mode
	Published, // a published level of the viewer's has its identity
	Yours, // one of the viewer's own has it
	Copy, // an edited copy of a level the viewer has (its `from`)
	Version, // another version of a level the viewer has by its id
	Unknown, // a level the viewer does not have
};

// the level shown, as the screen holds it (Ui::level)
struct LevelView {
	std::string id, title, sha256; // sha256: made from the files ("" in the free lab)
	std::string recorded; // the identity its record gave ("" none): one not its files' is said
	std::string from_id, from_sha256; // (a copy's) the level it was made from
	LevelStanding standing = LevelStanding::Free;
	std::string of; // the viewer's level it is a copy or a version of: its title
	std::string said() const; // its standing in words: "the published challenge", "an edited copy of X", ...
};

} // namespace lab
