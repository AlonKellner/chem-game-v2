// The tutorial recorder (Stage 234, GAME_SPEC §13.11; docs/TDD_234_RECORDER.md §3.2): a press and its release on one
// place a click; a press carried from one place to another a drag; an item picked up by a click and put down by the
// next a drag from it to where it went; keys in a row one typing.
#include "lab/recorder.hpp"
#include "chem/math.hpp"

#include <cmath>
#include <cstdio>

namespace lab {

namespace {

constexpr float MOVED_PX = 6.0f; // a press carried further than this is a drag

bool starts(std::string_view s, std::string_view prefix) {
	return s.substr(0, prefix.size()) == prefix;
}

} // namespace

void TutorialRecorder::add(TutorialGesture g) {
	typing_ = false;
	gestures_.push_back(std::move(g));
}

void TutorialRecorder::pointer(float x, float y, bool down, bool right) {
	if (down != down_ && std::getenv("RECDBG") != nullptr) {
		std::fprintf(stderr, "RECDBG %s at %.1f,%.1f right %d name '%s' line '%s' hand '%s' pressed '%s' consumed %d clicked '%s'\n", down ? "press" : "release", x, y, right, namer_(x, y, {}).c_str(), line_.c_str(), hand_.c_str(), pressed_.c_str(), consumed_, clicked_.c_str());
	}
	if (down && !down_) {
		typing_ = false;
		if (!line_.empty()) {
			// (Stage 278) a handle's line in hand: the press ends it there, the drag it is
			const std::string to = namer_(x, y, line_);
			consumed_ = true;
			if (!to.empty() && !own(to) && to != line_) {
				add(TutorialGesture{ true, line_, to, {} });
			}
			line_.clear();
		} else if (!hand_.empty()) {
			// where the item in hand goes: the press puts it down there
			const std::string to = namer_(x, y, "item:" + hand_);
			consumed_ = true;
			if (own(to) || starts(to, "view:")) {
				// (the recorder's own bar, or the view's buttons (Stage 290): the item stays in hand)
			} else if (dropper_ && !to.empty() && right != dropper_(hand_, to)) {
				// (a press a play does not make: the right button where nothing is poured, or a pour held by hand)
			} else {
				if (!to.empty()) {
					add(TutorialGesture{ true, "item:" + hand_, to, {} });
				}
				hand_.clear();
			}
		} else {
			consumed_ = false;
			pressed_ = namer_(x, y, {});
			px_ = x;
			py_ = y;
			right_ = right;
			moved_ = false;
		}
	} else if (down && down_ && chem::portable::hypot(x - px_, y - py_) > MOVED_PX) {
		moved_ = true;
	} else if (!down && down_) {
		moved_ = moved_ || chem::portable::hypot(x - px_, y - py_) > MOVED_PX;
		if (!consumed_ && !pressed_.empty() && !own(pressed_) && !starts(pressed_, "tab:") && !starts(pressed_, "view:")) { // (Stage 241: a tab is the cabinet's view, as its scroll is; Stage 290: the view's buttons, as the wheel)
			if (moved_) {
				const std::string to = namer_(x, y, pressed_);
				if (!to.empty() && !own(to) && to != pressed_) {
					add(TutorialGesture{ true, pressed_, to, {} });
				}
			} else if (starts(pressed_, "item:") && !right_) {
				clicked_ = pressed_; // (picked up, or not: held says)
			} else if ((starts(pressed_, "sense:") || starts(pressed_, "outlet:") || starts(pressed_, "port:")) && !right_) {
				line_ = pressed_; // (Stage 278) its line in hand: the next press ends it
			} else {
				add(TutorialGesture{ false, pressed_, {}, {} });
			}
		}
		consumed_ = false;
	}
	down_ = down;
}

void TutorialRecorder::held(bool carrying) {
	if (!clicked_.empty()) {
		if (carrying) {
			hand_ = clicked_.substr(5);
		} else {
			add(TutorialGesture{ false, clicked_, {}, {} });
		}
		clicked_.clear();
	} else if (!carrying && !hand_.empty() && !down_) {
		hand_.clear(); // (put back where it was: Escape)
	}
}

void TutorialRecorder::typed(std::string_view text) {
	if (text.empty()) {
		return;
	}
	if (text == "\x1b" && !line_.empty()) {
		line_.clear(); // (Stage 278) a line in hand let go by Escape: none drawn, none recorded
		return;
	}
	if (typing_ && !gestures_.empty() && !gestures_.back().type.empty()) {
		gestures_.back().type += std::string(text);
		return;
	}
	add(TutorialGesture{ false, {}, {}, std::string(text) });
	typing_ = true;
}

std::vector<TutorialGesture> TutorialRecorder::take() {
	std::vector<TutorialGesture> out(gestures_.begin() + static_cast<std::ptrdiff_t>(taken_), gestures_.end());
	taken_ = gestures_.size();
	typing_ = false;
	return out;
}

} // namespace lab

