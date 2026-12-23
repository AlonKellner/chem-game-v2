// chemsim (Stage 711, T-HEAD-2, R-HEAD-1; the surface: docs/TDD_710_CHEMSIM_COMMANDS.md): the lab from a shell, on
// the C API (GAME_SPEC §13, §14) and the formats' own check (lab/schema.hpp). No screen, no repository: the data is the
// build's own, or a table set given with --data. Data to stdout, everything else to stderr; --json a named format.
#include "chemsim.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <functional>

namespace chemsim {

namespace {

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

std::string upper_name() {
	std::string out = NAME;
	for (char &c : out) {
		c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
	}
	return out;
}

// (Stage 739, T-HEAD-6) roff's text: a line starting with . or ' escaped, backslashes and hyphens as roff wants them
std::string roff(const std::string &text) {
	std::string out;
	for (size_t i = 0; i < text.size(); ++i) {
		const char c = text[i];
		if (c == '\\') {
			out += "\\e";
		} else if (c == '-') {
			out += "\\-";
		} else if ((c == '.' || c == '\'') && (i == 0 || text[i - 1] == '\n')) {
			out += "\\&";
			out += c;
		} else {
			out += c;
		}
	}
	return out;
}

// (Stage 739) the manual page, from the verbs' own table: `help` and the man page one source
void print_man() {
	std::printf(".TH %s 1 \"\" \"%s %s\" \"User Commands\"\n.SH NAME\n%s \\- a chemistry lab from a shell\n", upper_name().c_str(), NAME, cg_build_name(), NAME);
	std::printf(".SH SYNOPSIS\n.B %s\n[\\-C DIR] [\\-\\-config FILE] [\\-q|\\-v] VERB ...\n", NAME);
	std::printf(".SH DESCRIPTION\n%s", roff("A bench (what is on the table and in each vessel), commands done to it, time, and what the instruments read. "
										  "The lab follows mechanical, physical and chemical laws, with the conservation laws held as invariants: the same inputs "
										  "give the same lab, digest and all, on every machine. Data goes to stdout, everything else to stderr; --json a named "
										  "format.\n")
												.c_str());
	std::printf(".SH VERBS\n");
	for (const Verb &v : verbs()) {
		std::printf(".TP\n.B %s %s\n%s\n", NAME, roff(v.usage).c_str(), roff(v.says).c_str());
		if (v.more[0] != '\0') {
			std::printf(".RS\n.nf\n%s.fi\n.RE\n", roff(v.more).c_str());
		}
		std::printf(".RS\nExample:\n.B %s %s\n.RE\n", NAME, roff(v.example).c_str());
	}
	std::printf(".SH \"COMMANDS IN WORDS\"\n%s", roff(std::string("A script (.chem), `do` and `shell` take the lab's commands in words, one a line, # a note: ") + NAME +
														   " help words lists the phrases, " + NAME + " help words fields every command's fields and their units.\n")
															   .c_str());
	std::printf(".SH SETTINGS\n%s", roff(std::string("data (a table set folder, --data) and notebook (csv, json or wide, --format). A flag wins over CHEMSIM_DATA "
												 "and CHEMSIM_NOTEBOOK, which win over the lab folder's chemsim.json, then over the user's (") +
										 "$XDG_CONFIG_HOME/chemsim/config.json, ~/.config/chemsim/config.json; --config FILE in its place), then over the built-in "
										 "default. " + NAME + " config list says where each came from.\n")
										 .c_str());
	std::printf(".SH FILES\n%s", roff("A lab folder holds chemsim.json, benches/, scripts/, saves/ and runs/ (" + std::string(NAME) +
										  " init). A run in one keeps runs/<date>-<time>-<script>/: the notebook in each format, final.save.json, log.txt "
										  "and run.json.\n")
										  .c_str());
	std::printf(".SH \"EXIT STATUS\"\n.TP\n0\ndone\n.TP\n1\nthe lab refused a command (said which)\n.TP\n2\na usage or file error\n.TP\n3\n"
				"a conservation law moved (said which: the engine's fault, reported)\n.TP\n130\ninterrupted\n");
	std::printf(".SH \"SEE ALSO\"\n%s", roff(std::string(NAME) + " help VERB; " + NAME + " completion bash|zsh|fish.\n").c_str());
}

int help(const Args &a) {
	if (a.has("--man")) {
		print_man();
		return DONE;
	}
	if (!a.words.empty() && a.words[0] == "words") {
		if (a.words.size() > 1 && a.words[1] == "fields") {
			print_fields();
		} else {
			print_words(a.has("--json"));
		}
		return DONE;
	}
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
	std::printf("\nevery verb: --help (or %s help VERB); -C DIR as if started in DIR; --config FILE in place of the user's settings;\n"
				"-q quiet, -v each command on stderr;\n"
				"--no-color (no colour is written yet)\n"
				"exit codes: 0 done; 1 the lab refused a command; 2 a usage or file error; 3 a conservation law moved;\n"
				"130 interrupted\n",
			NAME);
	return DONE;
}

int completion(const Args &a);

const std::vector<Verb> &verbs() {
	static const std::vector<Verb> all = {
		{ "run", "run SCRIPT [--bench FILE | --from SAVE] [--until TIME] [--every TIME] [--data DIR] [--out DIR] [--save FILE] [--format json|csv|wide] [--digest] [--json]",
				"a script (chem-session/1) played on its bench, or on a save from where it stood; the notebook out",
				"  --bench FILE    in place of the bench the script names\n"
				"  --from SAVE     on a save (chem-save/2), from where it stood: as that lab would have gone on\n"
				"  --until TIME    stop when the lab's clock reads TIME (90s, 15m, 2h): the script cut there, or the lab left\n"
				"                  to itself until then\n"
				"  --every TIME    (Stage 809) every reading the instruments give, at each multiple of TIME (1s to 1h) and as the\n"
				"                  run begins: a CSV on stdout (the notebook with --format), readings.csv in --out, in --json\n"
				"  --data DIR      a table set read from DIR in place of the built-in data\n"
				"  --out DIR       notebook.json, notebook.csv, notebook-wide.csv, final.save.json and run.json into DIR\n"
				"  --save FILE     the lab as it ended (chem-save/2); an interrupted run's where it stood\n"
				"  --format F      the notebook on stdout as json, csv (the default) or wide (a column an instrument)\n"
				"  --digest        stdout the lab's digest alone: the same inputs give the same digest on every machine\n"
				"  --json          stdout one chemsim-run/1 document: the digest, the clock, the laws, the notebook\n",
				"run data/sessions/pressure.json --save pressure.save.json --digest", { "--bench", "--from", "--until", "--every", "--data", "--out", "--save", "--format" }, { "--digest", "--json" }, run },
		{ "step", "step SAVE --for TIME [--save FILE]", "a save left to itself for TIME (90s, 15m, 2h); the save after it to stdout, or --save",
				"  --for TIME      how long, with its unit\n  --save FILE     the save after it into FILE (else stdout)\n",
				"step pressure.save.json --for 60s --save later.save.json", { "--for", "--save" }, {}, step },
		{ "do", "do SAVE COMMAND [--save FILE]", "one command done to a save, in words (help words) or as JSON; the save after it to stdout, or --save",
				"  --save FILE     the save after it into FILE (else stdout)\n",
				"do later.save.json 'valve burner 0' --save later.save.json", { "--save" }, {}, do_ },
		{ "read", "read SAVE [ITEM...] [--json]", "what the instruments read now, each reading with its resolution (an item's, or all)", "",
				"read pressure.save.json flask", {}, { "--json" }, read },
		{ "show", "show SAVE [ITEM...] [--json]", "the whole state, item by item: each vessel's temperature, volumes and contents", "",
				"show pressure.save.json flask", {}, { "--json" }, show },
		{ "export", "export SAVE|RUN [--format json|csv|wide] [--out FILE]", "a save's notebook, or a run folder's (run --out), in one format", "",
				"export pressure.save.json --format wide", { "--format", "--out" }, {}, export_ },
		{ "diff", "diff SAVE SAVE [--json]", "what differs between two labs, item by item (the same digest: the same lab)", "",
				"diff pressure.save.json later.save.json", {}, { "--json" }, diff },
		{ "shell", "shell BENCH|SAVE", "a lab kept open: commands one by one, the clock moved by hand, undo, save (help in it)", "",
				"shell pressure.save.json", {}, {}, shell },
		{ "check", "check FILE... [--json] | check SCRIPT --words", "each file held to the format it names (\"format\": \"chem-bench/2\" ...)",
				"  --words         (Stage 809) a script said in words (help words): each command as the phrase that reads back to it,\n"
				"                  else by its fields; its notes as comments. The same lab: run it with the bench it names\n",
				"check data/benches/lab.json data/sessions/demo.json", {}, { "--json", "--words" }, check },
		{ "species", "species [QUERY] [--json]", "the built-in species: id, formula, phase, charge, molar mass (QUERY: a part of an id or a formula)", "",
				"species copper", {}, { "--json" }, species },
		{ "reactions", "reactions [QUERY] [--json]", "the built-in reactions: id and equation (QUERY: a part of either)", "", "reactions CO2", {}, { "--json" },
				reactions },
		{ "version", "version [--data DIR] [--json]", "the build, the C API's version, the data's species and reactions", "", "version --json", { "--data" },
				{ "--json" }, version },
		{ "init", "init [DIR] [--template NAME]", "a lab folder: chemsim.json, benches/ scripts/ saves/ runs/ (a run in it keeps its outputs in runs/)",
				"  --template NAME  empty (the default), demo, pressure or titration: a bench and a script to start from\n",
				"init --template titration", { "--template" }, {}, init },
		{ "new", "new bench FILE [--template NAME] | new script FILE [--bench FILE]", "a bench or a script to edit, from a template",
				"  --template NAME  the bench of demo (the default), pressure or titration\n  --bench FILE     the bench the script names\n",
				"new script scripts/mine.chem --bench benches/titration.json", { "--template", "--bench" }, {}, new_ },
		{ "runs", "runs [--json]", "the lab folder's runs (runs/<date>-<time>-<script>), newest first", "", "runs", {}, { "--json" }, runs },
		{ "config", "config list|get KEY|set KEY VALUE|unset KEY|path|edit [--user] [--json]",
				"the settings (data, notebook) and where each came from: a flag, CHEMSIM_<SETTING>, the lab folder's chemsim.json, the user's",
				"  --user          the user's file (~/.config/chemsim/config.json) even in a lab folder\n", "config list", {}, { "--user", "--json" }, config },
		{ "data", "data check DIR [--json]", "a table set of one's own read as --data DIR would read it", "", "data check data", {}, { "--json" }, data },
		{ "completion", "completion bash|zsh|fish", "the shell's completion script (bash: source <(chemsim completion bash))", "", "completion bash", {}, {},
				completion },
		{ "help", "help [VERB | words [fields]] [--json] [--man]", "the verbs, or one verb's usage and example; words: commands in words, its phrases",
				"  --man           the manual page (roff), from the same table: chemsim help --man > chemsim.1\n", "help words", {}, { "--json", "--man" }, help },
	};
	return all;
}

// (Stage 734) the shell's completion script, from the verbs' own table
int completion(const Args &a) {
	const std::string shell = a.words.size() == 1 ? a.words[0] : "";
	if (shell != "bash" && shell != "zsh" && shell != "fish") {
		return fail(USAGE, std::string("completion: bash, zsh or fish (") + NAME + " completion bash)");
	}
	std::string names, cases, fish;
	const std::string fn = std::string("_") + NAME;
	for (const Verb &v : verbs()) {
		names += (names.empty() ? "" : " ") + std::string(v.name);
		std::string options = "--help";
		for (const auto &o : v.values) {
			options += " " + o;
		}
		for (const auto &o : v.flags) {
			options += " " + o;
		}
		cases += "\t\t" + std::string(v.name) + ") opts=\"" + options + "\" ;;\n";
		fish += std::string("complete -c ") + NAME + " -n '__fish_use_subcommand' -a " + v.name + " -d '" + std::string(v.says).substr(0, 60) + "'\n";
		for (const auto &o : v.values) {
			fish += std::string("complete -c ") + NAME + " -n '__fish_seen_subcommand_from " + v.name + "' -l " + o.substr(2) + " -r\n";
		}
		for (const auto &o : v.flags) {
			if (o.rfind("--", 0) == 0) {
				fish += std::string("complete -c ") + NAME + " -n '__fish_seen_subcommand_from " + v.name + "' -l " + o.substr(2) + "\n";
			}
		}
	}
	if (shell == "fish") {
		std::printf("# %s's completion for fish: %s completion fish | source\n%s", NAME, NAME, fish.c_str());
		return DONE;
	}
	if (shell == "zsh") {
		std::printf("# %s's completion for zsh: source <(%s completion zsh)\nautoload -U +X bashcompinit && bashcompinit\n", NAME, NAME);
	} else {
		std::printf("# %s's completion for bash: source <(%s completion bash)\n", NAME, NAME);
	}
	std::printf("%s() {\n"
				"\tlocal cur=${COMP_WORDS[COMP_CWORD]} opts\n"
				"\tif [ \"$COMP_CWORD\" -eq 1 ]; then COMPREPLY=($(compgen -W \"%s\" -- \"$cur\")); return; fi\n"
				"\tcase ${COMP_WORDS[1]} in\n%s\t\t*) opts=\"--help\" ;;\n\tesac\n"
				"\tcase $cur in -*) COMPREPLY=($(compgen -W \"$opts -C -q -v --no-color --config\" -- \"$cur\")) ;; *) COMPREPLY=() ;; esac\n"
				"}\ncomplete -o default -F %s %s\n",
			fn.c_str(), names.c_str(), cases.c_str(), fn.c_str(), NAME);
	return DONE;
}

} // namespace

} // namespace chemsim

using namespace chemsim;

int main(int argc, char **argv) {
	// the global options first, wherever they stand; then the verb, its words and its options
	static const std::set<std::string> global_values = { "-C", "--config" }, global_flags = { "-q", "-v", "--no-color", "--help", "-h" };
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
	// (Stage 734) a setting where its option was not given: the environment, the lab folder's, the user's
	std::vector<std::string> options = verb->values;
	apply_settings(args, options);
	return verb->run(args);
}
