// chem_tool pack (Stage 245, GAME_SPEC §13.15, §18 D24; docs/TDD_245_PACKS.md): a level pack made from a catalogue's
// folder, and a pack read as the game reads it
#include "lab/lab.hpp"
#include "lab/level.hpp"
#include "lab/limits.hpp"
#include "lab/pack.hpp"
#include "lab/tutorial.hpp"

#include <nlohmann/json.hpp>

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::optional<std::string> file_text(const std::filesystem::path &path) {
	std::ifstream in(path, std::ios::binary);
	if (!in) {
		return std::nullopt;
	}
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

int usage() {
	std::fprintf(stderr, "usage: chem_tool pack make DIR NAME [ID ...] | chem_tool pack check FILE.zip\n");
	return 2;
}

// chem_tool pack make DIR NAME [ID ...]: NAME.zip in the working folder, of DIR's catalogue's levels (every one, or those
// named), each with its bench and tutorial as DIR holds them
int make(int argc, char **argv) {
	if (argc < 2) {
		return usage();
	}
	const std::filesystem::path dir = argv[0];
	const std::string name = argv[1];
	const std::vector<std::string> ids(argv + 2, argv + argc);
	const std::optional<std::string> text = file_text(dir / "experiments.json");
	const nlohmann::json catalogue = text ? nlohmann::json::parse(*text, nullptr, false) : nlohmann::json();
	if (!catalogue.is_object() || !catalogue.contains("experiments") || !catalogue.at("experiments").is_array()) {
		std::fprintf(stderr, "chem_tool pack: %s is not a catalogue\n", (dir / "experiments.json").string().c_str());
		return 2;
	}
	std::vector<lab::PackLevel> levels;
	for (const nlohmann::json &e : catalogue.at("experiments")) {
		const std::string id = e.value("id", std::string());
		if (e.contains("scene") || (!ids.empty() && std::find(ids.begin(), ids.end(), id) == ids.end())) {
			continue;
		}
		lab::PackLevel l;
		l.entry = e;
		for (const char *key : { "bench", "tutorial" }) {
			std::string &into = std::strcmp(key, "bench") == 0 ? l.bench : l.tutorial;
			if (!e.contains(key) || e.at(key).is_null()) {
				continue;
			}
			if (e.at(key).is_object()) {
				into = e.at(key).dump();
			} else if (const std::optional<std::string> t = e.at(key).is_string() ? file_text(dir / e.at(key).get<std::string>()) : std::nullopt) {
				into = *t;
			} else {
				std::fprintf(stderr, "chem_tool pack: %s: its %s cannot be read\n", id.c_str(), key);
				return 1;
			}
		}
		levels.push_back(std::move(l));
	}
	if (!ids.empty() && levels.size() != ids.size()) {
		std::fprintf(stderr, "chem_tool pack: the catalogue has %zu of the %zu levels named\n", levels.size(), ids.size());
		return 1;
	}
	std::string bytes, why;
	if (!lab::pack_name_ok(name) || !lab::make_pack(levels, bytes, why)) {
		std::fprintf(stderr, "chem_tool pack: %s\n", lab::pack_name_ok(name) ? why.c_str() : "a pack's name: letters, digits, _ and -, at most forty");
		return 1;
	}
	std::ofstream out(name + ".zip", std::ios::binary);
	out << bytes;
	if (!out) {
		std::fprintf(stderr, "chem_tool pack: %s.zip cannot be written\n", name.c_str());
		return 1;
	}
	std::printf("%s.zip: %zu levels, %zu bytes\n", name.c_str(), levels.size(), bytes.size());
	return 0;
}

// chem_tool pack check FILE.zip: read as the game reads it, each level opened; a line a level, "ID SHA256 TITLE" (its id
// in the game), then its replays. Exit 1 where it is refused
int check(const std::filesystem::path &file) {
	const std::optional<std::string> bytes = file_text(file);
	if (!bytes) {
		std::fprintf(stderr, "chem_tool pack: %s cannot be read\n", file.string().c_str());
		return 2;
	}
	lab::Pack p;
	std::string why;
	if (!lab::read_pack(file.stem().string(), *bytes, p, why)) {
		std::fprintf(stderr, "chem_tool pack: %s\n", why.c_str());
		return 1;
	}
	for (const nlohmann::json &e : p.catalogue.at("experiments")) {
		const std::string id = e.value("id", std::string());
		if (e.contains("scene")) {
			continue;
		}
		const auto file_of = [&](const char *key) -> std::string {
			if (!e.contains(key) || e.at(key).is_null()) {
				return std::string();
			}
			return e.at(key).is_object() ? e.at(key).dump() : p.files.at(e.at(key).get<std::string>());
		};
		const std::string tutorial = file_of("tutorial");
		const std::string bench = lab::entry_bench(e, file_of("bench"), tutorial, why);
		std::unique_ptr<lab::Lab> opened = bench.empty() ? nullptr : lab::Lab::open(bench, why);
		if (!opened || (!tutorial.empty() && !lab::Tutorial::open(tutorial, opened->view(), why))) {
			std::fprintf(stderr, "chem_tool pack: %s.zip: %s: %s\n", p.name.c_str(), id.c_str(), why.c_str());
			return 1;
		}
		std::printf("%s %s %s\n", lab::pack_id(p.name, id).c_str(), lab::level_sha256(bench, tutorial).c_str(), e.value("title", std::string()).c_str());
	}
	for (const std::string &r : p.replays) {
		std::printf("replay %s\n", r.c_str());
	}
	return 0;
}

} // namespace

int pack(int argc, char **argv) {
	if (argc >= 1 && std::strcmp(argv[0], "make") == 0) {
		return make(argc - 1, argv + 1);
	}
	if (argc == 2 && std::strcmp(argv[0], "check") == 0) {
		return check(argv[1]);
	}
	return usage();
}
