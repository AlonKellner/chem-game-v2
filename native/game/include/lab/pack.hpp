// Level packs (Stage 245, GAME_SPEC §13.14; §18 D24; docs/TDD_245_PACKS.md; the roadmap's T-ED-5): levels handed on as
// one file, a zip of stored entries (lab/zip.hpp) holding a catalogue (experiments.json, chem-experiments/1) and each
// bench and tutorial it names by a path inside it, and optionally replays (replays/*.jsonl). Read whole or refused
// whole; made from levels, the same levels make the same bytes. Whether each level opens is the list's to say
// (Ui::pack), as for any catalogue.
#pragma once

#include <nlohmann/json.hpp>

#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace lab {

struct Pack {
	std::string name; // its file's, without ".zip"
	nlohmann::json catalogue; // experiments.json as the pack holds it
	std::map<std::string, std::string> files; // every entry by its path
	std::vector<std::string> replays; // the replays' paths (replays/*.jsonl), in the zip's order
};

// a pack's name: letters, digits, '_' and '-', one to forty of them
bool pack_name_ok(std::string_view name);

// a pack's level's id in the game: "<pack>/<id>"
std::string pack_id(std::string_view pack, std::string_view id);

// the pack of this name from its file's bytes: a zip of stored entries (a compressed one refused, saying so), no path
// absolute, with "..", or twice; experiments.json there and of its format; every bench and tutorial it names by path
// there; at most MOST_BYTES of entries and MOST_ENTRIES of them. false, with why, where it is not such a pack.
inline constexpr size_t PACK_MOST_BYTES = 16u << 20, PACK_MOST_ENTRIES = 2000;
bool read_pack(std::string_view name, std::string_view bytes, Pack &out, std::string &why);

// a level as it goes into a pack: its catalogue entry as kept (its bench and tutorial are replaced by their paths in
// the pack), its bench's and its tutorial's texts ("" none), its replays' texts
struct PackLevel {
	nlohmann::json entry;
	std::string bench, tutorial;
	std::vector<std::string> replays;
};

// the pack's bytes: experiments.json (each level's entry, its bench at "<id>/bench.json", its tutorial at
// "<id>/tutorial.json"), the files, then the replays at "replays/<id>-<n>.jsonl"; entries in that order. false, with
// why, for no level, an entry with no id, or two of one id.
bool make_pack(const std::vector<PackLevel> &levels, std::string &bytes, std::string &why);

} // namespace lab
