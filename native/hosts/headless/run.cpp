// chem_tool run / bench: a session script (data/sessions/*.json) played through
// the C API alone, as any host plays the game (GAME_SPEC §13, §14).
#include "chem_api.h"

#include <nlohmann/json.hpp>

#include "lab/record.hpp"
#include "lab/schema.hpp"
#include "lab/work.hpp"

#include <chrono>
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

bool read(const std::filesystem::path &path, std::string &text) {
	std::ifstream in(path);
	if (!in) {
		return false;
	}
	std::ostringstream out;
	out << in.rdbuf();
	text = out.str();
	return true;
}

// The measured results of the demo: what was submitted, and the conservation laws.
void print_results(const json &report, const json &start) {
	std::printf("\nmeasured after %.0f s of simulated time (%lld steps)\n", report.at("seconds").get<double>(), static_cast<long long>(report.at("step").get<int64_t>()));
	bool warned = false; // what the lab warned of, and its dangers (GAME_SPEC §13.4)
	for (const json &n : report.value("notices", json::array())) {
		const std::string level = n.value("level", "");
		if (level == "warning" || level == "danger") {
			std::printf("%s  %8.1f s  %-7s %s\n", warned ? "" : "\n  warnings and dangers:\n", static_cast<double>(n.value("ticks", n.at("step").get<int64_t>() * 1000000)) / 6.0e7, level.c_str(), // (Stage 117: by the clock)
					n.at("says").get<std::string>().c_str());
			warned = true;
		}
	}
	for (const json &item : report.at("items")) {
		// (Stage 1446) a kind reported by its components (a balance, a viewer: lab_report.cpp) has no "submitted": not submitted
		if (item.at("kind") == "burner" || !item.value("submitted", false)) {
			continue;
		}
		std::printf("\n  submitted: %s, at %.2f C, %.1f mL of gas, %.2f mL of solids and liquids\n", item.at("id").get<std::string>().c_str(), item.at("celsius").get<double>(),
				item.at("gas_ml").get<double>(), item.at("condensed_ml").get<double>());
		double gas_mol = 0.0, condensed_g = 0.0;
		for (const json &row : item.at("contents")) {
			if (row.at("wall").get<bool>()) {
				continue;
			}
			if (row.at("phase") == "g") {
				gas_mol += row.at("mol").get<double>();
			} else {
				condensed_g += row.at("g").get<double>();
			}
		}
		for (const json &row : item.at("contents")) {
			if (row.at("wall").get<bool>()) {
				continue;
			}
			const std::string name = row.value("written", row.at("formula").get<std::string>()) + "(" + row.at("phase").get<std::string>() + ")";
			if (row.at("phase") == "g") {
				std::printf("    %-16s %10.6f g  %6.2f%% of the gas\n", name.c_str(), row.at("g").get<double>(), 100.0 * row.at("mol").get<double>() / gas_mol);
			} else if (row.contains("particles")) {
				std::printf("    %-16s %10.6f g  %7.3f%% of the solids and liquids, in %lld particles of %.1f um\n", name.c_str(), row.at("g").get<double>(),
						100.0 * row.at("g").get<double>() / condensed_g, static_cast<long long>(row.at("particles").get<int64_t>()), row.at("size_um").get<double>());
			} else {
				std::printf("    %-16s %10.6f g  %7.3f%% of the solids and liquids\n", name.c_str(), row.at("g").get<double>(), 100.0 * row.at("g").get<double>() / condensed_g);
			}
		}
	}
	const json &now = report.at("conserved");
	// (Stage 61) the start with what came in from Supplies and what left from the trash (C9): what the end should be
	const json &then = now.contains("expected") ? now.at("expected") : start.at("conserved");
	if (now.value("supplied_g", 0.0) != 0.0 || now.value("retired_g", 0.0) != 0.0) {
		std::printf("\n  across the world's boundary: %.9f g supplied, %.9f g retired\n", now.at("supplied_g").get<double>(), now.at("retired_g").get<double>());
	}
	std::printf("\n  conservation, start (with what crossed its boundary) -> end (integers):\n");
	for (const auto &[symbol, atoms] : now.at("atom_quanta").items()) {
		std::printf("    %-3s %22lld -> %22lld quanta of atoms\n", symbol.c_str(), static_cast<long long>(then.at("atom_quanta").at(symbol).get<int64_t>()),
				static_cast<long long>(atoms.get<int64_t>()));
	}
	std::printf("    energy %19lld -> %22lld quanta (1e-9 J)\n", static_cast<long long>(then.at("energy_quanta").get<int64_t>()),
			static_cast<long long>(now.at("energy_quanta").get<int64_t>()));
	std::printf("    mass   %.9f g -> %.9f g\n", then.at("mass_g").get<double>(), now.at("mass_g").get<double>());
	std::printf("    %s\n", now.at("unchanged").get<bool>() ? "every element, the mass, the charge and the energy: unchanged" : "THE TOTALS MOVED");
}

