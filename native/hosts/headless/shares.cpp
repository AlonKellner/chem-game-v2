// chem_tool shares (Stage 332, GAME_SPEC §13.7 Each reason's share, §18 D34; docs/TDD_332_SHARES.md): each
// experiment's report items measured with its reasons off in every combination (lab/shares.hpp).
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include <nlohmann/json.hpp>

#include "lab/shares.hpp"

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

// the last line of a golden record's readings: its report's
std::string last_line(const std::string &text) {
	std::string last;
	std::stringstream in(text);
	for (std::string line; std::getline(in, line);) {
		if (!line.empty()) {
			last = line;
		}
	}
	return last;
}

std::string summary(const lab::shares::Experiment &e) {
	if (!e.unmeasured.empty()) {
		return "unmeasured: " + e.unmeasured;
	}
	std::string s = "against " + e.against + ", " + std::to_string(e.players.size()) + " players, " + std::to_string(e.runs) + " runs";
	if (!e.subjects.empty()) {
		s += ", subject";
		for (const std::string &k : e.subjects) {
			s += " " + k;
		}
	}
	for (const lab::shares::Item &i : e.items) {
		const std::vector<lab::shares::Row> rows = lab::shares::rows(e, i);
		char line[512];
		std::snprintf(line, sizeof line, "\n    %s: %s %.6g %s, the method's own %.6g; most: %s %.4g (%.0f %%)", i.label.c_str(), i.error ? "off by" : "is", i.real, i.unit.c_str(),
				i.ideal, rows.empty() ? "" : rows[0].reason.c_str(), rows.empty() ? 0.0 : rows[0].value, rows.empty() ? 0.0 : 100.0 * rows[0].of_whole);
		s += line;
	}
	return s;
}

double magnitude(double x) {
	return x < 0.0 ? -x : x;
}

} // namespace

