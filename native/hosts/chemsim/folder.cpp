// chemsim's lab folders and settings (Stage 734, T-HEAD-5; docs/TDD_710_CHEMSIM_COMMANDS.md §3, §4): `init`, `new`,
// `runs`, `config` and the order of settings, `data check`. A lab folder is one holding chemsim.json; outside one,
// nothing is written that was not asked for.
#include "chemsim.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>

namespace chemsim {

namespace {

// the data's own benches and scripts (CMakeLists: CHEMSIM_TEMPLATE_FILES), built in
const std::map<std::string, std::string> &built_in() {
	static const std::map<std::string, std::string> files = {
#include "chemsim_templates.inc"
	};
	return files;
}

// (a template: the files a lab folder starts with, path in the folder -> text)
const char *const TITRATION_SCRIPT = R"(# A titration (chemsim help words: the commands in words; # starts a note)
bench ../benches/titration.json
pour acid into pipette 25mL
pour pipette into flask all
pour base into burette 50mL
pour burette into flask 10mL
wait 30s
)";

// (Stage 809) its readings say the salt stayed: water in the receiver, no sodium or chloride (ctest chemsim_folder)
const char *const DISTILLATION_SCRIPT = R"(# Distillation (chemsim help words: the commands in words; # starts a note): salt water boiled in the flask, its
# steam cooled in the condenser into the receiver; the salt stays behind
bench ../benches/distillation.json
attach condenser to flask
put receiver under condenser
heat flask with burner
valve burner 1
wait until flask above 99C, at most 20m
wait 8m
valve burner 0
wait 2m
read receiver water as distilled
read flask water as left
)";

const char *const CONFIG_TEXT = R"(// chemsim's settings for this lab folder (chemsim config list: each setting, its value and where it came from).
// A flag wins over CHEMSIM_<SETTING> in the environment, which wins over this file, then over the user's
// (~/.config/chemsim/config.json), then over the built-in default.
{
}
)";

struct Template {
	const char *name;
	const char *says;
	std::vector<std::pair<std::string, std::string>> files; // (in the folder, the built-in file or "" with the text)
	const char *script; // the script a `new script` names, "" for none
};

const std::vector<Template> &templates() {
	static const std::vector<Template> all = {
		{ "empty", "the folders alone", {}, "" },
		{ "demo", "the three-stage demo: malachite heated, its gas, copper", { { "benches/demo.json", "benches/demo.json" }, { "scripts/demo.json", "sessions/demo.json" } },
				"scripts/demo.json" },
		{ "pressure", "a gas's pressure in a sealed flask as it is heated", { { "benches/pressure.json", "benches/pressure.json" }, { "scripts/pressure.json", "sessions/pressure.json" } },
				"scripts/pressure.json" },
		{ "titration", "an acid measured out, a base run in from a burette", { { "benches/titration.json", "benches/titration.json" }, { "scripts/titration.chem", "" } },
				"scripts/titration.chem" },
		{ "distillation", "salt water boiled, its steam condensed into a receiver, the salt left behind",
				{ { "benches/distillation.json", "benches/distillation.json" }, { "scripts/distillation.chem", "" } }, "scripts/distillation.chem" },
	};
	return all;
}

const Template *template_named(const std::string &name) {
	const auto t = std::find_if(templates().begin(), templates().end(), [&](const Template &x) { return name == x.name; });
	return t == templates().end() ? nullptr : &*t;
}

std::string template_names() {
	std::string out;
	for (const Template &t : templates()) {
		out += (out.empty() ? "" : ", ") + std::string(t.name);
	}
	return out;
}

std::string file_text(const Template &t, const std::pair<std::string, std::string> &f) {
	if (!f.second.empty()) {
		return built_in().at(f.second);
	}
	return std::string(t.name) == "titration" ? TITRATION_SCRIPT : (std::string(t.name) == "distillation" ? DISTILLATION_SCRIPT : "");
}

