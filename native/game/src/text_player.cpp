// The game played by text (Stage 686, GAME_SPEC §13.21; lab/text_player.hpp)
#include "lab/text_player.hpp"
#include "lab/play.hpp"

#include "lab/a11y.hpp"
#include "lab/a11y_gaps.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>

namespace lab {

namespace {

constexpr double FRAME_S = 1.0 / 60.0;
constexpr int COLOUR_SCENES_MOST = 40; // (a name settles within ten: a liquid still changing is told as it read last)

std::string_view trimmed(std::string_view s) {
	while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) {
		s.remove_prefix(1);
	}
	while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r' || s.back() == '\n')) {
		s.remove_suffix(1);
	}
	return s;
}

// the family and id of a name with a setting ("valve:burner@0.5": "valve:burner@"; "speed:60": "speed:"), "" for one without
std::string_view setting_of(std::string_view name) {
	const size_t at = name.find('@');
	return at != std::string_view::npos ? name.substr(0, at + 1) : name.substr(0, 6) == "speed:" ? name.substr(0, 6) : std::string_view();
}

const a11y::Element *find(const std::vector<a11y::Element> &tree, std::string_view name) {
	const auto it = std::find_if(tree.begin(), tree.end(), [&](const a11y::Element &e) { return e.name == name; });
	return it == tree.end() ? nullptr : &*it;
}

const a11y::Element *bench_of(const std::vector<a11y::Element> &tree) {
	return find(tree, "square:");
}

// the bench's square the middle of an element's foot stands on ("" with none in sight): `x0`, `y0` the middle of square 0,0
std::string square_of(const a11y::Element &e, float x0, float y0, float pitch) {
	if (pitch <= 0.0f) {
		return {};
	}
	const int c = static_cast<int>(std::floor((e.x + e.w / 2.0f - x0) / pitch + 0.5f)), r = static_cast<int>(std::floor((e.y + e.h - 1.0f - y0) / pitch + 0.5f));
	return "square:" + std::to_string(c) + "," + std::to_string(r);
}

// one element's line: what a player sees of it
std::string line_of(const a11y::Element &e) {
	std::string s = e.name;
	if (e.role == a11y::Role::Grid) {
		return s + "C,R: " + e.label + ", " + std::to_string(e.cols) + " squares across and " + std::to_string(e.rows) + " down; square:0,0 is its top left";
	}
	if (!e.label.empty() && e.label != a11y::words_of(e.name)) {
		s += " \"" + e.label + "\"";
	}
	s += ", " + std::string(a11y::role_name(e.role));
	if (!e.value.empty()) {
		s += ": " + e.value;
	}
	if (e.name.rfind("plunger:", 0) == 0 && e.name.find('@') == std::string::npos) { // (Stage 1025)
		s += " (drag " + e.name + " to " + e.name + "@65 sets it at 65 mL)";
	}
	if (e.name.rfind("speed:", 0) == 0) { // (Stage 688: it is drawn with marks and no numbers)
		s += " (it slides from a millionth to a million times; click speed:60 presses it at 60x)";
	}
	if ((e.state & a11y::On) != 0) {
		s += " [on]";
	}
	if ((e.state & a11y::Held) != 0) {
		s += " [in your hand]";
	}
	return s;
}

} // namespace

TextPlayer::TextPlayer(std::unique_ptr<Ui> ui, TextLimits limits, std::string_view host) : ui_(std::move(ui)), limits_(limits) {
	ui_->record(host);
	frames(2);
	said_.clear(); // (the first step, said as it opened: `look` gives it)
	seen_ = ui_->elements();
	message_ = ui_->message();
}

