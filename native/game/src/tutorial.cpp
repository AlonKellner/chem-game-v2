#include "lab/tutorial.hpp"
#include "schema_check.hpp"
#include "lab/names.hpp"
#include "lab/notebook.hpp"

#include "chem/species.hpp"
#include "conditions_json.hpp"
#include "lab/conditions.hpp"
#include "lab/reasons.hpp"
#include "lab/tables.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <optional>
#include <set>
#include <utility>

namespace lab {

using json = nlohmann::json;

namespace {

// ---- the button a card names (Stage 691)

std::string lowered(std::string_view s) {
	std::string out(s);
	for (char &c : out) {
		c = c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
	}
	return out;
}

// the words that tell one thing of a bench from another: no article, and nothing of one letter but a name's ("A", "1")
std::vector<std::string> words_of(std::string_view s) {
	std::vector<std::string> out(1);
	for (const char c : lowered(s)) {
		if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.') {
			out.back() += c;
		} else if (!out.back().empty()) {
			out.emplace_back();
		}
	}
	std::erase_if(out, [](const std::string &w) { return w.empty() || w == "the" || w == "of" || w == "an" || w == "and" || w == "in" || w == "with"; });
	return out;
}

// how many of `said`'s words are of `thing`'s
int shared(const std::vector<std::string> &said, const std::vector<std::string> &thing) {
	return static_cast<int>(std::count_if(said.begin(), said.end(), [&](const std::string &w) { return std::find(thing.begin(), thing.end(), w) != thing.end(); }));
}

// What a text asks of a hand, in its order: "pick up X", and each "right-click Y" or "click Y" (not a button's words in
// quotes, nor a control's "+5" or "60x")
struct Asked {
	enum What { PickUp, Left, Right } what;
	std::vector<std::string> of; // X's or Y's words
};
std::vector<Asked> asked_by(std::string_view text) {
	const std::string t = lowered(text);
	const auto until = [&](size_t at) { // its thing's words: to the next verb or stop
		size_t end = t.find_first_of(",;:.", at);
		while (end != std::string::npos && t[end] == '.' && end + 1 < t.size() && t[end + 1] >= '0' && t[end + 1] <= '9') { // (0.10 M)
			end = t.find_first_of(",;:.", end + 1);
		}
		for (const char *verb : { " and ", "click", " (", " again" }) {
			end = std::min(end, t.find(verb, at));
		}
		return words_of(std::string_view(t).substr(at, end == std::string::npos ? end : end - at));
	};
	std::vector<Asked> out;
	for (size_t i = 0; i < t.size(); ++i) {
		const std::string_view rest = std::string_view(t).substr(i);
		if (rest.starts_with("pick up ")) {
			out.push_back(Asked{ Asked::PickUp, until(i + 8) });
		} else if (rest.starts_with("pick it up")) {
			out.push_back(Asked{ Asked::PickUp, { "it" } });
		} else if (rest.starts_with("click ") && rest.size() > 6 && (i == 0 || t[i - 1] == ' ' || t[i - 1] == '-')) {
			const bool right = i >= 6 && t.compare(i - 6, 6, "right-") == 0;
			const char next = rest[6];
			if (right || (next >= 'a' && next <= 'z')) {
				out.push_back(Asked{ right ? Asked::Right : Asked::Left, until(i + 6) });
			}
		}
	}
	return out;
}

// Each item carried onto another, given the button its card names for it: that of the first click after "pick up" it.
// The same thing carried on ("then click the flask") takes the next one that names where it goes; what the card does not
// say of a carry ("drag", "the same into tube 2") stays unnamed.
void name_buttons(std::string_view text, std::vector<TutorialGesture> &gestures, const LabView &bench) {
	const std::vector<Asked> asked = asked_by(text);
	const auto thing = [&](const std::string &name) {
		const std::string id = name.starts_with("item:") ? name.substr(5) : name.starts_with("depth:") ? name.substr(6, name.find(':', 6) - 6) : std::string();
		std::vector<std::string> words = words_of(id);
		for (const std::vector<ItemView> *all : { &bench.items, &bench.supplies }) {
			for (const ItemView &v : *all) {
				if (v.id == id) {
					for (const std::string &from : { v.label, v.glassware, v.kind }) {
						const std::vector<std::string> more = words_of(from);
						words.insert(words.end(), more.begin(), more.end());
					}
				}
			}
		}
		return words;
	};
	std::vector<TutorialGesture *> carried;
	for (TutorialGesture &g : gestures) {
		if (g.drag && g.what.starts_with("item:")) {
			carried.push_back(&g);
		}
	}
	const size_t picks = static_cast<size_t>(std::count_if(asked.begin(), asked.end(), [](const Asked &a) { return a.what == Asked::PickUp; }));
	size_t at = 0; // what is read
	for (size_t k = 0; k < carried.size(); ++k) {
		TutorialGesture &g = *carried[k];
		const std::vector<std::string> mine = thing(g.what), to = thing(g.to);
		const auto next = [&](size_t from) { // the next click before another thing is picked up
			for (; from < asked.size() && asked[from].what != Asked::PickUp; ++from) {
				return from;
			}
			return asked.size();
		};
		size_t pick = at;
		for (; pick < asked.size(); ++pick) {
			if (asked[pick].what != Asked::PickUp) {
				continue;
			}
			const std::vector<std::string> &said = asked[pick].of;
			const int is = shared(said, mine);
			bool better = false; // another of the step's carries is what it says
			for (size_t o = k + 1; o < carried.size(); ++o) {
				better = better || shared(said, thing(carried[o]->what)) > is;
			}
			if (picks == carried.size() || said == std::vector<std::string>{ "it" } || (is > 0 && !better)) {
				break;
			}
			pick = asked.size();
			break;
		}
		const bool goes_on = k > 0 && carried[k - 1]->what == g.what;
		size_t click = asked.size();
		if (const size_t on = next(at); goes_on && on < asked.size() && shared(asked[on].of, to) > 0) {
			click = on;
		} else if (pick < asked.size()) {
			click = next(pick + 1);
		}
		if (click < asked.size()) {
			at = click + 1;
			g.button = !g.to.starts_with("item:") && !g.to.starts_with("depth:") ? TutorialGesture::Unnamed : asked[click].what == Asked::Right ? TutorialGesture::Right : TutorialGesture::Left;
		}
	}
}

struct Check {
	std::string text;
	bool wait = false;
	bool kept = false; // (Stage 1339, GAME_SPEC §13.2) it must hold to the end: lost once passed, its step is gone back to
	Cond when;
};

struct Step {
	std::string part, title, text, why;
	std::string text_marked, why_marked; // (Stage 1254) "" where it names none
	std::vector<Check> checks;
	std::vector<TutorialGesture> gestures;
	std::vector<Watch> watches; // (Stage 404)
	// (Stage 1363) its text's parts, and the checks each asks for (parts_asked)
	std::vector<std::string> parts;
	std::vector<std::vector<size_t>> asks;
};

// ---- what is left of a step (Stage 1363, GAME_SPEC §13.2 "What is left of a step")

// a text's parts, in order: its sentences, and the clauses a ";" ends ("0.5 g" ends none: a stop is one a space follows)
std::vector<std::string> parts_of(const std::string &text) {
	std::vector<std::string> out;
	size_t from = 0;
	for (size_t i = 0; i < text.size(); ++i) {
		const char c = text[i];
		if ((c == '.' || c == ';' || c == '?' || c == '!') && (i + 1 == text.size() || text[i + 1] == ' ')) {
			out.push_back(text.substr(from, i + 1 - from));
			for (from = i + 1; from < text.size() && text[from] == ' '; ++from) {
			}
			i = from - 1;
		}
	}
	if (from < text.size()) {
		out.push_back(text.substr(from));
	}
	return out;
}

// the words that tell what a part or a check is of: none of fewer than three letters, nor a gesture's ("click", "pick"),
// nor a plural's "s" ("burners" is "burner"s)
std::vector<std::string> told_words(std::string_view s) {
	static const std::set<std::string> PLAIN{ "its", "then", "click", "right", "pick", "into", "from", "for", "this", "that", "all", "not", "are", "has", "was", "each", "one" };
	std::vector<std::string> out;
	for (std::string w : words_of(s)) {
		while (!w.empty() && w.back() == '.') {
			w.pop_back();
		}
		if (w.size() > 3 && w.back() == 's' && w[w.size() - 2] != 's') {
			w.pop_back();
		}
		if (w.size() >= 3 && !PLAIN.contains(w)) {
			out.push_back(w);
		}
	}
	std::sort(out.begin(), out.end());
	out.erase(std::unique(out.begin(), out.end()), out.end());
	return out;
}

// Each check asked for by the parts of the text that share the most of its words (each of them where two share as
// many); a check that shares none, by no part
void parts_asked(Step &s) {
	s.parts = parts_of(s.text);
	s.asks.assign(s.parts.size(), {});
	std::vector<std::vector<std::string>> said;
	for (const std::string &p : s.parts) {
		said.push_back(told_words(p));
	}
	for (size_t c = 0; c < s.checks.size(); ++c) {
		const std::vector<std::string> mine = told_words(s.checks[c].text);
		int best = 0;
		std::vector<size_t> at;
		for (size_t k = 0; k < said.size(); ++k) {
			const int n = shared(mine, said[k]);
			if (n > best) {
				best = n;
				at = { k };
			} else if (n == best && n > 0) {
				at.push_back(k);
			}
		}
		for (const size_t k : at) {
			s.asks[k].push_back(c);
		}
	}
}

// The step's text without its parts done: a part is done where it asks for a check and every check it asks for holds.
// Each part a sentence's that follows a stop or begins it, its last clause ended by a stop; the whole text where none is
// done, or all are.
std::string left_of(const Step &s, const std::vector<TutorialCheck> &checks) {
	std::vector<const std::string *> kept;
	for (size_t k = 0; k < s.parts.size(); ++k) {
		const std::vector<size_t> &asks = s.asks[k];
		const bool done = !asks.empty() && std::all_of(asks.begin(), asks.end(), [&](size_t c) { return c < checks.size() && checks[c].done; });
		if (!done) {
			kept.push_back(&s.parts[k]);
		}
	}
	if (kept.size() == s.parts.size() || kept.empty()) {
		return s.text;
	}
	std::string out;
	for (const std::string *p : kept) {
		const bool begins = out.empty() || out.back() == '.' || out.back() == '?' || out.back() == '!';
		out += (out.empty() ? "" : " ") + *p;
		if (char &first = out[out.size() - p->size()]; begins && first >= 'a' && first <= 'z') {
			first = static_cast<char>(first - 'a' + 'A');
		}
	}
	if (out.back() == ';') {
		out.back() = '.';
	}
	return out;
}

// (Stage 404) a condition as what a run can watch each step: true, with its watches added, where it is an item's
// species' mass, its temperature or a quantity of it compared with a value (one or two of these), or all of such;
// false where it gives any other key
bool as_watches(const Cond &c, std::vector<Watch> &out) {
	if (!c.all.empty()) {
		for (const Cond &a : c.all) {
			if (!as_watches(a, out)) {
				return false;
			}
		}
	}
	const bool other = c.place || c.on || c.under || c.drains_to || c.held_by || c.selected || c.probe_on || c.probe_in_flame || c.stands_in || c.logging || c.recorded || c.noted || c.noted_value ||
		c.noted_count || c.recorded_count || c.recorded_of || c.goal || c.lead || c.goals_met || c.slot || c.submitted || c.stirred || c.spinning || c.turning || c.burst || c.conserved || c.broken ||
		c.divided || c.lit || c.capped || c.pumping || c.caught_up || c.valve_at_least || c.valve_at_most || c.collar_at_least || c.collar_at_most || c.liquid_above_ml || c.liquid_below_ml ||
		c.purity_above || c.speed_at_least || c.holds_only || c.part || c.wire || c.rig || !c.any.empty() || !c.nots.empty() || !c.extra.empty();
	if (other) {
		return false;
	}
	const bool leaf = c.above_c || c.below_c || c.above_g || c.below_g || c.quantity;
	if (!leaf) {
		return c.item.empty() && c.species.empty() && !c.all.empty(); // (all of them, and nothing of its own)
	}
	if ((c.item.empty() && (c.above_c || c.below_c || c.above_g || c.below_g)) || ((c.above_g || c.below_g) && c.species.empty())) {
		return false;
	}
	const auto add = [&](const std::string &what, Comparison::Op op, double value) {
		Watch w;
		w.quantity = Quantity{ c.item, what, "g" };
		w.comparison.op = op;
		w.comparison.a = value;
		out.push_back(std::move(w));
	};
	if (c.above_c) {
		add("celsius", Comparison::Above, *c.above_c);
	}
	if (c.below_c) {
		add("celsius", Comparison::Below, *c.below_c);
	}
	if (c.above_g) {
		add(c.species, Comparison::Above, *c.above_g);
	}
	if (c.below_g) {
		add(c.species, Comparison::Below, *c.below_g);
	}
	if (c.quantity) {
		const Comparison::Op op = c.comparison.op;
		if (op != Comparison::Above && op != Comparison::Below && op != Comparison::AtLeast && op != Comparison::AtMost) {
			return false;
		}
		Watch w;
		w.quantity = *c.quantity;
		w.quantity.item = w.quantity.item.empty() ? c.item : w.quantity.item; // (as holds reads it)
		if (w.quantity.item.empty()) {
			return false;
		}
		w.comparison = c.comparison;
		out.push_back(std::move(w));
	}
	return true;
}

// (Stage 404) a step's watches: every check it waits on as watches, and those of the rest that can be (a check made by
// a gesture holds while the lab runs); none where one it waits on cannot be
std::vector<Watch> watches_of(const Step &s) {
	std::vector<Watch> out;
	bool waits = false;
	for (const Check &c : s.checks) {
		std::vector<Watch> w;
		if (!as_watches(c.when, w)) {
			if (c.wait) {
				return {};
			}
			continue;
		}
		waits = waits || c.wait;
		out.insert(out.end(), w.begin(), w.end());
	}
	return waits ? out : std::vector<Watch>();
}

struct Result {
	std::string label, item, species;
	std::vector<std::string> show;
	// or a quantity of an item (Stage 41): shown as it was when the run began, its least and its most while it
	// ran (read each time the tutorial follows the lab, at least once a second of the lab's time), and now
	std::optional<Quantity> quantity;
	std::optional<double> start, least, most;
	// (Stage 1032) or the report row it names: the row's own truth, worked out as the run ends
	std::string truth, unit;
};

// What the screen's part editor holds, as a check names it (§13.3): every key given matches.
struct EditPattern {
	std::string editing, item, what, measure, control;
	std::optional<Comparison::Op> op;
	std::optional<double> value_at_least, value_at_most;
};

bool editor_holds(const EditPattern &p, const TutorialScreen *screen) {
	if (screen == nullptr || screen->edit.editing.empty()) {
		return false;
	}
	const TutorialEdit &e = screen->edit;
	const std::string &item = e.editing == "rig" ? e.item : e.quantity.item;
	if ((!p.editing.empty() && e.editing != p.editing) || (!p.item.empty() && item != p.item) || (!p.what.empty() && e.quantity.what != p.what) ||
			(!p.measure.empty() && e.quantity.measure != p.measure) || (!p.control.empty() && e.control != p.control) || (p.op && e.op != *p.op)) {
		return false;
	}
	if (p.value_at_least || p.value_at_most) {
		char *end = nullptr;
		const double v = std::strtod(e.value.c_str(), &end);
		if (e.value.empty() || end == nullptr || *end != '\0' || (p.value_at_least && !(v >= *p.value_at_least)) || (p.value_at_most && !(v <= *p.value_at_most))) {
			return false;
		}
	}
	return true;
}

std::string fmt(const char *format, double v) {
	char buffer[64];
	std::snprintf(buffer, sizeof buffer, format, v);
	return buffer;
}

// 447472 -> "447,472"
std::string grouped(int64_t n) {
	std::string digits = std::to_string(n < 0 ? -n : n), out;
	for (size_t i = 0; i < digits.size(); ++i) {
		if (i > 0 && (digits.size() - i) % 3 == 0) {
			out += ',';
		}
		out += digits[i];
	}
	return n < 0 ? "-" + out : out;
}

// the species' share of the item's gas, by amount
double gas_share(const ItemView &v, const std::string &species) {
	double all = 0.0, mine = 0.0;
	for (const SubstanceView &s : v.contents) {
		if (s.phase == 'g' && !s.wall) {
			all += s.mol;
			mine += s.species == species ? s.mol : 0.0;
		}
	}
	return all > 0.0 ? mine / all : 0.0;
}

// ------------------------------------------------------------- reading

struct Reader : CondReader {
	// `began`: when the step being followed began, on the lab's clock (ticks; below nought: not yet followed)
	explicit Reader(const LabView &b, std::shared_ptr<int64_t> began) :
			CondReader{ b, {}, {} } {
		// the screen's part editor, which only a tutorial reads (§13.3)
		extra_key = [began](const std::string &key, const json &value, Cond &c, CondReader &r, bool &ok) {
			if (key == "step_s") {
				// (Stage 151) the step has run this long on the lab's clock: a plating's ten minutes, Q = I t
				ok = value.is_number() && value.get<double>() >= 0.0;
				if (!ok) {
					r.why = "\"step_s\" is how many seconds of the lab's clock the step has run, at least 0";
					return true;
				}
				const auto ticks = static_cast<int64_t>(value.get<double>() * static_cast<double>(TICKS_PER_SECOND));
				c.extra.push_back([ticks, began](const CondContext &x) { return *began >= 0 && x.view.ticks - *began >= ticks; });
				return true;
			}
			if (key == "predicted") {
				// (Stage 55) at least that many of the report's predictions made, on the screen
				ok = value.is_number_integer() && value.get<int>() >= 1;
				if (!ok) {
					r.why = "\"predicted\" is how many predictions are made, at least 1";
					return true;
				}
				const int n = value.get<int>();
				c.extra.push_back([n](const CondContext &x) { return x.host != nullptr && static_cast<const TutorialScreen *>(x.host)->predicted >= n; });
				return true;
			}
			if (key == "calculated") {
				// (Stage 58) the calculator shows a result of this kind
				ok = value.is_string();
				if (!ok) {
					r.why = "\"calculated\" names what the calculator works out: mass, moles, solution, dilution or reaction";
					return true;
				}
				const std::string kind = value.get<std::string>();
				c.extra.push_back([kind](const CondContext &x) { return x.host != nullptr && static_cast<const TutorialScreen *>(x.host)->calculated == kind; });
				return true;
			}
			if (key == "lights_at_most" || key == "lights_at_least") {
				// (Stage 90) the room's lights, on the screen: dimmed to this share of their full light or less, or this or more
				ok = value.is_number() && value.get<double>() > 0.0 && value.get<double>() <= 1.0;
				if (!ok) {
					r.why = "\"" + key + "\" is a share of the room's full light, over 0 and at most 1";
					return true;
				}
				const double share = value.get<double>();
				const bool most = key == "lights_at_most";
				c.extra.push_back([share, most](const CondContext &x) {
					if (x.host == nullptr) {
						return false;
					}
					const double lights = static_cast<const TutorialScreen *>(x.host)->lights;
					return most ? lights <= share + 1e-9 : lights >= share - 1e-9;
				});
				return true;
			}
			if (key != "editor") {
				return false;
			}
			EditPattern p;
			ok = static_cast<Reader &>(r).pattern(value, p);
			c.extra.push_back([p](const CondContext &x) { return editor_holds(p, static_cast<const TutorialScreen *>(x.host)); });
			return true;
		};
	}

