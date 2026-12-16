// Where a substance's numbers come from, in words (Stage 510): lab/provenance.hpp.
#include "lab/provenance.hpp"

#include <utility>

namespace lab::provenance {

std::vector<std::string> lines_of(const chemdata::Sources &sources, std::string_view species) {
	// (a species' row, data/species.json: the keys it can have, in a reader's words)
	static constexpr std::pair<const char *, const char *> ROW[] = { { "thermo/hf_kj", "heat of formation" }, { "thermo/s0", "entropy" }, { "thermo/cp", "heat capacity" },
		{ "density", "density" }, { "volume_cm3", "volume in water" }, { "conductivity", "heat conduction" }, { "grain_um", "grain size" } };
	std::vector<std::string> out;
	for (const chemdata::ValueClass c : chemdata::VALUE_CLASSES) {
		std::string line;
		for (const auto &[key, words] : ROW) {
			const chemdata::SourceEntry *e = sources.of("species.json/species/" + std::string(species) + "/" + key);
			if (e != nullptr && e->kind == c) {
				line += (line.empty() ? std::string(c == chemdata::ValueClass::Design ? "the game's choice" : chemdata::name_of(c)) + ": " : std::string(", ")) + words;
			}
		}
		if (!line.empty()) {
			out.push_back(std::move(line));
		}
	}
	return out;
}

} // namespace lab::provenance
