// chem_tool verify (Stage 199, GAME_SPEC §13.7, Verified by playing; docs/TDD_199_VERIFY.md): the catalogue's
// experiments verified by playing them (lab/verify.hpp).
#include "lab/limits.hpp"
#include "lab/times.hpp"
#include "lab/verify.hpp"
#include "lab/work.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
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

// (Stage 399) pace's samples, taken in the strict run (pace.cpp)
struct PaceSamples;
std::shared_ptr<PaceSamples> pace_samples();
void pace_on_wait(PaceSamples &p, const lab::Lab &lab, int step, const std::string &title, int what);
std::string pace_json(const PaceSamples &p, const std::string &id, const std::string &ended);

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

// (Stage 299) DIR/parts.json: {"ID": N, ...}, the experiments whose strict run is checked in N parts
std::map<std::string, int> parts_of(const std::filesystem::path &dir) {
	std::map<std::string, int> out;
	if (const std::optional<std::string> text = read_file(dir / "parts.json")) {
		const nlohmann::json parts = nlohmann::json::parse(*text); // (held: items() reads it)
		for (const auto &[id, n] : parts.items()) {
			out[id] = n.get<int>();
		}
	}
	return out;
}

std::vector<std::string> lines_of(const std::string &text) {
	std::vector<std::string> out;
	std::stringstream in(text);
	for (std::string line; std::getline(in, line);) {
		if (!line.empty()) {
			out.push_back(line);
		}
	}
	return out;
}

// (Stage 299) where N parts' points go: of the places a run stood at, with the CPU it had taken (from its start) when
// it stood there, the one nearest each share j/N of the whole, in order, each once
std::vector<size_t> chosen(const std::vector<double> &cpu, int n) {
	std::vector<size_t> out;
	if (cpu.size() < 2 || n < 2) {
		return out;
	}
	const double total = cpu.back();
	for (int j = 1; j < n; ++j) {
		const double want = total * j / n;
		size_t best = 0;
		for (size_t i = 0; i + 1 < cpu.size(); ++i) {
			if (std::fabs(cpu[i] - want) < std::fabs(cpu[best] - want)) {
				best = i;
			}
		}
		if (out.empty() || best > out.back()) {
			out.push_back(best);
		}
	}
	return out;
}

// (Stage 462) a kept record's points stand where each is still within this share of the whole run's CPU of its own,
// j/N: taken in the record's own run, not chosen again by a second (each part a fifth of its quarter, at most, longer)
constexpr double POINTS_SHARE_HELD = 0.05;

nlohmann::json at_json(const lab::VerifyOptions::At &at) {
	return { { "step", at.step }, { "ticks", at.ticks }, { "mid", at.mid } };
}

lab::VerifyOptions::At at_of(const nlohmann::json &j) {
	return { j.value("step", -1), j.value("ticks", static_cast<int64_t>(-1)), j.value("mid", false) };
}

} // namespace

