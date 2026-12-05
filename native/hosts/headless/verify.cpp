// chem_tool verify (Stage 199, GAME_SPEC §13.7, Verified by playing; docs/TDD_199_VERIFY.md): the catalogue's
// experiments verified by playing them (lab/verify.hpp).
#include "lab/verify.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::optional<std::string> read_file(const std::filesystem::path &path) {
	std::ifstream in(path, std::ios::binary);
	if (!in) {
		return std::nullopt;
	}
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

} // namespace

// verify [ID...] [--catalogue FILE] [--modes strict,person,free | --static] [--wait S] [--json]: each experiment named (all of
// the catalogue's without one) verified; a line each, or the result as JSON. 0: every one passed; 1: one failed; 2: the
// catalogue or the arguments refused.
int verify(int argc, char **argv) {
	std::string catalogue_path = "data/experiments.json";
	std::vector<std::string> ids;
	lab::VerifyOptions options;
	bool as_json = false;
	for (int i = 0; i < argc; ++i) {
		if (std::strcmp(argv[i], "--catalogue") == 0 && i + 1 < argc) {
			catalogue_path = argv[++i];
		} else if (std::strcmp(argv[i], "--modes") == 0 && i + 1 < argc) {
			options.modes.clear();
			std::stringstream list(argv[++i]);
			for (std::string mode; std::getline(list, mode, ',');) {
				if (mode == "strict") {
					options.modes.push_back(lab::VerifyMode::Strict);
				} else if (mode == "person") {
					options.modes.push_back(lab::VerifyMode::Person);
				} else if (mode == "free") {
					options.modes.push_back(lab::VerifyMode::Free);
				} else {
					std::fprintf(stderr, "chem_tool verify: a mode is strict, person or free, not \"%s\"\n", mode.c_str());
					return 2;
				}
			}
		} else if (std::strcmp(argv[i], "--wait") == 0 && i + 1 < argc) {
			options.wait_s = std::atof(argv[++i]);
		} else if (std::strcmp(argv[i], "--static") == 0) {
			options.modes.clear(); // (its files checked and opened, nothing played)
		} else if (std::strcmp(argv[i], "--json") == 0) {
			as_json = true;
		} else if (argv[i][0] == '-') {
			std::fprintf(stderr, "chem_tool verify: no option %s\n", argv[i]);
			return 2;
		} else {
			ids.emplace_back(argv[i]);
		}
	}
	const std::optional<std::string> catalogue = read_file(catalogue_path);
	if (!catalogue) {
		std::fprintf(stderr, "chem_tool verify: cannot read the catalogue %s\n", catalogue_path.c_str());
		return 2;
	}
	const std::filesystem::path dir = std::filesystem::path(catalogue_path).parent_path();
	std::vector<lab::Verified> verified;
	std::string why;
	if (!lab::verify(*catalogue, [&](const std::string &path) { return read_file(dir / path); }, ids, options, verified, why)) {
		std::fprintf(stderr, "chem_tool verify: %s\n", why.c_str());
		return 2;
	}
	bool ok = true;
	if (as_json) {
		std::printf("%s\n", lab::verified_json(verified).c_str());
	}
	for (const lab::Verified &v : verified) {
		ok = ok && v.ok;
		if (as_json) {
			continue;
		}
		std::printf("%-6s %s", v.ok ? "ok" : "FAILED", v.id.c_str());
		if (v.runs.empty() && v.problems.empty()) {
			std::printf("  (opened; no tutorial to play)");
		}
		for (const lab::VerifyRun &r : v.runs) {
			std::printf("  %s: %s, %d gestures, %.0f s", lab::verify_mode_name(r.mode), r.ok ? "ok" : "failed", r.gestures, r.seconds);
		}
		std::printf("\n");
		for (const std::string &p : v.problems) {
			std::printf("         %s\n", p.c_str());
		}
		for (const lab::VerifyRun &r : v.runs) {
			if (!r.ok) {
				std::printf("         %s: %s\n", lab::verify_mode_name(r.mode), r.why.c_str());
			}
		}
		std::fflush(stdout);
	}
	return ok ? 0 : 1;
}
