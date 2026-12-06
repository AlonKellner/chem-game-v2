// chem_tool verify (Stage 199, GAME_SPEC §13.7, Verified by playing; docs/TDD_199_VERIFY.md): the catalogue's
// experiments verified by playing them (lab/verify.hpp).
#include "lab/limits.hpp"
#include "lab/times.hpp"
#include "lab/verify.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <map>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>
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

// verify [ID...] [--catalogue FILE] [--modes strict,person,free | --static] [--unknowns] [--record DIR | --check DIR] [--wait S]
// [--json]: each experiment named (all of the catalogue's without one) verified; (Stage 203) --unknowns: its unknowns swept, each point
// played strict (alone, unless --modes is given too); (Stage 204) --record DIR: the strict run's golden record written
// (DIR/ID.jsonl, DIR/ID.readings.jsonl), one kept held to first and replaced where a reading moved beyond its
// resolution only with --approved; --check DIR: held to it. A line each, or the result as JSON. 0: every one
// passed (and its record the same, digest for digest); 3: a record's digest moved, every reading within its resolution;
// 1: one failed, or a reading moved beyond its resolution; 2: the catalogue or the arguments refused.
// (Stage 214, GAME_SPEC §13.10) a student's seed, as a per-student bench draws it: the instructor's side
// (Stage 229) `--group`: a group's seed, as a per-group bench draws it (the third name the group's)
int student_seed(int argc, char **argv) {
	std::vector<const char *> names;
	bool group = false;
	for (int i = 0; i < argc; ++i) {
		if (std::strcmp(argv[i], "--group") == 0) {
			group = true;
		} else {
			names.push_back(argv[i]);
		}
	}
	if (names.size() != 3) {
		std::fprintf(stderr, "chem_tool seed COURSE ASSIGNMENT STUDENT | seed COURSE ASSIGNMENT GROUP --group\n");
		return 2;
	}
	const uint64_t seed = group ? lab::group_seed(names[0], names[1], names[2]) : lab::student_seed(names[0], names[1], names[2]);
	std::printf("%llu\n", static_cast<unsigned long long>(seed));
	return 0;
}