// ------------------------------------------------------------- the checks proposed, the text drafted

#include "conditions_json.hpp"
#include "lab/conditions.hpp"

#include <algorithm>
#include <map>

namespace lab {

namespace {

using json = nlohmann::json;

// a number by a printf format of one double
std::string number_text(const char *format, double v) {
	char out[64];
	std::snprintf(out, sizeof out, format, v);
	return out;
}

// four figures, as a tutorial writes a threshold
double figures4(double x) {
	if (x == 0.0 || !std::isfinite(x)) {
		return 0.0;
	}
	const double unit = chem::portable::pow(10.0, std::floor(chem::portable::log10(std::fabs(x))) - 3.0);
	return std::round(x / unit) * unit;
}

std::string id_at(const LabView &v, int index) {
	return index >= 0 && index < static_cast<int>(v.items.size()) ? v.items[static_cast<size_t>(index)].id : std::string();
}

// what a notebook holds: each (item, quantity, sample read) recorded, and each label written, counted
std::map<std::string, int> recorded_counts(const LabView &v) {
	std::map<std::string, int> out;
	for (const NoteEntry &e : v.notebook) {
		if (!e.quantity.item.empty()) {
			++out[e.quantity.item + "\n" + e.quantity.what + "\n" + e.of.value_or("")];
		}
	}
	return out;
}
std::map<std::string, int> noted_counts(const LabView &v) {
	std::map<std::string, int> out;
	for (const NoteEntry &e : v.notebook) {
		if (e.quantity.item.empty() && !e.label.empty()) {
			++out[e.label];
		}
	}
	return out;
}

} // namespace

std::vector<json> propose(const StepEnd &before, const StepEnd &after) {
	std::vector<json> found;
	const auto item_before = [&](const std::string &id) { return item_of(before.view, id); };
	// an item's place, what it is under, on or stands in (an item new over the step, a supply's copy taken: from nowhere)
	const ItemView nowhere{};
	for (const ItemView &a : after.view.items) {
		const ItemView *b = item_before(a.id);
		if (b == nullptr) {
			b = &nowhere;
		}
		if (a.under >= 0 && id_at(after.view, a.under) != id_at(before.view, b->under)) {
			found.push_back({ { "item", a.id }, { "under", id_at(after.view, a.under) } });
		}
		if (a.on >= 0 && id_at(after.view, a.on) != id_at(before.view, b->on)) {
			found.push_back({ { "item", a.id }, { "on", id_at(after.view, a.on) } });
		}
		if (!a.stands_in.empty() && a.stands_in != b->stands_in) {
			found.push_back({ { "item", a.id }, { "stands_in", a.stands_in } });
		}
		if (a.place != b->place) { // (after what it stands under, on or in: that says more, and is ticked first)
			found.push_back({ { "item", a.id }, { "place", a.place } });
		}
	}
	// a species' grams in anything that holds some, past nine tenths of its change (a change past ten micrograms, an
	// indicator's drops, and a fiftieth of the most)
	for (const ItemView &a : after.view.items) {
		const ItemView *b = item_before(a.id);
		if (b == nullptr) {
			continue;
		}
		std::vector<std::string> species;
		for (const ItemView *v : { b, &a }) {
			for (const SubstanceView &s : v->contents) {
				if (std::find(species.begin(), species.end(), s.species) == species.end()) {
					species.push_back(s.species);
				}
			}
		}
		for (const std::string &s : species) {
			const double g0 = grams(*b, s), g1 = grams(a, s), change = g1 - g0;
			if (!(std::fabs(change) > std::max(1e-5, 0.02 * std::max(g0, g1)))) {
				continue;
			}
			found.push_back({ { "item", a.id }, { "species", s }, { change > 0 ? "above_g" : "below_g", figures4(g0 + 0.9 * change) } });
		}
	}
	// a temperature, past nine tenths of a change over 2 K
	for (const ItemView &a : after.view.items) {
		const ItemView *b = item_before(a.id);
		if (a.gas) { // (Stage 514: a Bunsen's flame follows its valve, checked below)
			continue;
		}
		if (b != nullptr && std::fabs(a.celsius - b->celsius) > 2.0) {
			const double change = a.celsius - b->celsius;
			found.push_back({ { "item", a.id }, { change > 0 ? "above_c" : "below_c", std::round((b->celsius + 0.9 * change) * 10.0) / 10.0 } });
		}
	}
	// a valve; stirring, a cap, a flame (an item new over the step: from nowhere, shut and still)
	for (const ItemView &a : after.view.items) {
		const ItemView *b = item_before(a.id);
		if (b == nullptr) {
			b = &nowhere;
		}
		const bool came = a.place != b->place && a.valve > 1e-4; // (one taken out already open: its valve read now)
		if (std::fabs(a.valve - b->valve) > 1e-4 || came) { // (to a hundredth of a percent: a burner held low)
			if (a.valve > b->valve || came) {
				found.push_back({ { "item", a.id }, { "valve_at_least", std::floor(a.valve * 1e4 + 1e-6) / 1e4 } });
			} else {
				found.push_back({ { "item", a.id }, { "valve_at_most", std::ceil(a.valve * 1e4 - 1e-6) / 1e4 } });
			}
		}
		if (a.collared && (!b->collared || std::fabs(a.air - b->air) > 1e-4)) { // (Stage 523) its air, set apart
			if (a.air >= b->air) {
				found.push_back({ { "item", a.id }, { "collar_at_least", std::floor(a.air * 1e4 + 1e-6) / 1e4 } });
			} else {
				found.push_back({ { "item", a.id }, { "collar_at_most", std::ceil(a.air * 1e4 - 1e-6) / 1e4 } });
			}
		}
		if (a.stirred != b->stirred) {
			found.push_back({ { "item", a.id }, { "stirred", a.stirred } });
		}
		if ((a.shaken_w_kg > 0.0) != (b->shaken_w_kg > 0.0)) { // (Stage 560)
			found.push_back({ { "item", a.id }, { "shaken", a.shaken_w_kg > 0.0 } });
		}
		if (a.drops.has_value() != b->drops.has_value()) {
			found.push_back({ { "item", a.id }, { "cloudy", a.drops.has_value() } });
		}
		if (a.screwed != b->screwed) { // (a cap screwed on, as the condition reads it)
			found.push_back({ { "item", a.id }, { "capped", a.screwed } });
		}
		if (a.spirit && a.lit != b->lit) {
			found.push_back({ { "item", a.id }, { "lit", a.lit } });
		}
	}
	// a reading recorded; a number noted
	const std::map<std::string, int> r0 = recorded_counts(before.view), r1 = recorded_counts(after.view);
	for (const auto &[key, n] : r1) {
		const auto was = r0.find(key);
		if (was == r0.end() || was->second < n) {
			const size_t cut = key.find('\n');
			const size_t of = key.find('\n', cut + 1);
			json c = { { "item", key.substr(0, cut) }, { "recorded", key.substr(cut + 1, of - cut - 1) } };
			if (of + 1 < key.size()) { // (Stage 1027) the sample it was read of
				c["recorded_of"] = key.substr(of + 1);
			}
			if (n > 1) {
				c["recorded_count"] = n;
			}
			found.push_back(c);
		}
	}
	const std::map<std::string, int> n0 = noted_counts(before.view), n1 = noted_counts(after.view);
	for (const auto &[label, n] : n1) {
		const auto was = n0.find(label);
		if (was == n0.end() || was->second < n) {
			json c = { { "noted", label } };
			if (n > 1) {
				c["noted_count"] = n;
			}
			found.push_back(c);
		}
	}
	// a quantity logged (a logger set going)
	for (const NoteLogger &l : after.view.loggers) {
		const bool was = std::any_of(before.view.loggers.begin(), before.view.loggers.end(), [&](const NoteLogger &o) { return o.quantity.item == l.quantity.item && o.quantity.what == l.quantity.what; });
		if (!was && !l.quantity.item.empty()) {
			found.push_back({ { "item", l.quantity.item }, { "logging", l.quantity.what } });
		}
	}
	// the clock's speed, made faster
	if (after.speed > before.speed) {
		found.push_back({ { "speed_at_least", after.speed } });
	}
	// each false as the step began and true as it ends
	std::vector<json> out;
	for (const json &c : found) {
		std::string why;
		if (!holds_when(c, before, why) && why.empty() && holds_when(c, after, why)) {
			out.push_back(c);
		}
	}
	return out;
}

bool holds_when(const json &when, const StepEnd &at, std::string &why) {
	Cond cond;
	CondReader reader{ at.view, {}, {} };
	if (!reader.cond(when, cond)) {
		why = reader.why;
		return false;
	}
	return holds(cond, CondContext{ at.view, at.speed, false, {}, nullptr });
}

namespace {

std::string after_colon(const std::string &name) {
	const size_t c = name.find(':');
	return c == std::string::npos ? std::string() : name.substr(c + 1);
}

} // namespace

std::string described(const json &when) {
	const auto spaced = [](std::string s) {
		for (char &c : s) {
			c = c == '_' ? ' ' : c;
		}
		return s;
	};
	const std::string item = "the " + spaced(when.value("item", ""));
	const auto number = [&](const char *key) { return number_text("%g", when.at(key).get<double>()); };
	if (when.contains("place")) {
		const std::string place = when.at("place").get<std::string>();
		return item + (place == "bench" ? " stands on the bench" : place == "cabinet" ? " is back in the cabinet" : place == "trash" ? " is in the trash" : place == "outbox" ? " is handed in" : " is " + place);
	}
	for (const char *key : { "under", "on", "stands_in" }) {
		if (when.contains(key)) {
			return item + (std::string(key) == "stands_in" ? " stands in the " : std::string(" is ") + key + " the ") + spaced(when.at(key).get<std::string>());
		}
	}
	if (when.contains("held_by")) {
		return item + " stands in the " + spaced(when.at("held_by").get<std::string>());
	}
	if (when.contains("above_g") || when.contains("below_g")) {
		const bool above = when.contains("above_g");
		return item + " holds " + (above ? "more" : "less") + " than " + number(above ? "above_g" : "below_g") + " g of " + spaced(when.value("species", ""));
	}
	if (when.contains("above_c") || when.contains("below_c")) {
		const bool above = when.contains("above_c");
		return item + (above ? " is above " : " is below ") + number(above ? "above_c" : "below_c") + " C";
	}
	if (when.contains("valve_at_least")) {
		return item + "'s valve open to at least " + number_text("%g", 100.0 * when.at("valve_at_least").get<double>()) + " %";
	}
	if (when.contains("valve_at_most")) {
		return when.at("valve_at_most").get<double>() <= 0.0 ? item + "'s valve shut" : item + "'s valve at most " + number_text("%g", 100.0 * when.at("valve_at_most").get<double>()) + " %";
	}
	if (when.contains("collar_at_least")) { // (Stage 523)
		return item + "'s air open to at least " + number_text("%g", 100.0 * when.at("collar_at_least").get<double>()) + " %";
	}
	if (when.contains("collar_at_most")) {
		return when.at("collar_at_most").get<double>() <= 0.0 ? item + "'s air shut" : item + "'s air at most " + number_text("%g", 100.0 * when.at("collar_at_most").get<double>()) + " %";
	}
	for (const char *key : { "stirred", "shaken", "cloudy", "capped", "lit" }) {
		if (when.contains(key)) {
			return item + (when.at(key).get<bool>() ? " " : " not ") + key;
		}
	}
	if (when.contains("recorded")) {
		return item + "'s " + spaced(when.at("recorded").get<std::string>()) + (when.contains("recorded_of") ? " of the " + spaced(when.at("recorded_of").get<std::string>()) : std::string()) + " recorded" + (when.contains("recorded_count") ? " " + std::to_string(when.at("recorded_count").get<int>()) + " times" : "");
	}
	if (when.contains("logging")) {
		return item + "'s " + spaced(when.at("logging").get<std::string>()) + " logged";
	}
	if (when.contains("noted")) {
		return "\"" + when.at("noted").get<std::string>() + "\" written in the notebook";
	}
	if (when.contains("speed_at_least")) {
		return "the clock at " + number("speed_at_least") + "x or faster";
	}
	return when.dump();
}

Drafted draft(const std::vector<TutorialGesture> &gestures, const LabView &view) {
	const auto called = [&](const std::string &id) {
		const ItemView *v = item_of(view, id);
		std::string name = v != nullptr && !v->label.empty() ? v->label : id;
		for (char &ch : name) {
			ch = ch == '_' ? ' ' : ch;
		}
		return "the " + name;
	};
	const auto item_name = [&](const std::string &name) { return called(after_colon(name).substr(0, after_colon(name).find('@'))); };
	std::vector<std::string> said;
	for (const TutorialGesture &g : gestures) {
		std::string s;
		const std::string family = g.what.substr(0, g.what.find(':') + 1);
		if (!g.type.empty()) {
			std::string shown;
			for (const char c : g.type) {
				shown += c == '\n' ? std::string(" (Enter)") : c == '\b' ? std::string(" (Backspace)") : c == '\x1b' ? std::string(" (Escape)") : std::string(1, c);
			}
			s = "Type " + shown;
		} else if (g.drag && family == "item:") {
			const std::string a = item_name(g.what), to_family = g.to.substr(0, g.to.find(':') + 1);
			const ItemView *carried = item_of(view, after_colon(g.what));
			if (to_family == "square:") {
				s = "Pick up " + a + " and put it on the bench";
			} else if (g.to == "cabinet") {
				s = "Put " + a + " back in the cabinet";
			} else if (g.to == "trash") {
				s = "Put " + a + " in the trash";
			} else if (to_family == "slot:" || g.to == "outbox") {
				s = "Hand in " + a;
			} else if (to_family == "item:") {
				const ItemView *onto = item_of(view, after_colon(g.to));
				const bool pours = carried != nullptr && onto != nullptr && carried->kind == "vessel" && onto->kind == "vessel";
				s = pours ? "Pour from " + a + " into " + item_name(g.to)
					  : carried != nullptr && carried->place == "under" ? "Put " + a + " under " + item_name(g.to) // (as it stands as the step ends)
																: "Put " + a + " on " + item_name(g.to);
			} else {
				s = g.to.rfind("square:", 0) == 0 ? "Put " + a + " on the bench at " + after_colon(g.to) : "Put " + a + " at " + g.to;
			}
		} else if (g.drag) {
			if (family == "drawer:") {
				s = "Take a " + after_colon(g.what) + " from the supplies' parts and put it on the bench";
			} else if (family == "port:") {
				s = "Wire " + item_name(g.what) + " to " + item_name(g.to);
			} else if (family == "plunger:") {
				s = "Move " + item_name(g.what) + "'s plunger to " + g.to.substr(g.to.find('@') + 1) + " mL";
			} else if (family == "probe:" || family == "sense:") {
				s = "Hold " + item_name(g.what) + "'s probe to " + item_name(g.to);
			} else {
				s = "Drag " + g.what + " to " + g.to;
			}
		} else if (family == "collar:" && g.what.find('@') == std::string::npos) { // (Stage 523)
			s = "Let " + item_name(g.what.substr(0, g.what.rfind(':'))) + "'s air follow its gas";
		} else if (family == "valve:" || family == "cap:" || family == "collar:") {
			const double open = std::atof(g.what.substr(g.what.find('@') + 1).c_str());
			const std::string what = family == "cap:" ? "'s tap" : family == "collar:" ? "'s air collar" : "'s valve";
			s = open <= 0.0 ? "Close " + item_name(g.what) + what : "Open " + item_name(g.what) + what + " to " + std::to_string(static_cast<int>(std::lround(open * 100.0))) + " %";
		} else if (family == "stir:") {
			s = "Stir " + item_name(g.what);
		} else if (family == "record:") {
			const std::string rest = after_colon(g.what);
			s = "Record " + called(rest.substr(0, rest.find(':'))) + "'s reading";
		} else if (family == "speed:") {
			s = "Set the clock to " + after_colon(g.what) + "x";
		} else if (family == "item:") {
			s = "Choose " + item_name(g.what);
		} else if (g.what == "panel:pour") {
			s = "Pour";
		} else {
			s = "Press " + g.what;
		}
		said.push_back(s);
	}
	Drafted d;
	for (const std::string &s : said) {
		d.text += (d.text.empty() ? "" : " ") + s + ".";
	}
	d.title = said.empty() ? std::string("Wait") : said.front();
	if (d.title.size() > 48) {
		d.title = d.title.substr(0, 45) + "...";
	}
	return d;
}

} // namespace lab
