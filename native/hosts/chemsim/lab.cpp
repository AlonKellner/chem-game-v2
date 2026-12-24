// chemsim: the lab: run (Stage 711)
#include "chemsim.hpp"

#include "lab/schema.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <csignal>
#include <cstdio>
#include <cstring>

#ifdef _WIN32
#include <io.h> // (Stage 809, Windows) _write
#define write _write
#else
#include <unistd.h>
#endif

namespace chemsim {

namespace {

// ---- run

volatile std::sig_atomic_t interrupted = 0;

void on_interrupt(int) {
	interrupted = 1;
	static const char said[] = "\ninterrupted: stopping after this command (again: at once)\n";
	(void)!write(2, said, sizeof said - 1);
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

// (Stage 717) a command cut to the time left before --until: a wait shortened, a wait_until's timeout; false: none left
bool cut_to(json &command, double left) {
	if (left <= 0.0) {
		return false;
	}
	const std::string verb = command.value("do", "");
	if (verb == "wait" && command.value("seconds", 0.0) > left) {
		command["seconds"] = left;
	} else if (verb == "wait_until" && (!command.contains("timeout") || command.at("timeout").get<double>() > left)) {
		command["timeout"] = left;
	}
	return true;
}

// (Stage 809, TDD 710 §4) run --every TIME: every reading the instruments give (cg_lab_readings, as `read` says them)
// at each whole multiple of TIME on the lab's clock, and once as the run begins. A wait is cut at those moments and a
// wait_until's timeout too, as a logger cuts the lab's steps (Stage 115): the lab between them goes on as it would.
std::string scalar(const json &v);

struct Every {
	double every = 0.0; // seconds; 0: none
	double next = 0.0;
	std::vector<std::string> columns;
	std::vector<std::vector<json>> rows;
};

void take(cg_lab *lab, Every &e) {
	const json readings = json::parse(cg_lab_readings(lab));
	if (e.columns.empty()) {
		for (const auto &[name, r] : readings.items()) {
			(void)r;
			e.columns.push_back(name);
		}
	}
	std::vector<json> row = { clock(lab) };
	for (const std::string &c : e.columns) {
		const json *r = readings.contains(c) ? &readings.at(c) : nullptr;
		row.push_back(r != nullptr && r->is_array() && !r->empty() ? (*r)[0] : json());
	}
	e.rows.push_back(row);
}

std::string every_csv(const Every &e) {
	const auto cell = [](const std::string &x) { return x.find_first_of(",\"\n") == std::string::npos ? x : json(x).dump(); };
	std::string out = "seconds";
	for (const std::string &c : e.columns) {
		out += "," + cell(c);
	}
	out += "\n";
	for (const auto &row : e.rows) {
		for (size_t i = 0; i < row.size(); ++i) {
			out += (i == 0 ? "" : ",") + (row[i].is_null() ? std::string() : scalar(row[i]));
		}
		out += "\n";
	}
	return out;
}

// a command done, a wait or a wait_until cut at --every's moments (a reading taken at each); CG_OK or the lab's refusal
int command_every(cg_lab *lab, const json &command, Every &e) {
	const std::string verb = command.value("do", "");
	if (e.every <= 0.0 || (verb != "wait" && verb != "wait_until")) {
		return cg_lab_command(lab, command.dump().c_str());
	}
	constexpr double EPS = 1e-9;
	const bool until = verb == "wait_until";
	const double end = clock(lab) + (until ? (command.contains("timeout") ? command.at("timeout").get<double>() : 1e300) : command.value("seconds", 0.0));
	while (e.next < end - EPS) {
		json part = command;
		const double before = clock(lab);
		part[until ? "timeout" : "seconds"] = e.next - before;
		const int status = e.next - before > EPS ? cg_lab_command(lab, part.dump().c_str()) : CG_OK;
		if (status == CG_OK && until && clock(lab) < e.next - EPS) {
			return CG_OK; // (its condition met before the moment)
		}
		if (status != CG_OK && !(until && clock(lab) >= e.next - EPS)) {
			return status; // (refused for its own reason)
		}
		take(lab, e);
		e.next += e.every;
		if (status == CG_OK && until) {
			return CG_OK; // (met at the moment itself)
		}
	}
	json last = command;
	if (!until || command.contains("timeout")) {
		last[until ? "timeout" : "seconds"] = std::max(0.0, end - clock(lab));
	}
	return end - clock(lab) > EPS || until ? cg_lab_command(lab, last.dump().c_str()) : CG_OK;
}

// The lab written where --save says, else to stdout (step, do: data to stdout)
int put_save(cg_lab *lab, const Args &a) {
	const char *saved = cg_lab_save(lab);
	if (saved == nullptr) {
		return fail(USAGE, std::string("the lab cannot be saved: ") + cg_last_error());
	}
	if (a.values.count("--save") == 0) {
		std::fputs(saved, stdout);
		return DONE;
	}
	return write_file(a.value("--save"), saved) ? DONE : fail(USAGE, "cannot write the save \"" + a.value("--save") + "\"");
}


// "flask celsius" is ITEM's where its name begins with ITEM and a space
bool of_items(const std::string &name, const std::vector<std::string> &items, size_t from) {
	if (items.size() <= from) {
		return true;
	}
	return std::any_of(items.begin() + static_cast<std::ptrdiff_t>(from), items.end(), [&](const std::string &i) { return name == i || name.rfind(i + " ", 0) == 0; });
}

std::string scalar(const json &v) {
	if (v.is_number_float()) {
		char out[32];
		std::snprintf(out, sizeof out, "%.6g", v.get<double>());
		return out;
	}
	return v.is_string() ? v.get<std::string>() : v.dump();
}

// What a lab holds, item by item, as rows (item, what, value): what show prints and diff compares
std::vector<std::array<std::string, 3>> rows_of(const json &report) {
	std::vector<std::array<std::string, 3>> rows;
	rows.push_back({ "lab", "seconds", scalar(report.value("seconds", json(0.0))) });
	for (const json &item : report.value("items", json::array())) {
		const std::string id = item.value("id", "?");
		for (const auto &[key, v] : item.items()) {
			if (key != "id" && key != "contents" && v.is_primitive() && !v.is_null()) {
				rows.push_back({ id, key, scalar(v) });
			}
		}
		for (const json &c : item.value("contents", json::array())) {
			const std::string name = c.value("written", c.value("formula", std::string("?"))) + "(" + c.value("phase", std::string("?")) + ")" + (c.value("wall", false) ? " on the wall" : "");
			rows.push_back({ id, name, scalar(c.value("g", json(0.0))) + " g" });
		}
	}
	return rows;
}

} // namespace

// A command done to a lab, its laws compared after (exit 3 where one moved)
int command_on(cg_lab *lab, const json &command) {
	const json start = json::parse(cg_lab_report(lab));
	if (cg_lab_command(lab, command.dump().c_str()) != CG_OK) {
		return fail(REFUSED, "refused: " + command.dump() + ": " + cg_last_error());
	}
	const json conserved = json::parse(cg_lab_report(lab)).at("conserved");
	if (!conserved.at("unchanged").get<bool>()) {
		return fail(MOVED, "a conservation law moved: " + what_moved(conserved, start));
	}
	return DONE;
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
	if (is_words(text)) {
		// (Stage 717) a script in words (TDD 710 §5)
		if (std::string why; !words_to_session(text, session, why)) {
			return fail(USAGE, session_path + ": " + why);
		}
		if (!session.contains("bench") && a.values.count("--bench") == 0 && a.values.count("--from") == 0) {
			return fail(USAGE, session_path + ": names no bench (a line `bench PATH`, or --bench FILE, or --from SAVE)");
		}
	} else {
		try {
			session = json::parse(text, nullptr, true, true);
		} catch (const std::exception &e) {
			return fail(USAGE, session_path + " is not JSON: " + e.what());
		}
	}
	if (std::string why; !session.is_object() || session.value("format", "") != "chem-session/1" || !lab::schema::check(session.dump(), "chem-session/1", why)) {
		return fail(USAGE, session_path + ": " + (why.empty() ? std::string("not a \"chem-session/1\"") : why));
	}
	// (Stage 809) --every TIME: the readings at that interval (1 s to an hour of the lab's time)
	Every every;
	if (a.values.count("--every") != 0) {
		std::string why;
		if (!parse_time(a.value("--every"), every.every, why) || every.every < 1.0 || every.every > 3600.0) {
			return fail(USAGE, "run: --every " + a.value("--every") + ": " + (why.empty() ? std::string("1 s to 1 h, with its unit (10s, 5m)") : why));
		}
	}
	// (Stage 717) --until TIME: the lab's clock where the run stops (the script cut there, or the lab left to itself to it)
	double until = -1.0;
	if (a.values.count("--until") != 0) {
		if (std::string why; !parse_time(a.value("--until"), until, why)) {
			return fail(USAGE, "run: --until " + a.value("--until") + ": " + why);
		}
	}
	fs::path bench_path;
	cg_lab *lab = nullptr;
	if (a.values.count("--from") != 0) {
		// (Stage 717) on a save, from where it stood: the script's bench not read
		if (a.values.count("--bench") != 0 || a.values.count("--data") != 0) {
			return fail(USAGE, "run: --from takes neither --bench nor --data (a save holds its lab, on the build's data)");
		}
		bench_path = a.value("--from");
		if (const int status = open_save(bench_path.string(), lab); status != DONE) {
			return status;
		}
	} else {
		bench_path = a.values.count("--bench") != 0 ? fs::path(a.value("--bench")) : fs::path(session_path).parent_path() / session.value("bench", "");
		std::string bench_text;
		if (!read_file(bench_path, bench_text)) {
			return fail(USAGE, "cannot read the bench \"" + bench_path.string() + "\"");
		}
		cg_tables *tables = nullptr;
		if (const int status = read_tables(a.value("--data"), tables); status != DONE) {
			return status;
		}
		lab = tables != nullptr ? cg_lab_open_on(tables, bench_text.c_str()) : cg_lab_open(bench_text.c_str());
		cg_tables_free(tables); // (the lab keeps its set)
		if (lab == nullptr) {
			return fail(USAGE, bench_path.string() + ": " + cg_last_error());
		}
	}
	cg_lab_set_checking(lab, 0); // (D1: the same digests as checked; the conservation laws compared at the end)
	const json start = json::parse(cg_lab_report(lab));
	const bool verbose = a.has("-v");
	const bool quiet = a.has("-q");

	if (every.every > 0.0) { // (Stage 809) the first row as the run begins; the next at the next whole multiple
		take(lab, every);
		every.next = (std::floor(clock(lab) / every.every + 1e-9) + 1.0) * every.every;
	}
	interrupted = 0;
	std::signal(SIGINT, on_interrupt);
	int status = DONE;
	int done = 0;
	std::string log;
	for (const json &command : session.at("script")) {
		if (interrupted != 0) {
			status = INTERRUPTED;
			break;
		}
		json plain = command;
		plain.erase("note");
		if (until >= 0.0 && !cut_to(plain, until - clock(lab))) {
			break; // (the clock at --until: the rest not done)
		}
		const std::string spelled = plain.dump();
		if (command_every(lab, plain, every) != CG_OK) {
			log += "  refused: " + spelled + ": " + cg_last_error() + "\n";
			std::fprintf(stderr, "%s: command %d refused: %s: %s\n", NAME, done, spelled.c_str(), cg_last_error());
			status = REFUSED;
			break;
		}
		char line[64];
		std::snprintf(line, sizeof line, "  %3d  %9.1f s  ", done, clock(lab));
		log += line + spelled + "\n"; // (Stage 734: a run folder's log.txt)
		if (verbose) {
			std::fprintf(stderr, "%s%s\n", line, spelled.c_str());
		}
		++done;
	}
	if (status == DONE && interrupted == 0 && until > clock(lab)) {
		// (Stage 717) the script done before --until: the lab left to itself until then
		if (command_every(lab, json{ { "do", "wait" }, { "seconds", until - clock(lab) } }, every) != CG_OK) {
			std::fprintf(stderr, "%s: the wait to --until refused: %s\n", NAME, cg_last_error());
			status = REFUSED;
		}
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
		{ "of", session.at("script").size() }, { "seconds", clock(lab) }, { "steps", cg_lab_step(lab) },
		{ "digest", cg_lab_digest(lab) }, { "conserved", held }, { "exit", status }, { "version", cg_build_name() } };

	// --save FILE: the lab where it stood (an interrupted run's too)
	if (a.values.count("--save") != 0) {
		const char *saved = cg_lab_save(lab);
		if (saved == nullptr || !write_file(a.value("--save"), saved)) {
			cg_lab_close(lab);
			return fail(USAGE, "cannot write the save \"" + a.value("--save") + "\"");
		}
	}
	// --out DIR: every notebook format, the final save and the run's own record; (Stage 734) in a lab folder, without
	// --out, the run's own folder there (runs/<date>-<time>-<script>), with its log and its inputs' hashes
	const fs::path out_dir = a.values.count("--out") != 0 ? fs::path(a.value("--out")) : run_folder(session_path);
	if (!out_dir.empty()) {
		std::string bench_text;
		result["inputs"] = { { "script", fnv1a(text) }, { "bench", read_file(bench_path, bench_text) ? json(fnv1a(bench_text)) : json() },
			{ "data", a.values.count("--data") != 0 ? json(a.value("--data")) : json("built in") } };
	}
	if (!out_dir.empty()) {
		const fs::path dir = out_dir;
		std::error_code made;
		fs::create_directories(dir, made);
		const char *saved = cg_lab_save(lab);
		bool written = saved != nullptr && write_file(dir / "final.save.json", saved) && write_file(dir / "run.json", result.dump(1, '\t') + "\n");
		char summary[160];
		std::snprintf(summary, sizeof summary, "%d of %zu commands, %.1f s of the lab's time, exit %d, %s\n", done, session.at("script").size(), clock(lab), status,
				held ? "every conservation law held" : "a conservation law MOVED");
		written = written && write_file(dir / "log.txt", log + summary);
		for (const auto &[file, f] : { std::pair<const char *, const char *>{ "notebook.json", "json" }, { "notebook.csv", "csv" }, { "notebook-wide.csv", "wide" } }) {
			const char *notebook = cg_lab_notebook(lab, f);
			written = written && notebook != nullptr && write_file(dir / file, notebook);
		}
		if (every.every > 0.0) {
			written = written && write_file(dir / "readings.csv", every_csv(every)); // (Stage 809)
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
		if (every.every > 0.0) { // (Stage 809)
			result["readings"] = { { "every", every.every }, { "columns", every.columns }, { "rows", every.rows } };
		}
		std::printf("%s\n", result.dump(1, '\t').c_str());
	} else if (a.has("--digest")) {
		std::printf("%s\n", result["digest"].get<std::string>().c_str());
	} else if (a.values.count("--out") == 0 && every.every > 0.0 && a.values.count("--format") == 0) {
		std::fputs(every_csv(every).c_str(), stdout); // (Stage 809) --every: its readings, the notebook with --format or --out
	} else if (a.values.count("--out") == 0) {
		const char *notebook = cg_lab_notebook(lab, format.c_str());
		std::fputs(notebook != nullptr ? notebook : "", stdout);
	}
	cg_lab_close(lab);
	if (!quiet) {
		std::fprintf(stderr, "%s: %d of %zu commands, %.1f s of the lab's time, %s\n", NAME, done, session.at("script").size(), result["seconds"].get<double>(),
				held ? "every conservation law held" : "a conservation law MOVED");
		if (a.values.count("--out") == 0 && !out_dir.empty()) {
			std::fprintf(stderr, "%s: the run kept in %s\n", NAME, out_dir.string().c_str());
		}
	}
	return status;
}

// (Stage 717) step SAVE --for TIME: the lab left to itself; the save after it to stdout or --save
int step(const Args &a) {
	double seconds = 0.0;
	if (a.words.size() != 1 || a.values.count("--for") == 0) {
		return fail(USAGE, std::string("step: one save and --for TIME (") + NAME + " step SAVE --for 60s)");
	}
	if (std::string why; !parse_time(a.value("--for"), seconds, why)) {
		return fail(USAGE, "step: --for " + a.value("--for") + ": " + why);
	}
	cg_lab *lab = nullptr;
	if (const int status = open_save(a.words[0], lab); status != DONE) {
		return status;
	}
	int status = command_on(lab, json{ { "do", "wait" }, { "seconds", seconds } });
	if (status != REFUSED) {
		if (const int put = put_save(lab, a); put != DONE) {
			status = put;
		}
	}
	cg_lab_close(lab);
	return status;
}

// (Stage 717) do SAVE COMMAND: one command done to a save, in words or as the lab's JSON
int do_(const Args &a) {
	if (a.words.size() != 2) {
		return fail(USAGE, std::string("do: a save and one command (") + NAME + " do SAVE '{\"do\": \"wait\", \"seconds\": 60}')");
	}
	json command;
	if (std::string why; !words_to_command(a.words[1], command, why)) {
		return fail(USAGE, "do: " + why);
	}
	cg_lab *lab = nullptr;
	if (const int status = open_save(a.words[0], lab); status != DONE) {
		return status;
	}
	int status = command_on(lab, command);
	if (status != REFUSED) {
		if (const int put = put_save(lab, a); put != DONE) {
			status = put;
		}
	}
	cg_lab_close(lab);
	return status;
}

// (Stage 718) what the instruments of a lab read now (ITEMs from items[from]: theirs alone), as read prints it
void print_readings(cg_lab *lab, const std::vector<std::string> &items, size_t from, bool as_json) {
	const json readings = json::parse(cg_lab_readings(lab));
	json out = json::object();
	for (const auto &[name, r] : readings.items()) {
		if (of_items(name, items, from) && r.is_array() && r.size() >= 2) {
			out[name] = { { "value", r[0] }, { "resolution", r[1] } };
			if (r.size() >= 3 && r[2].is_boolean() && r[2].get<bool>()) {
				out[name]["resolution_is_share"] = true;
			}
		}
	}
	if (as_json) {
		std::printf("%s\n", json{ { "format", "chemsim-readings/1" }, { "seconds", clock(lab) }, { "readings", out } }.dump(1, '\t').c_str());
	} else {
		for (const auto &[name, r] : out.items()) {
			const bool share = r.value("resolution_is_share", false);
			std::printf("%-36s %14s  +/- %s%s\n", name.c_str(), scalar(r["value"]).c_str(), share ? scalar(json(r["resolution"].get<double>() * 100.0)).c_str() : scalar(r["resolution"]).c_str(), share ? " %" : "");
		}
	}
	if (out.empty() && items.size() > from) {
		std::fprintf(stderr, "%s: no reading of %s\n", NAME, items[from].c_str());
	}
}

// (Stage 718) a lab's state, item by item (the lab's report), as show prints it
void print_state(cg_lab *lab, const std::vector<std::string> &items, size_t from, bool as_json) {
	json report = json::parse(cg_lab_report(lab));
	json kept = json::array();
	for (const json &item : report.value("items", json::array())) {
		if (of_items(item.value("id", ""), items, from)) {
			kept.push_back(item);
		}
	}
	if (as_json) {
		std::printf("%s\n", json{ { "format", "chemsim-show/1" }, { "seconds", clock(lab) }, { "items", kept }, { "conserved", report.value("conserved", json()) } }.dump(1, '\t').c_str());
		return;
	}
	std::string last;
	for (const auto &row : rows_of(json{ { "seconds", clock(lab) }, { "items", kept } })) {
		if (row[0] != last) {
			std::printf("%s%s\n", last.empty() ? "" : "\n", row[0].c_str());
			last = row[0];
		}
		std::printf("  %-28s %s\n", row[1].c_str(), row[2].c_str());
	}
}

// (Stage 717) read SAVE [ITEM...]: what the instruments read now, each with its resolution
int read(const Args &a) {
	if (a.words.empty()) {
		return fail(USAGE, std::string("read: a save (") + NAME + " read SAVE [ITEM...])");
	}
	cg_lab *lab = nullptr;
	if (const int status = open_save(a.words[0], lab); status != DONE) {
		return status;
	}
	print_readings(lab, a.words, 1, a.has("--json"));
	cg_lab_close(lab);
	return DONE;
}

// (Stage 717) show SAVE [ITEM...]: the whole state, item by item (the lab's report)
int show(const Args &a) {
	if (a.words.empty()) {
		return fail(USAGE, std::string("show: a save (") + NAME + " show SAVE [ITEM...])");
	}
	cg_lab *lab = nullptr;
	if (const int status = open_save(a.words[0], lab); status != DONE) {
		return status;
	}
	print_state(lab, a.words, 1, a.has("--json"));
	cg_lab_close(lab);
	return DONE;
}

// (Stage 717) export SAVE|RUN: a save's notebook, or a run folder's (run --out), in one format
int export_(const Args &a) {
	const std::string format = a.values.count("--format") != 0 ? a.value("--format") : "csv";
	static const std::map<std::string, std::string> files = { { "json", "notebook.json" }, { "csv", "notebook.csv" }, { "wide", "notebook-wide.csv" } };
	if (a.words.size() != 1 || files.count(format) == 0) {
		return fail(USAGE, std::string("export: a save or a run folder, --format json|csv|wide (") + NAME + " export SAVE --format csv)");
	}
	std::string text;
	std::error_code none;
	if (fs::is_directory(a.words[0], none)) {
		if (!read_file(fs::path(a.words[0]) / files.at(format), text)) {
			return fail(USAGE, a.words[0] + ": no " + files.at(format) + " (a folder of run --out)");
		}
	} else {
		cg_lab *lab = nullptr;
		if (const int status = open_save(a.words[0], lab); status != DONE) {
			return status;
		}
		const char *notebook = cg_lab_notebook(lab, format.c_str());
		text = notebook != nullptr ? notebook : "";
		cg_lab_close(lab);
	}
	if (a.values.count("--out") == 0) {
		std::fputs(text.c_str(), stdout);
		return DONE;
	}
	return write_file(a.value("--out"), text) ? DONE : fail(USAGE, "cannot write \"" + a.value("--out") + "\"");
}

// (Stage 717) diff SAVE SAVE: what differs between two labs, item by item; the same digest, the same lab
int diff(const Args &a) {
	if (a.words.size() != 2) {
		return fail(USAGE, std::string("diff: two saves (") + NAME + " diff A.json B.json)");
	}
	json reports[2];
	std::string digests[2];
	for (int n = 0; n < 2; ++n) {
		cg_lab *lab = nullptr;
		if (const int status = open_save(a.words[static_cast<size_t>(n)], lab); status != DONE) {
			return status;
		}
		reports[n] = json::parse(cg_lab_report(lab));
		reports[n]["seconds"] = clock(lab);
		digests[n] = cg_lab_digest(lab);
		cg_lab_close(lab);
	}
	std::map<std::pair<std::string, std::string>, std::array<std::string, 2>> both;
	for (int n = 0; n < 2; ++n) {
		for (const auto &row : rows_of(reports[n])) {
			both[{ row[0], row[1] }][static_cast<size_t>(n)] = row[2];
		}
	}
	json changes = json::array();
	for (const auto &[key, values] : both) {
		if (values[0] != values[1]) {
			changes.push_back({ { "item", key.first }, { "what", key.second }, { "a", values[0].empty() ? json() : json(values[0]) }, { "b", values[1].empty() ? json() : json(values[1]) } });
		}
	}
	const bool same = digests[0] == digests[1];
	if (a.has("--json")) {
		std::printf("%s\n", json{ { "format", "chemsim-diff/1" }, { "same", same }, { "changes", changes } }.dump(1, '\t').c_str());
	} else if (same) {
		std::printf("the same lab (digest %s)\n", digests[0].c_str());
	} else {
		for (const json &c : changes) {
			std::printf("%-16s %-28s %16s -> %s\n", c["item"].get<std::string>().c_str(), c["what"].get<std::string>().c_str(), c["a"].is_null() ? "(none)" : c["a"].get<std::string>().c_str(),
					c["b"].is_null() ? "(none)" : c["b"].get<std::string>().c_str());
		}
		if (changes.empty()) {
			std::printf("the labs differ in what no reading shows (digests %.12s and %.12s)\n", digests[0].c_str(), digests[1].c_str());
		}
	}
	return DONE;
}

} // namespace chemsim