// the settings: their names, what each is, the option a verb takes it as
struct Setting {
	const char *key;
	const char *option;
	const char *says;
};
const std::vector<Setting> &settings_known() {
	static const std::vector<Setting> all = {
		{ "data", "--data", "a table set read from this folder in place of the built-in data (run, version)" },
		{ "notebook", "--format", "the notebook's format on run's stdout and in export: csv, json or wide" },
	};
	return all;
}
const Setting *setting_named(const std::string &key) {
	const auto s = std::find_if(settings_known().begin(), settings_known().end(), [&](const Setting &x) { return key == x.key; });
	return s == settings_known().end() ? nullptr : &*s;
}

std::string config_given; // --config FILE, in place of the user's

bool read_config(const fs::path &path, json &out, std::string &why) {
	std::string text;
	if (!read_file(path, text)) {
		out = json::object();
		return true; // (none: nothing set there)
	}
	try {
		out = json::parse(text, nullptr, true, true);
	} catch (const std::exception &e) {
		why = path.string() + " is not JSON: " + e.what();
		return false;
	}
	if (!out.is_object()) {
		why = path.string() + ": not an object of settings";
		return false;
	}
	return true;
}

// the file `config set` writes: the lab folder's, else (or with --user) the user's
fs::path config_file(bool user) {
	const fs::path folder = lab_folder();
	return !user && !folder.empty() ? folder / "chemsim.json" : user_config();
}

std::string upper(std::string s) {
	std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
	return s;
}

bool write_new(const fs::path &path, const std::string &text) {
	std::error_code none;
	if (fs::exists(path, none)) {
		std::fprintf(stderr, "%s: %s is there already: kept as it is\n", NAME, path.string().c_str());
		return true;
	}
	fs::create_directories(path.parent_path().empty() ? fs::path(".") : path.parent_path(), none);
	return write_file(path, text);
}

} // namespace

fs::path lab_folder() {
	std::error_code none;
	for (fs::path at = fs::current_path(none); !at.empty(); at = at.parent_path()) {
		if (fs::is_regular_file(at / "chemsim.json", none)) {
			return at;
		}
		if (at == at.parent_path()) {
			break;
		}
	}
	return {};
}

fs::path user_config() {
	if (!config_given.empty()) {
		return config_given;
	}
	const char *xdg = std::getenv("XDG_CONFIG_HOME");
	const char *home = std::getenv("HOME");
#ifdef _WIN32
	if (home == nullptr) { // (Stage 809) Windows: the user's profile, the folder HOME names elsewhere
		home = std::getenv("USERPROFILE");
	}
#endif
	const fs::path base = xdg != nullptr && xdg[0] != '\0' ? fs::path(xdg) : fs::path(home != nullptr ? home : ".") / ".config";
	return base / "chemsim" / "config.json";
}

// a setting's value and where it came from: the environment, the lab folder's file, the user's; false where none set it
bool setting(const std::string &key, std::string &value, std::string &from) {
	if (const char *env = std::getenv(("CHEMSIM_" + upper(key)).c_str()); env != nullptr && env[0] != '\0') {
		value = env;
		from = "CHEMSIM_" + upper(key);
		return true;
	}
	const fs::path folder = lab_folder();
	for (const fs::path &file : { folder.empty() ? fs::path() : folder / "chemsim.json", user_config() }) {
		json config;
		std::string why;
		if (file.empty() || !read_config(file, config, why) || !config.contains(key) || !config[key].is_string()) {
			continue;
		}
		value = config[key].get<std::string>();
		// (a folder named in a lab folder's file is the lab folder's own)
		if (key == "data" && fs::path(value).is_relative() && !folder.empty() && file == folder / "chemsim.json") {
			value = (folder / value).lexically_normal().string();
		}
		from = file.string();
		return true;
	}
	return false;
}

void apply_settings(Args &a, const std::vector<std::string> &options) {
	if (a.values.count("--config") != 0) {
		config_given = a.value("--config");
	}
	for (const Setting &s : settings_known()) {
		if (std::find(options.begin(), options.end(), s.option) == options.end() || a.values.count(s.option) != 0) {
			continue;
		}
		if (std::string(s.key) == "data" && a.values.count("--from") != 0) {
			continue; // (a save holds its lab on the build's data)
		}
		if (std::string value, from; setting(s.key, value, from)) {
			a.values[s.option] = value;
		}
	}
}