// (Stage 147) a record's readings stand beside its digests: NAME.jsonl's in NAME.readings.jsonl
std::string readings_path(const std::string &record) {
	const std::string end = ".jsonl";
	const bool named = record.size() > end.size() && record.compare(record.size() - end.size(), end.size(), end) == 0;
	return (named ? record.substr(0, record.size() - end.size()) : record) + ".readings.jsonl";
}

} // namespace

// run:   plays the session with every invariant checked on every step.
//          --record FILE   writes one line per command: its index, the step it ended on, the state's digest; and
//                          (Stage 147) beside it, FILE's .readings.jsonl: what instruments read after each command
//          --check FILE    compares with a recorded file instead. 0: digest for digest. Where a digest differs
//                          (Stage 147), the readings are compared: 3 where every one is within its instrument's
//                          resolution of the record's (a change no reading tells), 1 where one is beyond it
//          --quiet         no per-command lines
//          --export DIR    (Stage 145) the notebook at the end, into DIR: notebook.json, notebook.csv, notebook-wide.csv
//          --bench FILE    (Stage 198) the lab as a bench into FILE, as it stood after its last command before any time
//                          passed (Lab::bench: the session's bench, those commands in its setup)
//          --items         (Stage 220) with --bench: its items form (the commands folded into its items while each can be)
//          --save-at N FILE (Stage 254) the lab's save into FILE after command N (-1: as opened, before any command):
//                          two builds' saves compared field by field (tools/save_diff.py) name what their digests differ by
//          --tables DIR    (Stage 478) on a table set read now from DIR's files (the formats of data/), through the C
//                          API (cg_tables_add, cg_tables_load, cg_lab_open_on), in place of the build's tables
// bench: plays it with the checks off and times it; with --record or --check, the same digests (D1), unchecked (Stage 64).
int run_session(int argc, char **argv, bool bench) {
	std::string session_path, record_path, check_path, export_dir, bench_out, arranged, tables_dir;
	bool items_form = false;
	bool quiet = false;
	int save_at = -2; // (Stage 254) none
	std::string save_path;
	for (int i = 0; i < argc; ++i) {
		if (std::strcmp(argv[i], "--record") == 0 && i + 1 < argc) {
			record_path = argv[++i];
		} else if (std::strcmp(argv[i], "--check") == 0 && i + 1 < argc) {
			check_path = argv[++i];
		} else if (std::strcmp(argv[i], "--export") == 0 && i + 1 < argc) {
			export_dir = argv[++i];
		} else if (std::strcmp(argv[i], "--items") == 0) {
			items_form = true;
		} else if (std::strcmp(argv[i], "--bench") == 0 && i + 1 < argc) {
			bench_out = argv[++i];
		} else if (std::strcmp(argv[i], "--quiet") == 0) {
			quiet = true;
		} else if (std::strcmp(argv[i], "--tables") == 0 && i + 1 < argc) {
			tables_dir = argv[++i];
		} else if (std::strcmp(argv[i], "--save-at") == 0 && i + 2 < argc) {
			save_at = std::atoi(argv[++i]);
			save_path = argv[++i];
		} else {
			session_path = argv[i];
		}
	}
	std::string text;
	if (session_path.empty() || !read(session_path, text)) {
		std::fprintf(stderr, "chem_tool: cannot read the session \"%s\"\n", session_path.c_str());
		return 2;
	}
	json session;
	try {
		session = json::parse(text, nullptr, true, true);
	} catch (const std::exception &e) {
		std::fprintf(stderr, "chem_tool: %s is not JSON: %s\n", session_path.c_str(), e.what());
		return 2;
	}
	if (!session.is_object() || !session.contains("format") || session.at("format") != "chem-session/1" || !session.contains("script")) {
		std::fprintf(stderr, "chem_tool: %s is not a \"chem-session/1\"\n", session_path.c_str());
		return 2;
	}
	// (Stage 143, GAME_SPEC §13.8) of its format: every key known, of its type, its commands' too
	if (std::string why; !lab::schema::check(text, "chem-session/1", why)) {
		std::fprintf(stderr, "chem_tool: %s: %s\n", session_path.c_str(), why.c_str());
		return 2;
	}
	std::string bench_text;
	const std::filesystem::path bench_path = std::filesystem::path(session_path).parent_path() / session.value("bench", "");
	if (!read(bench_path, bench_text)) {
		std::fprintf(stderr, "chem_tool: cannot read the bench \"%s\"\n", bench_path.string().c_str());
		return 2;
	}
	// (Stage 478) the tables read now from a directory: its .json files and its optics' .json and .csv files, each by its name under it
	cg_tables *tables = nullptr;
	if (!tables_dir.empty()) {
		tables = cg_tables_new();
		std::error_code none;
		// (its own files and its optics' folder: a table set's; what else a data folder holds is not read)
		for (const char *under : { "", "optics" }) {
			for (const std::filesystem::directory_entry &entry : std::filesystem::directory_iterator(std::filesystem::path(tables_dir) / under, none)) {
				const std::string ext = entry.path().extension().string();
				std::string file;
				if (entry.is_regular_file(none) && (ext == ".json" || ext == ".csv") && read(entry.path(), file)) {
					cg_tables_add(tables, std::filesystem::relative(entry.path(), tables_dir, none).generic_string().c_str(), file.data(), file.size());
				}
			}
		}
		if (cg_tables_load(tables) != CG_OK) {
			std::fprintf(stderr, "chem_tool: the tables of \"%s\": %s\n", tables_dir.c_str(), cg_last_error());
			cg_tables_free(tables);
			return 1;
		}
		if (!quiet) {
			std::printf("tables: %d species, %d reactions, read from %s (%s)\n", cg_tables_species_count(tables), cg_tables_reaction_count(tables), tables_dir.c_str(), cg_tables_hash(tables));
		}
	}
	cg_lab *lab = tables != nullptr ? cg_lab_open_on(tables, bench_text.c_str()) : cg_lab_open(bench_text.c_str());
	cg_tables_free(tables); // (the lab keeps its set)
	if (lab == nullptr) {
		std::fprintf(stderr, "chem_tool: %s\n", cg_last_error());
		return 1;
	}
	cg_lab_set_checking(lab, bench ? 0 : 1);
	if (!bench_out.empty()) {
		arranged = items_form ? cg_lab_bench_items(lab) : cg_lab_bench(lab); // (Stage 198) as opened, until a command arranges it
	}
	const json start = json::parse(cg_lab_report(lab));
	// (Stage 254) the lab's save, written where --save-at asks
	const auto save_here = [&](int at) {
		if (at != save_at) {
			return;
		}
		const char *saved = cg_lab_save(lab);
		if (std::FILE *f = std::fopen(save_path.c_str(), "wb"); f != nullptr && saved != nullptr) {
			std::fputs(saved, f);
			std::fclose(f);
		} else {
			std::fprintf(stderr, "chem_tool: cannot write the save \"%s\"\n", save_path.c_str());
		}
	};
	save_here(-1);

	std::vector<std::string> lines, read_lines;
	int status = 0;
	const auto t0 = std::chrono::steady_clock::now();
	const double work0 = lab::work_done();
	int index = 0;
	for (const json &command : session.at("script")) {
		if (command.contains("note") && !quiet && !bench) {
			std::printf("\n%s\n", command.at("note").get<std::string>().c_str());
		}
		json plain = command;
		plain.erase("note");
		const std::string spelled = plain.dump();
		const cg_status result = cg_lab_command(lab, spelled.c_str());
		if (result != CG_OK) {
			std::fprintf(stderr, "chem_tool: command %d %s: %s\n", index, spelled.c_str(), cg_last_error());
			status = 1;
			break;
		}
		if (!bench_out.empty()) {
			if (const char *written = items_form ? cg_lab_bench_items(lab) : cg_lab_bench(lab)) { // (Stage 198) none once time has passed
				arranged = written;
			}
		}
		json line;
		line["i"] = index;
		line["do"] = command.at("do");
		line["step"] = cg_lab_step(lab);
		line["digest"] = cg_lab_digest(lab);
		lines.push_back(line.dump());
		save_here(index);
		if (!record_path.empty() || !check_path.empty()) {
			const char *readings = cg_lab_readings(lab); // (Stage 147)
			read_lines.push_back(lab::record_line(index, command.at("do").get<std::string>(), readings != nullptr ? readings : "{}"));
		}
		if (!quiet && !bench) {
			std::printf("  %2d  %8.1f s  %s\n", index, static_cast<double>(cg_lab_ticks(lab)) / 6.0e7, spelled.c_str()); // (Stage 117: by the clock)
		}
		++index;
	}
	const double wall = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
	const double work = lab::work_done() - work0;
	const json report = json::parse(cg_lab_report(lab));
	const int64_t steps = cg_lab_step(lab);
	const double simulated = static_cast<double>(cg_lab_ticks(lab)) / 6.0e7; // (Stage 117: by the clock)
	if (!export_dir.empty()) {
		// (Stage 145, GAME_SPEC §13.9) the notebook as it ends, each format a file
		std::error_code made;
		std::filesystem::create_directories(export_dir, made);
		for (const auto &[name, format] : { std::pair<const char *, const char *>{ "notebook.json", "json" }, { "notebook.csv", "csv" }, { "notebook-wide.csv", "wide" } }) {
			const std::filesystem::path path = std::filesystem::path(export_dir) / name;
			std::ofstream out(path, std::ios::binary);
			const char *written = cg_lab_notebook(lab, format);
			if (!out || written == nullptr || !(out << written)) {
				std::fprintf(stderr, "chem_tool: cannot write %s\n", path.string().c_str());
				cg_lab_close(lab);
				return 2;
			}
		}
	}
	cg_lab_close(lab);
	if (!bench_out.empty()) {
		std::ofstream out(bench_out, std::ios::binary);
		if (!out || !(out << arranged << '\n')) {
			std::fprintf(stderr, "chem_tool: cannot write %s\n", bench_out.c_str());
			return 2;
		}
	}

	if (bench) {
		std::printf("%lld steps (%.0f s of simulated time) in %.3f s: %.2f us a step, %.0f times real time\n", static_cast<long long>(steps), simulated, wall,
				wall / static_cast<double>(steps) * 1e6, simulated / wall);
		std::printf("at 600 steps a frame (ten simulated seconds a frame): %.2f ms a frame\n", wall / static_cast<double>(steps) * 600.0 * 1e3);
		// (Stage 75) the work, not the clock: what the gates' step cost compares (gates.sh)
		std::printf("step cost: %.0f %s a step\n", work / static_cast<double>(steps), lab::work_is_instructions() ? "instructions" : "ns of the thread's time");
		if (record_path.empty() && check_path.empty()) {
			return status;
		}
		// (Stage 64) unchecked, its digests and results are the checked run's (D1): a record made or compared, and what
		// was measured, in a fraction of the time
	}
	if (status == 0) {
		print_results(report, start);
		if (!report.at("conserved").at("unchanged").get<bool>()) {
			status = 1;
		}
	}
	if (!record_path.empty() && status == 0) {
		std::ofstream out(record_path);
		for (const std::string &line : lines) {
			out << line << "\n";
		}
		std::ofstream readings(readings_path(record_path));
		for (const std::string &line : read_lines) {
			readings << line << "\n";
		}
		std::printf("\nrecorded %zu commands to %s\n", lines.size(), record_path.c_str());
	}
	if (!check_path.empty() && status == 0) {
		std::ifstream in(check_path);
		std::string expected;
		size_t at = 0;
		bool same = static_cast<bool>(in);
		while (same && std::getline(in, expected)) {
			same = at < lines.size() && lines[at] == expected;
			if (!same) {
				std::fprintf(stderr, "chem_tool: the session differs from %s at command %zu\n  recorded: %s\n  now:      %s\n", check_path.c_str(), at, expected.c_str(),
						at < lines.size() ? lines[at].c_str() : "(nothing)");
			}
			++at;
		}
		if (same && at != lines.size()) {
			std::fprintf(stderr, "chem_tool: the session has %zu commands, %s has %zu\n", lines.size(), check_path.c_str(), at);
			same = false;
		}
		std::printf("\n%s\n", same ? "the session reproduces its record, digest for digest" : "THE SESSION DIFFERS FROM ITS RECORD");
		status = same ? 0 : 1;
		// (Stage 147, GAME_SPEC §13, A record's readings) what moved, as an instrument would tell it
		std::string recorded;
		if (!same && read(readings_path(check_path), recorded)) {
			std::string now;
			for (const std::string &line : read_lines) {
				now += line + "\n";
			}
			const lab::RecordDifference d = lab::record_compare(recorded, now);
			if (!d.comparable) {
				std::printf("its readings are not to be compared with the record's: %s\n", d.why.c_str());
			} else if (d.beyond == 0) {
				std::printf("every reading within its instrument's resolution of the record's (%zu moved, the most by %.3g of one)\n%s", d.moved.size(), d.worst,
						lab::record_table(d).c_str());
				status = 3;
			} else {
				std::printf("%zu readings BEYOND their instrument's resolution (%zu moved, the most by %.3g of one)\n%s", d.beyond, d.moved.size(), d.worst,
						lab::record_table(d).c_str());
			}
		} else if (!same) {
			std::printf("no readings beside the record (%s): what moved is not known\n", readings_path(check_path).c_str());
		}
	}
	return status;
}
