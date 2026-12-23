// chemsim (Stage 711, T-HEAD-2, R-HEAD-1; the surface: docs/TDD_710_CHEMSIM_COMMANDS.md): the lab from a shell, on
// the C API (GAME_SPEC §13, §14) and the formats' own check (lab/schema.hpp). No screen, no repository: the data is the
// build's own, or a table set given with --data. Data to stdout, everything else to stderr; --json a named format.
#include "chem_api.h"

#include <nlohmann/json.hpp>

#include "lab/schema.hpp"

#include <algorithm>
#include <cctype>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32 // (Stage 896) Windows has no unistd.h: its own _write, as Stage 809's
#include <io.h>
#define CHEMSIM_WRITE _write
#else
#include <unistd.h>
#define CHEMSIM_WRITE write
#endif

#ifndef CHEMSIM_NAME
#define CHEMSIM_NAME "chemsim"
#endif

namespace {

using json = nlohmann::json;
namespace fs = std::filesystem;

// The exit codes (TDD 710 §2; 3: the inbox's change to q195, a broken law is the engine's fault, not the command's)
constexpr int DONE = 0;
constexpr int REFUSED = 1; // the lab refused a command
constexpr int USAGE = 2; // a usage or file error
constexpr int MOVED = 3; // a conservation law moved
constexpr int INTERRUPTED = 130;

const char *const NAME = CHEMSIM_NAME;

struct Args {
	std::vector<std::string> words; // the verb's own, the verb left out
	std::map<std::string, std::string> values; // --bench FILE ...
	std::set<std::string> flags; // --json ...
	bool has(const std::string &f) const { return flags.count(f) != 0; }
	std::string value(const std::string &k) const {
		const auto it = values.find(k);
		return it == values.end() ? std::string() : it->second;
	}
};

int fail(int code, const std::string &message) {
	std::fprintf(stderr, "%s: %s\n", NAME, message.c_str());
	return code;
}

bool read_file(const fs::path &path, std::string &text) {
	std::ifstream in(path, std::ios::binary);
	if (!in) {
		return false;
	}
	std::ostringstream out;
	out << in.rdbuf();
	text = out.str();
	return true;
}

bool write_file(const fs::path &path, const std::string &text) {
	std::ofstream out(path, std::ios::binary);
	return out && (out << text);
}

std::string lower(std::string s) {
	std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	return s;
}

bool matches(const std::string &query, std::initializer_list<std::string> fields) {
	if (query.empty()) {
		return true;
	}
	const std::string q = lower(query);
	return std::any_of(fields.begin(), fields.end(), [&](const std::string &f) { return lower(f).find(q) != std::string::npos; });
}

// ---- the table set given with --data: its .json files and its optics' .json and .csv files, each by its name under
// it (chem_tool's --tables, Stage 478); nullptr where none was given; the caller frees it
int read_tables(const std::string &dir, cg_tables *&out) {
	out = nullptr;
	if (dir.empty()) {
		return DONE;
	}
	std::error_code none;
	if (!fs::is_directory(dir, none)) {
		return fail(USAGE, "--data " + dir + ": not a folder");
	}
	cg_tables *tables = cg_tables_new();
	for (const char *under : { "", "optics" }) {
		for (const fs::directory_entry &entry : fs::directory_iterator(fs::path(dir) / under, none)) {
			const std::string ext = entry.path().extension().string();
			std::string file;
			if (entry.is_regular_file(none) && (ext == ".json" || ext == ".csv") && read_file(entry.path(), file)) {
				cg_tables_add(tables, fs::relative(entry.path(), dir, none).generic_string().c_str(), file.data(), file.size());
			}
		}
	}
	if (cg_tables_load(tables) != CG_OK) {
		const std::string why = cg_last_error();
		cg_tables_free(tables);
		return fail(USAGE, "--data " + dir + ": " + why);
	}
	out = tables;
	return DONE;
}

// ---- the verbs

struct Verb {
	const char *name;
	const char *usage; // after the binary's name
	const char *says; // one line
	const char *more; // the options, one a line
	const char *example; // runs as written from the repository's root (ctest chemsim_examples)
	std::vector<std::string> values; // the options that take a value
	std::vector<std::string> flags;
	std::function<int(const Args &)> run;
};

const std::vector<Verb> &verbs();

void print_help(const Verb &v) {
	std::printf("usage: %s %s\n\n%s\n", NAME, v.usage, v.says);
	if (v.more[0] != '\0') {
		std::printf("\n%s", v.more);
	}
	std::printf("\nexample:\n  %s %s\n", NAME, v.example);
}

int help(const Args &a) {
	if (!a.words.empty()) {
		for (const Verb &v : verbs()) {
			if (a.words[0] == v.name) {
				print_help(v);
				return DONE;
			}
		}
		return fail(USAGE, "no verb \"" + a.words[0] + "\" (" + NAME + " help lists them)");
	}
	std::printf("usage: %s [-C DIR] [-q|-v] VERB ...\n\na chemistry lab from a shell: a bench, commands done to it, time, and what the instruments read\n\n", NAME);
	for (const Verb &v : verbs()) {
		std::printf("  %-10s %s\n", v.name, v.says);
	}
	std::printf("\nevery verb: --help (or %s help VERB); -C DIR as if started in DIR; -q quiet, -v each command on stderr;\n"
				"--no-color (no colour is written yet)\n"
				"exit codes: 0 done; 1 the lab refused a command; 2 a usage or file error; 3 a conservation law moved;\n"
				"130 interrupted\n",
			NAME);
	return DONE;
}

int version(const Args &a) {
	cg_tables *tables = nullptr;
	if (const int status = read_tables(a.value("--data"), tables); status != DONE) {
		return status;
	}
	json out = { { "format", "chemsim-version/1" }, { "name", NAME }, { "build", cg_build_name() }, { "c_api", cg_api_version() } };
	out["species"] = tables != nullptr ? cg_tables_species_count(tables) : cg_species_count();
	out["reactions"] = tables != nullptr ? cg_tables_reaction_count(tables) : cg_reaction_count();
	out["data"] = tables != nullptr ? json(a.value("--data")) : json("built in");
	if (tables != nullptr) {
		out["data_hash"] = cg_tables_hash(tables);
	}
	cg_tables_free(tables);
	if (a.has("--json")) {
		std::printf("%s\n", out.dump(1, '\t').c_str());
	} else {
		std::printf("%s %s (C API %d): %d species and %d reactions, data %s\n", NAME, cg_build_name(), cg_api_version(), out["species"].get<int>(),
				out["reactions"].get<int>(), out["data"].get<std::string>().c_str());
	}
	return DONE;
}

const char *phase_name(int32_t phase) {
	switch (phase) {
	case CG_PHASE_SOLID:
		return "s";
	case CG_PHASE_LIQUID:
		return "l";
	case CG_PHASE_GAS:
		return "g";
	default:
		return "aq";
	}
}

int species(const Args &a) {
	const std::string query = a.words.empty() ? "" : a.words[0];
	json rows = json::array();
	for (int32_t i = 0; i < cg_species_count(); ++i) {
		cg_species_info s{};
		s.size = sizeof s;
		if (cg_species_get(i, &s) != CG_OK || !matches(query, { s.id, s.formula })) {
			continue;
		}
		rows.push_back({ { "id", s.id }, { "formula", s.formula }, { "phase", phase_name(s.phase) }, { "charge", s.charge }, { "molar_mass_g_mol", s.molar_mass } });
	}
	if (a.has("--json")) {
		std::printf("%s\n", json{ { "format", "chemsim-species/1" }, { "species", rows } }.dump(1, '\t').c_str());
	} else {
		for (const json &r : rows) {
			std::printf("%-28s %-18s %-3s %+3d  %10.4f g/mol\n", r["id"].get<std::string>().c_str(), r["formula"].get<std::string>().c_str(),
					r["phase"].get<std::string>().c_str(), r["charge"].get<int>(), r["molar_mass_g_mol"].get<double>());
		}
	}
	if (rows.empty() && !query.empty()) {
		std::fprintf(stderr, "%s: no species matches \"%s\"\n", NAME, query.c_str());
	}
	return DONE;
}

int reactions(const Args &a) {
	const std::string query = a.words.empty() ? "" : a.words[0];
	json rows = json::array();
	for (int32_t i = 0; i < cg_reaction_count(); ++i) {
		const char *id = cg_reaction_id(i);
		const char *equation = cg_reaction_equation(i);
		if (id != nullptr && equation != nullptr && matches(query, { id, equation })) {
			rows.push_back({ { "id", id }, { "equation", equation } });
		}
	}
	if (a.has("--json")) {
		std::printf("%s\n", json{ { "format", "chemsim-reactions/1" }, { "reactions", rows } }.dump(1, '\t').c_str());
	} else {
		for (const json &r : rows) {
			std::printf("%-36s %s\n", r["id"].get<std::string>().c_str(), r["equation"].get<std::string>().c_str());
		}
	}
	if (rows.empty() && !query.empty()) {
		std::fprintf(stderr, "%s: no reaction matches \"%s\"\n", NAME, query.c_str());
	}
	return DONE;
}

// Each file held to the format it names ("format"), by the description the loaders check against
int check(const Args &a) {
	if (a.words.empty()) {
		return fail(USAGE, std::string("check: no file given (") + NAME + " check FILE...)");
	}
	const std::vector<std::string> known = lab::schema::formats();
	json files = json::array();
	int status = DONE;
	for (const std::string &path : a.words) {
		json row = { { "path", path } };
		std::string text, why;
		json doc;
		if (!read_file(path, text)) {
			why = "cannot read it";
		} else {
			try {
				doc = json::parse(text, nullptr, true, true);
			} catch (const std::exception &e) {
				why = std::string("not JSON: ") + e.what();
			}
		}
		if (why.empty() && (!doc.is_object() || !doc.contains("format") || !doc["format"].is_string())) {
			why = "names no format (a \"format\" key, as \"chem-bench/2\")";
		}
		if (why.empty()) {
			row["format"] = doc["format"];
			if (std::find(known.begin(), known.end(), doc["format"].get<std::string>()) == known.end()) {
				why = "no format \"" + doc["format"].get<std::string>() + "\" is known";
			} else {
				lab::schema::check(text, doc["format"].get<std::string>(), why);
			}
		}
		row["ok"] = why.empty();
		if (!why.empty()) {
			row["why"] = why;
			status = USAGE;
			if (!a.has("--json")) {
				std::fprintf(stderr, "%s: %s\n", path.c_str(), why.c_str());
			}
		} else if (!a.has("--json")) {
			std::printf("%s: %s\n", path.c_str(), doc["format"].get<std::string>().c_str());
		}
		files.push_back(row);
	}
	if (a.has("--json")) {
		std::printf("%s\n", json{ { "format", "chemsim-check/1" }, { "files", files } }.dump(1, '\t').c_str());
	}
	return status;
}

// ---- run

volatile std::sig_atomic_t interrupted = 0;

void on_interrupt(int) {
	interrupted = 1;
	static const char said[] = "\ninterrupted: stopping after this command (again: at once)\n";
	(void)!CHEMSIM_WRITE(2, said, sizeof said - 1);
	std::signal(SIGINT, SIG_DFL);
}

// What moved, by name: each element, the energy, the mass (the report's own sums, GAME_SPEC §18 C1-C3)
std::string what_moved(const json &conserved, const json &start) {
	const json &then = conserved.contains("expected") ? conserved.at("expected") : start.at("conserved");
	std::string moved;
	const auto add = [&](const std::string &what) { moved += (moved.empty() ? "" : ", ") + what; };
	for (const auto &[symbol, atoms] : conserved.value("atom_quanta", json::object()).items()) {
		if (!then.contains("atom_quanta") || !then.at("atom_quanta").contains(symbol) || then.at("atom_quanta").at(symbol) != atoms) {
			add(symbol);
		}
	}
	for (const char *key : { "energy_quanta", "charge_quanta" }) {
		if (conserved.contains(key) && then.contains(key) && conserved.at(key) != then.at(key)) {
			add(std::string(key).substr(0, std::strlen(key) - 7));
		}
	}
	return moved.empty() ? "the totals" : moved;
}

int run(const Args &a) {
	if (a.words.size() != 1) {
		return fail(USAGE, std::string("run: one script, a chem-session/1 file (") + NAME + " run SCRIPT)");
	}
	const std::string format = a.values.count("--format") != 0 ? a.value("--format") : "csv";
	if (format != "json" && format != "csv" && format != "wide") {
		return fail(USAGE, "run: --format " + format + ": json, csv or wide");
	}
	const std::string &session_path = a.words[0];
	std::string text;
	if (!read_file(session_path, text)) {
		return fail(USAGE, "cannot read the script \"" + session_path + "\"");
	}
	json session;
	try {
		session = json::parse(text, nullptr, true, true);
	} catch (const std::exception &e) {
		return fail(USAGE, session_path + " is not JSON: " + e.what());
	}
	if (std::string why; !session.is_object() || session.value("format", "") != "chem-session/1" || !lab::schema::check(text, "chem-session/1", why)) {
		return fail(USAGE, session_path + ": " + (why.empty() ? std::string("not a \"chem-session/1\"") : why));
	}
	const fs::path bench_path = a.values.count("--bench") != 0 ? fs::path(a.value("--bench")) : fs::path(session_path).parent_path() / session.value("bench", "");
	std::string bench_text;
	if (!read_file(bench_path, bench_text)) {
		return fail(USAGE, "cannot read the bench \"" + bench_path.string() + "\"");
	}
	cg_tables *tables = nullptr;
	if (const int status = read_tables(a.value("--data"), tables); status != DONE) {
		return status;
	}
	cg_lab *lab = tables != nullptr ? cg_lab_open_on(tables, bench_text.c_str()) : cg_lab_open(bench_text.c_str());
	cg_tables_free(tables); // (the lab keeps its set)
	if (lab == nullptr) {
		return fail(USAGE, bench_path.string() + ": " + cg_last_error());
	}
	cg_lab_set_checking(lab, 0); // (D1: the same digests as checked; the conservation laws compared at the end)
	const json start = json::parse(cg_lab_report(lab));
	const bool verbose = a.has("-v");
	const bool quiet = a.has("-q");

	interrupted = 0;
	std::signal(SIGINT, on_interrupt);
	int status = DONE;
	int done = 0;
	for (const json &command : session.at("script")) {
		if (interrupted != 0) {
			status = INTERRUPTED;
			break;
		}
		json plain = command;
		plain.erase("note");
		const std::string spelled = plain.dump();
		if (cg_lab_command(lab, spelled.c_str()) != CG_OK) {
			std::fprintf(stderr, "%s: command %d refused: %s: %s\n", NAME, done, spelled.c_str(), cg_last_error());
			status = REFUSED;
			break;
		}
		if (verbose) {
			std::fprintf(stderr, "  %3d  %9.1f s  %s\n", done, static_cast<double>(cg_lab_ticks(lab)) / 6.0e7, spelled.c_str());
		}
		++done;
	}
	std::signal(SIGINT, SIG_DFL);
	if (interrupted != 0 && status == DONE) {
		status = INTERRUPTED; // (the last command ended as the interrupt came)
	}

	const json report = json::parse(cg_lab_report(lab));
	const json &conserved = report.at("conserved");
	const bool held = conserved.at("unchanged").get<bool>();
	if (status == DONE && !held) {
		status = MOVED;
		std::fprintf(stderr, "%s: a conservation law moved: %s\n", NAME, what_moved(conserved, start).c_str());
	}
	json result = { { "format", "chemsim-run/1" }, { "script", session_path }, { "bench", bench_path.generic_string() }, { "commands", done },
		{ "of", session.at("script").size() }, { "seconds", static_cast<double>(cg_lab_ticks(lab)) / 6.0e7 }, { "steps", cg_lab_step(lab) },
		{ "digest", cg_lab_digest(lab) }, { "conserved", held }, { "exit", status }, { "version", cg_build_name() } };

	// --save FILE: the lab where it stood (an interrupted run's too)
	if (a.values.count("--save") != 0) {
		const char *saved = cg_lab_save(lab);
		if (saved == nullptr || !write_file(a.value("--save"), saved)) {
			cg_lab_close(lab);
			return fail(USAGE, "cannot write the save \"" + a.value("--save") + "\"");
		}
	}
	// --out DIR: every notebook format, the final save and the run's own record
	if (a.values.count("--out") != 0) {
		const fs::path dir = a.value("--out");
		std::error_code made;
		fs::create_directories(dir, made);
		const char *saved = cg_lab_save(lab);
		bool written = saved != nullptr && write_file(dir / "final.save.json", saved) && write_file(dir / "run.json", result.dump(1, '\t') + "\n");
		for (const auto &[file, f] : { std::pair<const char *, const char *>{ "notebook.json", "json" }, { "notebook.csv", "csv" }, { "notebook-wide.csv", "wide" } }) {
			const char *notebook = cg_lab_notebook(lab, f);
			written = written && notebook != nullptr && write_file(dir / file, notebook);
		}
		if (!written) {
			cg_lab_close(lab);
			return fail(USAGE, "cannot write into \"" + dir.string() + "\"");
		}
	}
	// stdout: one thing, the run's document (--json), else its digest (--digest), else the notebook (--format)
	if (a.has("--json")) {
		const char *notebook = cg_lab_notebook(lab, "json");
		result["notebook"] = notebook != nullptr ? json::parse(notebook) : json();
		std::printf("%s\n", result.dump(1, '\t').c_str());
	} else if (a.has("--digest")) {
		std::printf("%s\n", result["digest"].get<std::string>().c_str());
	} else if (a.values.count("--out") == 0) {
		const char *notebook = cg_lab_notebook(lab, format.c_str());
		std::fputs(notebook != nullptr ? notebook : "", stdout);
	}
	cg_lab_close(lab);
	if (!quiet) {
		std::fprintf(stderr, "%s: %d of %zu commands, %.1f s of the lab's time, %s\n", NAME, done, session.at("script").size(), result["seconds"].get<double>(),
				held ? "every conservation law held" : "a conservation law MOVED");
	}
	return status;
}

const std::vector<Verb> &verbs() {
	static const std::vector<Verb> all = {
		{ "run", "run SCRIPT [--bench FILE] [--data DIR] [--out DIR] [--save FILE] [--format json|csv|wide] [--digest] [--json]",
				"a script (chem-session/1) played on its bench; the notebook out",
				"  --bench FILE    in place of the bench the script names\n"
				"  --data DIR      a table set read from DIR in place of the built-in data\n"
				"  --out DIR       notebook.json, notebook.csv, notebook-wide.csv, final.save.json and run.json into DIR\n"
				"  --save FILE     the lab as it ended (chem-save/2); an interrupted run's where it stood\n"
				"  --format F      the notebook on stdout as json, csv (the default) or wide (a column an instrument)\n"
				"  --digest        stdout the lab's digest alone: the same inputs give the same digest on every machine\n"
				"  --json          stdout one chemsim-run/1 document: the digest, the clock, the laws, the notebook\n",
				"run data/sessions/pressure.json --digest", { "--bench", "--data", "--out", "--save", "--format" }, { "--digest", "--json" }, run },
		{ "check", "check FILE... [--json]", "each file held to the format it names (\"format\": \"chem-bench/2\" ...)", "",
				"check data/benches/lab.json data/sessions/demo.json", {}, { "--json" }, check },
		{ "species", "species [QUERY] [--json]", "the built-in species: id, formula, phase, charge, molar mass (QUERY: a part of an id or a formula)", "",
				"species copper", {}, { "--json" }, species },
		{ "reactions", "reactions [QUERY] [--json]", "the built-in reactions: id and equation (QUERY: a part of either)", "", "reactions CO2", {}, { "--json" },
				reactions },
		{ "version", "version [--data DIR] [--json]", "the build, the C API's version, the data's species and reactions", "", "version --json", { "--data" },
				{ "--json" }, version },
		{ "help", "help [VERB]", "the verbs, or one verb's usage and example", "", "help run", {}, {}, help },
	};
	return all;
}

} // namespace

