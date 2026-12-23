// chem_tool glass-modes (GAME_SPEC §13.22, Stage 745): every glassware size's own modes, solved as a thin shell
// (lab/shell.hpp), written as data/glass_modes.json, or held to it.
//
//   glass-modes --write PATH   make the table and write it
//   glass-modes --check PATH   make it again and compare: each number within its printed precision (0: the same)
#include "lab/shell.hpp"

#include <nlohmann/json.hpp>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

namespace {

using json = nlohmann::json;

// every number of a and b alike within `tolerance` of its size, the rest the same
bool alike(const json &a, const json &b, double tolerance, std::string &where, const std::string &at) {
	if (a.is_number() && b.is_number()) {
		const double x = a.get<double>(), y = b.get<double>();
		if (std::abs(x - y) > tolerance * std::max({std::abs(x), std::abs(y), 1e-3})) {
			where = at + ": " + std::to_string(x) + " against " + std::to_string(y);
			return false;
		}
		return true;
	}
	if (a.type() != b.type() || a.size() != b.size()) {
		where = at + ": not the same shape";
		return false;
	}
	if (a.is_object()) {
		for (auto it = a.begin(); it != a.end(); ++it) {
			if (!b.contains(it.key()) || !alike(it.value(), b.at(it.key()), tolerance, where, at + "/" + it.key())) {
				where = where.empty() ? at + "/" + it.key() + ": missing" : where;
				return false;
			}
		}
		return true;
	}
	if (a.is_array()) {
		for (size_t i = 0; i < a.size(); ++i) {
			if (!alike(a[i], b[i], tolerance, where, at + "/" + std::to_string(i))) {
				return false;
			}
		}
		return true;
	}
	if (a != b) {
		where = at + ": differs";
		return false;
	}
	return true;
}

} // namespace

int glass_modes(int argc, char **argv) {
	if (argc != 2 || (std::strcmp(argv[0], "--write") != 0 && std::strcmp(argv[0], "--check") != 0)) {
		std::fprintf(stderr, "usage: chem_tool glass-modes --write PATH | --check PATH\n");
		return 2;
	}
	const std::string made = lab::shell::table_json();
	if (std::strcmp(argv[0], "--write") == 0) {
		std::ofstream out(argv[1], std::ios::binary);
		out << made;
		std::printf("glass-modes: %s written\n", argv[1]);
		return out ? 0 : 1;
	}
	std::ifstream in(argv[1], std::ios::binary);
	std::stringstream text;
	text << in.rdbuf();
	const json kept = json::parse(text.str(), nullptr, false), again = json::parse(made, nullptr, false);
	std::string where;
	// (the table's 5 significant figures: a platform's last bit moves none of them by more than a unit of the last)
	if (kept.is_discarded() || !alike(again, kept, 2e-4, where, "")) {
		std::fprintf(stderr, "glass-modes: %s is not the solver's table made again (%s): make it with chem_tool glass-modes --write %s\n", argv[1],
		             kept.is_discarded() ? "not JSON" : where.c_str(), argv[1]);
		return 1;
	}
	std::printf("glass-modes: %s is the solver's table\n", argv[1]);
	return 0;
}
