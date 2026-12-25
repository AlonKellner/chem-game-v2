// chem_tool gestures (Stage 1438, GAME_SPEC §13.21; docs/TDD_1438_EVERY_GESTURE.md): the gestures' scripts played, and
// what of the screen no row has.
#include "lab/a11y.hpp"
#include "lab/gestures.hpp"
#include "lab/lab.hpp"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::optional<std::string> read(const std::filesystem::path &path) {
	std::ifstream in(path, std::ios::binary);
	if (!in) {
		return std::nullopt;
	}
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

} // namespace

// gestures [ID...] [--data DIR] [--say] [--at EXPERIMENT --script FILE]
// exit 0: every script asked did its gesture (and, all asked, the list is whole); 1: one did not; 2: nothing could be played
int gestures(int argc, char **argv) {
	std::filesystem::path data = std::filesystem::path(CHEM_REPO_ROOT) / "data";
	std::set<std::string> asked;
	std::string at, script_file;
	bool say = false, good = true;
	for (int i = 0; i < argc && good; ++i) {
		const auto value = [&](auto &into) {
			good = i + 1 < argc;
			if (good) {
				into = argv[++i];
			}
		};
		if (std::strcmp(argv[i], "--data") == 0) {
			value(data);
		} else if (std::strcmp(argv[i], "--at") == 0) {
			value(at);
		} else if (std::strcmp(argv[i], "--script") == 0) {
			value(script_file);
		} else if (std::strcmp(argv[i], "--say") == 0) {
			say = true;
		} else if (argv[i][0] != '-') {
			asked.insert(argv[i]);
		} else {
			good = false;
		}
	}
	if (!good || at.empty() != script_file.empty()) {
		std::fprintf(stderr, "usage: chem_tool gestures [ID...] [--data DIR] [--say] [--at EXPERIMENT --script FILE]\n");
		return 2;
	}
	const auto file = [&](const std::string &path) { return read(data / path); };
	const auto played = [&](const std::string &id, const std::string &where, const std::optional<std::string> &script, const std::vector<std::string> &marks, std::set<std::string> &families) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::gestures::open(where, file, why);
		if (!ui || !script) {
			std::printf("%s: %s\n", id.c_str(), ui ? "no script" : why.c_str());
			return false;
		}
		lab::HandPlayer player(std::move(ui), {}, "chem_tool gestures");
		const lab::gestures::Played p = lab::gestures::play(player, *script, marks);
		families.insert(p.families.begin(), p.families.end());
		if (say) {
			std::printf("%s\n", p.told.c_str());
			for (const lab::a11y::Element &e : player.ui().elements()) { // (what a script may name, <item:flask>)
				std::printf("  <%s> %s%s%s\n", e.name.c_str(), e.label.c_str(), e.value.empty() ? "" : ", ", e.value.c_str());
			}
		}
		std::string did;
		for (const std::string &m : p.marks) {
			did += (did.empty() ? "" : ", ") + m;
		}
		std::printf("%s: %s (%s)\n", id.c_str(), p.ok ? "done" : p.why.c_str(), did.c_str());
		std::fflush(stdout);
		return p.ok;
	};
	std::set<std::string> families;
	if (!at.empty()) {
		return played(script_file, at, read(script_file), {}, families) ? 0 : 1;
	}
	std::string why;
	const std::optional<std::string> text = file("gestures.json");
	const std::optional<lab::gestures::List> list = text ? lab::gestures::read(*text, why) : std::nullopt;
	if (!list) {
		std::fprintf(stderr, "chem_tool gestures: %s\n", text ? why.c_str() : "no gestures.json");
		return 2;
	}
	bool ok = true;
	for (const lab::gestures::Row &row : list->rows) {
		if (asked.empty() || asked.count(row.id) != 0) {
			ok = played(row.id, row.at, file("gestures/" + row.id + ".txt"), row.marks, families) && ok;
			asked.erase(row.id);
			if (asked.empty() && argc > 0 && argv[0][0] != '-') {
				return ok ? 0 : 1;
			}
		}
	}
	for (const std::string &line : lab::gestures::unlisted(*list, lab::command_names(), families)) {
		std::printf("%s\n", line.c_str());
		ok = false;
	}
	return ok ? 0 : 1;
}
