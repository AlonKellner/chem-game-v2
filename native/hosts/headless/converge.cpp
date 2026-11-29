// chem_tool converge SESSION [STEP_S...] (Stage 116; GAME_SPEC §3, the user's contract, 2026-11-29: "converged"): a
// session played at steps of each length given (1/60 s, a tenth, one, ten and sixty seconds as asked), every wait
// taken to its seconds exactly (its whole steps, then one of what is left), every other command's own steps at 1/60 s,
// and after each command what an instrument
// reads of each vessel (its temperature to 0.1 C, its pH to 0.01, its pressure to 0.1 kPa, its conductivity to 0.5 %,
// each substance's mass in each phase to 0.01 g) against the run at the first length: the largest difference, in the
// instrument's resolutions, and where. A length converges where every difference is under one resolution.
#include "lab/lab.hpp"

#include <nlohmann/json.hpp>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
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

struct Reading {
	double value = 0.0, resolution = 1.0; // a relative resolution where `relative`
	bool relative = false;
};
using Readings = std::map<std::string, Reading>; // "flask celsius", "flask water l g"

Readings readings_of(const lab::LabView &v) {
	Readings out;
	for (const lab::ItemView &i : v.items) {
		if (i.kind != "vessel" || i.place == "retired" || i.place == "supplies" || i.place == "trash") {
			continue;
		}
		out[i.id + " celsius"] = Reading{ i.celsius, 0.1 };
		if (i.ph) {
			out[i.id + " pH"] = Reading{ *i.ph, 0.01 };
		}
		if (i.us_cm) {
			out[i.id + " uS/cm"] = Reading{ *i.us_cm, 0.005, true };
		}
		out[i.id + " kPa"] = Reading{ i.pressure_kpa, 0.1 };
		std::map<std::string, double> grams;
		for (const lab::SubstanceView &s : i.contents) {
			if (!s.wall) {
				grams[s.species + " " + s.phase] += s.g;
			}
		}
		for (const auto &[k, g] : grams) {
			out[i.id + " " + k + " g"] = Reading{ g, 0.01 };
		}
	}
	return out;
}

struct Run {
	std::vector<Readings> after; // after each command
	int64_t steps = 0;
	double ms = 0.0;
	std::string failed;
};

Run play(const std::string &bench, const json &script, int64_t ticks) {
	Run run;
	std::string why;
	std::unique_ptr<lab::Lab> l = lab::Lab::open(bench, why);
	if (!l) {
		run.failed = "the bench: " + why;
		return run;
	}
	l->set_checking(false);
	const auto start = std::chrono::steady_clock::now();
	for (const json &c : script) {
		bool ok = true;
		if (c.value("do", "") == "wait") {
			// its seconds exactly: whole steps of the length, then one of what is left
			const auto total = static_cast<int64_t>(std::llround(c.value("seconds", 0.0) * lab::TICKS_PER_SECOND));
			l->set_step_ticks(ticks);
			ok = l->advance(total / ticks, why);
			if (ok && total % ticks != 0) {
				l->set_step_ticks(total % ticks);
				ok = l->advance(1, why);
			}
			l->set_step_ticks(ticks);
		} else {
			// a command's own steps (one that changes connections takes the lab to a step's end; a pour runs until its
			// volume has run) at 1/60 s in every run: the runs differ in their waits alone
			json bare = c;
			bare.erase("note");
			l->set_step_ticks(lab::STEP_TICKS);
			ok = l->command(bare.dump(), why);
		}
		if (!ok) {
			run.failed = c.dump() + ": " + why;
			break;
		}
		run.after.push_back(readings_of(l->view()));
	}
	run.ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
	run.steps = l->step();
	return run;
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
	if (!session.is_object() || !read_text(std::filesystem::path(argv[0]).parent_path() / session.value("bench", ""), bench)) {
		std::fprintf(stderr, "chem_tool: \"%s\" is not a session with a bench\n", argv[0]);
		return 2;
	}
	std::vector<double> lengths;
	for (int k = 1; k < argc; ++k) {
		lengths.push_back(std::atof(argv[k]));
	}
	if (lengths.empty()) {
		lengths = { 1.0 / 60.0, 0.1, 1.0, 10.0, 60.0 };
	}
	const json &script = session.at("script");
	std::printf("%s: %zu commands\n", argv[0], script.size());
	std::printf("%10s %9s %10s %12s  %s\n", "step s", "steps", "ms", "worst (res)", "where");
	Run first;
	for (size_t n = 0; n < lengths.size(); ++n) {
		const auto ticks = std::max<int64_t>(1, static_cast<int64_t>(std::llround(lengths[n] * lab::TICKS_PER_SECOND)));
		const Run run = play(bench, script, ticks);
		if (!run.failed.empty()) {
			std::printf("%10.4g  failed: %s\n", lengths[n], run.failed.c_str());
			continue;
		}
		if (const char *show = std::getenv("CHEM_CONVERGE_SHOW")) { // an item's every reading after each command, as the run left it
			for (size_t k = 0; k < run.after.size(); ++k) {
				for (const auto &[key, r] : run.after[k]) {
					if (key.rfind(std::string(show) + " ", 0) == 0) {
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
		double worst = 0.0;
		std::string where;
		for (size_t k = 0; k < run.after.size() && k < first.after.size(); ++k) {
			for (const auto &[key, ref] : first.after[k]) {
				const auto it = run.after[k].find(key);
				const double got = it != run.after[k].end() ? it->second.value : 0.0;
				const double res = ref.relative ? std::max(std::fabs(ref.value) * ref.resolution, 1e-9) : ref.resolution;
				const double d = std::fabs(got - ref.value) / res;
				if (d > worst) {
					worst = d;
					char buffer[256];
					std::snprintf(buffer, sizeof buffer, "command %zu (%s): %s %.6g, not %.6g", k, script[k].value("do", "").c_str(), key.c_str(), got, ref.value);
					where = buffer;
				}
			}
		}
		std::printf("%10.4g %9lld %10.1f %12.3g  %s\n", lengths[n], static_cast<long long>(run.steps), run.ms, worst, where.c_str());
	}
	return 0;
}