	bool pattern(const json &j, EditPattern &p) {
		if (!j.is_object()) {
			return fail("an editor's pattern is an object");
		}
		for (const auto &[key, value] : j.items()) {
			bool ok = true;
			if (key == "item") {
				ok = item(value, "item", p.item);
			} else if (key == "editing" || key == "what" || key == "measure" || key == "control") {
				ok = value.is_string() || fail("\"" + key + "\" is not a name");
				if (ok) {
					(key == "editing" ? p.editing : key == "what" ? p.what : key == "measure" ? p.measure : p.control) = value.get<std::string>();
				}
			} else if (key == "compare") {
				Comparison::Op op = Comparison::Below;
				ok = (value.is_string() && op_of(value.get<std::string>(), op)) || fail("no comparison \"" + value.dump() + "\"");
				p.op = op;
			} else if (key == "value_at_least") {
				ok = number(value, "value_at_least", p.value_at_least);
			} else if (key == "value_at_most") {
				ok = number(value, "value_at_most", p.value_at_most);
			} else {
				ok = fail("an editor's pattern has no key \"" + key + "\"");
			}
			if (!ok) {
				return false;
			}
		}
		if (!p.what.empty()) {
			std::string why_not;
			if (!valid(table_of(bench.table), Quantity{ p.item, p.what, p.measure.empty() ? "g" : p.measure }, why_not)) {
				return fail(why_not);
			}
		}
		return true;
	}