// shares [ID...] [--data DIR] [--record FILE | --check FILE | --drift FILE] [--golden DIR] [--pending FILE] [--jobs N] [--budget S] [--players N]:
// each experiment of DIR's catalogue named (all where none is) measured and said, a line each.
// --record FILE: kept in FILE (chem-shares/1; the others it holds as they were; an experiment kept there with the same
// reasons keeps its players). --check FILE: measured with its players kept and held to it (0 the same; 3 every value
// within a tenth of its gap or a hundredth of its tolerance; 1 beyond). --drift FILE: nothing played: each kept
// experiment held to its golden record's report line (DIR/ID.readings.jsonl, bench/verify where none) and to D34
// (ctest shares_drift). (Stage 416) --pending FILE: those it names (bench/verify/shares_pending.txt, lab::shares::
// pending_ids) are held to D34 alone and said "pending": measured again on main after the land. --players N: at most N
// players (the budget's; 1, a smoke: the measure played through, two runs). 2: the arguments, the catalogue or a file
// refused.
int shares(int argc, char **argv) {
	std::filesystem::path data = "data", golden = "bench/verify";
	std::string record, check, drift_file, pending_file;
	std::vector<std::string> ids;
	lab::shares::Options options;
	options.jobs = std::max(1, static_cast<int>(std::thread::hardware_concurrency()));
	options.progress = [](const std::string &line) { // (Stage 1660) a measuring that never ended had said nothing of why
		std::fprintf(stderr, "%s\n", line.c_str());
	};
	for (int i = 0; i < argc; ++i) {
		const bool more = i + 1 < argc;
		if (std::strcmp(argv[i], "--data") == 0 && more) {
			data = argv[++i];
		} else if (std::strcmp(argv[i], "--golden") == 0 && more) {
			golden = argv[++i];
		} else if (std::strcmp(argv[i], "--record") == 0 && more) {
			record = argv[++i];
		} else if (std::strcmp(argv[i], "--check") == 0 && more) {
			check = argv[++i];
		} else if (std::strcmp(argv[i], "--drift") == 0 && more) {
			drift_file = argv[++i];
		} else if (std::strcmp(argv[i], "--pending") == 0 && more) {
			pending_file = argv[++i];
		} else if (std::strcmp(argv[i], "--players") == 0 && more) {
			options.budget.most_players = std::max(1, std::atoi(argv[++i]));
		} else if (std::strcmp(argv[i], "--jobs") == 0 && more) {
			options.jobs = std::max(1, std::atoi(argv[++i]));
		} else if (std::strcmp(argv[i], "--budget") == 0 && more) {
			options.budget.cpu_s = std::atof(argv[++i]);
		} else if (argv[i][0] == '-') {
			std::fprintf(stderr, "usage: chem_tool shares [ID...] [--data DIR] [--record FILE | --check FILE | --drift FILE] [--golden DIR] [--pending FILE] [--jobs N] [--budget S] [--players N]\n");
			return 2;
		} else {
			ids.push_back(argv[i]);
		}
	}
	if ((!record.empty()) + (!check.empty()) + (!drift_file.empty()) > 1) {
		std::fprintf(stderr, "chem_tool shares: one of --record, --check and --drift\n");
		return 2;
	}
	const std::string kept_path = !record.empty() ? record : !check.empty() ? check : drift_file;
	lab::shares::Shares kept;
	if (!kept_path.empty()) {
		const std::optional<std::string> text = read_file(kept_path);
		std::string why;
		if (text && !lab::shares::read(*text, kept, why)) {
			std::fprintf(stderr, "chem_tool shares: %s: %s\n", kept_path.c_str(), why.c_str());
			return 2;
		}
		if (!text && record.empty()) {
			std::fprintf(stderr, "chem_tool shares: cannot read %s\n", kept_path.c_str());
			return 2;
		}
	}

	if (!drift_file.empty()) { // (ctest shares_drift: nothing played)
		std::set<std::string> pending;
		if (!pending_file.empty()) {
			const std::optional<std::string> text = read_file(pending_file);
			if (!text) {
				std::fprintf(stderr, "chem_tool shares: cannot read %s\n", pending_file.c_str());
				return 2;
			}
			pending = lab::shares::pending_ids(*text);
		}
		int code = 0;
		for (const auto &[id, e] : kept) {
			if (!ids.empty() && std::find(ids.begin(), ids.end(), id) == ids.end()) {
				continue;
			}
			std::string wrong = lab::shares::check_D34(e);
			if (wrong.empty() && pending.contains(id)) { // (Stage 416) measured again on main after the land
				std::printf("%-8s %s: its golden record moved; measured again after the land (%s)\n", "pending", id.c_str(),
						pending_file.c_str());
				continue;
			}
			if (wrong.empty() && e.unmeasured.empty()) {
				const std::optional<std::string> readings = read_file(golden / (id + ".readings.jsonl"));
				wrong = !readings ? "no golden record" : lab::shares::drift(e, last_line(*readings));
				if (!wrong.empty()) {
					wrong += ": its golden record moved; mark it pending (make shares-pending), measured again on main after the land";
				}
			} else if (!wrong.empty()) {
				wrong = "D34: " + wrong;
			}
			std::printf("%-8s %s%s%s\n", wrong.empty() ? "ok" : "MOVED", id.c_str(), wrong.empty() ? "" : ": ", wrong.c_str());
			code = wrong.empty() ? code : 1;
		}
		return code;
	}

	const std::optional<std::string> catalogue = read_file(data / "experiments.json");
	const nlohmann::json c = catalogue ? nlohmann::json::parse(*catalogue, nullptr, false) : nlohmann::json();
	if (!c.is_object() || !c.contains("experiments")) {
		std::fprintf(stderr, "chem_tool shares: %s is not a catalogue\n", (data / "experiments.json").string().c_str());
		return 2;
	}
	if (ids.empty()) {
		for (const nlohmann::json &e : c.at("experiments")) { // (one with no tutorial kept as unmeasured: its page says why)
			ids.push_back(e.value("id", std::string()));
		}
	}
	int code = 0;
	for (const std::string &id : ids) {
		lab::shares::Experiment e;
		std::string why;
		const auto k = kept.find(id);
		options.kept = k != kept.end() ? &k->second : nullptr;
		if (!lab::shares::measure(*catalogue, [&](const std::string &path) { return read_file(data / path); }, id, options, e, why)) {
			std::fprintf(stderr, "chem_tool shares: %s\n", why.c_str());
			return 2;
		}
		const std::string d34 = lab::shares::check_D34(e);
		if (!d34.empty()) {
			std::printf("D34      %s: %s\n", id.c_str(), d34.c_str());
			code = 1;
			continue;
		}
		if (!check.empty()) {
			const char *verdict = "golden";
			if (k == kept.end()) {
				verdict = "NOT KEPT";
				code = 1;
			} else if (lab::shares::Experiment same = e; same.runs = k->second.runs, !(k->second == same)) { // (the runs it took aside: a kept measure plays no reason alone)
				bool within = k->second.unmeasured == e.unmeasured && k->second.players == e.players && k->second.items.size() == e.items.size();
				for (size_t q = 0; within && q < e.items.size(); ++q) {
					const lab::shares::Item &a = k->second.items[q], &b = e.items[q];
					const double tol = std::max(0.1 * magnitude(a.real - a.ideal), 0.01 * a.tolerance);
					within = a.label == b.label && magnitude(a.real - b.real) <= tol && magnitude(a.ideal - b.ideal) <= tol && a.shares.size() == b.shares.size();
					for (size_t s = 0; within && s < a.shares.size(); ++s) {
						within = magnitude(a.shares[s] - b.shares[s]) <= tol;
					}
				}
				verdict = within ? "within" : "MOVED";
				code = within ? (code == 1 ? 1 : 3) : 1;
			}
			std::printf("%-8s %s: %s\n", verdict, id.c_str(), summary(e).c_str());
			continue;
		}
		std::printf("%-8s %s: %s\n", e.unmeasured.empty() ? "ok" : "--", id.c_str(), summary(e).c_str());
		std::fflush(stdout);
		if (!record.empty()) {
			kept[id] = e;
			std::ofstream(record) << lab::shares::to_json(kept); // (after each: a long run keeps what it measured)
		}
	}
	return code;
}