// (Stage 809) A settings file edited in its text: a member's value replaced, a member added before the closing brace,
// or a member taken out with its line, so the comments and spacing a person wrote stay. The file's members are found by
// scanning its text (strings and comments skipped); "" where its shape is not one object of members (it is then
// written again as JSON, its comments lost, and that is said).
namespace edit {

size_t skip_space(const std::string &t, size_t i) {
	while (i < t.size()) {
		if (std::isspace(static_cast<unsigned char>(t[i])) != 0) {
			++i;
		} else if (t.compare(i, 2, "//") == 0) {
			i = t.find('\n', i);
			i = i == std::string::npos ? t.size() : i;
		} else if (t.compare(i, 2, "/*") == 0) {
			const size_t end = t.find("*/", i + 2);
			i = end == std::string::npos ? t.size() : end + 2;
		} else {
			break;
		}
	}
	return i;
}

size_t skip_string(const std::string &t, size_t i) { // t[i] == '"'; the index past its closing quote, npos unclosed
	for (++i; i < t.size(); ++i) {
		if (t[i] == '\\') {
			++i;
		} else if (t[i] == '"') {
			return i + 1;
		}
	}
	return std::string::npos;
}

size_t skip_value(const std::string &t, size_t i) {
	if (i >= t.size()) {
		return std::string::npos;
	}
	if (t[i] == '"') {
		return skip_string(t, i);
	}
	if (t[i] == '{' || t[i] == '[') {
		int depth = 0;
		while (i < t.size()) {
			i = skip_space(t, i);
			if (i >= t.size()) {
				break;
			}
			if (t[i] == '"') {
				i = skip_string(t, i);
				if (i == std::string::npos) {
					return i;
				}
				continue;
			}
			depth += t[i] == '{' || t[i] == '[' ? 1 : (t[i] == '}' || t[i] == ']' ? -1 : 0);
			++i;
			if (depth == 0) {
				return i;
			}
		}
		return std::string::npos;
	}
	while (i < t.size() && std::string(",}] \t\r\n/").find(t[i]) == std::string::npos) {
		++i;
	}
	return i;
}

struct Member {
	std::string key;
	size_t begin, value_begin, value_end, comma; // comma: npos where none follows
};

// the top object's members and its closing brace; false where the text is not one object of members
bool members(const std::string &t, std::vector<Member> &out, size_t &close) {
	size_t i = skip_space(t, 0);
	if (i >= t.size() || t[i] != '{') {
		return false;
	}
	i = skip_space(t, i + 1);
	while (i < t.size() && t[i] != '}') {
		if (t[i] != '"') {
			return false;
		}
		Member m{};
		m.begin = i;
		const size_t key_end = skip_string(t, i);
		if (key_end == std::string::npos) {
			return false;
		}
		try {
			m.key = json::parse(t.substr(i, key_end - i)).get<std::string>();
		} catch (const std::exception &) {
			return false;
		}
		i = skip_space(t, key_end);
		if (i >= t.size() || t[i] != ':') {
			return false;
		}
		m.value_begin = skip_space(t, i + 1);
		m.value_end = skip_value(t, m.value_begin);
		if (m.value_end == std::string::npos || m.value_end == m.value_begin) {
			return false;
		}
		i = skip_space(t, m.value_end);
		m.comma = std::string::npos;
		if (i < t.size() && t[i] == ',') {
			m.comma = i;
			i = skip_space(t, i + 1);
		}
		out.push_back(m);
	}
	if (i >= t.size()) {
		return false;
	}
	close = i;
	return skip_space(t, i + 1) == t.size();
}

// the end of the line from I when only spaces and a // comment are left on it (past its newline), else I
size_t rest_of_line(const std::string &t, size_t i) {
	size_t j = i;
	while (j < t.size() && (t[j] == ' ' || t[j] == '\t' || t[j] == '\r')) {
		++j;
	}
	if (t.compare(j, 2, "//") == 0) {
		j = t.find('\n', j);
		j = j == std::string::npos ? t.size() : j;
	}
	return j < t.size() && t[j] == '\n' ? j + 1 : (j == t.size() ? j : i);
}

// the start of I's line when only spaces come before it on that line, else I
size_t line_start(const std::string &t, size_t i) {
	size_t j = i;
	while (j > 0 && (t[j - 1] == ' ' || t[j - 1] == '\t')) {
		--j;
	}
	return j == 0 || t[j - 1] == '\n' ? j : i;
}

// TEXT with KEY set to VALUE (VALUE null: taken out); "" where TEXT's shape is not known
std::string setting(const std::string &text, const std::string &key, const json &value) {
	std::vector<Member> ms;
	size_t close = 0;
	if (!members(text, ms, close)) {
		return "";
	}
	std::string t = text;
	const auto m = std::find_if(ms.begin(), ms.end(), [&](const Member &x) { return x.key == key; });
	if (!value.is_null()) {
		if (m != ms.end()) {
			return t.replace(m->value_begin, m->value_end - m->value_begin, value.dump());
		}
		std::string line = "\t" + json(key).dump() + ": " + value.dump() + "\n";
		const size_t at = line_start(t, close);
		if (at == close) { // the brace not alone on its line
			line = "\n" + line;
		}
		t.insert(at, line);
		if (!ms.empty() && ms.back().comma == std::string::npos) {
			t.insert(ms.back().value_end, ",");
		}
		return t;
	}
	if (m == ms.end()) {
		return t;
	}
	if (m->comma != std::string::npos) {
		const size_t from = line_start(t, m->begin);
		return t.erase(from, rest_of_line(t, m->comma + 1) - from);
	}
	// the last member: the comma before it goes too
	const size_t from = line_start(t, m->begin);
	t.erase(from, rest_of_line(t, m->value_end) - from);
	if (m != ms.begin()) {
		t.erase((m - 1)->comma, 1);
	}
	return t;
}

} // namespace edit