	bool check(const json &j, Check &out) {
		if (!j.is_object() || !j.contains("text") || !j["text"].is_string() || !j.contains("when")) {
			return fail("a check is not {\"text\", \"when\"}");
		}
		for (const auto &[key, value] : j.items()) {
			if (key != "text" && key != "when" && key != "wait" && key != "kept") {
				return fail("a check has no key \"" + key + "\"");
			}
		}
		if (j.contains("wait") && !j["wait"].is_boolean()) {
			return fail("\"wait\" is not true or false");
		}
		if (j.contains("kept") && !j["kept"].is_boolean()) {
			return fail("\"kept\" is not true or false");
		}
		out.text = j["text"].get<std::string>();
		out.wait = j.value("wait", false);
		out.kept = j.value("kept", false);
		return cond(j["when"], out.when);
	}

	bool checks(const json &j, const char *what, std::vector<Check> &out) {
		if (!j.is_array()) {
			return fail(std::string("\"") + what + "\" is not a list of checks");
		}
		for (const json &e : j) {
			Check c;
			if (!check(e, c)) {
				return false;
			}
			out.push_back(std::move(c));
		}
		return true;
	}

	static bool target(const json &j) { return j.is_string() && !j.get<std::string>().empty(); }

	bool gesture(const json &j, TutorialGesture &g) {
		if (j.is_object() && j.size() == 1 && j.contains("type") && target(j["type"])) {
			g.type = j["type"].get<std::string>();
			return true;
		}
		if (j.is_object() && j.size() == 1 && j.contains("click") && target(j["click"])) {
			g.what = j["click"].get<std::string>();
			return true;
		}
		if (j.is_object() && j.size() == 1 && j.contains("drag") && j["drag"].is_array() && j["drag"].size() == 2 && target(j["drag"][0]) && target(j["drag"][1])) {
			g.drag = true;
			g.what = j["drag"][0].get<std::string>();
			g.to = j["drag"][1].get<std::string>();
			return true;
		}
		return fail("a gesture is not {\"click\": what}, {\"drag\": [what, to]} or {\"type\": text}");
	}
};

} // namespace