// verify [ID...] [--catalogue FILE] [--modes strict,person,free,keys | --static] [--unknowns] [--record DIR | --check DIR] [--wait S]
// [--json]: each experiment named (all of the catalogue's without one) verified; (Stage 203) --unknowns: its unknowns swept, each point
// played strict (alone, unless --modes is given too); (Stage 204) --record DIR: the strict run's golden record written
// (DIR/ID.jsonl, DIR/ID.readings.jsonl), one kept held to first and replaced where a reading moved beyond its
// resolution only with --approved; --check DIR: held to it. A line each, or the result as JSON. 0: every one
// passed (and its record the same, digest for digest); 3: a record's digest moved, every reading within its resolution;
// 1: one failed, or a reading moved beyond its resolution; 2: the catalogue or the arguments refused.
// (Stage 299) --record DIR also writes DIR/ID.points.jsonl for each experiment DIR/parts.json names (N parts: N - 1
// points, between steps, splitting the strict run's CPU evenly), and --check DIR --part K plays its strict run's part K
// alone (from point K - 1, to point K's step), its lines held to the record's own. (Stage 462) The kept points are
// taken in the record's own run and kept where each still stands within POINTS_SHARE_HELD of its share; else chosen
// again and taken by a second run.
// (Stage 399) --pace-out FILE: the strict run (one experiment's, or its part's) takes chem_tool pace's samples as it
// plays, the same play digest for digest, and writes pace's JSON to FILE (tools/check_pace.py --from FILE holds it):
// the experiment played once for its golden record and its pace.
int verify(int argc, char **argv) {
	std::string catalogue_path = "data/experiments.json";
	std::vector<std::string> ids;
	lab::VerifyOptions options;
	bool as_json = false, modes_given = false;
	std::string record_dir, check_dir;
	std::string times_file, times_check; // (Stage 229)
	bool approved = false;
	int part = -1; // (Stage 299)
	std::string end_point; // (Stage 299) the point a part ends at (none: the last part)
	std::string pace_out; // (Stage 399)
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
				} else if (mode == "keys") { // (Stage 288)
					options.modes.push_back(lab::VerifyMode::Keys);
				} else {
					std::fprintf(stderr, "chem_tool verify: a mode is strict, person, free or keys, not \"%s\"\n", mode.c_str());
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
		} else if (std::strcmp(argv[i], "--part") == 0 && i + 1 < argc) {
			part = std::atoi(argv[++i]);
		} else if (std::strcmp(argv[i], "--pace-out") == 0 && i + 1 < argc) {
			pace_out = argv[++i]; // (Stage 399)
		} else if (std::strcmp(argv[i], "--approved") == 0) {
			approved = true;
		} else if (std::strcmp(argv[i], "--unknowns") == 0) {
			options.unknowns = true;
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
	if (part >= 0) { // (Stage 299) a strict run's part, from the record's points
		if (check_dir.empty() || ids.size() != 1 || !times_file.empty() || !times_check.empty()) {
			std::fprintf(stderr, "chem_tool verify: --part K wants one experiment and --check DIR\n");
			return 2;
		}
		const int n = parts_of(check_dir)[ids[0]];
		const std::filesystem::path path = std::filesystem::path(check_dir) / (ids[0] + ".points.jsonl");
		const std::vector<std::string> points = lines_of(read_file(path).value_or(""));
		if (n < 2 || part >= n || static_cast<int>(points.size()) != n - 1) {
			std::printf("NO POINTS  %s: part %d of %d, %zu points in %s (make verify-record, then make pace-parts)\n", ids[0].c_str(), part, n, points.size(), path.string().c_str());
			return 1;
		}
		options.modes = { lab::VerifyMode::Strict };
		if (part > 0) {
			options.from = points[static_cast<size_t>(part - 1)];
			// the point is the record's: its lab's digest the record's line where it was taken
			const nlohmann::json at = nlohmann::json::parse(options.from);
			const std::vector<std::string> record = lines_of(read_file(std::filesystem::path(check_dir) / (ids[0] + ".jsonl")).value_or(""));
			const int line = at.value("lines", 0) - 1;
			const std::string after = line >= 0 && line < static_cast<int>(record.size()) ? nlohmann::json::parse(record[static_cast<size_t>(line)]).value("digest", "") : std::string();
			if (after != at.value("after", "") || (!at.value("mid", false) && after != at.at("point").value("digest", ""))) {
				std::printf("MOVED      %s: point %d is not the record's (line %d's digest is not the one it came after): make verify-record, then make pace-parts\n", ids[0].c_str(), part, line);
				return 1;
			}
		}
		if (part + 1 < n) {
			end_point = points[static_cast<size_t>(part)];
			options.end_at = at_of(nlohmann::json::parse(end_point));
		}
	}
	// (Stage 299) the places a record's strict run stood at (each wait's frame, each step's passing), with the CPU it had
	// taken there, for the experiments parts.json names: its points chosen from them, then taken by a second run
	const std::map<std::string, int> parted = record_dir.empty() ? std::map<std::string, int>() : parts_of(record_dir);
	std::map<std::string, std::vector<std::pair<lab::VerifyOptions::At, double>>> stood;
	double started = 0.0;
	struct Taken { // (Stage 462) a point taken in the record's own run
		lab::VerifyOptions::At at;
		int lines = 0;
		std::string point;
	};
	std::map<std::string, std::vector<nlohmann::json>> kept_points; // the kept record's points' lines
	std::map<std::string, std::vector<Taken>> taken_first;
	if (!parted.empty()) {
		const auto progress = options.progress;
		options.progress = [&started, progress](const std::string &what) {
			if (what == "strict: playing") {
				started = lab::thread_cpu_ns();
			}
			if (progress) {
				progress(what);
			}
		};
		options.on_at = [&](const std::string &id, const lab::VerifyOptions::At &at) {
			const auto n = parted.find(id);
			if (n == parted.end() || n->second < 2) {
				return;
			}
			std::vector<std::pair<lab::VerifyOptions::At, double>> &list = stood[id];
			if (list.empty() || !(list.back().first == at)) { // (the first time it stands there names it)
				list.emplace_back(at, lab::thread_cpu_ns() - started);
			}
		};
		// (Stage 462) the kept record's points taken in this run where it stands at them (held after it: still
		// splitting the CPU evenly, POINTS_SHARE_HELD), the point told just after the place (on_at)
		for (const auto &[id, n] : parted) {
			if (n < 2 || (!ids.empty() && std::find(ids.begin(), ids.end(), id) == ids.end())) {
				continue;
			}
			const std::vector<std::string> lines = lines_of(read_file(std::filesystem::path(record_dir) / (id + ".points.jsonl")).value_or(""));
			if (static_cast<int>(lines.size()) != n - 1) {
				continue;
			}
			for (const std::string &line : lines) {
				const nlohmann::json j = nlohmann::json::parse(line, nullptr, false);
				if (j.is_discarded() || !j.is_object()) {
					kept_points.erase(id);
					options.take_at_of.erase(id);
					break;
				}
				kept_points[id].push_back(j);
				options.take_at_of[id].push_back(at_of(j));
			}
		}
		options.on_point = [&](const std::string &id, int, int lines_so_far, const std::string &point) {
			if (const auto s = stood.find(id); s != stood.end() && !s->second.empty()) {
				taken_first[id].push_back({ s->second.back().first, lines_so_far, point });
			}
		};
	}
	// (Stage 399) pace's samples in the strict run
	std::shared_ptr<PaceSamples> paced;
	if (!pace_out.empty()) {
		if (ids.size() != 1) {
			std::fprintf(stderr, "chem_tool verify: --pace-out FILE wants one experiment\n");
			return 2;
		}
		paced = pace_samples();
		options.on_wait = [paced](const lab::Lab &lab, int step, const std::string &title, lab::VerifyOptions::Wait what) {
			pace_on_wait(*paced, lab, step, title, static_cast<int>(what));
		};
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
	if (paced) { // (Stage 399) pace's JSON, its run's end and (a part's) its part, its points
		std::string ended = "no strict run";
		for (const lab::Verified &v : verified) {
			for (const lab::VerifyRun &r : v.runs) {
				if (r.mode == lab::VerifyMode::Strict && r.point.empty()) {
					ended = r.ok ? "complete" : r.why;
				}
			}
		}
		nlohmann::json out = nlohmann::json::parse(pace_json(*paced, ids[0], ended));
		if (part >= 0) {
			const int n = parts_of(check_dir)[ids[0]];
			std::string points_digest; // (as pace's: each point's digest's first 12 hex digits)
			for (const std::string &line : lines_of(read_file(std::filesystem::path(check_dir) / (ids[0] + ".points.jsonl")).value_or(""))) {
				points_digest += nlohmann::json::parse(line).at("point").value("digest", "").substr(0, 12);
			}
			out["part"] = part;
			out["parts_of"] = n;
			out["points"] = points_digest;
		}
		std::ofstream(pace_out) << out.dump() << "\n";
	}
	bool ok = true;
	int golden = 0; // (Stage 204) 3 where a record's digest moved within its readings' resolutions
	// (Stage 299) a part ends at the next point: the lab there as the record's run had it
	if (!end_point.empty()) {
		const std::string want = nlohmann::json::parse(end_point).at("point").value("digest", "");
		for (const lab::Verified &v : verified) {
			for (const lab::VerifyRun &r : v.runs) {
				if (r.mode != lab::VerifyMode::Strict || !r.point.empty()) {
					continue;
				}
				const bool same = r.ok && !want.empty() && r.end_digest == want;
				std::printf("%-10s %s: part %d %s\n", same ? "golden" : "MOVED", v.id.c_str(), part,
						same ? "ends at its point, digest for digest" : r.end_digest.empty() ? "did not reach its point" : "ends at its point with another digest");
				ok = ok && same;
			}
		}
	}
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
				// (Stage 912) the digests the same: the run is the record's, its readings alone another build's, written right
				if (status == 1 && !approved && lab::golden_text(r.digests) != *d) {
					std::printf("MOVED      %s: %s\n           (kept: --approved, only after the user approved the change)\n", v.id.c_str(), report.c_str());
					ok = false;
					continue;
				}
				std::ofstream(digests) << lab::golden_text(r.digests);
				std::ofstream(readings) << lab::golden_text(r.readings);
				if (const auto s = stood.find(v.id); s != stood.end()) {
					// (Stage 299) its points: where its parts split the CPU evenly, taken by playing it again strict (the
					// same run, digest for digest)
					std::vector<double> cpu;
					for (const auto &[at, c] : s->second) {
						cpu.push_back(c);
					}
					const auto after_of = [&](int lines_so_far) {
						// the record's digest it comes after (its last line before the point): the points are this record's
						return lines_so_far > 0 && static_cast<size_t>(lines_so_far) <= r.digests.size()
								? nlohmann::json::parse(r.digests[static_cast<size_t>(lines_so_far - 1)]).value("digest", "")
								: std::string();
					};
					// (Stage 462) the kept record's points, taken in this run, kept where each still stands within
					// POINTS_SHARE_HELD of its share: the second run goes (the points' file the same where the lab is)
					const std::vector<Taken> &first = taken_first[v.id];
					const std::vector<nlohmann::json> &kept = kept_points[v.id];
					std::string held = kept.empty() ? "" : "kept", held_shares;
					for (size_t k = 0; held == "kept" && k < kept.size(); ++k) {
						const lab::VerifyOptions::At want = at_of(kept[k]);
						const auto at = std::find_if(s->second.begin(), s->second.end(), [&](const auto &p) { return p.first == want; });
						const double share = at == s->second.end() ? -1.0 : at->second / std::max(cpu.back(), 1e-9);
						const double even = static_cast<double>(k + 1) / parted.at(v.id);
						if (first.size() != kept.size() || !(first[k].at == want) || share < 0.0 || std::fabs(share - even) > POINTS_SHARE_HELD) {
							char off[96];
							std::snprintf(off, sizeof off, "point %zu %s", k + 1, share < 0.0 || first.size() != kept.size() || !(first[k].at == want) ? "not stood at" : "off its share");
							held = off;
						} else {
							char now[32];
							std::snprintf(now, sizeof now, " %.2f", share);
							held_shares += now;
						}
					}
					if (held == "kept") {
						std::ofstream points(std::filesystem::path(record_dir) / (v.id + ".points.jsonl"));
						for (size_t k = 0; k < kept.size(); ++k) {
							nlohmann::json line = at_json(first[k].at);
							line["lines"] = first[k].lines;
							line["after"] = after_of(first[k].lines);
							line["cpu_share"] = kept[k].value("cpu_share", 0.0); // (the share it was chosen at)
							line["point"] = nlohmann::json::parse(first[k].point);
							points << line.dump() << "\n";
						}
						std::printf("points     %s: %zu, the record's kept, taken in its run (the CPU's shares now%s) (%d parts)\n", v.id.c_str(), kept.size(), held_shares.c_str(), parted.at(v.id));
						continue;
					}
					if (!kept.empty()) {
						std::printf("points     %s: the record's kept do not hold (%s): chosen again, taken by a second run\n", v.id.c_str(), held.c_str());
					}
					lab::VerifyOptions again;
					again.modes = { lab::VerifyMode::Strict };
					again.wait_s = options.wait_s;
					std::vector<double> shares;
					for (const size_t k : chosen(cpu, parted.at(v.id))) {
						again.take_at.push_back(s->second[k].first);
						shares.push_back(cpu[k] / std::max(cpu.back(), 1e-9));
					}
					std::vector<std::string> lines;
					again.on_point = [&](const std::string &, int, int lines_so_far, const std::string &point) {
						const size_t k = lines.size();
						nlohmann::json line = at_json(again.take_at[k]);
						line["lines"] = lines_so_far;
						line["after"] = after_of(lines_so_far);
						line["cpu_share"] = shares[k];
						line["point"] = nlohmann::json::parse(point);
						lines.push_back(line.dump());
					};
					std::vector<lab::Verified> replayed;
					std::string no;
					const bool replayed_ok = lab::verify(*catalogue, [&](const std::string &path) { return read_file(dir / path); }, { v.id }, again, replayed, no) &&
							!replayed.empty() && replayed[0].ok && lines.size() == again.take_at.size();
					if (!replayed_ok) {
						std::printf("NO POINTS  %s: its second run took %zu of %zu points%s%s\n", v.id.c_str(), lines.size(), again.take_at.size(), no.empty() ? "" : ": ", no.c_str());
						ok = false;
					} else {
						std::ofstream points(std::filesystem::path(record_dir) / (v.id + ".points.jsonl"));
						std::string said;
						for (size_t k = 0; k < lines.size(); ++k) {
							points << lines[k] << "\n";
							char share[64];
							std::snprintf(share, sizeof share, " %.2f%s", shares[k], again.take_at[k].mid ? " (in a wait)" : "");
							said += share;
						}
						std::printf("points     %s: %zu, after the CPU's shares%s (%d parts)\n", v.id.c_str(), lines.size(), said.c_str(), parted.at(v.id));
					}
				}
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