std::string TextPlayer::help() {
	return "look                    what is on the screen, by name\n"
		   "read                    what is written on the screen (readouts, panels, notices)\n"
		   "click NAME              press and let go of the left button on it (an item: picks it up; again elsewhere: puts it down)\n"
		   "right NAME              the right button (an item: chooses it, or its menu while you hold another)\n"
		   "drag NAME to NAME       press on the first, let go on the second\n"
		   "hold NAME SECONDS       press the left button on it and keep it down so long, then let go\n"
		   "hover NAME              move the pointer over it; its readout follows; a booknote's panel opens\n"
		   "wheel NAME up|down [N]  turn the wheel over it, N notches (a list scrolls, the bench zooms)\n"
		   "type TEXT               into the field you clicked\n"
		   "key NAME                enter, escape, backspace, tab, back-tab, up, down, left, right, menu, view, undo\n"
		   "wait SECONDS            let the screen run; it ends early when a step passes or a notice comes (over a thing: wait 0.6, its card)\n"
		   "report KIND: TEXT       tell the makers: stuck (could not do it), confused (did not understand it), bug or note\n"
		   "quit                    stop playing\n"
		   "A slider or a tap takes a setting from 0 to 1: click valve:burner@0.5; a plunger its mL: drag plunger:co2 to plunger:co2@65.\n"
		   "The bench's squares: square:20,18.\n";
}

void TextPlayer::frame(double seconds) {
	ui_->frame(seconds);
	++frames_;
	const std::string said = ui_->take_spoken();
	if (!said.empty()) {
		said_ += (said_.empty() ? "" : "\n") + said;
	}
}

void TextPlayer::frames(int n) {
	for (int i = 0; i < n; ++i) {
		frame(FRAME_S);
	}
}

// the pointer across the screen in a third of a second, as a hand moves it
void TextPlayer::move(float x, float y, bool down) {
	const float x0 = x_, y0 = y_;
	for (int i = 1; i <= 20; ++i) {
		const float f = static_cast<float>(i) / 20.0f;
		ui_->pointer(x0 + (x - x0) * f, y0 + (y - y0) * f, down);
		frame(FRAME_S);
	}
	x_ = x;
	y_ = y;
}

// where NAME is: only what the tree holds now, a setting of a slider it holds, or a square of the bench it shows
bool TextPlayer::point(std::string_view name, float &x, float &y, std::string &why) {
	const std::vector<a11y::Element> tree = ui_->elements();
	const std::string_view setting = setting_of(name);
	const bool square = name.substr(0, 7) == "square:" && name.size() > 7;
	const bool there = square ? bench_of(tree) != nullptr
							  : find(tree, name) != nullptr || (!setting.empty() && std::any_of(tree.begin(), tree.end(), [&](const a11y::Element &e) {
									// (Stage 1025) or a slider the tree names without a setting: plunger:co2's plunger:co2@65, as a
									// tutorial's own play says it
									return e.role == a11y::Role::Slider && (setting_of(e.name) == setting || e.name + "@" == setting);
								}));
	if (const std::string over = ui_->covered(name); !over.empty()) { // (Stage 1151)
		why = "\"" + std::string(name) + "\" is under the open " + over + ": a press there would meet the " + over + ". Shut or move away what lies over it first.";
		return false;
	}
	if (!there && name.substr(0, 10) == "panel:tip:" && name != "panel:tip:solid" && find(tree, "panel:tip:solid") != nullptr) {
		// (Stage 1511) one solid named out of a mixed heap
		why = "\"" + std::string(name) + "\": tip the solid (panel:tip:solid): a mix goes as a mix, every solid in its share.";
		return false;
	}
	if (!there || !ui_->locate(name, x, y) || !std::isfinite(x) || !std::isfinite(y) || x < 0.0f || y < 0.0f || x > 1920.0f || y > 1080.0f) {
		why = "There is no \"" + std::string(name) + "\" on the screen now. `look` lists what is there.";
		return false;
	}
	return true;
}