struct Tutorial::Impl {
	std::string title;
	std::vector<Step> steps;
	std::vector<Check> fails; // `text` is what went wrong
	std::vector<Check> goal;
	std::vector<Result> results;
	std::vector<TutorialReport> report; // (Stage 54)
	TutorialView view;
	std::vector<TutorialGesture> no_gestures;
	std::shared_ptr<int64_t> began = std::make_shared<int64_t>(-1); // (Stage 151) when the step being followed began
	std::string lost; // (Stage 1339) a kept check of a passed step that no longer holds: its step is followed again

	void show_checks(const std::vector<Check> &list, const CondContext &x) {
		view.checks.clear();
		for (const Check &c : list) {
			// (Stage 214, GAME_SPEC §13.10) no live value where the open file keeps card values from view
			view.checks.push_back(TutorialCheck{ c.text, holds(c.when, x), c.wait, x.view.limits.card_values ? now_of(c.when, x) : std::string() });
		}
	}

	void measure(const LabView &lv) {
		view.results.clear();
		if (!lv.limits.report_truth) { // (Stage 214, GAME_SPEC §13.10) what the model holds, kept from view by the file
			view.results.push_back("the results: kept by the file (its report_truth is \"never\")");
			view.results.push_back(lv.conserved ? "every element, mass and energy: unchanged" : "the world's totals moved");
			return;
		}
		for (const Result &r : results) {
			if (!r.truth.empty()) { // (Stage 1032) the report's own figure, printed as its check prints it
				double v = 0.0;
				std::string why;
				view.results.push_back(r.label + ": " + (evaluate(r.truth, lv, v, why) ? fmt("%.4g", v) + " " + r.unit : std::string("-")));
				continue;
			}
			if (r.quantity) {
				std::string line = r.label + ":";
				const char *sep = " ";
				const std::optional<double> now = lab::measure(lv, *r.quantity);
				for (const std::string &s : r.show) {
					if (s == "recorded") {
						line += sep + recorded(lv, *r.quantity);
						sep = ", ";
						continue;
					}
					const std::optional<double> &value = s == "start" ? r.start : s == "least" ? r.least : s == "most" ? r.most : now;
					line += sep + s + " " + (value ? shown(*r.quantity, *value) : std::string("-"));
					sep = ", ";
				}
				view.results.push_back(line);
				continue;
			}
			const ItemView *v = item_of(lv, r.item);
			if (v == nullptr) {
				continue;
			}
			std::string line = r.label + ":";
			const char *sep = " ";
			for (const std::string &s : r.show) {
				if (s == "g") {
					line += sep + fmt("%.3f g", grams(*v, r.species));
				} else if (s == "purity") {
					line += sep + fmt("%.3f%% pure", 100.0 * purity(*v, r.species));
				} else if (s == "gas_share") {
					line += sep + fmt("%.1f%% of its gas", 100.0 * gas_share(*v, r.species));
				} else if (s == "crystals") {
					const SubstanceView *sv = substance(*v, r.species);
					line += sep + grouped(sv != nullptr ? sv->particles : 0) + fmt(" crystals of %.2f mm", sv != nullptr ? sv->size_um / 1000.0 : 0.0);
				}
				sep = ", ";
			}
			view.results.push_back(line);
		}
		view.results.push_back(lv.conserved ? "every element, mass and energy: unchanged" : "the world's totals moved");
	}

