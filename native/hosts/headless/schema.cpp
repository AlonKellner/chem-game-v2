// chem_tool schema (Stage 143, GAME_SPEC §13.8): the formats an author writes, each as JSON Schema 2020-12, printed
// from the one description the loaders check against (lab/schema.hpp); and files checked against their format
#include "lab/declared.hpp"
#include "lab/lab.hpp"
#include "lab/schema.hpp"
#include "lab/tables.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

namespace {

// A format's file name in data/schema/: "chem-bench/2" -> "chem-bench-2.json"
std::string file_of(const std::string &format) {
	std::string out = format;
	for (char &c : out) {
		c = c == '/' ? '-' : c;
	}
	return out + ".json";
}

} // namespace

int schema(int argc, char **argv) {
	if (argc == 0) {
		for (const std::string &f : lab::schema::formats()) {
			std::printf("%s\n", f.c_str());
		}
		return 0;
	}
	if (std::strcmp(argv[0], "--write") == 0 && argc == 2) {
		for (const std::string &f : lab::schema::formats()) {
			const std::filesystem::path path = std::filesystem::path(argv[1]) / file_of(f);
			std::ofstream out(path, std::ios::binary);
			out << lab::schema::json_schema(f);
			if (!out) {
				std::fprintf(stderr, "chem_tool: cannot write %s\n", path.string().c_str());
				return 1;
			}
		}
		return 0;
	}
	if (std::strcmp(argv[0], "--check") == 0 && argc >= 3) {
		int status = 0;
		for (int n = 2; n < argc; ++n) {
			std::ifstream in(argv[n], std::ios::binary);
			std::ostringstream text;
			text << in.rdbuf();
			std::string why;
			if (!in || !lab::schema::check(text.str(), argv[1], why)) {
				std::fprintf(stderr, "%s: %s\n", argv[n], in ? why.c_str() : "cannot read it");
				status = 1;
			}
		}
		return status;
	}
	const std::string printed = lab::schema::json_schema(argv[0]);
	if (printed.empty() || argc != 1) {
		std::fprintf(stderr, "chem_tool: no format \"%s\" (chem_tool schema lists them)\n", argv[0]);
		return 2;
	}
	std::fputs(printed.c_str(), stdout);
	return 0;
}

// chem_tool state SAVE (Stage 177): a save loaded, saved again and loaded again, each to the same digest: a save the
// game exported (the debug panel's, user://saves/) checked by hand
int check_save(const char *path) {
	std::ifstream in(path);
	if (!in) {
		std::fprintf(stderr, "state: cannot read %s\n", path);
		return 2;
	}
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	std::string told;
	const auto lab = lab::Lab::load(text.str(), why, lab::builtin_tables(), &told);
	if (!lab) {
		std::printf("%s: refused: %s\n", path, why.c_str());
		return 1;
	}
	const std::string again = lab->save();
	const auto reloaded = lab::Lab::load(again, why);
	if (!reloaded) {
		std::printf("%s: saved again, refused: %s\n", path, why.c_str());
		return 1;
	}
	const bool same = reloaded->digest() == lab->digest() && reloaded->save() == again;
	const std::string format = nlohmann::json::parse(text.str()).value("format", "");
	std::printf("%s: %s at step %lld, digest %s; saved again as chem-save/2, %s\n", path, format.c_str(), static_cast<long long>(lab->step()), lab->digest().c_str(),
		same ? "the same lab" : "ANOTHER LAB");
	if (!told.empty()) { // (Stage 544)
		std::printf("%s: %s\n", path, told.c_str());
	}
	return same ? 0 : 1;
}

// chem_tool state (Stage 177, GAME_SPEC §18 D6): the lab's state as declared, as JSON (what tools/check_lab_state.py
// holds the structs' members to)
int state(int argc, char **argv) {
	if (argc > 0) {
		int worst = 0;
		for (int k = 0; k < argc; ++k) {
			worst = std::max(worst, check_save(argv[k]));
		}
		return worst;
	}
	nlohmann::json out = nlohmann::json::array();
	for (const lab::DeclaredField &f : lab::declared_state()) {
		out.push_back({ { "record", f.record }, { "key", f.key }, { "members", f.members }, { "digest", f.digest }, { "why", f.why }, { "stage", f.stage } });
	}
	std::printf("%s\n", out.dump(1, '\t').c_str());
	return 0;
}
