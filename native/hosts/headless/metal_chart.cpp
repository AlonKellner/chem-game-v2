// chem_tool metal-chart (GAME_SPEC §13.29, Stage 1173): the notebook's metal chart made by the engine's own speciation
// (lab/metal_chart.hpp), written as data/metal_chart.json, or held to it (MC1).
//
//   metal-chart --write PATH   make the chart and write it
//   metal-chart --check PATH   make it again and compare: each edge within 0.01 pH (MC1)
//   metal-chart --print        the chart made, as the file would hold it
#include "lab/metal_chart.hpp"
#include "lab/tables.hpp"

#include "chem/species.hpp"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

int metal_chart(int argc, char **argv) {
	const bool print = argc == 1 && std::strcmp(argv[0], "--print") == 0;
	if (!print && (argc != 2 || (std::strcmp(argv[0], "--write") != 0 && std::strcmp(argv[0], "--check") != 0))) {
		std::fprintf(stderr, "usage: chem_tool metal-chart --write PATH | --check PATH | --print\n");
		return 2;
	}
	lab::MetalChart made;
	std::string why;
	if (!lab::make_metal_chart(lab::builtin_table(), chem::builtin_reactions(), made, why)) {
		std::fprintf(stderr, "metal-chart: %s\n", why.c_str());
		return 1;
	}
	const std::string text = lab::metal_chart_json(made);
	if (print) {
		std::fputs(text.c_str(), stdout);
		return 0;
	}
	if (std::strcmp(argv[0], "--write") == 0) {
		std::ofstream out(argv[1], std::ios::binary);
		out << text;
		std::printf("metal-chart: %s written (%zu rows)\n", argv[1], made.rows.size());
		return out ? 0 : 1;
	}
	std::ifstream in(argv[1], std::ios::binary);
	std::stringstream kept;
	kept << in.rdbuf();
	lab::MetalChart file;
	if (!lab::parse_metal_chart(kept.str(), file, why)) {
		std::fprintf(stderr, "metal-chart: %s: %s\n", argv[1], why.c_str());
		return 1;
	}
	if (const std::string mc1 = lab::check_MC1(file, made); !mc1.empty()) {
		std::fprintf(stderr, "metal-chart: %s is not the engine's chart made again (%s): make it with chem_tool metal-chart --write %s\n", argv[1], mc1.c_str(), argv[1]);
		return 1;
	}
	std::printf("metal-chart: %s is the engine's chart (%zu rows)\n", argv[1], file.rows.size());
	return 0;
}