	// (Stage 1032) what the pupil wrote of the quantity in the notebook: the first reading, and the last where more
	static std::string recorded(const LabView &lv, const Quantity &q) {
		const NoteEntry *first = nullptr, *last = nullptr;
		for (const NoteEntry &e : lv.notebook) {
			if (e.quantity.item == q.item && e.quantity.what == q.what) {
				first = first != nullptr ? first : &e;
				last = &e;
			}
		}
		if (first == nullptr) {
			return "recorded -";
		}
		return "recorded " + shown(q, first->value) + (last != first ? " then " + shown(q, last->value) : std::string());
	}

	// what the quantities shown as results read now: the start, the least and the most so far
	void track(const LabView &lv) {
		for (Result &r : results) {
			if (!r.quantity) {
				continue;
			}
			if (const std::optional<double> v = lab::measure(lv, *r.quantity)) {
				r.start = r.start ? r.start : v;
				r.least = r.least ? std::min(*r.least, *v) : *v;
				r.most = r.most ? std::max(*r.most, *v) : *v;
			}
		}
	}

	void fill(const CondContext &x) {
		view.step = view.step < 0 ? 0 : view.step;
		if (view.step < static_cast<int>(steps.size())) {
			const Step &s = steps[static_cast<size_t>(view.step)];
			view.part = s.part;
			view.title = s.title;
			view.text = lost.empty() ? s.text : "No longer so: " + lost + ". " + s.text; // (Stage 1339)
			view.why = s.why;
			view.text_marked = s.text_marked;
			view.why_marked = s.why_marked;
			show_checks(s.checks, x);
			view.left = left_of(s, view.checks); // (Stage 1363)
		} else {
			view.part = title;
			view.title = "The goal";
			view.text.clear();
			view.left.clear();
			view.why.clear();
			view.text_marked.clear();
			view.why_marked.clear();
			show_checks(goal, x);
		}
	}
};

Tutorial::Tutorial(std::unique_ptr<Impl> impl) :
		impl_(std::move(impl)) {}
Tutorial::~Tutorial() = default;

namespace {

// Whether an expression of a report has a value on this bench, or none only as yet: a zero it divides by now may not be
// zero at the end, nor (Stage 65) a quantity with no value yet have none, nor a function undefined now be so then, nor
// (Stage 203) the notebook hold nothing of a quantity, nor (Stage 529) what it holds so far be too little for what is
// asked of it: a curve of one point, a reading not held still yet, a level not reached. Else why it never will.
bool may_be_worked_out(const std::string &expression, const LabView &bench, std::string &why) {
	double now = 0.0;
	forget_reason();
	if (evaluate(expression, bench, now, why)) {
		return true;
	}
	static const char *const YET[] = { "division_zero", "has_none_now", "none_recorded", "not_defined", "curve_too_short", "outside_curve", "none_between", "never_above", "never_below", "no_line", "never_held",
		"no_such_entry", "no_rebound" };
	return std::any_of(std::begin(YET), std::end(YET), [&](const char *id) { return last_reason().id == id; });
}

} // namespace