int main(int argc, char **argv) {
	// the global options first, wherever they stand; then the verb, its words and its options
	static const std::set<std::string> global_values = { "-C" }, global_flags = { "-q", "-v", "--no-color", "--help", "-h" };
	std::vector<std::string> rest;
	Args args;
	for (int i = 1; i < argc; ++i) {
		const std::string s = argv[i];
		if (global_values.count(s) != 0) {
			if (i + 1 >= argc) {
				return fail(USAGE, s + " wants a value");
			}
			args.values[s] = argv[++i];
		} else if (global_flags.count(s) != 0) {
			args.flags.insert(s == "-h" ? "--help" : s);
		} else {
			rest.push_back(s);
		}
	}
	if (args.values.count("-C") != 0) {
		std::error_code moved;
		fs::current_path(args.value("-C"), moved);
		if (moved) {
			return fail(USAGE, "-C " + args.value("-C") + ": " + moved.message());
		}
	}
	if (rest.empty()) {
		Args none;
		help(none);
		return args.has("--help") ? DONE : USAGE;
	}
	const auto verb = std::find_if(verbs().begin(), verbs().end(), [&](const Verb &v) { return rest[0] == v.name; });
	if (verb == verbs().end()) {
		return fail(USAGE, "no verb \"" + rest[0] + "\" (" + NAME + " help lists them)");
	}
	if (args.has("--help")) {
		print_help(*verb);
		return DONE;
	}
	for (size_t i = 1; i < rest.size(); ++i) {
		const std::string &s = rest[i];
		if (s.size() > 1 && s[0] == '-') {
			if (std::find(verb->values.begin(), verb->values.end(), s) != verb->values.end()) {
				if (i + 1 >= rest.size()) {
					return fail(USAGE, std::string(verb->name) + ": " + s + " wants a value");
				}
				args.values[s] = rest[++i];
			} else if (std::find(verb->flags.begin(), verb->flags.end(), s) != verb->flags.end()) {
				args.flags.insert(s);
			} else {
				return fail(USAGE, std::string(verb->name) + ": no option " + s + " (" + NAME + " help " + verb->name + ")");
			}
		} else {
			args.words.push_back(s);
		}
	}
	return verb->run(args);
}
