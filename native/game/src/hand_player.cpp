// The game played by hand, by text (Stage 1039, GAME_SPEC §13.21; lab/hand_player.hpp)
#include "lab/hand_player.hpp"

#include "lab/a11y.hpp"
#include "lab/a11y_gaps.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <vector>

namespace lab {

namespace {

constexpr int64_t HELD_FRAMES = 30; // a press half a second long is held

constexpr float ACROSS = 1920.0f, DOWN = 1080.0f;

std::string_view trimmed(std::string_view s) {
	const size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
	return a == std::string_view::npos ? std::string_view() : s.substr(a, b - a + 1);
}

// the first word of `s`, taken off it
std::string word(std::string_view &s) {
	s = trimmed(s);
	const size_t end = s.find(' ');
	const std::string w(s.substr(0, end));
	s = end == std::string_view::npos ? std::string_view() : trimmed(s.substr(end));
	return w;
}

// "3,4" or "3,4,5,6": exactly `n` numbers
std::optional<std::vector<float>> numbers(const std::string &s, size_t n) {
	std::vector<float> out;
	const char *p = s.c_str();
	while (true) {
		char *end = nullptr;
		const float v = std::strtof(p, &end);
		if (end == p || !std::isfinite(v)) {
			return std::nullopt;
		}
		out.push_back(v);
		if (*end == '\0') {
			break;
		}
		if (*end != ',') {
			return std::nullopt;
		}
		p = end + 1;
	}
	return out.size() == n ? std::optional(out) : std::nullopt;
}

std::string text(const char *format, double a, double b) {
	char out[96];
	std::snprintf(out, sizeof out, format, a, b);
	return out;
}

// the part of an element on the screen: its middle, its size
struct Seen {
	float x, y, w, h;
};
Seen seen_of(const a11y::Element &e) {
	const float x0 = std::clamp(e.x, 0.0f, ACROSS), y0 = std::clamp(e.y, 0.0f, DOWN), x1 = std::clamp(e.x + e.w, 0.0f, ACROSS), y1 = std::clamp(e.y + e.h, 0.0f, DOWN);
	return { (x0 + x1) / 2.0f, (y0 + y1) / 2.0f, x1 - x0, y1 - y0 };
}

std::string place_of(const a11y::Element &e) {
	const Seen s = seen_of(e);
	return text(", middle at %.0f,%.0f", s.x, s.y) + text(", size %.0f by %.0f", s.w, s.h);
}

} // namespace

std::string HandPlayer::help() {
	return "You have a mouse and a keyboard, and a voice that tells what is on the screen. The screen is 1920 across and 1080 down;\n"
		   "0,0 is its top left. Each thing is told with the place of its middle, where you point at it, and its size.\n"
		   "screen                  everything on the screen\n"
		   "screen X,Y,W,H          what is in one part of it: from X,Y, W across and H down\n"
		   "here                    what is under the pointer\n"
		   "move X,Y                move the pointer there; more places make a path: move X,Y X,Y; `in 2` at the end takes 2 seconds\n"
		   "click                   press and let go of the left button where the pointer is; click right: the right button\n"
		   "press, release          the button down, and up: a drag is press, move, release (press right: the right button)\n"
		   "wheel up|down [N]       turn the wheel N notches where the pointer is\n"
		   "pan DX,DY               two fingers on the pad: the bench's view moves by so many pixels\n"
		   "type TEXT               on the keyboard\n"
		   "key NAME                enter, escape, backspace, tab, back-tab, up, down, left, right, menu, view, undo\n"
		   "wait SECONDS            keep the hand still; it ends early when a step passes or a notice comes (over a thing: wait 0.6, its card comes after half a second of rest)\n"
		   "report KIND: TEXT       tell the makers: stuck (could not do it), confused (did not understand it), bug or note\n"
		   "quit                    stop playing\n";
}

// what a screen reader calls it: never its internal name
std::string HandPlayer::called(const a11y::Element &e) const {
	const bool none = !a11y::named(e);
	return std::string(a11y::role_name(e.role)) + (none ? " (no name)" : " \"" + e.label + "\"");
}

std::string HandPlayer::told(const a11y::Element &e) const {
	std::string s = called(e);
	if (!e.value.empty()) {
		s += ", " + e.value;
	}
	if ((e.state & a11y::On) != 0) {
		s += e.role == a11y::Role::Tab ? ", selected" : ", on";
	}
	if ((e.state & a11y::Held) != 0) {
		s += ", in your hand";
	}
	if (e.role == a11y::Role::Grid && e.name == "square:") {
		s += ", " + std::to_string(e.cols) + " squares across and " + std::to_string(e.rows) + " down";
		if (float x0 = 0.0f, y0 = 0.0f, pitch = 0.0f; squares(e, x0, y0, pitch)) {
			s += text(", each %.0f by %.0f", pitch, pitch) + text("; the middle of its square 0,0 is at %.0f,%.0f", x0, y0);
		}
	}
	return with_picture(e, std::move(s)) + place_of(e);
}

// what a press at a place reaches, as the screen itself names it (Ui::name_at); a square of the bench is told in `square`
const a11y::Element *HandPlayer::under(const std::vector<a11y::Element> &tree, float x, float y, std::string &square) const {
	// (Stage 1438) a label over a thing of the bench, and its ring, take a press before what they lie over (Ui::Impl::press),
	// and name_at, which names a tutorial's gestures, has none of them: until then a hand on one was told of the square
	// behind it
	const a11y::Element *label = nullptr;
	for (const a11y::Element &e : tree) {
		if (family_of(e.name) == "label" && x >= e.x && x <= e.x + e.w && y >= e.y && y <= e.y + e.h && (label == nullptr || e.w * e.h < label->w * label->h)) {
			label = &e;
		}
	}
	if (label != nullptr) {
		return label;
	}
	const std::string name = ui_->name_at(x, y);
	const bool bench = std::any_of(tree.begin(), tree.end(), [](const a11y::Element &e) { return e.name == "square:"; });
	// the menus are not named by name_at, which names a tutorial's gestures: there, the smallest element the place is in
	const auto smallest = [&]() {
		const a11y::Element *best = nullptr;
		for (const a11y::Element &e : tree) {
			if (e.role != a11y::Role::Grid && x >= e.x && x <= e.x + e.w && y >= e.y && y <= e.y + e.h && (best == nullptr || e.w * e.h < best->w * best->h)) {
				best = &e;
			}
		}
		return best;
	};
	if (name.empty() || !bench) {
		return smallest();
	}
	if (name.rfind("square:", 0) == 0) {
		// (Stage 1438) a control over the bench that no tutorial's gesture names (a puzzle's hint, its walk-through, a goal's chip)
		if (const a11y::Element *e = smallest(); e != nullptr && (e->role == a11y::Role::Button || e->role == a11y::Role::Tab || e->role == a11y::Role::TextField || e->role == a11y::Role::Slider || family_of(e->name) == "goals")) {
			return e;
		}
		square = name.substr(7);
		return nullptr;
	}
	const auto it = std::find_if(tree.begin(), tree.end(), [&](const a11y::Element &e) { return e.name == name; });
	if (it != tree.end()) {
		return &*it;
	}
	// a slider's place names its setting there: the slider it is of
	const std::string family = name.substr(0, name.find('@') != std::string::npos ? name.find('@') : name.rfind(':') == std::string::npos ? name.size() : name.rfind(':'));
	const auto of = std::find_if(tree.begin(), tree.end(), [&](const a11y::Element &e) {
		return e.role == a11y::Role::Slider && e.name.rfind(family, 0) == 0 && (e.name.size() == family.size() || e.name[family.size()] == '@' || e.name[family.size()] == ':');
	});
	return of == tree.end() ? smallest() : &*of;
}

std::string family_of(std::string_view name) {
	return std::string(name.substr(0, name.find_first_of(":@")));
}

const std::set<std::string> &HandPlayer::marks() {
	for (const std::string &command : ui_->take_commands()) {
		marks_.insert("do " + command);
	}
	return marks_;
}

std::string HandPlayer::here() {
	const std::vector<a11y::Element> tree = ui_->elements();
	std::string square;
	const a11y::Element *e = under(tree, x_, y_, square);
	// (Stage 1341) a square behind an open panel (the notebook, the notices): a press there is the panel's
	if (const std::string over = square.empty() ? std::string() : ui_->covered("square:" + square); !over.empty()) {
		return text("The pointer is at %.0f,%.0f, ", x_, y_) + (down_ ? "its button down, " : "") + "over the open " + over + ".\n";
	}
	return text("The pointer is at %.0f,%.0f, ", x_, y_) + (down_ ? "its button down, " : "") + (e != nullptr ? "over " + told(*e) : !square.empty() ? "over the bench's square " + square : "over nothing it can tell") + ".\n";
}

std::string HandPlayer::screen(float x, float y, float w, float h) {
	read_colour();
	seen_ = ui_->elements();
	std::string out, group;
	for (const a11y::Element &e : seen_) {
		if (e.x + e.w < x || e.x > x + w || e.y + e.h < y || e.y > y + h) {
			continue;
		}
		if (e.group != group) {
			group = e.group;
			out += "[" + group + "]\n";
		}
		// (Stage 1341) what a press at its place would meet instead of it
		const std::string over = (e.state & a11y::Held) != 0 ? std::string() : ui_->covered(e.name);
		out += told(e) + (over.empty() ? "" : ", under the open " + over) + "\n";
	}
	return (out.empty() ? "Nothing it can tell is there.\n" : out) + here();
}

std::string HandPlayer::look() {
	return screen(0.0f, 0.0f, ACROSS, DOWN);
}

std::string HandPlayer::changed() {
	return TextPlayer::changed() + here();
}

void HandPlayer::go(hand::Point to, double seconds) {
	const std::vector<a11y::Element> tree = ui_->elements();
	std::string square;
	const a11y::Element *e = under(tree, to.x, to.y, square);
	const float size = e != nullptr ? std::min(e->w, e->h) : 24.0f;
	for (const hand::Point &p : hand::reach({ x_, y_ }, to, { size, seconds, reaches_++ })) {
		x_ = std::clamp(p.x, 0.0f, ACROSS - 1.0f);
		y_ = std::clamp(p.y, 0.0f, DOWN - 1.0f);
		ui_->pointer(x_, y_, down_);
		dragged_ = dragged_ || (down_ && (std::fabs(x_ - press_x_) > 4.0f || std::fabs(y_ - press_y_) > 4.0f)); // (as the screen takes it)
		frame(hand::FRAME_S);
	}
}

std::string HandPlayer::act(std::string_view line) {
	std::string_view rest = trimmed(line);
	const std::string verb = word(rest);
	if (over() || verb == "type" || verb == "key" || verb == "wait" || verb == "report" || verb == "quit") {
		const int acted = actions();
		const std::string said = TextPlayer::act(line);
		if (actions() > acted && (verb == "type" || verb == "key")) {
			marks_.insert(verb == "type" ? "key text" : "key " + std::string(rest)); // (Stage 1438)
		}
		return said;
	}
	if (verb.empty() || verb == "help") {
		return help();
	}
	if (verb == "here") {
		return here();
	}
	if (verb == "screen") {
		if (rest.empty()) {
			return look();
		}
		const auto part = numbers(std::string(rest), 4);
		return part ? screen((*part)[0], (*part)[1], (*part)[2], (*part)[3]) : "Say it as: screen, or screen X,Y,W,H.\n";
	}
	if (verb == "move") {
		std::vector<hand::Point> way;
		double seconds = 0.0;
		while (!rest.empty()) {
			const std::string w = word(rest);
			if (w == "in" && !way.empty()) {
				seconds = std::atof(word(rest).c_str());
				if (seconds <= 0.0 || seconds > 60.0 || !rest.empty()) {
					return "Say it as: move X,Y in SECONDS (60 at most).\n";
				}
				break;
			}
			const auto p = numbers(w, 2);
			if (!p) {
				return "Say it as: move X,Y, in the screen's pixels: move 960,540. `screen` tells where things are.\n";
			}
			if ((*p)[0] < 0.0f || (*p)[1] < 0.0f || (*p)[0] >= ACROSS || (*p)[1] >= DOWN) {
				return "That is off the screen: it is 1920 across and 1080 down.\n";
			}
			way.push_back({ (*p)[0], (*p)[1] });
		}
		if (way.empty()) {
			return "Say it as: move X,Y.\n";
		}
		float whole = 0.0f;
		hand::Point last{ x_, y_ };
		std::vector<float> parts;
		for (const hand::Point &p : way) {
			parts.push_back(std::max(1.0f, std::fabs(p.x - last.x) + std::fabs(p.y - last.y)));
			whole += parts.back();
			last = p;
		}
		for (size_t i = 0; i < way.size(); ++i) {
			go(way[i], seconds * static_cast<double>(parts[i] / whole));
		}
		frames(4);
		return finish({});
	}
	const bool right = rest == "right", adding = rest == "shift" && verb == "click"; // (Stage 1438: shift held: a thing added to the chosen)
	if (verb == "press" || verb == "click") {
		if (!rest.empty() && !right && !adding && rest != "left") {
			return "It is pressed where the pointer is: move there first, then " + verb + ", or " + verb + " right.\n";
		}
		if (down_) {
			return "The button is down already: release it first.\n";
		}
		const int mods = right ? Ui::ModRight : adding ? Ui::ModShift : 0;
		{ // (Stage 1438) what it goes down on
			const std::vector<a11y::Element> tree = ui_->elements();
			std::string square;
			const a11y::Element *e = under(tree, x_, y_, square);
			pressed_ = !square.empty() ? "square" : e == nullptr ? "nothing" : family_of(e->name);
			press_x_ = x_;
			press_y_ = y_;
			press_frame_ = frames();
			dragged_ = false;
		}
		ui_->pointer(x_, y_, true, mods);
		down_ = true;
		right_ = right;
		frames(verb == "click" ? 6 : 4);
		if (verb == "press") {
			return finish({});
		}
	} else if (verb == "release") {
		if (!down_) {
			return "No button is down.\n";
		}
	} else if (verb == "wheel") {
		const std::string way = word(rest);
		const int n = rest.empty() ? 1 : std::atoi(std::string(rest).c_str());
		if ((way != "up" && way != "down") || n < 1 || n > 20) {
			return "Say it as: wheel up, or wheel down, and how many notches (20 at most).\n";
		}
		for (int i = 0; i < n; ++i) {
			ui_->zoom(x_, y_, way == "up" ? 1.25f : 0.8f);
			frames(4);
		}
		marks_.insert("wheel");
		return finish({});
	} else if (verb == "pan") {
		const auto by = numbers(std::string(rest), 2);
		if (!by) {
			return "Say it as: pan DX,DY, in pixels.\n";
		}
		for (int i = 0; i < 20; ++i) {
			ui_->pan((*by)[0] / 20.0f, (*by)[1] / 20.0f);
			frames(1);
		}
		marks_.insert("pan");
		return finish({});
	} else {
		return "No such command: " + verb + ".\n" + help();
	}
	marks_.insert((right_ ? "right " : dragged_ ? "drag " : adding ? "shift " : frames() - press_frame_ >= HELD_FRAMES ? "hold " : "click ") + pressed_);
	ui_->pointer(x_, y_, false, right_ ? Ui::ModRight : adding ? Ui::ModShift : 0); // (as the host sends the button's own release)
	down_ = right_ = false;
	frames(20);
	return finish({});
}

} // namespace lab