std::unique_ptr<Tutorial> Tutorial::open(std::string_view tutorial_json, const LabView &bench, std::string &why) {
	const json doc = json::parse(tutorial_json, nullptr, false);
	if (doc.is_discarded() || !doc.is_object()) {
		why = "the tutorial is not JSON";
		return nullptr;
	}
	if (!doc.contains("format") || doc.at("format") != "chem-tutorial/1") {
		why = "the tutorial is not \"chem-tutorial/1\"";
		return nullptr;
	}
	// (Stage 143, GAME_SPEC §13.8) of its format, or refused before anything of it is read
	if (!schema::check(doc, *schema::table("chem-tutorial/1"), why)) {
		why = "the tutorial's " + why;
		return nullptr;
	}
	auto impl = std::make_unique<Impl>();
	Reader r(bench, impl->began);
	impl->title = doc.value("title", "Tutorial");
	const json steps = doc.value("steps", json::array());
	if (!steps.is_array() || steps.empty()) {
		why = "the tutorial has no steps";
		return nullptr;
	}
	std::string part;
	std::set<const SubstanceName *> told_names; // (Stage 1163) those a step before has told in full
	for (const json &j : steps) {
		Step s;
		if (!j.is_object() || !j.contains("title") || !j.contains("text") || !j.contains("checks")) {
			why = "a step is not {\"title\", \"text\", \"checks\", ...}";
			return nullptr;
		}
		for (const auto &[key, value] : j.items()) {
			if (key != "part" && key != "title" && key != "text" && key != "why" && key != "checks" && key != "play") {
				why = "a step has no key \"" + key + "\"";
				return nullptr;
			}
		}
		part = j.value("part", part); // a part goes on until the next names another
		s.part = part;
		s.title = j.value("title", "");
		s.text = j.value("text", "");
		s.why = j.value("why", "");
		for (const auto &[lesson, marked] : { std::pair{ &s.text, &s.text_marked }, std::pair{ &s.why, &s.why_marked } }) {
			const bool names = lesson->find("{name:") != std::string::npos || lesson->find("{element:") != std::string::npos;
			if (std::string no_name; !names_written(*lesson, table_of(bench.table), told_names, no_name, marked)) {
				why = "the step \"" + s.title + "\": " + no_name;
				return nullptr;
			}
			if (!names) {
				marked->clear(); // (Stage 1254) a lesson naming none is painted as it always was
			}
		}
		if (!r.checks(j["checks"], "checks", s.checks) || (s.checks.empty() && !r.fail("the step \"" + s.title + "\" has no checks"))) {
			why = r.why;
			return nullptr;
		}
		for (const json &g : j.value("play", json::array())) {
			TutorialGesture gesture;
			if (!r.gesture(g, gesture)) {
				why = r.why;
				return nullptr;
			}
			s.gestures.push_back(std::move(gesture));
		}
		name_buttons(s.text, s.gestures, bench);
		if (s.gestures.empty()) {
			for (Check &c : s.checks) {
				c.wait = true; // a step that asks for no gesture waits on the lab
			}
		}
		parts_asked(s); // (Stage 1363)
		s.watches = watches_of(s);
		impl->steps.push_back(std::move(s));
	}
	if (!r.checks(doc.value("fails", json::array()), "fails", impl->fails) || !r.checks(doc.value("goal", json::array()), "goal", impl->goal)) {
		why = r.why;
		return nullptr;
	}
	for (const json &j : doc.value("report", json::array())) {
		if (j.is_object() && j.contains("choices")) {
			// (Stage 85) {label, choices: [{label, truth}], single?, why?}: the choices whose truth is above zero, picked
			TutorialReport item;
			if (!j.contains("label") || !j["label"].is_string() || !j["choices"].is_array() || j["choices"].size() < 2 || j.value("predict", false)) {
				why = "a report's choice is {\"label\", \"choices\": [{\"label\", \"truth\"}, ...] (two or more), \"single\"?, \"why\"?}";
				return nullptr;
			}
			item.label = j["label"].get<std::string>();
			item.single = j.value("single", false);
			item.why = j.value("why", std::string());
			for (const json &c : j["choices"]) {
				if (!c.is_object() || !c.contains("label") || !c["label"].is_string() || !c.contains("truth") || !c["truth"].is_string()) {
					why = "the report's \"" + item.label + "\": a choice is {\"label\", \"truth\"}";
					return nullptr;
				}
				TutorialChoice choice{ c["label"].get<std::string>(), c["truth"].get<std::string>() };
				double now = 0.0;
				std::string why_not;
				if (!evaluate(choice.truth, bench, now, why_not) && !(why_not == "a division by zero" || why_not.find("\" has none now") != std::string::npos ||
																		 why_not.find(": not defined") != std::string::npos)) {
					why = "the report's \"" + item.label + "\", \"" + choice.label + "\": " + why_not;
					return nullptr;
				}
				item.choices.push_back(std::move(choice));
			}
			impl->report.push_back(std::move(item));
			continue;
		}
		// (Stage 54) {label, unit, truth, ideal?, tolerance, relative?, why?}
		if (!j.is_object() || !j.contains("label") || !j["label"].is_string() || !j.contains("truth") || !j["truth"].is_string() || !j.contains("tolerance") ||
				!j["tolerance"].is_number() || !(j["tolerance"].get<double>() > 0.0)) {
			why = "a report's item is {\"label\", \"unit\", \"truth\": an expression, \"tolerance\" > 0, \"ideal\"?, \"relative\"?, \"why\"?}";
			return nullptr;
		}
		TutorialReport item;
		item.label = j["label"].get<std::string>();
		item.unit = j.value("unit", std::string());
		item.truth = j["truth"].get<std::string>();
		if (j.contains("ideal") && j["ideal"].is_number()) {
			item.ideal = j["ideal"].get<double>();
		}
		item.tolerance = j["tolerance"].get<double>();
		item.relative = j.value("relative", false);
		item.why = j.value("why", std::string());
		item.predict = j.value("predict", false);
		item.answer = j.value("answer", std::string());
		// what it names must be on the bench; what it has no value for yet may have one at the end (may_be_worked_out)
		std::string why_not;
		if (!may_be_worked_out(item.truth, bench, why_not)) {
			why = "the report's \"" + item.label + "\": " + why_not;
			return nullptr;
		}
		// (Stage 203) its answer, from the notebook: what it names must be on the bench; nothing recorded yet is not wrong
		if (!item.answer.empty() && !may_be_worked_out(item.answer, bench, why_not)) {
			why = "the report's \"" + item.label + "\", its answer: " + why_not;
			return nullptr;
		}
		impl->report.push_back(item);
	}
	for (const json &j : doc.value("results", json::array())) {
		Result res;
		if (j.is_object() && j.contains("report")) {
			// (Stage 1032) {label, report: a report row's label}: that row's truth
			const std::string name = j["report"].is_string() ? j["report"].get<std::string>() : std::string();
			const auto row = std::find_if(impl->report.begin(), impl->report.end(), [&](const TutorialReport &x) { return x.label == name && !x.truth.empty(); });
			if (!j.contains("label") || !j["label"].is_string() || row == impl->report.end()) {
				why = "a result is not {\"label\", \"report\": the label of a report's row with a truth}";
				return nullptr;
			}
			res.label = j["label"].get<std::string>();
			res.truth = row->truth;
			res.unit = row->unit;
			impl->results.push_back(std::move(res));
			continue;
		}
		if (j.is_object() && j.contains("quantity")) {
			// a quantity's start, least, most or value now (Stage 41)
			const json &qj = j["quantity"];
			Quantity q;
			std::string why_not;
			if (!j.contains("label") || !j["label"].is_string() || !qj.is_object() || !qj.contains("what") || !qj["what"].is_string() || !qj.contains("item") ||
					!r.item(qj["item"], "item", q.item)) {
				why = r.why.empty() ? "a result is not {\"label\", \"quantity\": {\"item\", \"what\", \"measure\"}, \"show\"}" : r.why;
				return nullptr;
			}
			q.what = qj["what"].get<std::string>();
			q.measure = qj.value("measure", std::string("g"));
			if (!valid(table_of(bench.table), q, why_not)) {
				why = why_not;
				return nullptr;
			}
			res.label = j["label"].get<std::string>();
			res.item = q.item;
			res.quantity = q;
			for (const json &s : j.value("show", json::array({ "now" }))) {
				const std::string name = s.is_string() ? s.get<std::string>() : "";
				if (name != "start" && name != "least" && name != "most" && name != "now" && name != "recorded") {
					why = "a quantity's result shows \"start\", \"least\", \"most\", \"now\" or \"recorded\"";
					return nullptr;
				}
				res.show.push_back(name);
			}
			impl->results.push_back(std::move(res));
			continue;
		}
		if (!j.is_object() || !j.contains("label") || !j.contains("item") || !j.contains("species") || !r.item(j["item"], "item", res.item) || !j["species"].is_string() ||
				!r.species(j["species"].get<std::string>())) {
			why = r.why.empty() ? "a result is not {\"label\", \"item\", \"species\", \"show\"}" : r.why;
			return nullptr;
		}
		res.label = j["label"].get<std::string>();
		res.species = j["species"].get<std::string>();
		for (const json &s : j.value("show", json::array({ "g" }))) {
			const std::string name = s.is_string() ? s.get<std::string>() : "";
			if (name != "g" && name != "purity" && name != "gas_share" && name != "crystals") {
				why = "a result shows \"g\", \"purity\", \"gas_share\" or \"crystals\"";
				return nullptr;
			}
			res.show.push_back(name);
		}
		impl->results.push_back(std::move(res));
	}
	impl->view.steps = static_cast<int>(impl->steps.size());
	std::unique_ptr<Tutorial> t(new Tutorial(std::move(impl)));
	t->impl_->fill(CondContext{ bench, 1.0, false, "", nullptr });
	return t;
}