// (Stage 679, GAME_SPEC §13.1) a name the tree holds that the pointer cannot go straight to (in a shut panel, or under an
// open one): the pointer glides by the panel's booknote into the panel, as a hand opens it, or off the panels first
bool TextPlayer::reach(std::string_view name, bool down) {
	const std::vector<a11y::Element> tree = ui_->elements();
	if (find(tree, name) == nullptr) {
		return false;
	}
	const std::vector<float> way = way_by_note(*ui_, name, x_, y_, down);
	ui_->pointer(x_, y_, down);
	for (size_t i = 0; i + 1 < way.size(); i += 2) {
		move(way[i], way[i + 1], down);
		if (i == 0 && way.size() >= 4) { // (Stage 1326) on the booknote, rested on until its panel opens, as a hand that means it
			frames(static_cast<int>(std::ceil((BOOKNOTE_REST_S + PANEL_SLIDE_S) / FRAME_S - 1e-9))); // (and its slide)
		}
	}
	return !way.empty();
}

bool TextPlayer::click(std::string_view name, bool right, std::string &why, double held_s) {
	float x = 0.0f, y = 0.0f;
	if (!point(name, x, y, why) && !(reach(name, false) && point(name, x, y, why))) {
		return false;
	}
	move(x, y, false);
	if (!point(name, x, y, why) && !(reach(name, false) && point(name, x, y, why))) { // (it moved as the pointer came: a row that opened; Stage 679: a panel shut as the pointer left its reach)
		return false;
	}
	move(x, y, false);
	const int mods = right ? Ui::ModRight : 0;
	ui_->pointer(x, y, true, mods);
	frames(std::max(4, static_cast<int>(std::lround(held_s / FRAME_S))));
	ui_->pointer(x, y, false, mods);
	x_ = x;
	y_ = y;
	frames(20);
	return true;
}

bool TextPlayer::drag(std::string_view from, std::string_view to, std::string &why) {
	float x = 0.0f, y = 0.0f;
	if (!point(from, x, y, why) && !(reach(from, false) && point(from, x, y, why))) {
		return false;
	}
	move(x, y, false);
	ui_->pointer(x, y, true);
	frames(4);
	if (!point(to, x, y, why) && !(reach(to, true) && point(to, x, y, why))) {
		ui_->pointer(x_, y_, false);
		frames(4);
		return false;
	}
	move(x, y, true);
	frames(4);
	ui_->pointer(x, y, false);
	frames(20);
	return true;
}

std::string TextPlayer::heading() const {
	const a11y::Element *card = find(seen_, "tutorial:card");
	return card != nullptr ? card->label : std::string();
}

std::string TextPlayer::wait(double seconds) {
	const double most = std::clamp(seconds, 0.0, limits_.wait_s);
	const std::string message = ui_->message();
	const size_t said = said_.size();
	double t = 0.0;
	while (t < most - 1e-9) {
		// a frame a sixtieth for the first two seconds, then a quarter: a long wait is the lab's time, not the screen's motion
		const double dt = std::min(t < 2.0 ? FRAME_S : 0.25, most - t);
		frame(dt);
		t += dt;
		if (said_.size() != said || ui_->message() != message) {
			break;
		}
	}
	char line[64];
	std::snprintf(line, sizeof line, "Waited %.1f s.\n", t);
	return line;
}

// what differs from what the player last had: what the screen said, its notice, the elements come, gone and changed
// (Playtest: no puzzle of a dye's colour can be played by who hears the screen) the colour of the vessel the readout is
// of is read by rays through the scene a host composes for its picture (GAME_SPEC §13.18); with no picture nothing
// composes one, and "colour: reading" stood for ever: composed here before the screen is told, until its name settles
void TextPlayer::read_colour() {
	for (int i = 0; i < COLOUR_SCENES_MOST; ++i) {
		ui_->optics();
		const Ui::ColourRead read = ui_->colour_read();
		if (read.item.empty() || read.settled) {
			break;
		}
	}
	(void)ui_->draw(); // (the readout's words with the name in them)
}

