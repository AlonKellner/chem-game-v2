// chemsim: the lab's commands in words (Stage 717, T-HEAD-3; TDD 710 §5, the inbox's q202 A). Any command is its verb
// then its fields by name, as in its JSON (`heat burner burner vessel flask`, `key=value` read too); a quantity with its
// unit is turned into the field's own (the unit lab/schema.hpp gives it); and the phrases of phrases() read on top. A
// line that is neither is refused, the verb's fields named.
#include "chemsim.hpp"

#include "lab/schema.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <functional>
#include <sstream>

namespace chemsim {

// The phrases: one table the parser, `chemsim help words` and the tests read (q202: "a new phrase is one line").
// {field} takes a word (an array field: its numbers), [ ... ] may be left out, every other word is said as written.
const std::vector<Phrase> &phrases() {
	static const std::vector<Phrase> all = {
		{ "heat {vessel} with {burner}", R"({"do": "heat"})", "heat flask with burner", R"({"do": "heat", "vessel": "flask", "burner": "burner"})" },
		{ "unheat {burner}", R"({"do": "unheat"})", "unheat burner", R"({"do": "unheat", "burner": "burner"})" },
		{ "light {burner}", R"({"do": "light"})", "light burner", R"({"do": "light", "burner": "burner"})" },
		{ "snuff {burner}", R"({"do": "snuff"})", "snuff burner", R"({"do": "snuff", "burner": "burner"})" },
		{ "valve {burner} {to}", R"({"do": "valve"})", "valve burner 1", R"({"do": "valve", "burner": "burner", "to": 1})" },
		{ "collar {burner} {to}", R"({"do": "collar"})", "collar burner 0.5", R"({"do": "collar", "burner": "burner", "to": 0.5})" },
		{ "wait {seconds}", R"({"do": "wait"})", "wait 90s", R"({"do": "wait", "seconds": 90})" },
		{ "wait until {item} above {above_c} [, at most {timeout}]", R"({"do": "wait_until"})", "wait until flask above 95C, at most 15m",
				R"({"do": "wait_until", "item": "flask", "above_c": 95, "timeout": 900})" },
		{ "wait until {item} below {below_c} [, at most {timeout}]", R"({"do": "wait_until"})", "wait until flask below 30C",
				R"({"do": "wait_until", "item": "flask", "below_c": 30})" },
		{ "pour {from} into {to} all", R"({"do": "pour", "all": true})", "pour beaker into flask all", R"({"do": "pour", "from": "beaker", "to": "flask", "all": true})" },
		{ "pour {from} into {to} [{ml}]", R"({"do": "pour"})", "pour beaker into flask 50mL", R"({"do": "pour", "from": "beaker", "to": "flask", "ml": 50})" },
		{ "tip {from} into {to} all", R"({"do": "tip", "all": true})", "tip jar into flask all", R"({"do": "tip", "from": "jar", "to": "flask", "all": true})" },
		{ "tip {from} into {to} [{g} [of {species}]]", R"({"do": "tip"})", "tip jar into flask 2g of malachite",
				R"({"do": "tip", "from": "jar", "to": "flask", "g": 2, "species": "malachite"})" },
		{ "stir {vessel} {on}", R"({"do": "stir"})", "stir flask on", R"({"do": "stir", "vessel": "flask", "on": true})" },
		{ "cap {item} {to}", R"({"do": "cap"})", "cap flask 1", R"({"do": "cap", "item": "flask", "to": 1})" },
		{ "attach {item} to {to}", R"({"do": "attach"})", "attach balloon to flask", R"({"do": "attach", "item": "balloon", "to": "flask"})" },
		{ "detach {item}", R"({"do": "detach"})", "detach balloon", R"({"do": "detach", "item": "balloon"})" },
		{ "put {item} under {of}", R"({"do": "under"})", "put beaker under condenser", R"({"do": "under", "item": "beaker", "of": "condenser"})" },
		{ "place {item} at {at}", R"({"do": "place"})", "place flask at 3 1", R"({"do": "place", "item": "flask", "at": [3, 1]})" },
		{ "stow {item}", R"({"do": "stow"})", "stow beaker", R"({"do": "stow", "item": "beaker"})" },
		{ "submit {item} [slot {slot}]", R"({"do": "submit"})", "submit flask slot 1", R"({"do": "submit", "item": "flask", "slot": 1})" },
		{ "read {item} {what} [as {label}]", R"({"do": "record"})", "read flask celsius as boiling",
				R"({"do": "record", "item": "flask", "what": "celsius", "label": "boiling"})" },
	};
	return all;
}

namespace {

struct Token {
	std::string text;
	bool quoted = false;
};

std::string lowered(std::string s) {
	std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	return s;
}

// A line's words: "quoted words" one, a comma its own, `key=value` two, `#` to the end a comment
bool tokens_of(const std::string &line, std::vector<Token> &out, std::string &why) {
	out.clear();
	size_t i = 0;
	while (i < line.size()) {
		const char c = line[i];
		if (std::isspace(static_cast<unsigned char>(c)) != 0) {
			++i;
		} else if (c == '#') {
			break;
		} else if (c == ',') {
			out.push_back({ ",", false });
			++i;
		} else if (c == '"') {
			const size_t end = line.find('"', i + 1);
			if (end == std::string::npos) {
				why = "a quote not closed";
				return false;
			}
			out.push_back({ line.substr(i + 1, end - i - 1), true });
			i = end + 1;
		} else {
			size_t end = i;
			while (end < line.size() && std::isspace(static_cast<unsigned char>(line[end])) == 0 && line[end] != ',' && line[end] != '#') {
				++end;
			}
			const std::string word = line.substr(i, end - i);
			const size_t eq = word.find('=');
			if (eq != std::string::npos && eq > 0) {
				out.push_back({ word.substr(0, eq), false });
				if (eq + 1 < word.size()) {
					out.push_back({ word.substr(eq + 1), false });
				}
			} else {
				out.push_back({ word, false });
			}
			i = end;
		}
	}
	return true;
}

// ---- units: a field's unit (lab/schema.hpp's) and the units a value may be written in, each to it as x * scale + shift
struct Unit {
	const char *written;
	double scale;
	double shift;
};
const std::vector<Unit> *units_of(const std::string &field_unit) {
	static const std::map<std::string, std::vector<Unit>> table = {
		{ "s", { { "ms", 1e-3, 0 }, { "s", 1, 0 }, { "min", 60, 0 }, { "m", 60, 0 }, { "h", 3600, 0 } } },
		{ "C", { { "C", 1, 0 }, { "K", 1, -273.15 } } },
		{ "g", { { "mg", 1e-3, 0 }, { "g", 1, 0 }, { "kg", 1e3, 0 } } },
		{ "mL", { { "uL", 1e-3, 0 }, { "mL", 1, 0 }, { "L", 1e3, 0 } } },
		{ "mm", { { "mm", 1, 0 }, { "cm", 10, 0 }, { "m", 1e3, 0 } } },
		{ "cm", { { "mm", 0.1, 0 }, { "cm", 1, 0 }, { "m", 100, 0 } } },
		{ "nm", { { "nm", 1, 0 } } },
		{ "rpm", { { "rpm", 1, 0 } } },
		{ "m/s", { { "m/s", 1, 0 } } },
		{ "V", { { "mV", 1e-3, 0 }, { "V", 1, 0 } } },
		{ "A", { { "mA", 1e-3, 0 }, { "A", 1, 0 } } },
		{ "1/s", { { "/s", 1, 0 }, { "Hz", 1, 0 } } },
	};
	const auto it = table.find(field_unit);
	return it == table.end() ? nullptr : &it->second;
}

std::string units_said(const std::vector<Unit> &units) {
	std::string out;
	for (const Unit &u : units) {
		out += (out.empty() ? "" : ", ") + std::string(u.written);
	}
	return out;
}

// A number, and what follows it ("95C": 95 and "C")
bool number_of(const std::string &word, double &n, std::string &rest) {
	size_t used = 0;
	try {
		n = std::stod(word, &used);
	} catch (const std::exception &) {
		return false;
	}
	rest = word.substr(used);
	return std::isfinite(n);
}

// A number of a field, its unit turned into the field's
bool quantity(const lab::schema::Key &key, const std::string &word, json &out, std::string &why) {
	double n = 0.0;
	std::string rest;
	if (!number_of(word, n, rest)) {
		why = std::string(key.name) + ": \"" + word + "\" is not a number";
		return false;
	}
	const std::vector<Unit> *units = units_of(key.unit);
	if (units != nullptr) {
		const auto u = std::find_if(units->begin(), units->end(), [&](const Unit &x) { return lowered(x.written) == lowered(rest); });
		if (rest.empty() || u == units->end()) {
			why = std::string(key.name) + ": " + word + (rest.empty() ? " wants its unit: " : " is not in ") + units_said(*units);
			return false;
		}
		n = n * u->scale + u->shift;
	} else if (!rest.empty()) {
		why = std::string(key.name) + ": " + word + ": a plain number, no unit";
		return false;
	}
	if ((key.types & (lab::schema::INTEGER | lab::schema::UNSIGNED)) != 0 && (key.types & lab::schema::NUMBER) == 0) {
		if (n != std::floor(n)) {
			why = std::string(key.name) + ": " + word + ": a whole number";
			return false;
		}
		out = static_cast<int64_t>(n);
	} else if (n == std::floor(n) && std::fabs(n) < 1e15) {
		out = static_cast<int64_t>(n); // (95, not 95.0: the same JSON a person writes)
	} else {
		out = n;
	}
	return true;
}

// A field's value from its words
bool value_of(const lab::schema::Key &key, const std::vector<Token> &words, json &out, std::string &why) {
	using namespace lab::schema;
	if ((key.types & ARRAY) != 0 && (words.size() != 1 || !words[0].quoted)) {
		out = json::array();
		for (const Token &w : words) {
			json n;
			if (!quantity(key, w.text, n, why)) {
				return false;
			}
			out.push_back(n);
		}
		return true;
	}
	if (words.size() != 1) {
		why = std::string(key.name) + ": one word";
		return false;
	}
	const Token &w = words[0];
	const std::string low = lowered(w.text);
	if (!w.quoted && (key.types & BOOL) != 0 && (low == "on" || low == "off" || low == "true" || low == "false" || low == "yes" || low == "no")) {
		out = low == "on" || low == "true" || low == "yes";
		return true;
	}
	if (!w.quoted && (key.types & NUL) != 0 && (low == "none" || low == "null")) {
		out = nullptr;
		return true;
	}
	if (!w.quoted && (key.types & (NUMBER | INTEGER | UNSIGNED)) != 0) {
		double n = 0.0;
		std::string rest;
		if (number_of(w.text, n, rest) || (key.types & STRING) == 0) {
			return quantity(key, w.text, out, why);
		}
	}
	if ((key.types & STRING) != 0) {
		out = w.text;
		return true;
	}
	why = std::string(key.name) + ": \"" + w.text + "\" is not " + ((key.types & BOOL) != 0 ? "on or off" : "of its type");
	return false;
}

// A verb's keys (its variant's, then those every command shares); null for no such verb
const lab::schema::Object *variant_of(const std::string &verb) {
	const lab::schema::Object *command = lab::schema::format("command");
	if (command == nullptr) {
		return nullptr;
	}
	for (const auto &[name, object] : command->variants) {
		if (name == verb) {
			return object;
		}
	}
	return nullptr;
}

const lab::schema::Key *key_of(const std::string &verb, const std::string &name) {
	const lab::schema::Object *v = variant_of(verb);
	const lab::schema::Object *command = lab::schema::format("command");
	for (const lab::schema::Object *o : { v, command }) {
		if (o == nullptr) {
			continue;
		}
		for (const lab::schema::Key &k : o->keys) {
			if (name == k.name && name != "do") {
				return &k;
			}
		}
	}
	return nullptr;
}

// A verb's fields, said: "valve takes burner, to (required)"
std::string fields_said(const std::string &verb) {
	std::string out;
	if (const lab::schema::Object *v = variant_of(verb)) {
		for (const lab::schema::Key &k : v->keys) {
			if (std::string(k.name) == "do") {
				continue;
			}
			out += (out.empty() ? "" : ", ") + std::string(k.name) + (*k.unit != '\0' ? std::string(" [") + k.unit + "]" : "") + (k.required ? " (required)" : "");
		}
	}
	return verb + " takes " + (out.empty() ? "no field" : out);
}

bool is_number_word(const Token &t) {
	double n = 0.0;
	std::string rest;
	return !t.quoted && number_of(t.text, n, rest);
}

// ---- a phrase's pattern, and a line matched to it

struct Element {
	enum Kind { WORD, FIELD, MAYBE } kind = WORD;
	std::string text;
	std::vector<Element> inside;
};

std::vector<Element> pattern_of(const std::vector<std::string> &words, size_t &at) {
	std::vector<Element> out;
	while (at < words.size()) {
		const std::string &w = words[at++];
		if (w == "]") {
			break;
		}
		if (w == "[") {
			Element e;
			e.kind = Element::MAYBE;
			e.inside = pattern_of(words, at);
			out.push_back(e);
		} else if (w.size() > 2 && w.front() == '{' && w.back() == '}') {
			out.push_back({ Element::FIELD, w.substr(1, w.size() - 2), {} });
		} else {
			out.push_back({ Element::WORD, w, {} });
		}
	}
	return out;
}

std::vector<Element> pattern_of(const std::string &pattern) {
	std::vector<std::string> words;
	std::string spaced;
	for (char c : pattern) {
		spaced += c == '[' || c == ']' || c == ',' ? std::string(" ") + c + " " : std::string(1, c);
	}
	std::istringstream in(spaced);
	for (std::string w; in >> w;) {
		words.push_back(w);
	}
	size_t at = 0;
	return pattern_of(words, at);
}

using Binds = std::map<std::string, std::vector<Token>>;

bool match(const std::string &verb, const std::vector<Element> &es, size_t i, const std::vector<Token> &line, size_t j, Binds &b, const std::function<bool(size_t)> &then) {
	if (i == es.size()) {
		return then(j);
	}
	const Element &e = es[i];
	if (e.kind == Element::WORD) {
		return j < line.size() && !line[j].quoted && lowered(line[j].text) == e.text && match(verb, es, i + 1, line, j + 1, b, then);
	}
	if (e.kind == Element::MAYBE) {
		const Binds kept = b;
		if (match(verb, e.inside, 0, line, j, b, [&](size_t k) { return match(verb, es, i + 1, line, k, b, then); })) {
			return true;
		}
		b = kept;
		return match(verb, es, i + 1, line, j, b, then);
	}
	// a field: one word, or an array's numbers (as many as there are, then fewer)
	const lab::schema::Key *key = key_of(verb, e.text);
	size_t most = j < line.size() ? 1 : 0;
	if (key != nullptr && (key->types & lab::schema::ARRAY) != 0) {
		most = 0;
		while (j + most < line.size() && is_number_word(line[j + most])) {
			++most;
		}
	}
	for (size_t n = most; n >= 1; --n) {
		b[e.text] = std::vector<Token>(line.begin() + static_cast<std::ptrdiff_t>(j), line.begin() + static_cast<std::ptrdiff_t>(j + n));
		if (match(verb, es, i + 1, line, j + n, b, then)) {
			return true;
		}
		b.erase(e.text);
	}
	return false;
}

// A line read by a phrase: false where its words are not the phrase's; `why` where they are but a value is wrong
bool by_phrase(const Phrase &p, const std::vector<Token> &line, json &out, std::string &why) {
	const json fixed = json::parse(p.fixed);
	const std::string verb = fixed.at("do").get<std::string>();
	Binds b;
	if (!match(verb, pattern_of(p.pattern), 0, line, 0, b, [&](size_t j) { return j == line.size(); })) {
		return false;
	}
	out = fixed;
	for (const auto &[field, words] : b) {
		const lab::schema::Key *key = key_of(verb, field);
		json v;
		if (key == nullptr) {
			why = "the phrase \"" + std::string(p.pattern) + "\": " + verb + " has no field " + field;
			return false;
		}
		if (!value_of(*key, words, v, why)) {
			return false;
		}
		out[field] = v;
	}
	return true;
}

// A line read as its verb then its fields by name (a yes-or-no field alone: yes)
bool by_fields(const std::vector<Token> &line, json &out, std::string &why) {
	const std::string verb = lowered(line[0].text);
	if (variant_of(verb) == nullptr) {
		why = "no command \"" + line[0].text + "\" (" + NAME + " help words lists them)";
		return false;
	}
	out = json{ { "do", verb } };
	size_t j = 1;
	while (j < line.size()) {
		const lab::schema::Key *key = line[j].quoted ? nullptr : key_of(verb, line[j].text);
		if (key == nullptr) {
			why = "\"" + line[j].text + "\" is not a field: " + fields_said(verb);
			return false;
		}
		const std::string name = line[j++].text;
		std::vector<Token> words;
		const auto is_key = [&](size_t k) { return !line[k].quoted && key_of(verb, line[k].text) != nullptr; };
		if ((key->types & lab::schema::ARRAY) != 0) {
			while (j < line.size() && (is_number_word(line[j]) || line[j].text == ",")) {
				if (line[j].text != ",") {
					words.push_back(line[j]);
				}
				++j;
			}
		} else if (j < line.size() && !(key->types == lab::schema::BOOL && is_key(j))) {
			words.push_back(line[j++]);
		}
		json v;
		if (words.empty() && (key->types & lab::schema::BOOL) != 0) {
			v = true;
		} else if (words.empty()) {
			why = name + " wants a value: " + fields_said(verb);
			return false;
		} else if (!value_of(*key, words, v, why)) {
			return false;
		}
		out[name] = v;
	}
	return true;
}

} // namespace

std::vector<std::string> completions(const std::string &before, const std::vector<std::string> &items) {
	std::vector<std::string> out;
	std::istringstream in(before);
	std::vector<std::string> said;
	for (std::string x; in >> x;) {
		said.push_back(lowered(x));
	}
	const lab::schema::Object *command = lab::schema::format("command");
	if (said.empty()) {
		// the first word: a command, a phrase's first word
		if (command != nullptr) {
			for (const auto &[name, object] : command->variants) {
				(void)object;
				out.push_back(name);
			}
		}
		for (const Phrase &p : phrases()) {
			const std::string pattern = p.pattern;
			out.push_back(pattern.substr(0, pattern.find(' ')));
		}
		return out;
	}
	// later words: the lab's items, the verb's fields, the words of its phrases
	out = items;
	if (const lab::schema::Object *v = variant_of(said[0])) {
		for (const lab::schema::Key &k : v->keys) {
			if (std::string(k.name) != "do") {
				out.push_back(k.name);
			}
		}
	}
	for (const Phrase &p : phrases()) {
		std::istringstream words(p.pattern);
		std::string first;
		words >> first;
		if (first != said[0]) {
			continue;
		}
		for (std::string x; words >> x;) {
			x.erase(std::remove_if(x.begin(), x.end(), [](char c) { return c == '[' || c == ']' || c == ','; }), x.end());
			if (!x.empty() && x.front() != '{') {
				out.push_back(x);
			}
		}
	}
	for (const char *on : { "on", "off", "all" }) {
		out.push_back(on);
	}
	return out;
}

bool words_to_command(const std::string &line, json &command, std::string &why) {
	why.clear();
	const size_t first = line.find_first_not_of(" \t");
	if (first != std::string::npos && line[first] == '{') {
		try {
			command = json::parse(line);
		} catch (const std::exception &e) {
			why = std::string("not JSON: ") + e.what();
			return false;
		}
	} else {
		std::vector<Token> tokens;
		if (!tokens_of(line, tokens, why)) {
			return false;
		}
		if (tokens.empty()) {
			why = "no command";
			return false;
		}
		bool read = false;
		std::string phrase_why;
		for (const Phrase &p : phrases()) {
			std::string w;
			if (by_phrase(p, tokens, command, w)) {
				read = true;
				break;
			}
			if (!w.empty() && phrase_why.empty()) {
				phrase_why = w;
			}
		}
		if (!read && !by_fields(tokens, command, why)) {
			if (!phrase_why.empty()) {
				why = phrase_why; // (the phrase it was, a value wrong)
			} else {
				std::string like;
				for (const Phrase &p : phrases()) {
					if (lowered(tokens[0].text) == std::string(p.pattern).substr(0, std::string(p.pattern).find(' '))) {
						like += std::string(like.empty() ? "; or as: " : " | ") + p.pattern;
					}
				}
				why += like;
			}
			return false;
		}
	}
	if (!lab::schema::check(command.dump(), "command", why)) {
		return false;
	}
	return true;
}

bool words_to_session(const std::string &text, json &session, std::string &why) {
	session = json{ { "format", "chem-session/1" }, { "script", json::array() } };
	std::istringstream in(text);
	int number = 0;
	for (std::string line; std::getline(in, line);) {
		++number;
		std::vector<Token> tokens;
		std::string w;
		if (!tokens_of(line, tokens, w)) {
			why = "line " + std::to_string(number) + ": " + w;
			return false;
		}
		if (tokens.empty()) {
			continue;
		}
		if (lowered(tokens[0].text) == "bench" && tokens.size() == 2) {
			session["bench"] = tokens[1].text; // (the bench, from the script's folder, as a session's)
			continue;
		}
		json command;
		if (!words_to_command(line, command, w)) {
			why = "line " + std::to_string(number) + ": " + w;
			return false;
		}
		session["script"].push_back(command);
	}
	return true;
}

bool is_words(const std::string &text) {
	const size_t first = text.find_first_not_of(" \t\r\n\xEF\xBB\xBF");
	return first == std::string::npos || text[first] != '{';
}

void print_words(bool as_json) {
	if (as_json) {
		json rows = json::array();
		for (const Phrase &p : phrases()) {
			rows.push_back({ { "phrase", p.pattern }, { "example", p.example }, { "means", json::parse(p.means) } });
		}
		std::printf("%s\n", json{ { "format", "chemsim-words/1" }, { "phrases", rows } }.dump(1, '\t').c_str());
		return;
	}
	std::printf("A script in words (.chem): a command a line, # a comment, `bench PATH` its bench. Each command is\n"
				"its verb then its fields by name, as in its JSON (heat burner burner vessel flask; key=value read too);\n"
				"a quantity takes its unit and is turned into the field's own (90s, 15m, 2h; 95C, 368K; 50mL, 0.05L;\n"
				"2g, 500mg; 3cm), a yes-or-no field on or off; a JSON object is read as it is. On top, these phrases:\n\n");
	for (const Phrase &p : phrases()) {
		std::printf("  %-52s %s\n", p.pattern, p.example);
	}
	std::printf("\n%s check --json SCRIPT.chem shows the JSON each line means; every command's fields:\n"
				"%s help words --fields\n",
			NAME, NAME);
}

void print_fields() {
	if (const lab::schema::Object *command = lab::schema::format("command")) {
		for (const auto &[name, object] : command->variants) {
			(void)object;
			std::printf("  %s\n", fields_said(name).c_str());
		}
	}
}

// ---- (Stage 809) a JSON session said in words: each command as the first phrase that reads back to it (the parser
// reads it, and it must give the command again), else as its verb and its fields by name, else its JSON on the line

namespace {

std::string trimmed(std::string s) {
	while (!s.empty() && s.back() == ' ') {
		s.pop_back();
	}
	return s;
}

// a word as the parser reads it: quoted where it holds a space, a comma, '#', '=' or a quote, or is empty
std::string word_of(const std::string &s) {
	const bool plain = !s.empty() && std::all_of(s.begin(), s.end(), [](char c) {
		return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_' || c == '-' || c == '.' || c == '/' || c == ':';
	});
	return plain ? s : json(s).dump();
}

// a field's value in words: a number with its field's unit, on or off, none, an array's numbers; "" where it has none
std::string value_words(const lab::schema::Key *key, const json &v) {
	const std::string unit = key != nullptr && key->unit != nullptr ? key->unit : "";
	if (v.is_boolean()) {
		return v.get<bool>() ? "on" : "off";
	}
	if (v.is_null()) {
		return "none";
	}
	if (v.is_number()) {
		return v.dump() + unit;
	}
	if (v.is_string()) {
		return word_of(v.get<std::string>());
	}
	if (v.is_array() && !v.empty() && std::all_of(v.begin(), v.end(), [](const json &x) { return x.is_number(); })) {
		std::string out;
		for (const json &x : v) {
			out += (out.empty() ? "" : " ") + x.dump() + unit;
		}
		return out;
	}
	return "";
}

// a pattern's words with its {fields} filled from COMMAND; a [group] said where every field in it is there
bool fill(const std::vector<std::string> &words, size_t &at, const std::string &verb, const json &command, std::string &out, bool &whole) {
	while (at < words.size()) {
		std::string w = words[at++];
		if (w == "]") {
			return true;
		}
		if (w == "[") {
			std::string inner;
			bool all = true;
			fill(words, at, verb, command, inner, all);
			if (all) {
				out = inner.rfind(",", 0) == 0 ? trimmed(out) + inner : out + inner;
			}
			continue;
		}
		if (w.size() > 2 && w.front() == '{' && w.back() == '}') {
			const std::string name = w.substr(1, w.size() - 2);
			const std::string said = command.contains(name) ? value_words(key_of(verb, name), command[name]) : "";
			if (said.empty()) {
				whole = false;
				continue;
			}
			out += (out.empty() || out.back() == ' ' ? "" : " ") + said + " ";
			continue;
		}
		if (w == ",") {
			out = trimmed(out);
		}
		out += (w == "," || out.empty() || out.back() == ' ' ? "" : " ") + w + " ";
	}
	return true;
}

std::vector<std::string> pattern_words(const std::string &pattern) {
	std::vector<std::string> out;
	std::string w;
	const auto flush = [&] {
		if (!w.empty()) {
			out.push_back(w);
		}
		w.clear();
	};
	for (const char c : pattern) {
		if (c == '[' || c == ']' || c == ',') {
			flush();
			out.push_back(std::string(1, c));
		} else if (c == ' ') {
			flush();
		} else {
			w += c;
		}
	}
	flush();
	return out;
}

bool reads_back(const std::string &line, const json &command) {
	json back;
	std::string why;
	return words_to_command(line, back, why) && back == command;
}

} // namespace

std::string command_to_words(const json &command) {
	if (!command.is_object() || !command.contains("do") || !command["do"].is_string()) {
		return "";
	}
	const std::string verb = command["do"].get<std::string>();
	for (const Phrase &p : phrases()) {
		const json fixed = json::parse(p.fixed);
		if (!std::all_of(fixed.items().begin(), fixed.items().end(), [&](const auto &f) { return command.contains(f.key()) && command[f.key()] == f.value(); })) {
			continue;
		}
		const std::vector<std::string> words = pattern_words(p.pattern);
		size_t at = 0;
		std::string line;
		bool whole = true;
		fill(words, at, verb, command, line, whole);
		line = trimmed(line);
		if (whole && reads_back(line, command)) {
			return line;
		}
	}
	std::string line = verb;
	for (const auto &[name, v] : command.items()) {
		if (name == "do") {
			continue;
		}
		const std::string said = value_words(key_of(verb, name), v);
		if (said.empty()) {
			line.clear();
			break;
		}
		line += " " + name + " " + said;
	}
	if (!line.empty() && reads_back(line, command)) {
		return line;
	}
	line = command.dump();
	return reads_back(line, command) ? line : "";
}

// chemsim check SCRIPT --words: a session (chem-session/1, or in words) said in words, as a .chem script reads (help
// words). (Not a verb `words`: `help words` is the phrases' table)
int words(const Args &a) {
	if (a.words.size() != 1) {
		return fail(USAGE, std::string("check --words: one script (") + NAME + " check SCRIPT --words)");
	}
	std::string text;
	if (!read_file(a.words[0], text)) {
		return fail(USAGE, "words: cannot read " + a.words[0]);
	}
	json session;
	std::string why;
	if (is_words(text)) {
		if (!words_to_session(text, session, why)) {
			return fail(USAGE, "words: " + a.words[0] + ": " + why);
		}
	} else {
		try {
			session = json::parse(text);
		} catch (const std::exception &e) {
			return fail(USAGE, "words: " + a.words[0] + " is not JSON: " + e.what());
		}
	}
	if (!session.is_object() || !session.contains("script") || !session["script"].is_array()) {
		return fail(USAGE, "words: " + a.words[0] + " is not a session (chem-session/1: its script, its commands)");
	}
	std::string out;
	for (const auto &[key, v] : session.items()) { // a session's note, and what words have no line for, as comments
		if (key == "note" && v.is_string()) {
			out += "# " + v.get<std::string>() + "\n";
		} else if (key != "format" && key != "script" && key != "bench") {
			out += "# " + key + ": " + v.dump() + " (no words for it: left out)\n";
		}
	}
	if (session.contains("bench") && session["bench"].is_string()) {
		out += "bench " + word_of(session["bench"].get<std::string>()) + "\n";
	}
	int number = 0;
	for (json command : session["script"]) {
		++number;
		if (command.is_object() && command.contains("note") && command["note"].is_string()) {
			out += "# " + command["note"].get<std::string>() + "\n";
			command.erase("note"); // (a note is a comment in words)
		}
		const std::string line = command_to_words(command);
		if (line.empty()) {
			return fail(USAGE, "words: command " + std::to_string(number) + " has no words that read back to it: " + command.dump());
		}
		out += line + "\n";
	}
	std::fputs(out.c_str(), stdout);
	return DONE;
}

} // namespace chemsim

