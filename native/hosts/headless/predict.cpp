// chem_tool predict (Stage 1391, GAME_SPEC §13.32): the calculator's prediction of two substances, headless, through the
// C API (cg_predict_start on its worker, then its result), printed as JSON with what it took
#include "chem_api.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

namespace {

bool read(const std::filesystem::path &path, std::string &text) {
	std::ifstream in(path, std::ios::binary);
	if (!in) {
		return false;
	}
	std::ostringstream out;
	out << in.rdbuf();
	text = out.str();
	return true;
}

std::string quoted(const char *s) {
	std::string out = "\"";
	for (const char *c = s; *c != '\0'; ++c) {
		if (*c == '"' || *c == '\\') {
			out += '\\';
		}
		out += *c;
	}
	return out + "\"";
}

int usage() {
	std::fprintf(stderr, "usage: chem_tool predict A B [--T C] [--mol-a MOL] [--mol-b MOL] [--water G] [--seconds S] [--add acid|base] [--add-mol MOL] [--data DIR]\n"
						 "  what the bench does with two substances (species ids), in a hidden test tube (as given: 25 C, 0.1 mol of each in 1 kg of\n"
						 "  water, 10 lab minutes); --data: the data whose sources.json names each number's source (data)\n");
	return 2;
}

} // namespace

int predict(int argc, char **argv) {
	if (argc < 2 || argv[0][0] == '-' || argv[1][0] == '-') {
		return usage();
	}
	std::string ask = "{\"a\": " + quoted(argv[0]) + ", \"b\": " + quoted(argv[1]);
	std::filesystem::path data = "data";
	for (int i = 2; i < argc; i += 2) { // (each option and its value)
		const char *key = nullptr;
		if (std::strcmp(argv[i], "--T") == 0) {
			key = "celsius";
		} else if (std::strcmp(argv[i], "--mol-a") == 0) {
			key = "mol_a";
		} else if (std::strcmp(argv[i], "--mol-b") == 0) {
			key = "mol_b";
		} else if (std::strcmp(argv[i], "--water") == 0) {
			key = "water_g";
		} else if (std::strcmp(argv[i], "--seconds") == 0) {
			key = "seconds";
		} else if (std::strcmp(argv[i], "--add-mol") == 0) {
			key = "add_mol";
		}
		if (i + 1 >= argc) {
			return usage();
		}
		if (key != nullptr) {
			char *end = nullptr;
			const double v = std::strtod(argv[i + 1], &end);
			if (end == argv[i + 1] || *end != '\0') {
				return usage();
			}
			char text[40];
			std::snprintf(text, sizeof text, "%.17g", v);
			ask += ", \"" + std::string(key) + "\": " + text;
		} else if (std::strcmp(argv[i], "--add") == 0) {
			ask += ", \"add\": " + quoted(argv[i + 1]);
		} else if (std::strcmp(argv[i], "--data") == 0) {
			data = argv[i + 1];
		} else {
			return usage();
		}
	}
	ask += "}";
	std::string sources;
	const bool have_sources = read(data / "sources.json", sources);
	cg_prediction *p = cg_predict_start(ask.c_str(), nullptr, nullptr, have_sources ? sources.c_str() : nullptr);
	if (p == nullptr) {
		std::fprintf(stderr, "chem_tool predict: %s\n", cg_last_error());
		return 2;
	}
	const char *result = cg_predict_result(p);
	if (result == nullptr) {
		std::fprintf(stderr, "chem_tool predict: %s\n", cg_last_error());
		cg_predict_free(p);
		return 1;
	}
	std::printf("%s\n", result);
	std::fprintf(stderr, "chem_tool predict: %.1f ms on its worker%s\n", cg_predict_ms(p), have_sources ? "" : " (no sources.json: paths alone)");
	cg_predict_free(p);
	return 0;
}