std::string TextPlayer::changed() {
	read_colour();
	std::string out;
	if (!said_.empty()) {
		out += said_ + "\n";
		said_.clear();
	}
	std::vector<a11y::Element> now = ui_->elements();
	const auto carrying = [](const std::vector<a11y::Element> &tree) { return std::any_of(tree.begin(), tree.end(), [](const a11y::Element &e) { return (e.state & a11y::Held) != 0; }); };
	if (ui_->message() != message_) {
		message_ = ui_->message();
		out += message_.empty() ? std::string() : "The screen says: " + message_ + "\n";
	} else if (!message_.empty() && carrying(seen_) && !carrying(now)) {
		// (Stage 688) a thing put down and refused in the words of the last refusal: a player sees it fly back under them
		out += "The screen still says: " + message_ + "\n";
	}
	std::string come, gone, other;
	int lines = 0;
	constexpr int MOST = 24;
	for (const a11y::Element &e : now) {
		if (e.name == "tutorial:card" || e.role == a11y::Role::Grid) {
			continue; // (said as it comes)
		}
		const a11y::Element *was = find(seen_, e.name);
		if (was != nullptr && told(*was) == told(e) && was->group == e.group) {
			continue;
		}
		if (++lines <= MOST) {
			(was == nullptr ? come : other) += (was == nullptr ? "+ " : "~ ") + told(e) + "\n";
		}
	}
	for (const a11y::Element &e : seen_) {
		if (find(now, e.name) == nullptr) {
			gone += (gone.empty() ? "- " : ", ") + called(e);
		}
	}
	seen_ = std::move(now);
	out += come + other + (gone.empty() ? std::string() : gone + "\n");
	if (lines > MOST) {
		out += "(and " + std::to_string(lines - MOST) + " more: look)\n";
	}
	if (out.empty()) {
		// (a refusal in the words of the last one is drawn as it was: the player sees it still)
		// (Stage 1104) what is only drawn (a meter's lead) is not told, so this says no more than it knows
		const std::string nothing = "Nothing that can be told changed (what is only drawn is not told).";
		return message_.empty() ? nothing + "\n" : nothing + " It still says: " + message_ + "\n";
	}
	return out;
}

std::string TextPlayer::told(const a11y::Element &e) const {
	return with_picture(e, line_of(e));
}

std::string TextPlayer::with_picture(const a11y::Element &e, std::string line) const {
	static constexpr std::string_view TAKE = "take; ", SETTINGS = "; settings";
	if (e.name.rfind("card:", 0) == 0) { // (the mouse drawn on it: its left button's word, then its right button's)
		const size_t from = line.find(TAKE), to = from == std::string::npos ? from : line.find(SETTINGS, from + TAKE.size() - 1);
		if (to != std::string::npos) {
			const std::string right = to > from + TAKE.size() ? "; right button: " + line.substr(from + TAKE.size(), to - from - TAKE.size()) : std::string();
			line.replace(from, to - from, "left button: take" + right);
		}
		return line;
	}
	if (e.name.rfind("item:", 0) != 0 || e.group != "bench") {
		return line;
	}
	const LabView view = ui_->lab().view();
	for (const ItemView &v : view.items) {
		if (v.id != e.name.substr(5)) {
			continue;
		}
		if (v.on >= 0) {
			line += ", on the mouth of " + view.items[static_cast<size_t>(v.on)].id;
		} else if (v.kind == "vessel" && v.place == "bench" && v.liquid_ml <= 0.0 && v.solid_ml <= 0.0 && e.value.find("hidden") == std::string::npos) {
			line += ", empty"; // (a hidden one is never called so: what it holds is the puzzle's to tell)
		}
		break;
	}
	return line;
}

std::string TextPlayer::called(const a11y::Element &e) const {
	return e.name;
}

// from the first square in sight with one below and to its right in sight
bool TextPlayer::squares(const a11y::Element &g, float &x0, float &y0, float &pitch) const {
	for (int r = 0; r + 1 < g.rows; ++r) {
		for (int c = 0; c + 1 < g.cols; ++c) {
			float x = 0.0f, y = 0.0f, x1 = 0.0f, y1 = 0.0f;
			if (ui_->locate("square:" + std::to_string(c) + "," + std::to_string(r), x, y) && ui_->locate("square:" + std::to_string(c + 1) + "," + std::to_string(r + 1), x1, y1) && x1 > x) {
				pitch = x1 - x;
				x0 = x - static_cast<float>(c) * pitch;
				y0 = y - static_cast<float>(r) * pitch;
				return true;
			}
		}
	}
	return false;
}

