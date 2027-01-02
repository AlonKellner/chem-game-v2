// Every gesture of the screen, listed and played (Stage 1438, GAME_SPEC §13.21; lab/gestures.hpp)
#include "lab/gestures.hpp"

#include "lab/a11y.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdio>

namespace lab::gestures {

using nlohmann::json;

std::optional<List> read(std::string_view text, std::string &why) {
	const json file = json::parse(text, nullptr, false);
	if (!file.is_object() || file.value("format", "") != "chem-gestures/1" || !file.contains("rows") || !file["rows"].is_array()) {
		why = "not a chem-gestures/1 file";
		return std::nullopt;
	}
	List list;
	std::set<std::string> ids;
	for (const json &r : file["rows"]) {
		Row row;
		if (!r.is_object() || !r.value("id", json()).is_string() || !r.value("since", json()).is_number_integer() || !r.value("does", json()).is_string() ||
				!r.value("at", json()).is_string() || !r.value("marks", json()).is_array() || r["marks"].empty()) {
			why = "a row has an id, since, does, at and marks: " + r.dump();
			return std::nullopt;
		}
		row.id = r["id"].get<std::string>();
		row.since = r["since"].get<int>();
		row.does = r["does"].get<std::string>();
		row.at = r["at"].get<std::string>();
		for (const json &m : r["marks"]) {
			if (!m.is_string()) {
				why = row.id + ": a mark is a word: " + m.dump();
				return std::nullopt;
			}
			row.marks.push_back(m.get<std::string>());
		}
		if (row.id.empty() || row.id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_") != std::string::npos || !ids.insert(row.id).second) {
			why = "an id is small letters, digits and _, and one row's alone: \"" + row.id + "\"";
			return std::nullopt;
		}
		list.rows.push_back(std::move(row));
	}
	for (const auto &[key, into] : { std::pair{ "no_gesture", &list.no_gesture }, std::pair{ "not_played", &list.not_played }, std::pair{ "no_script", &list.no_script } }) {
		const json excused = file.value(key, json::object());
		if (!excused.is_object()) {
			why = std::string(key) + " is what is excused, by name";
			return std::nullopt;
		}
		for (const auto &[name, reason] : excused.items()) {
			if (!reason.is_string() || reason.get<std::string>().empty()) {
				why = name + ": excused with no reason";
				return std::nullopt;
			}
			into->emplace(name, reason.get<std::string>());
		}
	}
	return list;
}

namespace {

// what a mark covers: "do pour" itself, a press by any way its family ("drag valve": "valve")
std::string covers(const std::string &mark) {
	const size_t space = mark.find(' ');
	return mark.rfind("do ", 0) == 0 || mark.rfind("key ", 0) == 0 || space == std::string::npos ? mark : mark.substr(space + 1);
}

} // namespace

std::vector<std::string> unlisted(const List &list, const std::vector<std::string> &commands, const std::set<std::string> &families) {
	std::vector<std::string> wrong;
	std::set<std::string> covered, known(families);
	for (const Row &row : list.rows) {
		for (const std::string &mark : row.marks) {
			covered.insert(covers(mark));
		}
	}
	for (const std::string &c : commands) {
		known.insert("do " + c);
	}
	for (const char *key : { "text", "enter", "escape", "backspace", "tab", "back-tab", "up", "down", "left", "right", "menu", "view", "undo", "report" }) {
		known.insert(std::string("key ") + key); // (Ui::Key's, as the player by hand names them)
	}
	for (const char *way : { "wheel", "pan" }) {
		known.insert(way);
	}
	for (const std::string &name : known) {
		const bool none = list.no_gesture.count(name) != 0, later = list.not_played.count(name) != 0;
		if (covered.count(name) == 0 && !none && !later) {
			wrong.push_back("\"" + name + "\" is in no row of data/gestures.json: add the gesture's row and its script, or say why no hand does it");
		} else if (none && later) {
			wrong.push_back("\"" + name + "\" is excused twice");
		} else if (covered.count(name) != 0 && (none || later)) {
			wrong.push_back("\"" + name + "\" is excused, and a row has it: take the excuse out");
		}
	}
	for (const Row &row : list.rows) {
		if (list.no_script.count(row.id) != 0) {
			wrong.push_back(row.id + " is said to have no script, and has a row: take it out of no_script");
		}
		for (const std::string &mark : row.marks) {
			if (mark.rfind("do ", 0) == 0 && known.count(mark) == 0) {
				wrong.push_back(row.id + ": \"" + mark + "\" is no command of the lab's");
			}
		}
	}
	return wrong;
}

std::unique_ptr<Ui> open(const std::string &id, const std::function<std::optional<std::string>(const std::string &path)> &file, std::string &why) {
	const std::optional<std::string> experiments = file("experiments.json"), puzzles = file("puzzles.json");
	if (!experiments || !puzzles) {
		why = "no catalogue";
		return nullptr;
	}
	std::string bench;
	for (const std::string &text : { *experiments, *puzzles }) {
		const json list = json::parse(text, nullptr, false);
		for (const json &e : list.is_object() ? list.value("experiments", json::array()) : json::array()) {
			if (e.value("id", "") == id && e.contains("bench") && e["bench"].is_string()) {
				bench = e["bench"].get<std::string>();
			}
		}
	}
	const std::optional<std::string> text = bench.empty() ? std::nullopt : file(bench);
	if (!text) {
		why = "no experiment " + id + " with a bench";
		return nullptr;
	}
	std::unique_ptr<Ui> ui = Ui::open(*text, why);
	std::string refused;
	if (!ui || !ui->experiments(*experiments, refused, file) || !ui->puzzles(*puzzles, why, file) || !ui->choose(id, why)) {
		return nullptr;
	}
	ui->set_strict(false); // (any gesture taken, not the tutorial's next alone)
	return ui;
}

namespace {

std::string trimmed(std::string_view s) {
	const size_t a = s.find_first_not_of(" \t\r");
	return a == std::string_view::npos ? std::string() : std::string(s.substr(a, s.find_last_not_of(" \t\r") - a + 1));
}

// each <name> or <name+dx,dy> of a line as the place it is at now; false, with why, where one is not on the screen
bool placed(Ui &ui, std::string &line, std::string &why) {
	for (size_t a = line.find('<'); a != std::string::npos; a = line.find('<', a)) {
		const size_t b = line.find('>', a);
		if (b == std::string::npos) {
			why = "a < with no >";
			return false;
		}
		std::string name = line.substr(a + 1, b - a - 1);
		float dx = 0.0f, dy = 0.0f, x = 0.0f, y = 0.0f;
		if (const size_t plus = name.rfind('+'); plus != std::string::npos && plus > 0 && name[plus - 1] != ':' && std::sscanf(name.c_str() + plus, "+%f,%f", &dx, &dy) == 2) {
			name.resize(plus);
		}
		const std::vector<a11y::Element> tree = ui.elements();
		const auto e = std::find_if(tree.begin(), tree.end(), [&](const a11y::Element &t) { return t.name == name && t.w > 0.0f; });
		if (e != tree.end()) {
			x = e->x + e->w / 2.0f;
			y = e->y + e->h / 2.0f;
		} else if (!ui.covered(name).empty() || !ui.locate(name, x, y)) {
			why = name + " is not on the screen" + (ui.covered(name).empty() ? "" : ": it is under " + ui.covered(name));
			return false;
		}
		char at[48];
		std::snprintf(at, sizeof at, "%.0f,%.0f", static_cast<double>(x + dx), static_cast<double>(y + dy));
		line.replace(a, b - a + 1, at);
	}
	return true;
}

} // namespace

Played play(HandPlayer &player, std::string_view script, const std::vector<std::string> &marks) {
	Played p;
	std::string said;
	bool begun = false, told_so = false;
	int number = 0;
	const auto fails = [&](const std::string &line, const std::string &why) {
		p.why = "line " + std::to_string(number) + ", " + line + ": " + why;
		p.marks = player.marks();
		return p;
	};
	const auto look = [&] {
		for (const a11y::Element &e : player.ui().elements()) {
			p.families.insert(family_of(e.name));
		}
	};
	look();
	while (!script.empty()) {
		const size_t end = script.find('\n');
		std::string line = trimmed(script.substr(0, end));
		script = end == std::string_view::npos ? std::string_view() : script.substr(end + 1);
		++number;
		if (line.empty() || line[0] == '#') {
			continue;
		}
		const std::string written = line, verb = line.substr(0, line.find(' ')), rest = line.size() > verb.size() ? line.substr(verb.size() + 1) : std::string();
		if (verb == "says" || verb == "not") {
			if ((said.find(rest) != std::string::npos) != (verb == "says")) {
				return fails(written, "it said: " + said);
			}
			told_so = true;
			continue;
		}
		if (verb == "given") {
			std::string why;
			if (begun) {
				return fails(written, "the hand has begun: what is given comes first");
			}
			if (!player.ui().lab().command(rest, why)) {
				return fails(written, why);
			}
			player.act("wait 0.1"); // (the screen as the lab now is)
			continue;
		}
		if (!begun) {
			player.marks(); // (what is counted begins here)
			begun = true;
		}
		if (verb == "seek") {
			said.clear();
			for (int i = 0; i < 80 && said.find(rest) == std::string::npos; ++i) {
				said = player.act("key tab");
			}
			p.told += "> " + written + "\n" + said;
			if (said.find(rest) == std::string::npos) {
				return fails(written, "80 presses of Tab never told it");
			}
			look();
			continue;
		}
		std::string why;
		if (!placed(player.ui(), line, why)) {
			return fails(written, why);
		}
		const bool asks = verb == "screen" || verb == "here";
		const int acted = player.actions();
		said = player.act(line);
		p.told += "> " + written + "\n" + said;
		if (!asks && player.actions() == acted) {
			return fails(written, "not done: " + said);
		}
		look();
	}
	p.marks = player.marks();
	for (const std::string &mark : marks) {
		if (p.marks.count(mark) == 0) {
			std::string did;
			for (const std::string &m : p.marks) {
				did += (did.empty() ? "" : ", ") + m;
			}
			p.why = "its hand never did \"" + mark + "\"; it did " + did;
			return p;
		}
	}
	if (!marks.empty() && !told_so && std::none_of(marks.begin(), marks.end(), [](const std::string &m) { return m.rfind("do ", 0) == 0; })) {
		p.why = "nothing shows that the gesture worked: a command of the lab's among its marks, or \"says\" what is then told";
		return p;
	}
	p.ok = true;
	return p;
}

} // namespace lab::gestures
