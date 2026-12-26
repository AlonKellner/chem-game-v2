// chem_tool structures (GAME_SPEC §13.26, Stage 1423): each substance's structure picture laid out from its SMILES
// (lab/structures.hpp: data/species.json's smiles, then data/structures.json's PubChem ones), written as
// data/structure_pictures.json, or held to it (the ctest structures_drift; ST1 on every picture).
//
//   structures --write PATH [--data DIR]   lay every picture out and write them
//   structures --check PATH [--data DIR]   lay them out again: the file is what they make, byte for byte
//   structures --print [--data DIR]        the pictures made, as the file would hold them
#include "lab/structures.hpp"
#include "lab/tables.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

namespace {

bool slurp(const std::string &path, std::string &out) {
	std::ifstream in(path, std::ios::binary);
	if (!in) {
		return false;
	}
	std::stringstream s;
	s << in.rdbuf();
	out = s.str();
	return true;
}

} // namespace

int structures(int argc, char **argv) {
	std::string mode, path, data = "data";
	for (int i = 0; i < argc; ++i) {
		const std::string a = argv[i];
		if ((a == "--write" || a == "--check") && i + 1 < argc) {
			mode = a;
			path = argv[++i];
		} else if (a == "--print") {
			mode = a;
		} else if (a == "--data" && i + 1 < argc) {
			data = argv[++i];
		} else {
			mode.clear();
			break;
		}
	}
	if (mode.empty()) {
		std::fprintf(stderr, "usage: chem_tool structures --write PATH | --check PATH | --print [--data DIR]\n");
		return 2;
	}
	std::string species, rows;
	if (!slurp(data + "/species.json", species) || !slurp(data + "/structures.json", rows)) {
		std::fprintf(stderr, "structures: %s/species.json or %s/structures.json is not there\n", data.c_str(), data.c_str());
		return 1;
	}
	std::vector<lab::structures::Picture> made;
	std::string why;
	if (!lab::structures::make_pictures(species, rows, lab::builtin_table(), made, why)) {
		std::fprintf(stderr, "structures: %s\n", why.c_str());
		return 1;
	}
	const std::string text = lab::structures::pictures_json(made);
	if (mode == "--print") {
		std::fputs(text.c_str(), stdout);
		return 0;
	}
	if (mode == "--write") {
		std::ofstream out(path, std::ios::binary);
		out << text;
		std::printf("structures: %s written (%zu pictures)\n", path.c_str(), made.size());
		return out ? 0 : 1;
	}
	std::string kept;
	if (!slurp(path, kept)) {
		std::fprintf(stderr, "structures: %s is not there\n", path.c_str());
		return 1;
	}
	if (kept != text) {
		size_t at = 0;
		while (at < kept.size() && at < text.size() && kept[at] == text[at]) {
			++at;
		}
		const size_t line = static_cast<size_t>(std::count(kept.begin(), kept.begin() + static_cast<long>(at), '\n')) + 1;
		std::fprintf(stderr, "structures: %s is not the layout made again (from line %zu): make it with chem_tool structures --write %s\n", path.c_str(), line, path.c_str());
		return 1;
	}
	std::printf("structures: %s is the layout made again (%zu pictures)\n", path.c_str(), made.size());
	return 0;
}