// chemsim config list|get KEY|set KEY VALUE|unset KEY|path|edit [--user]
int config(const Args &a) {
	const std::string what = a.words.empty() ? "list" : a.words[0];
	const bool user = a.has("--user");
	if (what == "list" && a.words.size() <= 1) {
		json out = json::object();
		for (const Setting &s : settings_known()) {
			std::string value, from;
			const bool set = setting(s.key, value, from);
			out[s.key] = { { "value", set ? json(value) : json() }, { "from", set ? from : "the built-in default" }, { "says", s.says } };
			if (!a.has("--json")) {
				std::printf("%-9s %-24s (%s)\n", s.key, set ? value.c_str() : "-", set ? from.c_str() : "the built-in default");
			}
		}
		if (a.has("--json")) {
			std::printf("%s\n", json{ { "format", "chemsim-config/1" }, { "settings", out } }.dump(1, '\t').c_str());
		}
		return DONE;
	}
	if (what == "path" && a.words.size() == 1) {
		std::printf("%s\n", config_file(user).string().c_str());
		return DONE;
	}
	if (what == "edit" && a.words.size() == 1) {
		const fs::path file = config_file(user);
		if (!write_new(file, CONFIG_TEXT)) {
			return fail(USAGE, "cannot write " + file.string());
		}
		const char *editor = std::getenv("VISUAL") != nullptr ? std::getenv("VISUAL") : std::getenv("EDITOR");
		const std::string command = std::string(editor != nullptr && editor[0] != '\0' ? editor : "vi") + " '" + file.string() + "'";
		return std::system(command.c_str()) == 0 ? DONE : fail(USAGE, "the editor ended with an error: " + command);
	}
	if ((what == "get" && a.words.size() == 2) || (what == "unset" && a.words.size() == 2) || (what == "set" && a.words.size() == 3)) {
		const std::string &key = a.words[1];
		if (setting_named(key) == nullptr) {
			std::string known;
			for (const Setting &s : settings_known()) {
				known += (known.empty() ? "" : ", ") + std::string(s.key);
			}
			return fail(USAGE, "config: no setting \"" + key + "\" (" + known + ")");
		}
		if (what == "get") {
			std::string value, from;
			if (!setting(key, value, from)) {
				return fail(REFUSED, "config: " + key + " is not set (the built-in default)");
			}
			std::printf("%s\n", value.c_str());
			return DONE;
		}
		const fs::path file = config_file(user);
		json config;
		if (std::string why; !read_config(file, config, why)) {
			return fail(USAGE, "config: " + why);
		}
		if (what == "set") {
			config[key] = a.words[2];
		} else {
			config.erase(key);
		}
		std::error_code none;
		fs::create_directories(file.parent_path(), none);
		// (Stage 809) edited in its text, its comments kept; a file of another shape written again as JSON, said
		std::string text, edited;
		if (!read_file(file, text)) {
			edited = edit::setting("{\n}\n", key, what == "set" ? json(a.words[2]) : json());
		} else {
			edited = edit::setting(text, key, what == "set" ? json(a.words[2]) : json());
			if (edited.empty() && !a.has("-q")) {
				std::fprintf(stderr, "%s: %s is not one object of settings as written: written again as JSON, its comments not kept\n", NAME,
						file.string().c_str());
			}
		}
		if (edited.empty()) {
			edited = config.dump(1, '\t') + "\n";
		}
		if (!write_file(file, edited)) {
			return fail(USAGE, "config: cannot write " + file.string());
		}
		if (!a.has("-q")) {
			std::fprintf(stderr, "%s: %s %s in %s\n", NAME, key.c_str(), what == "set" ? "set" : "unset", file.string().c_str());
		}
		return DONE;
	}
	return fail(USAGE, std::string("config: list, get KEY, set KEY VALUE, unset KEY, path or edit (") + NAME + " help config)");
}