std::string TextPlayer::look() {
	read_colour();
	seen_ = ui_->elements();
	std::string out, group;
	float out_x = 0.0f, out_y = 0.0f, pitch = 0.0f;
	if (const a11y::Element *g = bench_of(seen_); g != nullptr) {
		squares(*g, out_x, out_y, pitch);
	}
	for (const a11y::Element &e : seen_) {
		if (e.group != group) {
			group = e.group;
			out += "[" + group + "]\n";
		}
		out += told(e);
		if (e.name.rfind("item:", 0) == 0 && e.group == "bench") {
			if (const std::string square = square_of(e, out_x, out_y, pitch); !square.empty()) {
				out += ", at " + square;
			}
		}
		out += "\n";
	}
	return out;
}

std::string TextPlayer::read() {
	read_colour();
	seen_ = ui_->elements();
	const DrawList &d = ui_->draw();
	using Word = a11y::Painted;
	std::vector<Word> words = a11y::painted_words(d);
	// the screen's columns: the cabinet and the bench on the left, the card and the readout on the right, each from the top
	const auto column = [](const Word &w) { return w.x >= 1400.0f ? 1 : 0; };
	std::stable_sort(words.begin(), words.end(), [&](const Word &a, const Word &b) {
		return column(a) != column(b) ? column(a) < column(b) : std::lround(a.y / 6.0f) != std::lround(b.y / 6.0f) ? a.y < b.y : a.x < b.x;
	});
	std::string out;
	const Word *last = nullptr;
	for (const Word &w : words) {
		const bool same = last != nullptr && column(*last) == column(w) && std::lround(last->y / 6.0f) == std::lround(w.y / 6.0f);
		out += last == nullptr ? "" : same ? "   " : "\n";
		out += w.text;
		last = &w;
	}
	return out + "\n";
}