int verify(int argc, char **argv) {
	std::string catalogue_path = "data/experiments.json";
	std::vector<std::string> ids;
	lab::VerifyOptions options;
	bool as_json = false, modes_given = false;
	std::string record_dir, check_dir;
	std::string times_file, times_check; // (Stage 229)
	bool approved = false;
	for (int i = 0; i < argc; ++i) {
		if (std::strcmp(argv[i], "--catalogue") == 0 && i + 1 < argc) {
			catalogue_path = argv[++i];
		} else if (std::strcmp(argv[i], "--modes") == 0 && i + 1 < argc) {
			modes_given = true;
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
		} else if ((std::strcmp(argv[i], "--record") == 0 || std::strcmp(argv[i], "--check") == 0) && i + 1 < argc) {
			(argv[i][2] == 'r' ? record_dir : check_dir) = argv[i + 1];
			++i;
			options.record = true;
		} else if ((std::strcmp(argv[i], "--times") == 0 || std::strcmp(argv[i], "--times-check") == 0) && i + 1 < argc) {
			(std::strcmp(argv[i], "--times") == 0 ? times_file : times_check) = argv[i + 1]; // (Stage 229)
			++i;
		} else if (std::strcmp(argv[i], "--approved") == 0) {
			approved = true;
		} else if (std::strcmp(argv[i], "--unknowns") == 0) {
			options.unknowns = true;
		} else if (std::strcmp(argv[i], "--student") == 0 && i + 1 < argc) {
			options.student = argv[++i]; // (Stage 214: a per-student experiment as this student's)
		} else if (std::strcmp(argv[i], "--group") == 0 && i + 1 < argc) {
			options.group = argv[++i]; // (Stage 229: a per-group experiment as this group's)
		} else if (std::strcmp(argv[i], "--json") == 0) {
			as_json = true;
		} else if (argv[i][0] == '-') {
			std::fprintf(stderr, "chem_tool verify: no option %s\n", argv[i]);
			return 2;
		} else {
			ids.emplace_back(argv[i]);
		}
	}
	if (options.unknowns && !modes_given) {
		options.modes.clear(); // (the sweep alone)
	}
	if (options.record && !modes_given) {
		options.modes = { lab::VerifyMode::Strict }; // (the golden record's run alone)
	}
	if ((!times_file.empty() || !times_check.empty()) && !modes_given) {
		// (Stage 229) the person run, whose time is the experiment's (beside the golden record's, where it is asked)
		options.modes = options.record ? std::vector<lab::VerifyMode>{ lab::VerifyMode::Strict, lab::VerifyMode::Person } : std::vector<lab::VerifyMode>{ lab::VerifyMode::Person };
	}
	if (!times_file.empty() && !times_check.empty()) {
		std::fprintf(stderr, "chem_tool verify: --times or --times-check, not both\n");
		return 2;
	}
	if (!record_dir.empty() && !check_dir.empty()) {
		std::fprintf(stderr, "chem_tool verify: --record or --check, not both\n");
		return 2;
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
	int golden = 0; // (Stage 204) 3 where a record's digest moved within its readings' resolutions
	for (const lab::Verified &v : verified) {
		for (const lab::VerifyRun &r : v.runs) {
			if (r.mode != lab::VerifyMode::Strict || !r.point.empty() || !r.ok || r.digests.empty()) {
				continue;
			}
			const std::filesystem::path digests = std::filesystem::path(record_dir.empty() ? check_dir : record_dir) / (v.id + ".jsonl");
			std::filesystem::path readings = digests;
			readings.replace_extension(".readings.jsonl");
			const std::optional<std::string> d = read_file(digests), g = read_file(readings);
			if (!record_dir.empty()) {
				// (one pass: a record kept is held to first; one beyond its resolution is replaced only once approved)
				std::string report;
				const int status = d && g ? lab::golden_compare(r, *d, *g, report) : 0;
				if (status == 1 && !approved) {
					std::printf("MOVED      %s: %s\n           (kept: --approved, only after the user approved the change)\n", v.id.c_str(), report.c_str());
					ok = false;
					continue;
				}
				std::ofstream(digests) << lab::golden_text(r.digests);
				std::ofstream(readings) << lab::golden_text(r.readings);
				std::printf("recorded   %s: %zu lines to %s%s\n", v.id.c_str(), r.digests.size(), digests.string().c_str(),
						!d ? " (new)" : status == 0 ? " (the same)" : status == 3 ? " (its readings within resolution)" : " (approved)");
				continue;
			}
			if (!d || !g) {
				std::printf("NO RECORD  %s: %s\n", v.id.c_str(), digests.string().c_str());
				ok = false;
				continue;
			}
			std::string report;
			const int status = lab::golden_compare(r, *d, *g, report);
			std::printf("%-10s %s: %s\n", status == 0 ? "golden" : status == 3 ? "golden ~" : "MOVED", v.id.c_str(), report.c_str());
			ok = ok && status != 1;
			golden = status == 3 ? 3 : golden;
		}
	}
	// (Stage 229, GAME_SPEC §13.7) each experiment's time: its person run's, kept (--times: the file's other
	// experiments as they were) or held to the kept one (--times-check: 0 the same minutes, 3 within a tenth, 1 beyond)
	if (!times_file.empty() || !times_check.empty()) {
		const std::string path = times_file.empty() ? times_check : times_file;
		std::map<std::string, lab::ExperimentTime> times;
		if (const std::optional<std::string> text = read_file(path)) {
			std::string no;
			if (!lab::read_times(*text, times, no)) {
				std::fprintf(stderr, "chem_tool verify: %s: %s\n", path.c_str(), no.c_str());
				return 2;
			}
		}
		for (const lab::Verified &v : verified) {
			for (const lab::VerifyRun &r : v.runs) {
				if (r.mode != lab::VerifyMode::Person || !r.point.empty() || !r.ok) {
					continue;
				}
				const lab::ExperimentTime now{ r.screen_s, r.reading_s };
				const auto kept = times.find(v.id);
				if (!times_file.empty()) {
					std::printf("time       %s: about %d min (%.0f s on the screen, %.0f s reading)%s\n", v.id.c_str(), now.minutes(), now.screen_s, now.reading_s,
							kept == times.end() ? " (new)" : kept->second.minutes() == now.minutes() ? " (the same)" : " (moved)");
					times[v.id] = now;
					continue;
				}
				if (kept == times.end()) {
					std::printf("NO TIME    %s: %s\n", v.id.c_str(), path.c_str());
					ok = false;
					continue;
				}
				const int status = lab::time_compare(kept->second, now);
				std::printf("%-10s %s: about %d min, kept %d\n", status == 0 ? "time" : status == 3 ? "time ~" : "TIME MOVED", v.id.c_str(), now.minutes(), kept->second.minutes());
				ok = ok && status != 1;
				golden = status == 3 ? 3 : golden;
			}
		}
		if (!times_file.empty()) {
			std::ofstream(path) << lab::times_json(times);
		}
	}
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
			std::printf("  (opened; %s)", options.unknowns ? "no unknowns" : "no tutorial to play");
		}
		int points = 0, points_ok = 0;
		for (const lab::VerifyRun &r : v.runs) {
			if (!r.point.empty()) {
				++points;
				points_ok += r.ok ? 1 : 0;
				continue;
			}
			std::printf("  %s: %s, %d gestures, %.0f s", lab::verify_mode_name(r.mode), r.ok ? "ok" : "failed", r.gestures, r.seconds);
		}
		if (points > 0) {
			std::printf("  unknowns: %d of %d points ok", points_ok, points);
		}
		std::printf("\n");
		for (const std::string &p : v.problems) {
			std::printf("         %s\n", p.c_str());
		}
		for (const lab::VerifyRun &r : v.runs) {
			if (!r.ok) {
				std::printf("         %s: %s\n", r.point.empty() ? lab::verify_mode_name(r.mode) : r.point.c_str(), r.why.c_str());
			}
		}
		for (const std::string &w : v.warnings) {
			std::printf("         warning: %s\n", w.c_str());
		}
		std::fflush(stdout);
	}
	return ok ? golden : 1;
}
