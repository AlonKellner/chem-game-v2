// chem_tool smell (docs/roadmap/SMELL.md step 4; Stage 684): the table of smells as the game reads it, a file beside the
// program (data/smell/table.json, under CC BY-NC 4.0) and never in it.
//
//   smell [--table FILE]              how many rows it holds; every gas and vapour of the tables with none, 1 if any
//   smell SPECIES|NAME... [--table FILE]   each one's words, threshold in air, pleasantness and look
//
// With no file there is nothing to smell: it says so, and that is no failure.
#include "lab/smells.hpp"
#include "lab/tables.hpp"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

int smell(int argc, char **argv) {
	std::string path = "data/smell/table.json";
	std::vector<std::string> asked;
	for (int i = 0; i < argc; ++i) {
		if (std::strcmp(argv[i], "--table") == 0 && i + 1 < argc) {
			path = argv[++i];
		} else if (argv[i][0] == '-') {
			std::fprintf(stderr, "usage: chem_tool smell [SPECIES|NAME...] [--table FILE]\n");
			return 2;
		} else {
			asked.emplace_back(argv[i]);
		}
	}
	std::ifstream in(path, std::ios::binary);
	if (!in) {
		std::printf("no table of smells (%s): nothing smells\n", path.c_str());
		return 0;
	}
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	const auto smells = lab::Smells::read(text.str(), why);
	if (smells == nullptr) {
		std::fprintf(stderr, "chem_tool smell: %s\n", why.c_str());
		return 2;
	}
	int wrong = 0;
	for (const std::string &name : asked) {
		const lab::Smell *s = smells->of_species(name);
		s = s != nullptr ? s : smells->named(name);
		if (s == nullptr) {
			std::printf("%s: %s\n", name.c_str(), smells->odourless(name) ? "odourless" : "no smell row: it shows no smell");
			wrong += smells->odourless(name) ? 0 : 1;
			continue;
		}
		std::printf("%s: %s; found in air from %.3g ppm%s; pleasantness %+.2f%s\n  look", s->id.c_str(), s->said().c_str(), s->threshold * 1e6,
				s->guessed() ? " (an estimate from its structure)" : "", s->pleasantness, s->irritant ? "; irritates" : "");
		for (const double v : s->look) {
			std::printf(" %.4g", v);
		}
		std::printf("\n");
	}
	if (asked.empty()) {
		std::printf("%zu smells and %zu odourless compounds, under %s\n", smells->rows().size(), smells->odourless_count(), smells->licence().c_str());
		for (const std::string &species : smells->without(lab::builtin_table())) {
			std::printf("  %s can be in the air and has no smell row: make smell-row ID=%s\n", species.c_str(), species.c_str());
			++wrong;
		}
	}
	return wrong == 0 ? 0 : 1;
}