// chemsim init [DIR] [--template NAME]: chemsim.json, benches/ scripts/ saves/ runs/, and the template's files
int init(const Args &a) {
	if (a.words.size() > 1) {
		return fail(USAGE, std::string("init: one folder at most (") + NAME + " init [DIR])");
	}
	const Template *t = template_named(a.values.count("--template") != 0 ? a.value("--template") : "empty");
	if (t == nullptr) {
		return fail(USAGE, "init: no template \"" + a.value("--template") + "\" (" + template_names() + ")");
	}
	const fs::path dir = a.words.empty() ? fs::path(".") : fs::path(a.words[0]);
	std::error_code none;
	if (fs::exists(dir / "chemsim.json", none)) {
		return fail(USAGE, "init: " + (dir / "chemsim.json").string() + " is there already: a lab folder");
	}
	for (const char *sub : { "benches", "scripts", "saves", "runs" }) {
		fs::create_directories(dir / sub, none);
	}
	bool written = write_file(dir / "chemsim.json", CONFIG_TEXT);
	for (const auto &f : t->files) {
		written = written && write_new(dir / f.first, file_text(*t, f));
	}
	if (!written || none) {
		return fail(USAGE, "init: cannot write into " + dir.string());
	}
	if (!a.has("-q")) {
		std::fprintf(stderr, "%s: a lab folder in %s (template %s)%s\n", NAME, dir.string().c_str(), t->name,
				t->script[0] != '\0' ? (std::string(": ") + NAME + " run " + t->script).c_str() : "");
	}
	return DONE;
}

// chemsim new bench FILE [--template NAME] | new script FILE [--bench FILE]
int new_(const Args &a) {
	if (a.words.size() != 2 || (a.words[0] != "bench" && a.words[0] != "script")) {
		return fail(USAGE, std::string("new: bench FILE [--template NAME] or script FILE [--bench FILE] (") + NAME + " help new)");
	}
	const fs::path file = a.words[1];
	std::error_code none;
	if (fs::exists(file, none)) {
		return fail(USAGE, "new: " + file.string() + " is there already");
	}
	std::string text;
	if (a.words[0] == "bench") {
		const Template *t = template_named(a.values.count("--template") != 0 ? a.value("--template") : "demo");
		if (t == nullptr || t->files.empty()) {
			return fail(USAGE, "new bench: no template \"" + a.value("--template") + "\" with a bench (demo, pressure, titration, distillation)");
		}
		text = file_text(*t, t->files[0]);
	} else {
		const std::string bench = a.values.count("--bench") != 0 ? a.value("--bench") : "../benches/demo.json";
		const fs::path relative = fs::path(bench).is_absolute() ? fs::path(bench) : fs::relative(fs::absolute(bench), fs::absolute(file).parent_path(), none);
		text = "# A script: the lab's commands in words, one a line (" + std::string(NAME) + " help words); # starts a note\nbench " +
				(relative.empty() ? fs::path(bench) : relative).generic_string() + "\nwait 60s\n";
	}
	if (!write_new(file, text)) {
		return fail(USAGE, "new: cannot write " + file.string());
	}
	return DONE;
}

