// chemsim (Stage 711, T-HEAD-2; Stage 717, T-HEAD-3): what the verbs share. The surface: docs/TDD_710_CHEMSIM_COMMANDS.md.
#pragma once

#include "chem_api.h"

#include <nlohmann/json.hpp>

#include <filesystem>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

#ifndef CHEMSIM_NAME
#define CHEMSIM_NAME "chemsim"
#endif

namespace chemsim {

using json = nlohmann::json;
namespace fs = std::filesystem;

// The exit codes (TDD 710 §2; 3: the inbox's change, q195, a broken law is the engine's fault, not the command's)
constexpr int DONE = 0;
constexpr int REFUSED = 1; // the lab refused a command
constexpr int USAGE = 2; // a usage or file error
constexpr int MOVED = 3; // a conservation law moved
constexpr int INTERRUPTED = 130;

inline const char *const NAME = CHEMSIM_NAME;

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

int fail(int code, const std::string &message);
bool read_file(const fs::path &path, std::string &text);
bool write_file(const fs::path &path, const std::string &text);
// the table set given with --data (nullptr where none was given; the caller frees it)
int read_tables(const std::string &dir, cg_tables *&out);

// (Stage 717) a time with its unit: 90s, 15m, 2h, 250ms, 1h30m; a bare number refused (TDD 710 §2)
bool parse_time(const std::string &word, double &seconds, std::string &why);
// (Stage 717) a save (chem-save/2) opened, its checks off (D1: the same states); USAGE, said, where it cannot be
int open_save(const std::string &path, cg_lab *&lab);
// the lab's clock, in seconds
double clock(const cg_lab *lab);

// (Stage 717) the lab's commands in words (words.cpp): a phrase, what it reads as, an example and what it means
struct Phrase {
	const char *pattern;
	const char *fixed;
	const char *example;
	const char *means;
};
const std::vector<Phrase> &phrases();
bool words_to_command(const std::string &line, json &command, std::string &why);
bool words_to_session(const std::string &text, json &session, std::string &why); // (`why`: "line N: ...")
bool is_words(const std::string &text); // a file in words, not JSON
void print_words(bool as_json);
// (Stage 718) what the word after `before` may be: a command first, then the lab's items, the verb's fields, its phrases' words
std::vector<std::string> completions(const std::string &before, const std::vector<std::string> &items);

// (Stage 718) a line from a terminal, edited (line_editor.cpp); plain lines from a pipe
class LineEditor {
public:
	using Completer = std::function<std::vector<std::string>(const std::string &before)>;
	explicit LineEditor(std::vector<std::string> history);
	bool read(const std::string &prompt, std::string &line, const Completer &complete);

private:
	std::vector<std::string> history_;
};
void print_fields();

// (Stage 718) on an open lab (lab.cpp): a command done, its laws compared (REFUSED, MOVED, said); what it reads; its state
int command_on(cg_lab *lab, const json &command);
void print_readings(cg_lab *lab, const std::vector<std::string> &items, size_t from, bool as_json);
void print_state(cg_lab *lab, const std::vector<std::string> &items, size_t from, bool as_json);

// the verbs: data.cpp, lab.cpp
int version(const Args &a);
int species(const Args &a);
int reactions(const Args &a);
int check(const Args &a);
int run(const Args &a);
int step(const Args &a);
int do_(const Args &a);
int read(const Args &a);
int show(const Args &a);
int export_(const Args &a);
int diff(const Args &a);
int shell(const Args &a);

// (Stage 734, T-HEAD-5) lab folders and settings (folder.cpp)
fs::path lab_folder(); // the folder holding chemsim.json, here or above; empty outside one
fs::path user_config(); // ~/.config/chemsim/config.json (XDG_CONFIG_HOME), or --config FILE
bool setting(const std::string &key, std::string &value, std::string &from);
void apply_settings(Args &a, const std::vector<std::string> &options); // a setting where its option was not given
fs::path run_folder(const std::string &script); // runs/<date>-<time>-<script> in the lab folder; empty outside one
std::string fnv1a(const std::string &bytes);
std::vector<std::string> template_list();
int config(const Args &a);
int init(const Args &a);
int new_(const Args &a);
int runs(const Args &a);
int data(const Args &a);
// (Stage 809) a JSON session said in words (words.cpp): a command as the first phrase that reads back to it, else by
// its fields, else its JSON on the line; "" where none reads back to it
std::string command_to_words(const json &command);
int words(const Args &a);

} // namespace chemsim