void Tutorial::follow(const LabView &lv, double speed, bool broken) {
	TutorialScreen screen;
	screen.speed = speed;
	screen.broken = broken;
	follow(lv, screen);
}

void Tutorial::follow(const LabView &lv, const TutorialScreen &screen) {
	Impl &m = *impl_;
	const double speed = screen.speed;
	const bool broken = screen.broken;
	const CondContext x{ lv, speed, broken, screen.selected, &screen };
	if (m.view.state != TutorialView::Running) {
		return;
	}
	if (broken) {
		m.view.state = TutorialView::Failed;
		m.view.failure = "The lab stopped: an invariant failed (the readout names it). Press reset to start again.";
		return;
	}
	m.track(lv);
	if (*m.began < 0) {
		*m.began = lv.ticks; // (Stage 151) the first step begins as it is first followed
	}
	for (const Check &f : m.fails) {
		if (holds(f.when, x)) {
			m.view.state = TutorialView::Failed;
			m.view.failure = f.text;
			m.fill(x);
			return;
		}
	}
	if (lv.tipping) { // (Stage 1522) no step is judged on part of a heap: it passes once the tip has ended
		m.fill(x);
		return;
	}
	const int count = static_cast<int>(m.steps.size());
	// (Stage 1339, GAME_SPEC §13.2) a passed step's kept check that no longer holds: that step again, and it says so
	for (int s = 0; s < std::min(m.view.step, count); ++s) {
		const auto lost = std::find_if(m.steps[static_cast<size_t>(s)].checks.begin(), m.steps[static_cast<size_t>(s)].checks.end(),
				[&](const Check &c) { return c.kept && !holds(c.when, x); });
		if (lost != m.steps[static_cast<size_t>(s)].checks.end()) {
			m.view.step = s;
			m.lost = lost->text;
			*m.began = lv.ticks;
			break;
		}
	}
	while (m.view.step < count) {
		bool all = true;
		for (const Check &c : m.steps[static_cast<size_t>(m.view.step)].checks) {
			all = all && holds(c.when, x);
		}
		if (!all) {
			break;
		}
		++m.view.step;
		*m.began = lv.ticks;
		m.lost.clear();
	}
	m.fill(x);
	if (m.view.step == count) {
		for (const Check &g : m.goal) {
			if (!holds(g.when, x)) {
				m.view.state = TutorialView::Failed;
				m.view.failure = "Everything is handed in, but this does not hold: " + g.text + ".";
				return;
			}
		}
		m.view.state = TutorialView::Complete;
		m.measure(lv);
	}
}

void Tutorial::restart() {
	for (Result &r : impl_->results) {
		r.start.reset();
		r.least.reset();
		r.most.reset();
	}
	impl_->view.state = TutorialView::Running;
	impl_->view.step = 0;
	*impl_->began = -1;
	impl_->lost.clear();
	impl_->view.failure.clear();
	impl_->view.results.clear();
}

// (Stage 196) where it stands, kept and set again
std::string Tutorial::state() const {
	const Impl &m = *impl_;
	json results = json::array();
	for (const Result &r : m.results) {
		json one = json::object();
		if (r.start) {
			one["start"] = *r.start;
		}
		if (r.least) {
			one["least"] = *r.least;
		}
		if (r.most) {
			one["most"] = *r.most;
		}
		results.push_back(one);
	}
	const char *state = m.view.state == TutorialView::Complete ? "complete" : m.view.state == TutorialView::Failed ? "failed" : "running";
	json out{ { "state", state }, { "step", m.view.step }, { "steps", m.steps.size() }, { "began", *m.began }, { "results", results } };
	if (!m.view.failure.empty()) {
		out["failure"] = m.view.failure;
	}
	return out.dump();
}

