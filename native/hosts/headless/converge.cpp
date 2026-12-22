// chem_tool converge SESSION [STEP_S...] (Stage 116; GAME_SPEC §3, the user's contract, 2026-11-29: "converged"): a
// session played at steps of each length given (by default 1/60 s, a tenth, one, ten and sixty seconds), every wait
// taken to its seconds exactly, every other command's own steps at 1/60 s, and after each command what an instrument
// reads of each vessel against the run at the first length (lab/converge.hpp): the largest difference, in the
// instruments' resolutions, and where. A length of 0: the lab's guided steps (Stage 117; its limits, for calibration,
// CHEM_GUIDE_K, CHEM_GUIDE_HIDDEN_K, CHEM_GUIDE_SHARE, CHEM_GUIDE_HIDDEN_SHARE). CHEM_CONVERGE_SHOW=<item> prints that item's every reading in each run (Stage 690: "*", every item's).
#include "lab/converge.hpp"

#include <nlohmann/json.hpp>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

using json = nlohmann::json;

bool read_text(const std::filesystem::path &path, std::string &text) {
	std::ifstream in(path);
	if (!in) {
		return false;
	}
	std::ostringstream out;
	out << in.rdbuf();
	text = out.str();
	return true;
}

} // namespace

int converge(int argc, char **argv) {
	if (argc < 1) {
		std::fprintf(stderr, "usage: chem_tool converge SESSION [STEP_SECONDS...]\n");
		return 2;
	}
	std::string text, bench;
	if (!read_text(argv[0], text)) {
		std::fprintf(stderr, "chem_tool: cannot read \"%s\"\n", argv[0]);
		return 2;
	}
	const json session = json::parse(text, nullptr, false);
	if (!session.is_object() || !session.contains("script") || !read_text(std::filesystem::path(argv[0]).parent_path() / session.value("bench", ""), bench)) {
		std::fprintf(stderr, "chem_tool: \"%s\" is not a session with a bench\n", argv[0]);
		return 2;
	}
	std::vector<double> lengths;
	for (int k = 1; k < argc; ++k) {
		// (Stage 132) a length as a number or a fraction ("1/120": atof alone read it as 1 s)
		const char *slash = std::strchr(argv[k], '/');
		lengths.push_back(slash != nullptr ? std::atof(argv[k]) / std::atof(slash + 1) : std::atof(argv[k]));
	}
	if (lengths.empty()) {
		lengths = { 1.0 / 60.0, 0.1, 1.0, 10.0, 60.0 };
	}
	const std::string script = session.at("script").dump();
	std::printf("%s: %zu commands\n", argv[0], session.at("script").size());
	std::printf("%10s %9s %10s %12s  %s\n", "step s", "steps", "ms", "worst (res)", "where");
	lab::ConvergeRun first;
	for (size_t n = 0; n < lengths.size(); ++n) {
		// (Stage 117) a length of 0: the lab's own guided steps
		const auto ticks = lengths[n] > 0.0 ? std::max<int64_t>(1, static_cast<int64_t>(std::llround(lengths[n] * lab::TICKS_PER_SECOND))) : 0;
		// (Stage 117) the guide's limits, for calibration: CHEM_GUIDE_K, CHEM_GUIDE_HIDDEN_K, CHEM_GUIDE_SHARE, CHEM_GUIDE_HIDDEN_SHARE
		const auto env = [](const char *name, double fallback) {
			const char *v = std::getenv(name);
			return v != nullptr ? std::atof(v) : fallback;
		};
		const lab::ConvergeRun run = lab::converge_play(bench, script, ticks, [&](lab::Lab &l) {
			l.set_guide_limits(env("CHEM_GUIDE_K", 0.5), env("CHEM_GUIDE_HIDDEN_K", 0.03), env("CHEM_GUIDE_SHARE", 0.02), env("CHEM_GUIDE_HIDDEN_SHARE", 0.01),
					env("CHEM_GUIDE_HIDDEN_J", -1.0), env("CHEM_GUIDE_APART", -1.0)); // (Stage 132; Stage 161)
		});
		if (!run.failed.empty()) {
			std::printf("%10.4g  failed: %s\n", lengths[n], run.failed.c_str());
			continue;
		}
		if (const char *show = std::getenv("CHEM_CONVERGE_SHOW")) {
			for (size_t k = 0; k < run.after.size(); ++k) {
				for (const auto &[key, r] : run.after[k]) {
					if (std::strcmp(show, "*") == 0 || key.rfind(std::string(show) + " ", 0) == 0) { // (Stage 690: "*", every item's)
						std::printf("    %8.4g  command %zu  %-40s %.9g\n", lengths[n], k, key.c_str(), r.value);
					}
				}
			}
		}
		if (n == 0) {
			first = run;
			std::printf("%10.4g %9lld %10.1f %12s\n", lengths[n], static_cast<long long>(run.steps), run.ms, "reference");
			continue;
		}
		const lab::ConvergeDifference d = lab::converge_compare(first, run, script);
		std::printf("%10.4g %9lld %10.1f %12.3g  %s\n", lengths[n], static_cast<long long>(run.steps), run.ms, d.worst, d.where.c_str());
	}
	return 0;
}