// chemsim runs [--json]: the lab folder's runs (runs/<date>-<time>-<script>/run.json), newest first
int runs(const Args &a) {
	const fs::path folder = lab_folder();
	if (folder.empty()) {
		return fail(USAGE, std::string("runs: not in a lab folder (") + NAME + " init makes one)");
	}
	std::vector<std::pair<std::string, json>> found;
	std::error_code none;
	for (const fs::directory_entry &e : fs::directory_iterator(folder / "runs", none)) {
		std::string text;
		json run;
		if (e.is_directory(none) && read_file(e.path() / "run.json", text)) {
			try {
				run = json::parse(text);
			} catch (const std::exception &) {
				continue;
			}
			found.emplace_back(e.path().filename().string(), run);
		}
	}
	std::sort(found.begin(), found.end(), [](const auto &x, const auto &y) { return x.first > y.first; });
	if (a.has("--json")) {
		json out = json::array();
		for (const auto &[name, run] : found) {
			json one = run;
			one["run"] = name;
			out.push_back(one);
		}
		std::printf("%s\n", json{ { "format", "chemsim-runs/1" }, { "runs", out } }.dump(1, '\t').c_str());
		return DONE;
	}
	for (const auto &[name, run] : found) {
		std::printf("%-40s exit %d  %4d of %-4d commands  %9.1f s  %s\n", name.c_str(), run.value("exit", -1), run.value("commands", 0), run.value("of", 0),
				run.value("seconds", 0.0), run.value("digest", "").c_str());
	}
	return DONE;
}

// a run's own folder in the lab folder (runs/<date>-<time>-<script>), or empty outside one
fs::path run_folder(const std::string &script) {
	const fs::path folder = lab_folder();
	if (folder.empty()) {
		return {};
	}
	const std::time_t now = std::time(nullptr);
	char stamp[32];
	std::strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", std::localtime(&now));
	fs::path dir = folder / "runs" / (std::string(stamp) + "-" + fs::path(script).stem().string());
	std::error_code none;
	for (int n = 2; fs::exists(dir, none); ++n) {
		dir = folder / "runs" / (std::string(stamp) + "-" + fs::path(script).stem().string() + "-" + std::to_string(n));
	}
	return dir;
}

// chemsim data check DIR: a table set of one's own read as --data DIR would read it
int data(const Args &a) {
	if (a.words.size() != 2 || a.words[0] != "check") {
		return fail(USAGE, std::string("data: check DIR (") + NAME + " help data)");
	}
	cg_tables *tables = nullptr;
	if (const int status = read_tables(a.words[1], tables); status != DONE) {
		return status;
	}
	const json out = { { "format", "chemsim-data/1" }, { "data", a.words[1] }, { "species", cg_tables_species_count(tables) },
		{ "reactions", cg_tables_reaction_count(tables) }, { "data_hash", cg_tables_hash(tables) } };
	cg_tables_free(tables);
	if (a.has("--json")) {
		std::printf("%s\n", out.dump(1, '\t').c_str());
	} else {
		std::printf("%s: read as --data reads it: %d species, %d reactions (hash %s)\n", a.words[1].c_str(), out["species"].get<int>(), out["reactions"].get<int>(),
				out["data_hash"].get<std::string>().c_str());
	}
	return DONE;
}

// a short hash of a file's bytes (FNV-1a, 64 bits): which inputs a run had
std::string fnv1a(const std::string &bytes) {
	uint64_t h = 1469598103934665603ULL;
	for (const char c : bytes) {
		h = (h ^ static_cast<uint8_t>(c)) * 1099511628211ULL;
	}
	char out[17];
	std::snprintf(out, sizeof out, "%016llx", static_cast<unsigned long long>(h));
	return out;
}

std::vector<std::string> template_list() {
	std::vector<std::string> out;
	for (const Template &t : templates()) {
		out.push_back(std::string(t.name) + "  " + t.says);
	}
	return out;
}

} // namespace chemsim