bool Tutorial::restore(std::string_view state_json, const LabView &lv, std::string &why) {
	Impl &m = *impl_;
	const json s = json::parse(state_json, nullptr, false);
	if (!s.is_object() || s.value("steps", -1) != static_cast<int>(m.steps.size()) || !s.contains("results") || !s.at("results").is_array() ||
			s.at("results").size() != m.results.size()) {
		why = "the tutorial's state is not of this tutorial";
		return false;
	}
	const std::string state = s.value("state", "running");
	m.view.state = state == "complete" ? TutorialView::Complete : state == "failed" ? TutorialView::Failed : TutorialView::Running;
	m.view.step = std::clamp(s.value("step", 0), 0, static_cast<int>(m.steps.size()));
	m.view.failure = s.value("failure", "");
	*m.began = s.value("began", int64_t{ -1 });
	for (size_t k = 0; k < m.results.size(); ++k) {
		const json &r = s.at("results")[k];
		Result &to = m.results[k];
		to.start = r.contains("start") ? std::optional<double>(r.at("start").get<double>()) : std::nullopt;
		to.least = r.contains("least") ? std::optional<double>(r.at("least").get<double>()) : std::nullopt;
		to.most = r.contains("most") ? std::optional<double>(r.at("most").get<double>()) : std::nullopt;
	}
	// its card as it stood: what a running one shows is filled again at the next follow; a finished one is followed no
	// more, so it is filled now
	m.view.results.clear();
	if (m.view.state != TutorialView::Running) {
		const TutorialScreen screen{};
		const CondContext x{ lv, 1.0, false, "", &screen };
		m.fill(x);
		if (m.view.state == TutorialView::Complete) {
			m.measure(lv);
		}
	}
	return true;
}

const std::vector<TutorialReport> &Tutorial::report() const {
	return impl_->report;
}

const TutorialView &Tutorial::view() const {
	return impl_->view;
}

const std::vector<TutorialGesture> &Tutorial::gestures() const {
	const Impl &m = *impl_;
	if (m.view.state != TutorialView::Running || m.view.step >= static_cast<int>(m.steps.size())) {
		return m.no_gestures;
	}
	for (const TutorialCheck &c : m.view.checks) {
		if (!c.wait && !c.done) {
			return m.steps[static_cast<size_t>(m.view.step)].gestures;
		}
	}
	return m.no_gestures;
}

const std::vector<TutorialGesture> &Tutorial::step_gestures() const {
	const Impl &m = *impl_;
	return m.view.state != TutorialView::Running || m.view.step >= static_cast<int>(m.steps.size()) ? m.no_gestures : m.steps[static_cast<size_t>(m.view.step)].gestures;
}

bool Tutorial::would_pass(const LabView &lv, const TutorialScreen &screen, std::string &missing) const {
	const Impl &m = *impl_;
	if (m.view.state != TutorialView::Running || m.view.step >= static_cast<int>(m.steps.size())) {
		return true;
	}
	const CondContext x{ lv, screen.speed, screen.broken, screen.selected, &screen };
	for (const Check &c : m.steps[static_cast<size_t>(m.view.step)].checks) {
		if (!c.wait && !holds(c.when, x)) {
			missing = c.text;
			return false;
		}
	}
	return true;
}

bool Tutorial::settled(const LabView &lv, const TutorialScreen &screen) const {
	const Impl &m = *impl_;
	if (m.view.state != TutorialView::Running) {
		return true; // (follow() does nothing)
	}
	if (screen.broken) {
		return false;
	}
	const CondContext x{ lv, screen.speed, screen.broken, screen.selected, &screen };
	for (const Check &f : m.fails) {
		if (holds(f.when, x)) {
			return false;
		}
	}
	if (lv.tipping) {
		return true; // (Stage 1522: follow() passes no step till it has ended)
	}
	if (m.view.step >= static_cast<int>(m.steps.size())) {
		return false; // (at its goal: follow() judges it)
	}
	for (const Check &c : m.steps[static_cast<size_t>(m.view.step)].checks) {
		if (!holds(c.when, x)) {
			return true;
		}
	}
	return false; // every check of its step holds: follow() goes on to the next
}

std::vector<std::optional<double>> Tutorial::sampled(const LabView &lv) const {
	const Impl &m = *impl_;
	std::vector<std::optional<double>> out(m.results.size());
	for (size_t k = 0; k < m.results.size(); ++k) {
		if (m.results[k].quantity) {
			out[k] = lab::measure(lv, *m.results[k].quantity);
		}
	}
	return out;
}

void Tutorial::merge(const std::vector<std::optional<double>> &sample) {
	Impl &m = *impl_;
	for (size_t k = 0; k < m.results.size() && k < sample.size(); ++k) {
		Result &r = m.results[k];
		if (r.quantity && sample[k]) {
			const double v = *sample[k];
			r.start = r.start ? r.start : sample[k];
			r.least = r.least ? std::min(*r.least, v) : v;
			r.most = r.most ? std::max(*r.most, v) : v;
		}
	}
}

bool Tutorial::waiting() const {
	const Impl &m = *impl_;
	if (m.view.state != TutorialView::Running || m.view.step >= static_cast<int>(m.steps.size())) {
		return false;
	}
	bool open = false;
	for (const TutorialCheck &c : m.view.checks) {
		if (!c.done && !c.wait) {
			return false;
		}
		open = open || !c.done;
	}
	return open;
}

const std::vector<Watch> &Tutorial::watches() const {
	static const std::vector<Watch> none;
	const Impl &m = *impl_;
	if (m.view.state != TutorialView::Running || m.view.step < 0 || m.view.step >= static_cast<int>(m.steps.size())) {
		return none;
	}
	return m.steps[static_cast<size_t>(m.view.step)].watches;
}

const std::string &Tutorial::title() const {
	return impl_->title;
}

} // namespace lab
