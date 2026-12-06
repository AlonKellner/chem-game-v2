// chem_tool levels (Stage 236, GAME_SPEC §13.12, §18 D19; docs/TDD_236_LEVEL_IDENTITY.md): each level of a catalogue,
// its id, its identity and its title
#include "lab/level.hpp"
#include "lab/limits.hpp"

#include <nlohmann/json.hpp>

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>

namespace {

std::optional<std::string> text_of(const std::filesystem::path &path) {
	std::ifstream in(path, std::ios::binary);
	if (!in) {
		return std::nullopt;
	}
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

} // namespace

// chem_tool levels [--data DIR]: a line a level of DIR's catalogue (data/ where none is given), "ID SHA256 TITLE", its
// identity made as the game makes it (its bench as played: the entry's rules and seed joined; its tutorial); a scene
// has none. Exit 0, 1 where an entry's files do not make a level, 2 where the catalogue cannot be read
int levels(int argc, char **argv) {
	std::filesystem::path data = "data";
	for (int i = 0; i < argc; ++i) {
		if (std::strcmp(argv[i], "--data") == 0 && i + 1 < argc) {
			data = argv[++i];
		} else {
			std::fprintf(stderr, "usage: chem_tool levels [--data DIR]\n");
			return 2;
		}
	}
	const std::optional<std::string> catalogue = text_of(data / "experiments.json");
	const nlohmann::json c = catalogue ? nlohmann::json::parse(*catalogue, nullptr, false) : nlohmann::json();
	if (!c.is_object() || !c.contains("experiments") || !c.at("experiments").is_array()) {
		std::fprintf(stderr, "chem_tool levels: %s is not a catalogue\n", (data / "experiments.json").string().c_str());
		return 2;
	}
	int status = 0;
	for (const nlohmann::json &e : c.at("experiments")) {
		const std::string id = e.value("id", std::string());
		if (e.contains("scene")) {
			continue;
		}
		std::string files[2];
		bool read = true;
		for (int k = 0; k < 2; ++k) {
			const char *key = k == 0 ? "bench" : "tutorial";
			if (!e.contains(key) || e.at(key).is_null()) {
				continue;
			}
			if (e.at(key).is_object()) {
				files[k] = e.at(key).dump();
			} else if (const std::optional<std::string> t = e.at(key).is_string() ? text_of(data / e.at(key).get<std::string>()) : std::nullopt) {
				files[k] = *t;
			} else {
				read = false;
			}
		}
		std::string why;
		const std::string bench = read ? lab::entry_bench(e, files[0], files[1], why) : std::string();
		const std::string sha = bench.empty() ? std::string() : lab::level_sha256(bench, files[1]);
		if (sha.empty()) {
			std::fprintf(stderr, "chem_tool levels: %s: %s\n", id.c_str(), read ? (why.empty() ? "not JSON" : why.c_str()) : "a file cannot be read");
			status = 1;
			continue;
		}
		std::printf("%s %s %s\n", id.c_str(), sha.c_str(), e.value("title", std::string()).c_str());
	}
	return status;
}
