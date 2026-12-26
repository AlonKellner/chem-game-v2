// The calculators' inputs' sources (GAME_SPEC §13.34 "Sources", Stage 1485; docs/TDD_1485_CALCULATOR_SOURCES.md):
// typed numbers, readings the player took, numbers shown in fixed words; the ± a result carries; CA2.
#include "lab/calculators.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>

namespace lab::calcs {

namespace {

constexpr std::string_view MINUS = "\xE2\x88\x92", TIMES = "\xC3\x97";

bool digit(char c) {
	return c >= '0' && c <= '9';
}

bool wordy(char c) {
	return digit(c) || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

bool blank(char c) {
	return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

bool at(std::string_view s, size_t i, std::string_view what) {
	return s.substr(i, what.size()) == what;
}

double ten_to(int n) {
	double out = 1.0;
	for (int k = 0; k < (n < 0 ? -n : n); ++k) {
		out *= 10.0;
	}
	return n < 0 ? 1.0 / out : out;
}

bool same(double a, double b, double rel = 1e-12) {
	return std::fabs(a - b) <= rel * std::max(std::fabs(a), std::fabs(b));
}

// A number found in words: where it starts and ends (bytes), its value, its last digit's place
struct Found {
	size_t from = 0, to = 0;
	double value = 0.0, last = 0.0;
};

// the numbers in `s`, in order: digits (with a point) not inside a word ("CaCO3" holds none), a sign before them where
// it begins a word, and a power after them ("e-10", "× 10^−10", "x10^4")
std::vector<Found> numbers(std::string_view s) {
	std::vector<Found> out;
	size_t i = 0;
	while (i < s.size()) {
		const bool starts = digit(s[i]) || (s[i] == '.' && i + 1 < s.size() && digit(s[i + 1]));
		if (!starts || (i > 0 && (wordy(s[i - 1]) || s[i - 1] == '.'))) {
			++i;
			continue;
		}
		Found f;
		f.from = i;
		bool negative = false;
		const auto begins_word = [&](size_t k) { return k == 0 || blank(s[k - 1]) || s[k - 1] == '(' || s[k - 1] == '='; };
		if (i >= 1 && s[i - 1] == '-' && begins_word(i - 1)) {
			negative = true;
			f.from = i - 1;
		} else if (i >= MINUS.size() && s.substr(i - MINUS.size(), MINUS.size()) == MINUS && begins_word(i - MINUS.size())) {
			negative = true;
			f.from = i - MINUS.size();
		}
		std::string mantissa;
		int decimals = 0;
		bool point = false;
		size_t j = i;
		while (j < s.size() && (digit(s[j]) || (s[j] == '.' && !point && j + 1 < s.size() && digit(s[j + 1])))) {
			if (s[j] == '.') {
				point = true;
			} else if (point) {
				++decimals;
			}
			mantissa += s[j];
			++j;
		}
		// a power: e-10, or "× 10^n" / "x 10^n" / "*10^n"
		int power = 0;
		size_t k = j;
		const auto read_power = [&](size_t p, size_t &end) {
			int sign = 1;
			if (p < s.size() && (s[p] == '-' || s[p] == '+')) {
				sign = s[p] == '-' ? -1 : 1;
				++p;
			} else if (at(s, p, MINUS)) {
				sign = -1;
				p += MINUS.size();
			}
			if (p >= s.size() || !digit(s[p])) {
				return false;
			}
			int n = 0;
			while (p < s.size() && digit(s[p]) && n < 400) {
				n = n * 10 + (s[p] - '0');
				++p;
			}
			power = sign * n;
			end = p;
			return true;
		};
		if (k < s.size() && (s[k] == 'e' || s[k] == 'E') && !(k + 1 < s.size() && (s[k + 1] >= 'a' && s[k + 1] <= 'z'))) {
			size_t end = k;
			if (read_power(k + 1, end)) {
				j = end;
			}
		} else {
			size_t p = k;
			while (p < s.size() && blank(s[p])) {
				++p;
			}
			size_t q = p;
			if (at(s, q, TIMES)) {
				q += TIMES.size();
			} else if (q < s.size() && (s[q] == 'x' || s[q] == '*')) {
				++q;
			} else {
				q = std::string_view::npos;
			}
			if (q != std::string_view::npos) {
				while (q < s.size() && blank(s[q])) {
					++q;
				}
				if (at(s, q, "10^")) {
					size_t end = q;
					if (read_power(q + 3, end)) {
						j = end;
					}
				}
			}
		}
		f.to = j;
		f.value = std::strtod((mantissa + "e" + std::to_string(power)).c_str(), nullptr);
		f.value = negative ? -f.value : f.value;
		f.last = std::strtod(("1e" + std::to_string(power - decimals)).c_str(), nullptr);
		out.push_back(f);
		i = j;
	}
	return out;
}

// the unit right after byte `from`: the longest run of up to four words that parse_unit reads ("" where none)
std::string unit_after(std::string_view s, size_t from) {
	size_t i = from;
	while (i < s.size() && blank(s[i])) {
		++i;
	}
	std::vector<size_t> ends; // where each word ends
	size_t j = i;
	while (j < s.size() && ends.size() < 4) {
		while (j < s.size() && !blank(s[j])) {
			++j;
		}
		ends.push_back(j);
		while (j < s.size() && blank(s[j])) {
			++j;
		}
	}
	for (size_t n = ends.size(); n > 0; --n) {
		std::string_view cand = s.substr(i, ends[n - 1] - i);
		while (!cand.empty() && std::string_view(".,;:!?").find(cand.back()) != std::string_view::npos) {
			cand.remove_suffix(1);
		}
		if (cand.empty() || cand == "1") {
			continue;
		}
		Unit u;
		std::string why;
		if (parse_unit(cand, u, why)) {
			return std::string(cand);
		}
	}
	return "";
}

const char *kind_word(Pick::Kind k) {
	switch (k) {
	case Pick::Kind::Typed: return "typed";
	case Pick::Kind::Reading: return "reading";
	case Pick::Kind::Label: return "label";
	case Pick::Kind::Page: return "page";
	case Pick::Kind::Text: return "text";
	}
	return "typed";
}

// the source a pick names, so that two inputs picking one move together (a typed pick is its own: "")
std::string source_key(const Pick &p) {
	switch (p.kind) {
	case Pick::Kind::Typed: return "";
	case Pick::Kind::Reading: return "r\x1f" + p.label + "\x1f" + std::to_string(p.ticks);
	case Pick::Kind::Label: return "l\x1f" + p.label + "\x1f" + p.type + "\x1f" + std::to_string(p.nth);
	case Pick::Kind::Page: return "p\x1f" + p.label + "\x1f" + p.type;
	case Pick::Kind::Text: return "t\x1f" + p.label + "\x1f" + std::to_string(p.nth);
	}
	return "";
}

std::string number_text(double v) {
	char buf[64];
	std::snprintf(buf, sizeof buf, "%.6g", v);
	return buf;
}

bool offered_type(std::string_view type) {
	return type == "given"; // a mystery is a guess, a marker a letter, the player's own their typing (TDD 1485)
}

double reading_error(const Seen::Entry &e) {
	return e.stated ? e.error + e.resolution / 2.0 : 0.0;
}

bool kept(const Seen &seen, const Seen::Entry &e) {
	if (!seen.limits.secret || seen.solved) {
		return false;
	}
	const std::string word = secret_word(e);
	return !word.empty() && seen.limits.hides(e.of.empty() ? e.item : e.of, word);
}

std::string printed(const char *format, int decimals, double v) {
	char buf[96];
	std::snprintf(buf, sizeof buf, format, decimals, v);
	return buf;
}

} // namespace

Written written(std::string_view text, int nth) {
	Written w;
	const std::vector<Found> found = numbers(text);
	if (nth < 0 || static_cast<size_t>(nth) >= found.size()) {
		w.why = found.empty() ? "\"" + std::string(text) + "\" holds no number" : "\"" + std::string(text) + "\" holds " + std::to_string(found.size()) + " number" + (found.size() == 1 ? "" : "s") + ", not " + std::to_string(nth + 1);
		return w;
	}
	const Found &f = found[static_cast<size_t>(nth)];
	w.ok = true;
	w.value = f.value;
	w.last = f.last;
	w.unit = unit_after(text, f.to);
	return w;
}

std::string secret_word(const Seen::Entry &e) {
	static const std::map<std::string, std::string, std::less<>> words{
		{ "celsius", "" }, { "reading_c", "" }, { "tap", "" }, { "valve", "" }, { "collar", "" }, { "met", "" }, { "mark_off_ml", "" },
		{ "nm", "" }, { "scan_mm", "" }, { "rpm", "" }, { "rcf", "" }, { "volts", "" }, { "amps", "" }, { "plunger_ml", "" }, { "gas_ml", "" },
		{ "fill", "" }, { "front_mm", "" }, { "spread_mm", "" },
		{ "absorbance", "contents" }, { "lightness", "contents" },
		{ "reads_g", "mass" }, { "contents_g", "mass" },
		{ "liquid_ml", "volume" }, { "condensed_ml", "volume" }, { "cloud_ml", "volume" }, { "boundary_ml", "volume" }, { "scale_ml", "volume" },
		{ "ph", "ph" }, { "kpa", "pressure" }, { "us_cm", "conductivity" },
	};
	if (e.measure == "rests_ml") {
		return "volume";
	}
	const auto it = words.find(e.what);
	return it == words.end() ? "contents" : it->second; // a species' own
}

bool typed(std::string_view input, std::string_view text, std::string_view unit, Pick &out, std::string &why) {
	const std::vector<Found> found = numbers(text);
	std::string_view t = text;
	while (!t.empty() && blank(t.front())) {
		t.remove_prefix(1);
	}
	while (!t.empty() && blank(t.back())) {
		t.remove_suffix(1);
	}
	const size_t lead = static_cast<size_t>(t.data() - text.data());
	if (found.size() != 1 || found[0].from != lead || found[0].to != lead + t.size()) {
		why = "\"" + std::string(text) + "\" is not a number";
		return false;
	}
	Unit u;
	if (!parse_unit(unit, u, why)) {
		return false;
	}
	out = Pick{};
	out.input = std::string(input);
	out.kind = Pick::Kind::Typed;
	out.typed = std::string(t);
	out.unit = std::string(unit);
	out.value = found[0].value;
	out.error = found[0].last / 2.0;
	return true;
}

bool read_filled(std::string_view json, Filled &out, std::string &why) {
	const nlohmann::json j = nlohmann::json::parse(json, nullptr, false);
	if (j.is_discarded()) {
		why = "not JSON";
		return false;
	}
	out = Filled{};
	const auto fail = [&](std::string w) {
		why = std::move(w);
		return false;
	};
	if (!j.is_object()) {
		return fail("filled: an object");
	}
	for (const auto &[key, value] : j.items()) {
		if (key != "calculator" && key != "picks") {
			return fail("filled: \"" + key + "\" is not a key of a calculator's picks");
		}
	}
	if (!j.contains("calculator") || !j["calculator"].is_string()) {
		return fail("filled.calculator: a string, missing");
	}
	if (!j.contains("picks") || !j["picks"].is_array()) {
		return fail("filled.picks: an array, missing");
	}
	out.calculator = j["calculator"].get<std::string>();
	static const std::vector<std::string> kinds{ "typed", "reading", "label", "page", "text" };
	for (size_t k = 0; k < j["picks"].size(); ++k) {
		const nlohmann::json &e = j["picks"][k];
		const std::string where = "picks[" + std::to_string(k) + "]";
		if (!e.is_object()) {
			return fail(where + ": an object");
		}
		std::string kind;
		for (const auto &[key, value] : e.items()) {
			const bool is_kind = std::find(kinds.begin(), kinds.end(), key) != kinds.end();
			if (!is_kind && key != "input" && key != "value" && key != "unit" && key != "error") {
				return fail(where + ": \"" + key + "\" is not a key of a pick");
			}
			if (is_kind) {
				if (!kind.empty()) {
					return fail(where + ": two kinds, " + kind + " and " + key);
				}
				kind = key;
			}
		}
		if (kind.empty()) {
			return fail(where + ": no kind (typed, reading, label, page or text)");
		}
		if (!e.contains("input") || !e["input"].is_string()) {
			return fail(where + ".input: a string, missing");
		}
		if (!e.contains("unit") || !e["unit"].is_string()) {
			return fail(where + ".unit: a string, missing");
		}
		const std::string input = e["input"].get<std::string>(), unit = e["unit"].get<std::string>();
		Pick p;
		if (kind == "typed") {
			if (!e["typed"].is_string() || e.contains("value") || e.contains("error")) {
				return fail(where + ".typed: a string, its value and error its own");
			}
			std::string w;
			if (!typed(input, e["typed"].get<std::string>(), unit, p, w)) {
				return fail(where + ".typed: " + w);
			}
			out.picks.push_back(p);
			continue;
		}
		for (const char *key : { "value", "error" }) {
			if (!e.contains(key) || !e[key].is_number()) {
				return fail(where + "." + key + ": a number, missing");
			}
		}
		p.input = input;
		p.unit = unit;
		p.value = e["value"].get<double>();
		p.error = e["error"].get<double>();
		const nlohmann::json &o = e[kind];
		const auto fields = [&](std::initializer_list<std::pair<const char *, char>> want) {
			if (!o.is_object()) {
				return fail(where + "." + kind + ": an object");
			}
			for (const auto &[key, value] : o.items()) {
				if (std::none_of(want.begin(), want.end(), [&](const auto &w) { return key == w.first; })) {
					return fail(where + "." + kind + ": \"" + key + "\" is not a key of a " + kind + " pick");
				}
			}
			for (const auto &[key, type] : want) {
				if (!o.contains(key) || (type == 's' ? !o[key].is_string() : !o[key].is_number_integer())) {
					return fail(where + "." + kind + "." + key + ": " + (type == 's' ? "a string" : "a whole number") + ", missing");
				}
			}
			return true;
		};
		if (kind == "reading") {
			if (!fields({ { "label", 's' }, { "ticks", 'i' } })) {
				return false;
			}
			p.kind = Pick::Kind::Reading;
			p.label = o["label"].get<std::string>();
			p.ticks = o["ticks"].get<int64_t>();
		} else if (kind == "label") {
			if (!fields({ { "item", 's' }, { "type", 's' }, { "nth", 'i' } })) {
				return false;
			}
			p.kind = Pick::Kind::Label;
			p.label = o["item"].get<std::string>();
			p.type = o["type"].get<std::string>();
			p.nth = o["nth"].get<int>();
		} else if (kind == "page") {
			if (!fields({ { "species", 's' }, { "fact", 's' } })) {
				return false;
			}
			p.kind = Pick::Kind::Page;
			p.label = o["species"].get<std::string>();
			p.type = o["fact"].get<std::string>();
		} else {
			if (!fields({ { "where", 's' }, { "nth", 'i' } })) {
				return false;
			}
			p.kind = Pick::Kind::Text;
			p.label = o["where"].get<std::string>();
			p.nth = o["nth"].get<int>();
		}
		out.picks.push_back(p);
	}
	return true;
}

std::string write_filled(const Filled &filled) {
	std::string out = "{\"calculator\": " + nlohmann::json(filled.calculator).dump() + ", \"picks\": [";
	for (size_t k = 0; k < filled.picks.size(); ++k) {
		out += (k == 0 ? "" : ", ");
		nlohmann::ordered_json e;
		const Pick &p = filled.picks[k];
		e["input"] = p.input;
		switch (p.kind) {
		case Pick::Kind::Typed: e["typed"] = p.typed; break;
		case Pick::Kind::Reading: e["reading"] = nlohmann::ordered_json{ { "label", p.label }, { "ticks", p.ticks } }; break;
		case Pick::Kind::Label: e["label"] = nlohmann::ordered_json{ { "item", p.label }, { "type", p.type }, { "nth", p.nth } }; break;
		case Pick::Kind::Page: e["page"] = nlohmann::ordered_json{ { "species", p.label }, { "fact", p.type } }; break;
		case Pick::Kind::Text: e["text"] = nlohmann::ordered_json{ { "where", p.label }, { "nth", p.nth } }; break;
		}
		if (p.kind != Pick::Kind::Typed) {
			e["value"] = p.value;
		}
		e["unit"] = p.unit;
		if (p.kind != Pick::Kind::Typed) {
			e["error"] = p.error;
		}
		out += e.dump();
	}
	return out + "]}";
}

std::vector<Pick> offers(const Calculator &calc, int input, const Seen &seen) {
	std::vector<Pick> out;
	if (input < 0 || static_cast<size_t>(input) >= calc.inputs.size()) {
		return out;
	}
	const Input &in = calc.inputs[static_cast<size_t>(input)];
	Unit want;
	std::string why;
	if (!parse_unit(in.unit, want, why)) {
		return out;
	}
	const auto fits = [&](const std::string &unit) {
		Unit u;
		std::string w;
		return parse_unit(unit, u, w) && u.dim == want.dim;
	};
	for (auto it = seen.notebook.rbegin(); it != seen.notebook.rend(); ++it) {
		if (kept(seen, *it) || !fits(it->unit)) {
			continue;
		}
		Pick p;
		p.input = in.name;
		p.kind = Pick::Kind::Reading;
		p.label = it->label;
		p.ticks = it->ticks;
		p.value = it->value;
		p.unit = it->unit;
		p.error = reading_error(*it);
		out.push_back(p);
	}
	const auto add_numbers = [&](Pick::Kind kind, const std::string &label, const std::string &type, const std::string &text) {
		const size_t n = numbers(text).size();
		for (size_t k = 0; k < n; ++k) {
			const Written w = written(text, static_cast<int>(k));
			if (!w.ok || !fits(w.unit)) {
				continue;
			}
			Pick p;
			p.input = in.name;
			p.kind = kind;
			p.label = label;
			p.type = type;
			p.nth = static_cast<int>(k);
			p.value = w.value;
			p.unit = w.unit;
			p.error = w.last / 2.0;
			out.push_back(p);
		}
	};
	for (const Seen::Vessel &v : seen.vessels) {
		for (const auto &[type, text] : v.labels) {
			if (offered_type(type)) {
				add_numbers(Pick::Kind::Label, v.item, type, text);
			}
		}
	}
	for (const lab::page::SubstancePage &page : seen.pages) {
		for (const lab::page::Fact &f : page.facts) {
			const Written w = written(f.value, 0);
			if (w.ok && fits(w.unit)) {
				Pick p;
				p.input = in.name;
				p.kind = Pick::Kind::Page;
				p.label = page.species;
				p.type = f.id;
				p.value = w.value;
				p.unit = w.unit;
				p.error = w.last / 2.0;
				out.push_back(p);
			}
		}
	}
	for (const auto &[where, text] : seen.texts) {
		add_numbers(Pick::Kind::Text, where, "", text);
	}
	return out;
}

std::vector<Taken> taken(const Calculator &calc, const Filled &filled) {
	std::vector<Taken> out;
	for (const Input &in : calc.inputs) {
		Taken t;
		const auto it = std::find_if(filled.picks.begin(), filled.picks.end(), [&](const Pick &p) { return p.input == in.name; });
		if (it == filled.picks.end()) {
			t.why = "needs a value for " + in.name;
			out.push_back(t);
			continue;
		}
		Unit from, to;
		std::string why;
		if (!parse_unit(it->unit, from, why) || !parse_unit(in.unit, to, why)) {
			t.why = in.name + ": " + why;
			out.push_back(t);
			continue;
		}
		if (!(from.dim == to.dim)) {
			t.why = in.name + " is " + words(to.dim) + ", not " + words(from.dim) + " (" + it->unit + ")";
			out.push_back(t);
			continue;
		}
		if (!convert(it->value, it->unit, in.unit, t.value, why)) {
			t.why = in.name + ": " + why;
			out.push_back(t);
			continue;
		}
		t.ok = true;
		t.error = it->error * from.scale / to.scale; // a difference: no offset
		const std::string pm = it->error > 0.0 ? " (\xC2\xB1 " + number_text(it->error) + " " + it->unit + ")" : std::string();
		switch (it->kind) {
		case Pick::Kind::Typed: t.from = "typed: " + it->typed + " " + it->unit + pm; break;
		case Pick::Kind::Reading: t.from = "reading: " + it->label + ", " + number_text(static_cast<double>(it->ticks)) + " ticks" + pm; break;
		case Pick::Kind::Label: t.from = "the " + it->type + " label on " + it->label + pm; break;
		case Pick::Kind::Page: t.from = "the page of " + it->label + ": " + it->type + pm; break;
		case Pick::Kind::Text: t.from = "the puzzle's " + it->label + pm; break;
		}
		out.push_back(t);
	}
	return out;
}

std::vector<Uncertain> evaluate_uncertain(const chem::SpeciesTable &table, const Calculator &calc, const Filled &filled) {
	const std::vector<Taken> tk = taken(calc, filled);
	std::vector<std::optional<double>> values;
	for (const Taken &t : tk) {
		values.push_back(t.ok ? std::optional<double>(t.value) : std::nullopt);
	}
	const std::vector<Shown> base = evaluate(table, calc, values);
	std::vector<Uncertain> out;
	for (const Shown &s : base) {
		out.push_back(Uncertain{ s, 0.0, "" });
	}
	// the sources: each input's (a typed one its own), those that picked one source moved together
	std::vector<std::vector<size_t>> sources;
	std::map<std::string, size_t> by_key;
	for (size_t k = 0; k < calc.inputs.size(); ++k) {
		if (!tk[k].ok || !(tk[k].error > 0.0)) {
			continue;
		}
		const auto it = std::find_if(filled.picks.begin(), filled.picks.end(), [&](const Pick &p) { return p.input == calc.inputs[k].name; });
		const std::string key = it == filled.picks.end() ? std::string() : source_key(*it);
		if (!key.empty() && by_key.count(key) > 0) {
			sources[by_key[key]].push_back(k);
			continue;
		}
		if (!key.empty()) {
			by_key[key] = sources.size();
		}
		sources.push_back({ k });
	}
	constexpr double H = 1e-3; // each source moved by ±H of its error
	std::vector<double> sum(calc.results.size(), 0.0);
	for (const std::vector<size_t> &s : sources) {
		const auto moved = [&](double t) {
			std::vector<std::optional<double>> v = values;
			for (size_t k : s) {
				v[k] = tk[k].value + t * tk[k].error;
			}
			return evaluate(table, calc, v);
		};
		const std::vector<Shown> up = moved(H), down = moved(-H);
		for (size_t r = 0; r < calc.results.size(); ++r) {
			if (!base[r].ok) {
				continue;
			}
			double d = 0.0;
			if (up[r].ok && down[r].ok) {
				d = (up[r].value - down[r].value) / (2.0 * H);
			} else if (up[r].ok) {
				d = (up[r].value - base[r].value) / H;
			} else if (down[r].ok) {
				d = (base[r].value - down[r].value) / H;
			}
			sum[r] += d * d;
		}
	}
	for (size_t r = 0; r < calc.results.size(); ++r) {
		if (out[r].shown.ok) {
			out[r].error = std::sqrt(sum[r]);
			out[r].text = with_error(out[r].shown.value, out[r].error, calc.results[r].unit);
		}
	}
	return out;
}

std::string with_error(double value, double error, std::string_view unit) {
	const std::string tail = unit.empty() ? std::string() : " " + std::string(unit);
	if (!std::isfinite(value)) {
		return "?" + tail;
	}
	if (!(error > 0.0) || !std::isfinite(error)) {
		std::string f = lab::page::figures(value);
		if (!f.empty() && f[0] == '-') {
			f = std::string(MINUS) + f.substr(1);
		}
		return f + tail;
	}
	const double a = std::fabs(value);
	int power = 0;
	if (a >= 1e4 || (a > 0.0 && a < 1e-3)) {
		while (a >= ten_to(power + 1)) {
			++power;
		}
		while (a < ten_to(power)) {
			--power;
		}
	}
	const double v = value / ten_to(power), e = error / ten_to(power);
	// the ±'s first figure: one figure, two where it is 1
	int lead = 0;
	while (e >= ten_to(lead + 1)) {
		++lead;
	}
	while (e < ten_to(lead)) {
		--lead;
	}
	const int first = static_cast<int>(e / ten_to(lead) + 1e-9);
	const int place = first == 1 ? lead - 1 : lead;
	const int decimals = place < 0 ? -place : 0;
	const double step = ten_to(place);
	const double ve = std::round(v / step) * step, ee = std::round(e / step) * step;
	std::string vs = printed("%.*f", decimals, std::fabs(ve));
	const bool negative = ve < 0.0 && std::fabs(ve) >= step / 2.0;
	vs = (negative ? std::string(MINUS) : std::string()) + vs;
	const std::string es = printed("%.*f", decimals, ee);
	if (power == 0) {
		return vs + " \xC2\xB1 " + es + tail;
	}
	return "(" + vs + " \xC2\xB1 " + es + ") " + std::string(TIMES) + " 10^" + (power < 0 ? std::string(MINUS) + std::to_string(-power) : std::to_string(power)) + tail;
}

std::string check_CA2(const Calculator &calc, const Filled &filled, const Seen &seen) {
	std::vector<std::string> named;
	for (const Pick &p : filled.picks) {
		const std::string head = "CA2: " + calc.name + ": " + p.input + " (" + kind_word(p.kind) + ")";
		if (std::none_of(calc.inputs.begin(), calc.inputs.end(), [&](const Input &in) { return in.name == p.input; })) {
			return head + ": the calculator has no such input";
		}
		if (std::find(named.begin(), named.end(), p.input) != named.end()) {
			return head + ": picked twice";
		}
		named.push_back(p.input);
		// a number in words: the pick's value, unit and error its own (not narrower than its last digit)
		const auto holds = [&](const Written &w, const std::string &what) -> std::string {
			if (!w.ok) {
				return head + ": " + what + ": " + w.why;
			}
			if (!same(w.value, p.value) || w.unit != p.unit) {
				return head + " holds " + number_text(p.value) + " " + p.unit + ", but " + what + " shows " + number_text(w.value) + " " + w.unit;
			}
			if (p.error < w.last / 2.0 * (1.0 - 1e-9)) {
				return head + "'s error " + number_text(p.error) + " is narrower than " + what + "'s last digit";
			}
			return "";
		};
		switch (p.kind) {
		case Pick::Kind::Typed: {
			Pick again;
			std::string why;
			if (!typed(p.input, p.typed, p.unit, again, why)) {
				return head + ": " + why;
			}
			if (!same(again.value, p.value) || !same(again.error, p.error, 1e-9)) {
				return head + " holds " + number_text(p.value) + " \xC2\xB1 " + number_text(p.error) + ", its text \"" + p.typed + "\" " + number_text(again.value) + " \xC2\xB1 " + number_text(again.error);
			}
			break;
		}
		case Pick::Kind::Reading: {
			const auto it = std::find_if(seen.notebook.begin(), seen.notebook.end(), [&](const Seen::Entry &e) { return e.label == p.label && e.ticks == p.ticks; });
			if (it == seen.notebook.end()) {
				const bool let_go = !seen.notebook.empty() && seen.notebook.size() >= seen.notebook_most && p.ticks < seen.notebook.front().ticks;
				if (!let_go) {
					return head + ": the notebook has no reading \"" + p.label + "\" at " + std::to_string(p.ticks) + " ticks";
				}
				break;
			}
			if (kept(seen, *it)) {
				return head + " reads \"" + p.label + "\" of " + (it->of.empty() ? it->item : it->of) + ", which its secret bench keeps (" + secret_word(*it) + ")";
			}
			if (it->what == "contents_g") { // a details line's weight, as the line rounds it: to 0.01 g, no more (TDD 1485, Screen)
				const double cents = it->value / 0.01;
				if (std::fabs(cents - std::round(cents)) > 1e-6 || it->resolution < 0.01 * (1.0 - 1e-9)) {
					return head + ": \"" + p.label + "\" is more than its line shows (its weight to 0.01 g)";
				}
			}
			if (!same(it->value, p.value) || it->unit != p.unit) {
				return head + " holds " + number_text(p.value) + " " + p.unit + ", not its reading " + number_text(it->value) + " " + it->unit;
			}
			if (p.error < reading_error(*it) * (1.0 - 1e-9)) {
				return head + "'s error " + number_text(p.error) + " is narrower than its instrument states (" + number_text(reading_error(*it)) + ")";
			}
			break;
		}
		case Pick::Kind::Label: {
			const auto v = std::find_if(seen.vessels.begin(), seen.vessels.end(), [&](const Seen::Vessel &x) { return x.item == p.label; });
			if (v == seen.vessels.end()) {
				return head + ": " + p.label + " wears no label shown";
			}
			if (!offered_type(p.type)) {
				return head + ": a " + p.type + " label is no fact to read";
			}
			std::string first;
			bool found = false;
			for (const auto &[type, text] : v->labels) {
				if (type != p.type) {
					continue;
				}
				const std::string got = holds(written(text, p.nth), "its " + type + " label \"" + text + "\"");
				if (got.empty()) {
					found = true;
					break;
				}
				first = first.empty() ? got : first;
			}
			if (!found) {
				return first.empty() ? head + ": " + p.label + " wears no " + p.type + " label" : first;
			}
			break;
		}
		case Pick::Kind::Page: {
			const auto page = std::find_if(seen.pages.begin(), seen.pages.end(), [&](const lab::page::SubstancePage &x) { return x.species == p.label; });
			if (page == seen.pages.end()) {
				return head + ": " + p.label + " has not been met";
			}
			const auto fact = std::find_if(page->facts.begin(), page->facts.end(), [&](const lab::page::Fact &f) { return f.id == p.type; });
			if (fact == page->facts.end()) {
				return head + ": the page of " + p.label + " shows no " + p.type;
			}
			if (std::string got = holds(written(fact->value, 0), "the page's " + fact->label); !got.empty()) {
				return got;
			}
			break;
		}
		case Pick::Kind::Text: {
			const auto text = std::find_if(seen.texts.begin(), seen.texts.end(), [&](const auto &t) { return t.first == p.label; });
			if (text == seen.texts.end()) {
				return head + ": the puzzle's " + p.label + " has not been shown";
			}
			if (std::string got = holds(written(text->second, p.nth), "the puzzle's " + p.label); !got.empty()) {
				return got;
			}
			break;
		}
		}
	}
	return "";
}

} // namespace lab::calcs
