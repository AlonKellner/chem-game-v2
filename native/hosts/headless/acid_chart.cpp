// chem_tool acid-chart (GAME_SPEC §13.30, Stage 1368): the notebook's acid chart made from the engine's own equilibria
// (lab/acid_chart.hpp), written as data/acid_chart.json, or held to it (AB1).
//
//   acid-chart --write PATH   make the chart and write it
//   acid-chart --check PATH   make it again and compare: each pKa within 0.01 (AB1)
//   acid-chart --print        the chart made, as the file would hold it
#include "lab/acid_chart.hpp"
#include "lab/tables.hpp"

#include "chem/species.hpp"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

int acid_chart(int argc, char **argv) {
	const bool print = argc == 1 && std::strcmp(argv[0], "--print") == 0;
	if (!print && (argc != 2 || (std::strcmp(argv[0], "--write") != 0 && std::strcmp(argv[0], "--check") != 0))) {
		std::fprintf(stderr, "usage: chem_tool acid-chart --write PATH | --check PATH | --print\n");
		return 2;
	}
	lab::AcidChart made;
	std::string why;
	if (!lab::make_acid_chart(lab::builtin_table(), chem::builtin_reactions(), lab::builtin_acid_constants(), made, why)) {
		std::fprintf(stderr, "acid-chart: %s\n", why.c_str());
		return 1;
	}
	const std::string text = lab::acid_chart_json(made);
	if (print) {
		std::fputs(text.c_str(), stdout);
		return 0;
	}
	if (std::strcmp(argv[0], "--write") == 0) {
		std::ofstream out(argv[1], std::ios::binary);
		out << text;
		std::printf("acid-chart: %s written (%zu rows)\n", argv[1], made.rows.size());
		return out ? 0 : 1;
	}
	std::ifstream in(argv[1], std::ios::binary);
	std::stringstream kept;
	kept << in.rdbuf();
	lab::AcidChart file;
	if (!lab::parse_acid_chart(kept.str(), file, why)) {
		std::fprintf(stderr, "acid-chart: %s: %s\n", argv[1], why.c_str());
		return 1;
	}
	if (const std::string ab1 = lab::check_AB1(file, made); !ab1.empty()) {
		std::fprintf(stderr, "acid-chart: %s is not the engine's chart made again (%s): make it with chem_tool acid-chart --write %s\n", argv[1], ab1.c_str(), argv[1]);
		return 1;
	}
	std::printf("acid-chart: %s is the engine's chart (%zu rows)\n", argv[1], file.rows.size());
	return 0;
}