std::string TextPlayer::act(std::string_view line) {
	line = trimmed(line);
	const size_t space = line.find(' ');
	const std::string_view first_word = line.substr(0, space), verb = first_word == "right-click" ? std::string_view("right") : first_word, rest = space == std::string_view::npos ? std::string_view() : trimmed(line.substr(space));
	if (over_) {
		return "The play is over.\n";
	}
	if (verb.empty() || verb == "help") {
		return help();
	}
	if (verb == "look") {
		return look();
	}
	if (verb == "read") {
		return read();
	}
	if (verb == "quit") {
		over_ = true;
		return "The play is over.\n";
	}
	if (verb == "report") {
		const size_t colon = rest.find(':');
		const std::string_view kind = trimmed(rest.substr(0, colon));
		const std::string_view text = colon == std::string_view::npos ? std::string_view() : trimmed(rest.substr(colon + 1));
		if ((kind != "stuck" && kind != "confused" && kind != "bug" && kind != "note") || text.empty()) {
			return "Say it as: report stuck: TEXT, or confused, bug or note in place of stuck.\n";
		}
		seen_ = ui_->elements();
		reports_.push_back({ std::string(kind), std::string(text), heading(), frames_, actions_ });
		return "Noted. Play on.\n";
	}
	static const std::map<std::string_view, Ui::Key> KEYS = { { "enter", Ui::KeyEnter }, { "escape", Ui::KeyEscape }, { "backspace", Ui::KeyBackspace }, { "tab", Ui::KeyTab },
		{ "back-tab", Ui::KeyBackTab }, { "up", Ui::KeyUp }, { "down", Ui::KeyDown }, { "left", Ui::KeyLeft }, { "right", Ui::KeyRight }, { "undo", Ui::KeyUndo }, { "menu", Ui::KeyMenu }, { "view", Ui::KeyView } };
	std::string why, first;
	bool done = false;
	if (verb == "click" || verb == "right") {
		done = click(rest, verb == "right", why);
		// (Stage 688) the card's words and checks take no click; what changes beside one is the lab's own time
		if (const a11y::Element *e = find(seen_, rest); done && e != nullptr && e->group == "tutorial" && (e->role == a11y::Role::Region || e->role == a11y::Role::Row)) {
			first = "Those are words to read: a click on them does nothing.\n";
		}
	} else if (verb == "hold") { // (Stage 1201) as a hand holds it: what is poured by hand runs while it is down
		const size_t a = rest.rfind(' ');
		const std::string number(a == std::string_view::npos ? std::string_view() : trimmed(rest.substr(a)));
		char *end = nullptr;
		const double s = std::strtod(number.c_str(), &end);
		if (number.empty() || *end != '\0' || !(s > 0.0 && s <= 60.0)) {
			return "Say it as: hold NAME SECONDS, up to 60.\n";
		}
		done = click(trimmed(rest.substr(0, a)), false, why, s);
	} else if (verb == "drag") {
		const size_t to = rest.find(" to ");
		if (to == std::string_view::npos) {
			return "Say it as: drag NAME to NAME.\n";
		}
		done = drag(trimmed(rest.substr(0, to)), trimmed(rest.substr(to + 4)), why);
	} else if (verb == "hover") {
		float x = 0.0f, y = 0.0f;
		done = point(rest, x, y, why) || (reach(rest, false) && point(rest, x, y, why)); // (Stage 1230: off a panel a hover opened, as a click goes)
		if (done) {
			move(x, y, false);
			frames(36); // (Stage 1764: a hover rests past the card's half second)
		}
	} else if (verb == "wheel") {
		const size_t a = rest.find(' ');
		const std::string_view name = rest.substr(0, a);
		std::string_view way = a == std::string_view::npos ? std::string_view() : trimmed(rest.substr(a));
		const size_t b = way.find(' ');
		const int n = b == std::string_view::npos ? 1 : std::clamp(std::atoi(std::string(way.substr(b)).c_str()), 1, 20);
		way = way.substr(0, b);
		if (way != "up" && way != "down") {
			return "Say it as: wheel NAME up, or down, and how many notches.\n";
		}
		float x = 0.0f, y = 0.0f;
		done = point(name, x, y, why) || (reach(name, false) && point(name, x, y, why));
		if (done) {
			move(x, y, false);
			for (int i = 0; i < n; ++i) {
				ui_->zoom(x, y, way == "up" ? 1.25f : 0.8f);
				frames(4);
			}
		}
	} else if (verb == "type") {
		for (const char c : rest) {
			ui_->key(Ui::KeyText, static_cast<uint32_t>(static_cast<unsigned char>(c)));
			frames(6);
		}
		done = !rest.empty();
		why = "Say it as: type TEXT.";
	} else if (verb == "key") {
		const auto it = KEYS.find(rest);
		done = it != KEYS.end();
		why = "The keys are enter, escape, backspace, tab, back-tab, up, down, left, right, menu, view and undo.";
		if (done) {
			ui_->key(it->second);
			frames(12);
		}
	} else if (verb == "wait") {
		const double s = std::atof(std::string(rest).c_str());
		done = s > 0.0;
		why = "Say it as: wait SECONDS.";
		first = done ? wait(s) : std::string();
	} else {
		return "No such command: " + std::string(verb) + ".\n" + help();
	}
	if (!done) {
		return why + "\n";
	}
	return finish(first);
}

std::string TextPlayer::finish(const std::string &first) {
	++actions_;
	std::string out = first + changed();
	if (limits_.actions > 0 && actions_ >= limits_.actions) {
		over_ = true;
		out += "That was the last action you had. The play is over.\n";
	}
	return out;
}

std::string TextPlayer::journal() {
	ui_->mark_journal();
	return ui_->take_journal();
}

} // namespace lab
