// chemsim shell (Stage 718, T-HEAD-4; TDD 710 §4): a lab kept open, commands one by one, the clock moved by hand (`wait`,
// `wait until`). Each line is a lab command in words or JSON (help words), or one of the shell's own: read, show,
// export, digest, clock, save FILE, undo, help, quit. Prompts and what it says to stderr; what the lab reads to stdout.
#include "chemsim.hpp"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>

#ifdef _WIN32
#include <io.h> // (Stage 809, Windows) _isatty
#define isatty _isatty
#else
#include <unistd.h>
#endif

namespace chemsim {

namespace {

constexpr size_t UNDO_MOST = 64; // (a save a step back: about 0.2 MB each)
constexpr size_t HISTORY_MOST = 1000;

// The history file: CHEMSIM_HISTORY, else $XDG_STATE_HOME/chemsim/history, else ~/.local/state/chemsim/history
fs::path history_path() {
	if (const char *own = std::getenv("CHEMSIM_HISTORY")) {
		return own;
	}
	if (const char *state = std::getenv("XDG_STATE_HOME"); state != nullptr && *state != '\0') {
		return fs::path(state) / "chemsim" / "history";
	}
	const char *home = std::getenv("HOME");
	return home != nullptr ? fs::path(home) / ".local" / "state" / "chemsim" / "history" : fs::path();
}

std::vector<std::string> split(const std::string &line) {
	std::vector<std::string> out;
	std::istringstream in(line);
	for (std::string w; in >> w;) {
		out.push_back(w);
	}
	return out;
}

void say_help() {
	std::fprintf(stderr, "a lab command in words (%s help words) or JSON, e.g. heat flask with burner, wait 60s;\n"
						 "and the shell's own:\n"
						 "  read [ITEM...] [--json]     what the instruments read now\n"
						 "  show [ITEM...] [--json]     the state, item by item\n"
						 "  export [json|csv|wide]      the notebook\n"
						 "  digest                      the lab's digest     clock   the lab's time\n"
						 "  save FILE                   the lab as a save    undo    the last command undone\n"
						 "  help, quit (or ^D)\n",
			NAME);
}

} // namespace

// shell BENCH|SAVE: the exit code the worst that happened (3 a law moved, 1 a command refused, 0)
int shell(const Args &a) {
	if (a.words.size() != 1) {
		return fail(USAGE, std::string("shell: a bench or a save (") + NAME + " shell BENCH|SAVE)");
	}
	std::string text;
	if (!read_file(a.words[0], text)) {
		return fail(USAGE, "cannot read \"" + a.words[0] + "\"");
	}
	cg_lab *lab = nullptr;
	if (text.find("\"chem-save/") != std::string::npos) {
		if (const int status = open_save(a.words[0], lab); status != DONE) {
			return status;
		}
	} else {
		lab = cg_lab_open(text.c_str());
		if (lab == nullptr) {
			return fail(USAGE, a.words[0] + ": " + cg_last_error());
		}
		cg_lab_set_checking(lab, 0);
	}
	const bool terminal = isatty(0) != 0;
	const fs::path history = terminal ? history_path() : fs::path();
	std::ofstream remembered;
	if (!history.empty()) {
		std::error_code made;
		fs::create_directories(history.parent_path(), made);
		remembered.open(history, std::ios::app);
	}
	if (terminal && !a.has("-q")) {
		std::fprintf(stderr, "%s shell on %s: help for the commands, quit to leave\n", NAME, a.words[0].c_str());
	}
	std::vector<std::string> undo;
	int worst = DONE;
	std::string line;
	// (Stage 718, q207 A) the history the terminal had (its last HISTORY_MOST lines), and Tab completing from the lab
	std::vector<std::string> past;
	if (std::ifstream old(history); terminal && old) {
		for (std::string l; std::getline(old, l);) {
			past.push_back(l);
		}
		if (past.size() > HISTORY_MOST) {
			past.erase(past.begin(), past.end() - static_cast<std::ptrdiff_t>(HISTORY_MOST));
		}
	}
	LineEditor editor(std::move(past));
	const auto complete = [&](const std::string &before) {
		std::vector<std::string> items;
		for (const json &item : json::parse(cg_lab_report(lab)).value("items", json::array())) {
			items.push_back(item.value("id", ""));
		}
		std::vector<std::string> may = completions(before, items);
		if (before.find_first_not_of(' ') == std::string::npos) {
			for (const char *own : { "read", "show", "export", "digest", "clock", "save", "undo", "help", "quit" }) {
				may.push_back(own);
			}
		}
		return may;
	};
	for (;;) {
		char prompt[64];
		std::snprintf(prompt, sizeof prompt, "%s %.1fs> ", NAME, clock(lab));
		if (!editor.read(terminal ? prompt : "", line, complete)) {
			break;
		}
		const std::vector<std::string> words = split(line);
		if (words.empty() || words[0][0] == '#') {
			continue;
		}
		if (remembered.is_open()) {
			remembered << line << '\n' << std::flush;
		}
		const std::string &verb = words[0];
		const bool as_json = words.size() > 1 && words.back() == "--json";
		std::vector<std::string> items(words.begin(), words.end() - (as_json ? 1 : 0));
		if (verb == "quit" || verb == "exit") {
			break;
		} else if (verb == "help" || verb == "?") {
			say_help();
		} else if (verb == "read") {
			print_readings(lab, items, 1, as_json);
		} else if (verb == "show") {
			print_state(lab, items, 1, as_json);
		} else if (verb == "digest") {
			std::printf("%s\n", cg_lab_digest(lab));
		} else if (verb == "clock") {
			std::printf("%.3f s\n", clock(lab));
		} else if (verb == "export") {
			const char *notebook = cg_lab_notebook(lab, words.size() > 1 ? words[1].c_str() : "csv");
			if (notebook == nullptr) {
				std::fprintf(stderr, "%s: export json, csv or wide\n", NAME);
			} else {
				std::fputs(notebook, stdout);
			}
		} else if (verb == "save") {
			const char *saved = cg_lab_save(lab);
			if (words.size() != 2 || saved == nullptr || !write_file(words[1], saved)) {
				std::fprintf(stderr, "%s: save FILE (%s)\n", NAME, words.size() == 2 ? "it cannot be written" : "one file");
			} else if (terminal) {
				std::fprintf(stderr, "saved at %.1f s to %s\n", clock(lab), words[1].c_str());
			}
		} else if (verb == "undo") {
			if (undo.empty()) {
				std::fprintf(stderr, "%s: nothing to undo\n", NAME);
			} else if (cg_lab *before = cg_lab_load(undo.back().c_str())) {
				cg_lab_close(lab);
				lab = before;
				cg_lab_set_checking(lab, 0);
				undo.pop_back();
				if (terminal) {
					std::fprintf(stderr, "undone: the lab at %.1f s\n", clock(lab));
				}
			} else {
				std::fprintf(stderr, "%s: undo: %s\n", NAME, cg_last_error());
			}
		} else {
			json command;
			if (std::string why; !words_to_command(line, command, why)) {
				std::fprintf(stderr, "%s: %s\n", NAME, why.c_str());
				worst = std::max(worst, REFUSED);
				continue;
			}
			const char *saved = cg_lab_save(lab);
			std::string before = saved != nullptr ? saved : "";
			const int status = command_on(lab, command); // (refused, nothing changed; moved, said)
			if (status != REFUSED && !before.empty()) {
				undo.push_back(std::move(before));
				if (undo.size() > UNDO_MOST) {
					undo.erase(undo.begin());
				}
			}
			worst = status == MOVED ? MOVED : std::max(worst, status);
		}
		std::fflush(stdout);
	}
	cg_lab_close(lab);
	if (terminal) {
		std::fputc('\n', stderr);
	}
	return worst;
}

} // namespace chemsim
