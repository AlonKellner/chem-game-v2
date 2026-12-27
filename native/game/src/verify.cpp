// An experiment verified by playing it (Stage 199, GAME_SPEC §13.7, Verified by playing; docs/TDD_199_VERIFY.md): the
// pupil (Stage 41's, the tests' until Stage 199) and the catalogue's experiments played through it.
#include "lab/verify.hpp"

#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/times.hpp"
#include "lab/notebook.hpp"
#include "lab/record.hpp"
#include "lab/signals.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <map>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>

namespace lab {

namespace {

std::string step_of(const TutorialView &t) {
	return "step " + std::to_string(t.step + 1) + " (" + t.title + ")";
}

} // namespace

// ------------------------------------------------------------- the pupil

std::unique_ptr<Pupil> Pupil::open(std::string_view bench, std::string_view tutorial, bool strict, std::string &why) {
	auto p = std::make_unique<Pupil>();
	p->ui = Ui::open(bench, why);
	if (p->ui == nullptr) {
		why = "the bench: " + why;
		return nullptr;
	}
	p->ui->set_strict(strict);
	if (!p->ui->tutor(tutorial, why)) {
		why = "the tutorial: " + why;
		return nullptr;
	}
	return p;
}

std::string Pupil::watching_tutorial(const std::string &title, double seconds) {
	const nlohmann::json step{ { "title", "Left to itself" }, { "text", "Speed the clock up, then watch the bench." },
		{ "checks", nlohmann::json::array({ nlohmann::json{ { "text", "the clock at 60x" }, { "when", { { "speed_at_least", 60 } } } },
								   nlohmann::json{ { "text", "the bench watched" }, { "wait", true }, { "when", { { "step_s", seconds } } } } }) },
		{ "play", nlohmann::json::array({ nlohmann::json{ { "click", "speed:60" } } }) } };
	return nlohmann::json{ { "format", "chem-tutorial/1" }, { "title", title }, { "steps", nlohmann::json::array({ step }) } }.dump();
}

std::string Pupil::where() const {
	return ui->tutorial() == nullptr ? std::string(" (no tutorial)") : " (" + step_of(tutorial()) + ")"; // (Stage 220: authoring has none)
}

bool Pupil::at(const std::string &what, float &x, float &y, std::string &why) {
	if (!ui->locate(what, x, y)) {
		// (Stage 241) the cabinet's: a supply or a part out of sight, in another tab or scrolled away, found as a hand
		// finds it (lab::scroll_to: its tab pressed, the wheel turned), a second of the person's time
		if (scroll_to(*ui, what) && ui->locate(what, x, y)) {
			frames(60);
			return ui->locate(what, x, y);
		}
		why = "not on the screen: " + what + where();
		return false;
	}
	return true;
}

// (Stage 132: the gestures are the game layer's, lab::tap and lab::drag, shared with `chem_tool study pace`)
bool Pupil::click(const std::string &what, std::string &why) {
	std::string missed;
	if (!lab::tap(*ui, what, missed)) {
		why = "not on the screen: " + missed + where();
		return false;
	}
	return true;
}

// what a drag names: an item is carried, a click to pick it up and a click to put it down (Stage 27), a vessel onto a
// vessel with the right button (the menu: what to pour or tip); from a port, a part's box (Stage 241) or a slider, a drag
bool Pupil::drag(const std::string &what, const std::string &to, std::string &why, TutorialGesture::Button button) {
	std::string missed;
	if (!lab::drag(*ui, what, to, missed, button)) {
		why = "not on the screen: " + missed + where();
		return false;
	}
	return true;
}

void Pupil::type(const std::string &text) {
	for (const char c : text) {
		ui->key(Ui::KeyText, static_cast<uint32_t>(c));
	}
}

bool Pupil::resume(std::string &why) {
	return !ui->paused() || click("pause", why);
}

bool Pupil::play(const TutorialGesture &g, std::string &why) {
	if (!g.type.empty()) {
		type(g.type);
		return true;
	}
	return g.drag ? drag(g.what, g.to, why, g.button) : click(g.what, why);
}

std::optional<ItemView> Pupil::item(const std::string &id) const {
	for (const ItemView &v : ui->lab().view().items) {
		if (v.id == id) {
			return v;
		}
	}
	return std::nullopt;
}

bool Pupil::supplied(const std::string &id) const {
	const LabView view = ui->lab().view();
	bool found = false;
	for (const ItemView &s : view.supplies) {
		found = found || s.id == id;
	}
	for (const ItemView &v : view.items) {
		found = found && !(v.id == id && v.place != "retired");
	}
	return found;
}

std::string Pupil::open_checks() const {
	std::string out;
	for (const TutorialCheck &c : tutorial().checks) {
		if (!c.done) {
			out += " [open: " + c.text + (c.now.empty() ? "" : ", now " + c.now) + "]";
		}
	}
	return out;
}

// (Stage 508) the tick a wait is given up at: `seconds` of the lab's time from now, or, on a clock faster than 180x, two
// minutes of the screen's (a rotor's three days at 10000x are half a minute of them)
int64_t Pupil::wait_until(double seconds) const {
	constexpr double SCREEN_S = 120.0;
	return ui->lab().ticks() + static_cast<int64_t>(std::max(seconds, SCREEN_S * ui->speed()) * TICKS_PER_SECOND);
}

bool Pupil::watch(const std::function<bool()> &done, double seconds, double each, std::string &why) {
	const int64_t until = wait_until(seconds); // (Stage 117: by the clock)
	while (!done()) {
		if (at_wait && at_wait()) {
			ended = true; // (Stage 299) a part's end
			return true;
		}
		if (stop != nullptr && stop->load()) {
			why = "stopped";
			return false;
		}
		if (!resume(why)) {
			return false;
		}
		if (ui->lab().ticks() >= until) {
			why = "waited too long on " + step_of(tutorial()) + open_checks();
			return false;
		}
		if (ui->strict() && ui->clock_held() && tutorial().state == TutorialView::Running) { // (Stage 1412: a tap's fill set going runs it)
			why = step_of(tutorial()) + ": the clock waits for a gesture its gestures did not make; " + ui->message() + open_checks();
			return false;
		}
		frame(each);
		if (ui->lab().failed()) {
			why = ui->message();
			return false;
		}
		if (after_frame) {
			after_frame(); // (Stage 399)
		}
	}
	return true;
}

// ---- as a person plays: a second and a half to read and reach before each gesture, the pointer moved across the
// screen frame by frame, the clock running

void Pupil::frame(double seconds) {
	if (on_frame) {
		on_frame(seconds); // (Stage 311) the frame's the host's
	} else {
		ui->frame(seconds);
	}
	screen_s += seconds; // (Stage 229)
}

void Pupil::frames(int n) {
	for (int i = 0; i < n; ++i) {
		frame(1.0 / 60.0);
	}
}

bool Pupil::target(const std::string &what, float &x, float &y, std::string &why) {
	if (what == "outbox") {
		for (const ItemView &v : ui->lab().view().items) {
			if (v.place == "outbox" && ui->locate("item:" + v.id, x, y)) {
				return true; // over it
			}
		}
	}
	return at(what, x, y, why);
}

void Pupil::move(float x0, float y0, float x1, float y1, bool down) {
	for (int i = 1; i <= 20; ++i) {
		const float f = static_cast<float>(i) / 20.0f;
		ui->pointer(x0 + (x1 - x0) * f, y0 + (y1 - y0) * f, down);
		frame(1.0 / 60.0);
	}
}

bool Pupil::person(const TutorialGesture &g, std::string &why) {
	frames(90); // reading the card, finding the thing
	if (std::getenv("CHEM_PERSON_TRACE") != nullptr) {
		const View v = ui->view();
		float qx = -1, qy = -1;
		const bool found = ui->locate(g.what, qx, qy);
		std::fprintf(stderr, "person gesture %s%s: view %g (%g, %g) located %d (%g, %g)\n", g.what.c_str(), g.drag ? (" to " + g.to).c_str() : "", v.scale, v.x, v.y, found ? 1 : 0, qx, qy);
	}
	if (!g.type.empty()) {
		for (const char c : g.type) {
			ui->key(Ui::KeyText, static_cast<uint32_t>(c));
			frames(12);
		}
		return true;
	}
	float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
	if (!g.drag && g.what.rfind("collar:", 0) == 0 && g.what.find('@') != std::string::npos) { // (Stage 523) its knob, as a valve's
		const std::string burner = g.what.substr(7, g.what.find('@') - 7);
		const std::optional<ItemView> b = item(burner);
		if (!b) {
			why = "no item " + burner + where();
			return false;
		}
		if (!at("collar:" + burner + "@" + std::to_string(b->air), x0, y0, why) || !at(g.what, x1, y1, why)) {
			return false;
		}
	} else if (!g.drag && g.what.rfind("valve:", 0) == 0) {
		// a slider: taken at its knob, where it is now, and dragged
		const std::string burner = g.what.substr(6, g.what.find('@') - 6);
		const std::optional<ItemView> b = item(burner);
		if (!b) {
			why = "no item " + burner + where();
			return false;
		}
		if (!at("valve:" + burner + "@" + std::to_string(b->valve), x0, y0, why) || !at(g.what, x1, y1, why)) {
			return false;
		}
	} else if (g.drag) {
		// (Stage 290) where it goes first: finding it may show the bench whole, which moves what is taken
		if (!target(g.to, x1, y1, why) || !at(g.what, x0, y0, why) || !target(g.to, x1, y1, why)) {
			return false;
		}
	} else if (g.what.rfind("fill:", 0) == 0) { // (Stage 1412) from the vessel, where its bar is shown
		if (!at("item:" + g.what.substr(5, g.what.find('@') == std::string::npos ? std::string::npos : g.what.find('@') - 5), x0, y0, why)) {
			return false;
		}
		x1 = x0;
		y1 = y0;
	} else {
		if (!at(g.what, x0, y0, why)) {
			return false;
		}
		x1 = x0;
		y1 = y0;
	}
	// (Stage 679) the hand comes to a thing as a person's does: from up and to the left of it; where that leaves it
	// in a panel the hand's way shut, through the panel's booknote (over it the panel opens, and it stays open while the
	// hand goes on across it); where an open panel covers it, the hand off the panels first. Its place where it is then.
	float px = x0 - 200, py = y0 - 100;
	const auto reach = [&](const std::string &name, float &x, float &y, bool down) {
		move(px, py, x, y, down);
		px = x, py = y;
		if (ui->locate(name, x, y)) {
			if (x != px || y != py) {
				move(px, py, x, y, down);
				px = x, py = y;
			}
			return true;
		}
		for (const a11y::Element &note : ui->elements()) {
			if (note.group != "booknotes") {
				continue;
			}
			const float bx = note.x + note.w / 2, by = note.y + note.h / 2;
			move(px, py, bx, by, down);
			px = bx, py = by;
			// (Stage 1326) rested on until its panel opens, as a hand that means it does: one brushed opens nothing
			for (double rested = 0.0; rested < lab::BOOKNOTE_REST_S - 1e-9 && !ui->locate(name, x, y); rested += 1.0 / 60.0) {
				frame(1.0 / 60.0);
			}
			for (double slid = 0.0; slid < lab::PANEL_SLIDE_S - 1e-9; slid += 1.0 / 60.0) {
				frame(1.0 / 60.0); // (and watched while it slides in, to be pressed where it settles)
			}
			if (!ui->locate(name, x, y)) {
				continue;
			}
			// (into the panel beside it, on its side: a split screen's notes in its half; Stage 779: under the clock's pill, down)
			const bool under = y > note.y + note.h;
			const float ex = under ? bx : x > bx ? note.x + note.w + 24.0f : note.x - 24.0f, ey = under ? note.y + note.h + 12.0f : by;
			move(px, py, ex, ey, down);
			move(ex, ey, x, y, down);
			px = x, py = y;
			return true;
		}
		move(px, py, 1450.0f, 32.0f, down); // (off the panels: the top bar's empty part)
		px = 1450.0f, py = 32.0f;
		if (!ui->locate(name, x, y)) {
			return false;
		}
		move(px, py, x, y, down);
		px = x, py = y;
		return true;
	};
	if (g.what.rfind("fill:", 0) == 0) {
		// (Stage 1412) a standing vessel's fill bar, shown once the hand has rested on the vessel: there first, a moment
		// (the hand comes from away, so a bar shown before is let go on its way)
		const std::string vessel = "item:" + g.what.substr(5, g.what.find('@') == std::string::npos ? std::string::npos : g.what.find('@') - 5);
		float vx = 0.0f, vy = 0.0f;
		if (!at(vessel, vx, vy, why) || !reach(vessel, vx, vy, false)) {
			why = "not on the screen: " + vessel + where();
			return false;
		}
		frames(30);
		if (std::getenv("CHEM_PERSON_TRACE") != nullptr) {
			float fx = -1, fy = -1;
			const bool bar = ui->locate(g.what, fx, fy);
			const View v = ui->view();
			for (const ItemView &it : LabView(ui->lab().view()).items) {
				std::fprintf(stderr, "  item %s %s col %d row %d runs_into '%s'\n", it.id.c_str(), it.place.c_str(), it.col, it.row, it.runs_into.c_str());
			}
			std::fprintf(stderr, "person fill: view %g (%g, %g) vessel (%g, %g) bar %d at (%g, %g)\n", v.scale, v.x, v.y, vx, vy, bar ? 1 : 0, fx, fy);
		}
	}
	if (!reach(g.what, x0, y0, false)) {
		why = "not on the screen: " + g.what + where();
		return false;
	}
	if (g.what.rfind("fill:", 0) == 0) {
		x1 = x0; // (Stage 1412: pressed where the bar's height is)
		y1 = y0;
	}
	const bool trace_fill = std::getenv("CHEM_PERSON_TRACE") != nullptr && g.what.rfind("fill:", 0) == 0;
	if (trace_fill) {
		std::fprintf(stderr, "  before press at (%g, %g): %s\n", x0, y0, ui->stand_trace().c_str());
	}
	if (g.what.rfind("item:", 0) == 0 || g.what.rfind("supply:", 0) == 0) { // (Stage 1206: a supply by its own name, as an item)
		// an item is carried (Stage 27): a click picks it up, it follows the pointer, a click puts it down (onto a vessel
		// it pours into, with the right button: the menu); a click on it alone, put back where it was
		ui->pointer(x0, y0, true);
		frame(1.0 / 60.0);
		ui->pointer(x0, y0, false);
		frame(1.0 / 60.0);
		if (g.to.rfind("depth:", 0) == 0 && !target(g.to, x1, y1, why)) { // (Stage 508) where the hand, now it holds it, puts its tip there
			return false;
		}
		if (g.drag && !reach(g.to, x1, y1, false)) { // (Stage 679: found again, a panel shut as it was taken)
			why = "not on the screen: " + g.to + where();
			return false;
		}
		if (g.to == "outbox" && !target(g.to, x1, y1, why)) { // (over what it holds, the outbox open)
			return false;
		}
		move(px, py, x1, y1, false);
		// (Stage 691) with the button the card names: where a card and the game part, the person is stuck as a player is
		const int mods = g.drag && (g.button == TutorialGesture::Unnamed ? carried_onto_vessel(g.what.substr(g.what.find(':') + 1), g.to) : g.button == TutorialGesture::Right) ? Ui::ModRight : 0;
		ui->pointer(x1, y1, true, mods);
		frame(1.0 / 60.0);
		ui->pointer(x1, y1, false, mods);
		frame(1.0 / 60.0);
		return true;
	}
	ui->pointer(x0, y0, true);
	frame(1.0 / 60.0);
	if (trace_fill) {
		std::fprintf(stderr, "  after press: %s | message '%s' failed %d step %lld\n", ui->stand_trace().c_str(), ui->message().c_str(), ui->lab().failed() ? 1 : 0, static_cast<long long>(ui->lab().step()));
		for (const ItemView &it : LabView(ui->lab().view()).items) {
			if (it.kind == "water_tap" || it.id == "beaker_250ml") {
				std::fprintf(stderr, "    %s cap %g liquid_ml %g runs_into '%s'\n", it.id.c_str(), it.cap, it.liquid_ml, it.runs_into.c_str());
			}
		}
	}
	if (g.drag && !reach(g.to, x1, y1, true)) { // (Stage 679: found again, a panel shut as it was taken)
		ui->pointer(px, py, false);
		why = "not on the screen: " + g.to + where();
		return false;
	}
	move(px, py, x1, y1, true);
	if (g.what.rfind("plunger:", 0) == 0) {
		// (Stage 89) a hand on a plunger holds it until it gets there or stands: what crosses a nozzle takes its time (a
		// third of a second moved 6 mL of water through two of them), and a person feels it still going
		const std::string id = g.what.substr(8);
		const std::optional<ItemView> start = item(id);
		double before = start ? start->plunger_ml : 0.0;
		for (int k = 0; k < 60; ++k) { // (ten seconds at the most)
			frames(10);
			const std::optional<ItemView> now = item(id);
			const double ml = now ? now->plunger_ml : before;
			if (std::fabs(ml - before) < 0.02) {
				break;
			}
			before = ml;
		}
	}
	ui->pointer(x1, y1, false);
	frame(1.0 / 60.0);
	if (trace_fill) {
		frames(60);
		std::fprintf(stderr, "  one second after: %s | step %lld\n", ui->stand_trace().c_str(), static_cast<long long>(ui->lab().step()));
		for (const ItemView &it : LabView(ui->lab().view()).items) {
			if (it.kind == "water_tap" || it.id == "beaker_250ml") {
				std::fprintf(stderr, "    %s cap %g liquid_ml %g\n", it.id.c_str(), it.cap, it.liquid_ml);
			}
		}
	}
	return true;
}

// ---- (Stage 288, GAME_SPEC §13.18, its fourth part) by keys: each gesture's keyboard twin, no pointer

namespace {

bool begins(const std::string &s, const char *with) {
	return s.rfind(with, 0) == 0;
}

// a control's item: "sense:monitor1" -> "monitor1", "valve:burner@0.4" -> "burner", "jack:meter.a" -> "meter"
std::string owner_of(const std::string &name) {
	const size_t colon = name.find(':');
	if (colon == std::string::npos) {
		return std::string();
	}
	std::string id = name.substr(colon + 1);
	for (const char end : { '@', ':', '.' }) {
		if (const size_t at = id.find(end); at != std::string::npos) {
			id = id.substr(0, at);
		}
	}
	return id;
}

// a slider's family and the value a click on it names: "valve:burner@0.4" -> ("valve:burner@", 0.4)
bool slider_value(const std::string &name, std::string &family, double &value) {
	const size_t at = name.find('@');
	if (at == std::string::npos || !(begins(name, "valve:") || begins(name, "collar:") || begins(name, "cap:") || begins(name, "nm:") || begins(name, "scan:") || begins(name, "panel:slider@"))) {
		return false;
	}
	family = name.substr(0, at + 1);
	value = std::atof(name.c_str() + at + 1);
	return true;
}

const a11y::Element *element_named(const std::vector<a11y::Element> &tree, const std::string &name) {
	const std::string looked = begins(name, "square:") ? std::string("square:") : name;
	for (const a11y::Element &e : tree) {
		if (e.name == looked) {
			return &e;
		}
	}
	return nullptr;
}

const a11y::Element *element_starting(const std::vector<a11y::Element> &tree, const std::string &family) {
	for (const a11y::Element &e : tree) {
		if (begins(e.name, family.c_str())) {
			return &e;
		}
	}
	return nullptr;
}

// (Stage 241) a name the cabinet may hold out of sight (lab::scroll_to's)
bool in_cabinet(const std::string &what) {
	return begins(what, "item:") || begins(what, "supply:") || begins(what, "drawer:") || what == "tubing:new";
}

// a group the arrows move within (Ui's a11y_grid: one stop of Tab)
bool grid_group(const std::string &group) {
	return group == "bench" || group == "cabinet" || group == "storage" || group == "list rows" || group == "library rows" || group == "comparison rows" ||
			group == "cabinet tabs";
}

} // namespace

void Pupil::press(Ui::Key key, uint32_t codepoint) {
	ui->key(key, codepoint);
	frames(12); // a fifth of a second a key
	if (std::getenv("CHEM_KEYS_TRACE") != nullptr && key == Ui::KeyEnter) {
		std::string hand;
		for (const a11y::Element &e : ui->elements()) {
			hand += e.group == "hand" ? " " + e.name : std::string();
		}
		std::fprintf(stderr, "keys: Enter at %s (%s): '%s'; in hand:%s\n", ui->focused().c_str(), ui->focus_means().c_str(), ui->message().c_str(), hand.c_str());
	}
}

bool Pupil::focused_on(const std::string &what) const {
	const std::string focus = ui->focused();
	if (focus.empty()) {
		return false;
	}
	if (focus == what) {
		return true;
	}
	return begins(focus, "square:") && begins(what, "item:") && ui->focus_means() == what;
}

bool Pupil::reach(const std::string &what, std::string &why, const std::string &or_means) {
	std::string target = what;
	std::string tabbing, escaped; // the square whose stops Tab goes through; the stop Escape was pressed on
	std::set<std::string> tabbed; // (each square's stops gone through once)
	for (int n = 0; n < 800; ++n) {
		if (stop != nullptr && stop->load()) {
			why = "stopped";
			return false;
		}
		if (focused_on(target) || (!or_means.empty() && focused_on(or_means))) { // (or a square that stands for what is sought)
			return true;
		}
		const std::vector<a11y::Element> tree = ui->elements();
		const a11y::Element *t = element_named(tree, target);
		if (t == nullptr && target.find('@') != std::string::npos) {
			t = element_starting(tree, target.substr(0, target.find('@') + 1)); // a slider, named by its value now
			if (t != nullptr) {
				target = t->name;
				continue;
			}
		}
		if (t == nullptr && n == 0 && (begins(target, "valve:") || begins(target, "collar:") || begins(target, "stir:") || begins(target, "cap:") || begins(target, "nm:") || begins(target, "scan:"))) {
			// an item's controls are shown for the item chosen (Stage 22): it is chosen first, by keys
			const std::string item = "item:" + owner_of(target);
			if (!reach(item, why)) {
				return false;
			}
			press(Ui::KeyEnter); // taken up,
			press(Ui::KeyEnter); // and put down where it was: chosen
			continue;
		}
		if (t == nullptr && ui->past_view(target)) {
			// (Stage 290) the bench's, past the view (so not in the tree): the arrows to its square, the view following
			std::string square;
			if (!square_of(target, square, why) || !reach(square, why, target)) {
				return false;
			}
			if (focused_on(target)) {
				return true;
			}
			if (ui->past_view(target)) {
				why = "keys: still past the view at its square: " + target + where();
				return false;
			}
			continue;
		}
		if (t == nullptr && n == 0 && in_cabinet(target)) {
			if (!find_in_cabinet(target, why)) {
				return false;
			}
			continue;
		}
		if (float px = 0.0f, py = 0.0f; t == nullptr && ui->place_of(target, px, py)) {
			press(Ui::KeyTab); // (Stage 679) in a shut panel: Tab on round the ring, which holds every panel's (the focus on it opens it)
			continue;
		}
		if (t == nullptr) {
			why = "keys: not on the screen: " + target + where();
			return false;
		}
		const std::string focus = ui->focused();
		const a11y::Element *f = focus.empty() ? nullptr : element_named(tree, focus);
		Ui::Key key = Ui::KeyTab;
		// (Stage 673) a laid tubing is a thing on the bench, as an item is; its button is its control
		const bool tubing = begins(target, "tubing:") && element_named(tree, "tubing:" + owner_of(target)) != nullptr;
		const bool control = t->group == "bench" && !begins(target, "item:") && !begins(target, "square:") && target != "tubing:" + owner_of(target);
		const std::string near = control ? (tubing ? "tubing:" : "item:") + owner_of(target) : target; // a square's control: its item's square first
		const auto arrow = [&] {
			float fx = 0.0f, fy = 0.0f, tx = 0.0f, ty = 0.0f;
			if (ui->place_of(focus, fx, fy) && ui->place_of(near, tx, ty)) { // (Stage 290: where each lies, as at 1x)
				const float dx = tx - fx, dy = ty - fy;
				key = std::abs(dx) >= std::abs(dy) ? (dx < 0 ? Ui::KeyLeft : Ui::KeyRight) : (dy < 0 ? Ui::KeyUp : Ui::KeyDown);
			}
		};
		if (t->group == "bench" && f != nullptr && f->group == "bench") {
			if (begins(focus, "square:")) {
				// on a square: its stops by Tab (its item's controls, then the other items drawn over it: the screen's rule,
				// their rectangles meet) where the target is one of them, once from a square; else the arrows toward it
				tabbing.clear();
				float fx = 0.0f, fy = 0.0f, side = 0.0f;
				bool over = false;
				// (a control's: its item drawn over the square, the square's stops hold it and its controls after it)
				const a11y::Element *o = control ? element_named(tree, near) : t;
				if (o != nullptr && !begins(target, "square:") && ui->locate(focus, fx, fy) && square_side(focus, side)) {
					const float l = fx - 0.5f * side, tp = fy - 0.5f * side;
					over = o->x < l + side && l < o->x + o->w && o->y < tp + side && tp < o->y + o->h;
				}
				if ((control ? focused_on(near) || over : over) && tabbed.insert(focus).second) {
					tabbing = focus;
				} else {
					arrow();
				}
			} else if (tabbing.empty()) {
				// a square's stop come to before: the arrows, back to its square and on; a slider's (a plunger's, which
				// the arrows move) left by Escape first
				arrow();
				if (f->role == a11y::Role::Slider && escaped != focus) {
					key = Ui::KeyEscape;
					escaped = focus;
				}
			}
		} else if (f != nullptr && f->group == t->group && grid_group(t->group)) {
			arrow();
		}
		if (f == nullptr || f->group != "bench") {
			tabbing.clear();
		}
		if (std::getenv("CHEM_KEYS_TRACE") != nullptr) {
			float fx = 0.0f, fy = 0.0f, tx = 0.0f, ty = 0.0f;
			ui->place_of(focus, fx, fy);
			ui->place_of(near, tx, ty);
			std::fprintf(stderr, "keys: %s (%s) at %.0f,%.0f: focus %s (%s, %s) at %.0f,%.0f key %d\n", target.c_str(), t->group.c_str(), tx, ty, focus.c_str(), f != nullptr ? f->group.c_str() : "-", ui->focus_means().c_str(), fx, fy, static_cast<int>(key));
		}
		press(key);
	}
	why = "keys: the focus never came to " + target + " (it is on " + ui->focused() + ")" + where();
	return false;
}

// (Stage 288) a supply, an item or a part's box out of the cabinet's sight: the arrows down its column and up again
// (past its last row in sight, it scrolls), and in the tab that holds it (every supply's, or the parts') if not there
bool Pupil::find_in_cabinet(const std::string &what, std::string &why) {
	const auto shown = [&] { return element_named(ui->elements(), what) != nullptr; };
	const auto sweep = [&] {
		for (const Ui::Key way : { Ui::KeyDown, Ui::KeyUp }) {
			std::string was;
			for (int n = 0, still = 0; n < 200 && still < 3; ++n) {
				if (shown()) {
					return true;
				}
				std::string seen = ui->focused();
				for (const a11y::Element &e : ui->elements()) {
					seen += e.group == "cabinet" ? "|" + e.name : std::string();
				}
				still = seen == was ? still + 1 : 0;
				was = seen;
				press(way);
			}
		}
		return shown();
	};
	if (!reach("trash", why)) { // (the cabinet's, under its rows)
		return false;
	}
	if (sweep()) {
		return true;
	}
	if (!reach(begins(what, "item:") ? "tab:all" : "tab:parts", why)) {
		return false;
	}
	press(Ui::KeyEnter);
	if (!reach("trash", why)) {
		return false;
	}
	if (sweep()) {
		return true;
	}
	why = "keys: not in the cabinet: " + what + where();
	return false;
}

// (Stage 288) the bench's square a named point of the screen lies in ("tubing-point:x,z", "item:lamp@0.5,0.35")
bool Pupil::square_of(const std::string &what, std::string &square, std::string &why) {
	float x = 0.0f, y = 0.0f, sx = 0.0f, sy = 0.0f, s1x = 0.0f, s1y = 0.0f;
	if (!ui->place_of(what, x, y) || !ui->place_of("square:0,0", sx, sy) || !ui->place_of("square:1,1", s1x, s1y)) { // (Stage 290: as at 1x)
		why = "keys: not on the screen: " + what + where();
		return false;
	}
	const float side = s1x - sx;
	square = "square:" + std::to_string(static_cast<int>(std::floor((x - sx) / side + 0.5f))) + "," + std::to_string(static_cast<int>(std::floor((y - sy) / side + 0.5f)));
	return true;
}

// (Stage 290) a square's side on the screen now, at the view's scale: from the square to a neighbour the view shows
bool Pupil::square_side(const std::string &square, float &side) const {
	const int c = std::atoi(square.c_str() + 7), r = std::atoi(square.c_str() + square.find(',') + 1);
	float x = 0.0f, y = 0.0f, nx = 0.0f, ny = 0.0f;
	if (!ui->locate(square, x, y)) {
		return false;
	}
	for (const auto &[dc, dr] : { std::pair{ 1, 0 }, std::pair{ -1, 0 }, std::pair{ 0, 1 }, std::pair{ 0, -1 } }) {
		if (ui->locate("square:" + std::to_string(c + dc) + "," + std::to_string(r + dr), nx, ny)) {
			side = std::abs(nx - x) + std::abs(ny - y);
			return side > 0.0f;
		}
	}
	return false;
}

bool Pupil::keys(const TutorialGesture &g, std::string &why) {
	frames(90); // reading the card, finding the thing
	const int step = tutorial().step;
	const auto done = [&] { return tutorial().step != step || tutorial().state != TutorialView::Running; }; // (the step passed: no further press)
	if (!g.type.empty()) {
		for (const char c : g.type) {
			press(Ui::KeyText, static_cast<uint32_t>(static_cast<unsigned char>(c)));
		}
		return true;
	}
	std::string family;
	double value = 0.0;
	if (!g.drag && begins(g.what, "fill:") && g.what.find('@') != std::string::npos) {
		// (Stage 1412) a standing vessel's fill bar by its keys: its square, Tab to its stop, Up a mark at a time to the
		// height named (its value says what is to be held), Enter
		const std::string id = g.what.substr(5, g.what.find('@') - 5), stop_name = "fill:" + id;
		const double ml = std::atof(g.what.c_str() + g.what.find('@') + 1);
		if (!reach("item:" + id, why) || !reach(stop_name, why)) {
			return false;
		}
		const auto held = [&] {
			for (const a11y::Element &e : ui->elements()) {
				if (e.name == stop_name) {
					const size_t at = e.value.find("to be held: ");
					return at == std::string::npos ? -1.0 : std::atof(e.value.c_str() + at + 12);
				}
			}
			return -1.0;
		};
		for (int n = 0; n < 60 && held() >= 0.0 && held() < ml - 0.5; ++n) {
			const double was = held();
			press(Ui::KeyUp);
			if (std::getenv("CHEM_KEYS_TRACE") != nullptr) {
				std::fprintf(stderr, "keys: fill %s: %g -> %g (focus %s)\n", id.c_str(), was, held(), ui->focused().c_str());
			}
			if (held() == was) {
				break;
			}
		}
		press(Ui::KeyEnter);
		return true;
	}
	if (!g.drag && begins(g.what, "speed:")) {
		// the clock's speed: its slider (one element, its value the speed) a stop a press, to the stop named
		const double speed = std::atof(g.what.c_str() + 6);
		if (!reach("speed:1", why)) {
			return false;
		}
		for (int n = 0; n < 40 && std::fabs(ui->speed() / speed - 1.0) > 1e-9 && !done(); ++n) {
			const double was = ui->speed();
			press(was < speed ? Ui::KeyRight : Ui::KeyLeft);
			if (ui->speed() == was) {
				break; // (no faster than the file allows)
			}
		}
		return true;
	}
	if (!g.drag && slider_value(g.what, family, value)) {
		// a slider clicked at a value: its arrows to it, a stop a press, until the next would pass it
		if (!reach(family, why)) {
			return false;
		}
		const std::string id = owner_of(g.what);
		const auto now = [&] { // (its element's name stays as it was: its setting is the item's)
			if (begins(g.what, "panel:")) { // (the pour's share: said, "8.0 mL of 210.0 mL", or "about 8 mL of about 210 mL")
				const std::vector<a11y::Element> tree = ui->elements(); // (held: the element points into it)
				const a11y::Element *e = element_starting(tree, family);
				if (e == nullptr) {
					return value;
				}
				const std::string said = begins(e->value, "about ") ? e->value.substr(6) : e->value;
				const size_t of = said.find(" of ");
				const std::string whole = of == std::string::npos ? std::string() : said.substr(of + 4);
				const double total = std::atof(begins(whole, "about ") ? whole.c_str() + 6 : whole.c_str());
				return of == std::string::npos || total <= 0.0 ? std::atof(said.c_str()) / 100.0 : std::atof(said.c_str()) / total;
			}
			const std::optional<ItemView> v = item(id);
			return !v ? value : begins(g.what, "valve:") ? v->valve : begins(g.what, "collar:") ? v->air : begins(g.what, "nm:") ? v->nm : begins(g.what, "scan:") ? v->scan.mm : v->cap;
		};
		// (Stage 1091) the step's asks all met on the way, its lab's wait begun: a person stops there (a further press is
		// refused, "Not now: wait for the lab"), as the pointer's one drag ends on its value
		const auto met = [&] { return done() || (ui->tutorial() != nullptr && ui->tutorial()->waiting()); };
		double was = now();
		// (Stage 572) a setting said rounded (whole millilitres by a vessel's marks) can say the same after a press that moved it:
		// the slider's end is three presses in a row that say nothing new
		int same = 0;
		for (int n = 0; n < 400 && std::fabs(was - value) > 1e-12 && !met(); ++n) {
			press(was < value ? Ui::KeyRight : Ui::KeyLeft);
			const double is = now();
			if (std::getenv("CHEM_KEYS_TRACE") != nullptr) {
				std::fprintf(stderr, "keys: slider %s: %g -> %g (focus %s)\n", g.what.c_str(), was, is, ui->focused().c_str());
			}
			same = is == was ? same + 1 : 0;
			if (same > 0 && same < 3) {
				continue;
			}
			if (is == was || (is - value) * (was - value) <= 0.0) {
				if (std::fabs(is - value) > std::fabs(was - value) && !met()) {
					press(is < value ? Ui::KeyRight : Ui::KeyLeft); // (past it: back to the nearer stop)
				}
				break;
			}
			was = is;
		}
		return true;
	}
	if (g.drag && begins(g.what, "plunger:") && begins(g.to, "plunger:")) {
		// (Stage 278) a plunger by its arrows, a graduation a press, held where the keys leave it
		const std::string id = g.what.substr(8);
		const double ml = std::atof(g.to.c_str() + g.to.find('@') + 1);
		if (!reach(g.what, why)) {
			return false;
		}
		for (int n = 0; n < 400; ++n) {
			const std::optional<ItemView> v = item(id);
			if (!v || std::fabs(v->plunger_ml - ml) < 0.5 || done()) {
				break;
			}
			press(v->plunger_ml < ml ? Ui::KeyRight : Ui::KeyLeft);
		}
		frames(120); // what crosses its nozzle takes its time
		press(Ui::KeyEscape); // and the hand let go: the focus back to its square
		if (ui->focused() == g.what) {
			press(Ui::KeyTab);
		}
		return true;
	}
	if (!g.drag && begins(g.what, "tubing-point:")) {
		// (Stage 97) a point of glass tubing being laid: the bench's square it lies in, then the fine point the arrows move
		// (a quarter of a square a press) to it, across and then up, until a press more would pass it; Enter lays it
		std::string square;
		if (!square_of(g.what, square, why) || !reach(square, why)) {
			return false;
		}
		const std::string named = g.what.substr(13);
		const double want[2] = { std::atof(named.c_str()), std::atof(named.c_str() + named.find(',') + 1) };
		const auto point = [&](int axis) {
			const std::string m = ui->focus_means();
			if (!begins(m, "tubing-point:")) {
				return want[axis] + 1e9; // (no fine point yet)
			}
			const std::string at = m.substr(13);
			return axis == 0 ? std::atof(at.c_str()) : std::atof(at.c_str() + at.find(',') + 1);
		};
		for (int axis = 0; axis < 2; ++axis) {
			if (point(axis) > want[axis] + 1e8) {
				press(axis == 0 ? Ui::KeyLeft : Ui::KeyUp); // (the fine point begun, from the square's middle)
			}
			for (int n = 0; n < 200; ++n) {
				const double was = point(axis);
				const bool more = was < want[axis];
				press(axis == 0 ? (more ? Ui::KeyRight : Ui::KeyLeft) : (more ? Ui::KeyUp : Ui::KeyDown));
				const double is = point(axis);
				if ((is - want[axis]) * (was - want[axis]) <= 0.0 || is == was) {
					if (std::fabs(is - want[axis]) > std::fabs(was - want[axis])) {
						press(axis == 0 ? (more ? Ui::KeyLeft : Ui::KeyRight) : (more ? Ui::KeyDown : Ui::KeyUp)); // (past it: back)
					}
					break;
				}
			}
		}
		press(Ui::KeyEnter);
		return true;
	}
	if (!reach(g.what, why)) {
		return false;
	}
	const std::vector<a11y::Element> tree = ui->elements(); // (held: the element points into it)
	if (const a11y::Element *e = element_named(tree, g.what); !g.drag && e != nullptr && e->role == a11y::Role::TextField) {
		return true; // a field: come to by Tab, it is focused as a click focuses it (Enter in it would be its "set")
	}
	press(Ui::KeyEnter);
	if (!g.drag) {
		if (begins(g.what, "item:")) {
			press(Ui::KeyEnter); // an item taken up is put down where it was: chosen
		}
		return true;
	}
	std::string to = g.to;
	if (begins(to, "item:") && to.find('@') != std::string::npos && !square_of(to, to, why)) {
		return false; // (a point on an item, "item:lamp@0.5,0.35": the bench's square it lies in)
	}
	if (begins(to, "depth:")) {
		// (Stage 508) a pipette's tip at a height in a vessel: over the vessel, then . and , a millimetre a press
		if (!reach("item:" + owner_of(to), why)) {
			return false;
		}
		const double mm = std::atof(to.c_str() + to.rfind(':') + 1);
		press(Ui::KeyText, ',');
		for (int n = 0; n < 400; ++n) {
			const std::string tip = ui->focus_means();
			if (!begins(tip, "depth:")) {
				why = "keys: no tip to lower: " + to + where();
				return false;
			}
			const double now = std::atof(tip.c_str() + tip.rfind(':') + 1);
			if (std::fabs(now - mm) < 0.5) {
				break;
			}
			press(Ui::KeyText, now < mm ? '.' : ',');
		}
	} else if (!reach(to, why)) {
		return false;
	}
	if (std::getenv("CHEM_KEYS_TRACE") != nullptr) {
		std::fprintf(stderr, "keys: drop %s on %s (focus %s) message '%s'\n", g.what.c_str(), to.c_str(), ui->focused().c_str(), ui->message().c_str());
	}
	const bool onto = begins(g.what, "item:") && (g.button == TutorialGesture::Unnamed ? carried_onto_vessel(g.what.substr(g.what.find(':') + 1), g.to) : g.button == TutorialGesture::Right);
	press(onto ? Ui::KeyMenu : Ui::KeyEnter); // onto a vessel it pours into: the menu
	return true;
}

bool Pupil::drawn(const std::string &text) {
	return ui->draw().text.find(text) != std::string::npos;
}

// ------------------------------------------------------------- the whole run

// The lab waited on a third of a second's frame at a time (Stage 68: the screen's view taken once a frame; Stage 117:
// at 60x, twenty seconds of the clock, how soon a free run sees a step's end and plays the next)
bool follow_through(Pupil &p, double wait_s, std::string &why, int *played, const std::function<void(int step, const std::string &title)> &passed,
		const std::function<void(const Lab &lab, int step, const std::string &title, int what)> &on_wait) {
	const double frame = 1.0 / 3.0;
	const int steps = p.tutorial().steps;
	int made = 0;
	while (p.tutorial().state == TutorialView::Running && p.tutorial().step < steps) {
		const int step = p.tutorial().step;
		const std::string title = p.tutorial().title;
		const bool made_already = p.mid; // (Stage 299) from a point in this step's wait: its gestures made
		p.mid = false;
		const std::vector<TutorialGesture> gestures = made_already ? std::vector<TutorialGesture>() : p.ui->tutorial()->gestures();
		for (const TutorialGesture &g : gestures) {
			if (!p.play(g, why)) {
				return false;
			}
			if (!p.ui->message().empty()) {
				why = "step " + std::to_string(step + 1) + ": " + p.ui->message();
				return false;
			}
		}
		made += static_cast<int>(gestures.size());
		if (played != nullptr) {
			*played = made;
		}
		if (on_wait) { // (Stage 399) where pace samples: the step's gestures made, then each frame of its wait
			on_wait(p.ui->lab(), step, title, static_cast<int>(made_already ? VerifyOptions::Wait::Resumed : VerifyOptions::Wait::Start));
			p.after_frame = [&] { on_wait(p.ui->lab(), step, title, static_cast<int>(VerifyOptions::Wait::Frame)); };
		}
		const bool waited = p.watch([&] { return p.tutorial().step != step || p.tutorial().state != TutorialView::Running; }, wait_s, frame, why);
		p.after_frame = nullptr;
		if (!waited) {
			return false;
		}
		if (p.ended) {
			return true; // (Stage 299) a part's end, in this step's wait
		}
		if (p.tutorial().state == TutorialView::Failed) {
			why = "step " + std::to_string(step + 1) + " (" + p.tutorial().title + "): " + p.tutorial().failure;
			return false;
		}
		if (passed) {
			passed(step, title);
		}
		if (step == p.last_step) {
			return true; // (Stage 299) a part's end
		}
	}
	return true;
}

std::string Pupil::point(bool in_wait) const {
	return nlohmann::json{ { "format", "chem-verify-point/1" }, { "resume", ui->resume_point() }, { "frame", ui->frame_debt() }, { "screen_s", screen_s }, { "digest", ui->lab().digest() },
		{ "mid", in_wait } }
			.dump();
}

bool Pupil::from_point(std::string_view text, std::string &why) {
	try {
		const nlohmann::json j = nlohmann::json::parse(text);
		if (j.value("format", "") != "chem-verify-point/1") {
			why = "not a verify point (chem-verify-point/1)";
			return false;
		}
		if (!ui->resume(j.at("resume").get<std::string>(), why) || !ui->set_frame_debt(j.at("frame").get<std::string>(), why)) {
			return false;
		}
		screen_s = j.at("screen_s").get<double>();
		mid = j.value("mid", false);
		return true;
	} catch (const std::exception &e) {
		why = std::string("a verify point: ") + e.what();
		return false;
	}
}

bool play_as_person(Pupil &p, double wait_s, std::string &why, int *played, const std::function<void(int step, const std::string &title)> &passed) {
	const int steps = p.tutorial().steps;
	int made = 0;
	while (p.tutorial().state == TutorialView::Running && p.tutorial().step < steps) {
		const int step = p.tutorial().step;
		const std::string title = p.tutorial().title;
		const std::string at = "step " + std::to_string(step + 1) + " (" + title + ")";
		for (const TutorialGesture &g : std::vector<TutorialGesture>(p.ui->tutorial()->gestures())) {
			if (!p.person(g, why)) {
				return false;
			}
			if (played != nullptr) {
				*played = ++made;
			}
			const std::string gesture = std::string(g.drag ? "drag " : "click ") + g.what + (g.drag ? " to " + g.to : std::string());
			if (p.ui->lab().failed() || !p.ui->message().empty()) {
				why = at + ", " + gesture + ": " + p.ui->message();
				return false;
			}
			if (p.tutorial().state != TutorialView::Running) {
				break;
			}
		}
		const int64_t limit = p.wait_until(wait_s); // (Stage 117: by the clock)
		while (p.tutorial().step == step && p.tutorial().state == TutorialView::Running) {
			if (p.stop != nullptr && p.stop->load()) {
				why = "stopped"; // (Stage 237)
				return false;
			}
			if (p.ui->lab().ticks() >= limit) {
				why = "waited too long on " + at + p.open_checks(); // (Stage 605: which of its checks)
				return false;
			}
			p.frame(0.75);
			if (!p.resume(why)) {
				return false;
			}
			const int64_t before = p.ui->lab().step();
			p.frame(0.5);
			if (p.ui->lab().failed()) {
				why = at + ": " + p.ui->message();
				return false;
			}
			if (p.ui->lab().step() == before && p.tutorial().step == step) {
				why = at + ": the clock stands, waiting for a gesture its gestures did not make; " + p.ui->message();
				return false;
			}
		}
		if (p.tutorial().state == TutorialView::Failed) {
			why = at + ": " + p.tutorial().failure;
			return false;
		}
		if (passed) {
			passed(step, title);
		}
	}
	return true;
}

// (Stage 566) the clock set by keys to a speed, as its slider's
bool clock_to(Pupil &p, double speed, std::string &why) {
	TutorialGesture g;
	char what[32];
	std::snprintf(what, sizeof what, "speed:%g", speed);
	g.what = what;
	return p.keys(g, why);
}

bool play_by_keys(Pupil &p, double wait_s, std::string &why, int *played, const std::function<void(int step, const std::string &title)> &passed) {
	const int steps = p.tutorial().steps;
	int made = 0;
	while (p.tutorial().state == TutorialView::Running && p.tutorial().step < steps) {
		const int step = p.tutorial().step;
		const std::string title = p.tutorial().title;
		const std::string at = "step " + std::to_string(step + 1) + " (" + title + ")";
		for (const TutorialGesture &g : std::vector<TutorialGesture>(p.ui->tutorial()->gestures())) {
			if (!p.keys(g, why)) {
				return false;
			}
			if (p.ui->pointer_presses() != 0) {
				why = at + ": a pointer pressed in the keys way"; // (its self-test's)
				return false;
			}
			if (played != nullptr) {
				*played = ++made;
			}
			const std::string gesture = !g.type.empty() ? "type \"" + g.type + "\"" : std::string(g.drag ? "drag " : "click ") + g.what + (g.drag ? " to " + g.to : std::string());
			if (p.ui->lab().failed() || !p.ui->message().empty()) {
				why = at + ", keys for " + gesture + ": " + p.ui->message();
				return false;
			}
			if (p.tutorial().state != TutorialView::Running) {
				break;
			}
		}
		const int64_t limit = p.wait_until(wait_s);
		// (Stage 566) a long wait's clock sped up by keys, as a person's is, and set back after it: past a minute of the
		// lab's to 10x, past five to 60x
		constexpr double LONG_WAITS[][2] = { { 60.0, 10.0 }, { 300.0, 60.0 } }; // (s, the speed)
		const double speed = p.ui->speed();
		const int64_t began = p.ui->lab().ticks();
		bool sped = false;
		while (p.tutorial().step == step && p.tutorial().state == TutorialView::Running) {
			if (p.stop != nullptr && p.stop->load()) {
				why = "stopped";
				return false;
			}
			if (p.ui->lab().ticks() >= limit) {
				why = "waited too long on " + at + p.open_checks(); // (Stage 605: which of its checks)
				return false;
			}
			double faster = p.ui->speed();
			for (const auto &[seconds, at_least] : LONG_WAITS) {
				faster = p.ui->lab().ticks() - began >= static_cast<int64_t>(seconds * TICKS_PER_SECOND) ? std::max(faster, at_least) : faster;
			}
			if (faster > p.ui->speed() && !p.ui->paused()) {
				const double was = p.ui->speed();
				if (!clock_to(p, faster, why)) {
					return false;
				}
				sped = sped || p.ui->speed() != was;
				if (p.ui->speed() != was) {
					continue; // (no faster than the file allows: on at what it has)
				}
			}
			p.frame(0.75);
			if (std::getenv("CHEM_KEYS_TRACE") != nullptr) {
				std::fprintf(stderr, "keys: waiting on %s: %lld ticks, step %lld, speed %g, paused %d%s\n", at.c_str(), static_cast<long long>(p.ui->lab().ticks()), static_cast<long long>(p.ui->lab().step()), p.ui->speed(), p.ui->paused() ? 1 : 0, p.open_checks().c_str());
			}
			if (p.ui->paused()) { // a paused clock (a timer fired) played on, by keys
				if (!p.reach("pause", why)) {
					return false;
				}
				p.press(Ui::KeyEnter);
			}
			const int64_t before = p.ui->lab().step();
			p.frame(0.5);
			if (p.ui->lab().failed()) {
				why = at + ": " + p.ui->message();
				return false;
			}
			if (p.ui->lab().step() == before && p.tutorial().step == step) {
				why = at + ": the clock stands, waiting for a gesture its gestures did not make; " + p.ui->message();
				return false;
			}
		}
		if (sped && p.tutorial().state == TutorialView::Running && !clock_to(p, speed, why)) {
			return false;
		}
		if (p.tutorial().state == TutorialView::Failed) {
			why = at + ": " + p.tutorial().failure;
			return false;
		}
		if (passed) {
			passed(step, title);
		}
	}
	return true;
}

// ------------------------------------------------------------- verified

const char *verify_mode_name(VerifyMode mode) {
	switch (mode) {
	case VerifyMode::Strict: return "strict";
	case VerifyMode::Person: return "person";
	case VerifyMode::Free: return "free";
	case VerifyMode::Keys: return "keys";
	}
	return "";
}

namespace {

// an entry's file: a path read by `read`, or inlined (as a host hands a screen the catalogue)
std::optional<std::string> file_of(const nlohmann::json &e, const char *key, const std::function<std::optional<std::string>(const std::string &path)> &read) {
	if (!e.is_object() || !e.contains(key)) {
		return std::nullopt;
	}
	const nlohmann::json &f = e.at(key);
	if (f.is_string()) {
		return read ? read(f.get<std::string>()) : std::nullopt;
	}
	return f.is_object() ? std::optional<std::string>(f.dump()) : std::nullopt;
}

std::string named(const nlohmann::json &e, const char *key) {
	return e.is_object() && e.contains(key) && e.at(key).is_string() ? e.at(key).get<std::string>() : std::string("(inlined)");
}

std::string number(double v) {
	char text[32];
	std::snprintf(text, sizeof text, "%.4g", v);
	return text;
}

// what a run's end must hold: the tutorial complete, the totals conserved, each of the report's truths worked out;
// (Stage 203) each answer worked out from the notebook and the truth within its tolerance of it, a single choice's one
// holding. `warnings`: a tolerance tighter than the readings support.
std::string ended_well(const Pupil &p, std::vector<std::string> &warnings) {
	if (p.tutorial().state != TutorialView::Complete) {
		return "the tutorial did not end";
	}
	const LabView view = p.ui->lab().view();
	if (!view.conserved) {
		return "the totals are not what they were at the start";
	}
	for (const TutorialReport &r : p.ui->tutorial()->report()) {
		std::vector<std::string> truths;
		if (r.choices.empty()) {
			truths.push_back(r.truth);
		}
		for (const TutorialChoice &c : r.choices) {
			truths.push_back(c.truth);
		}
		int holding = 0;
		double truth = 0.0;
		for (const std::string &t : truths) {
			double value = 0.0;
			std::string why;
			if (!evaluate(t, view, value, why) || !std::isfinite(value)) {
				return "the report's \"" + r.label + "\": its truth " + t + " is not worked out at the end" + (why.empty() ? std::string() : ": " + why);
			}
			holding += value > 0.0 ? 1 : 0;
			truth = value;
		}
		if (r.single && !r.choices.empty() && holding != 1) {
			return "the report's \"" + r.label + "\": " + std::to_string(holding) + " of its choices hold at the end (one only should)";
		}
		if (!r.choices.empty() || r.answer.empty()) {
			continue;
		}
		double answer = 0.0;
		std::string why;
		std::vector<size_t> read;
		if (!evaluate(r.answer, view, answer, why, &read)) {
			return "the report's \"" + r.label + "\": its answer " + r.answer + " is not worked out from the notebook: " + why;
		}
		const double allowed = r.relative ? r.tolerance * std::fabs(truth) : r.tolerance;
		if (!(std::fabs(answer - truth) <= allowed)) {
			return "the report's \"" + r.label + "\": the notebook's answer " + number(answer) + " is off its truth " + number(truth) + " by " + number(answer - truth) +
					" (its tolerance " + number(allowed) + ")";
		}
		// the tolerance against the readings: each entry read nudged by half its instrument's resolution
		std::sort(read.begin(), read.end());
		read.erase(std::unique(read.begin(), read.end()), read.end());
		LabView nudged = view;
		double spread = 0.0;
		for (const size_t i : read) {
			const NoteEntry &e = view.notebook[i];
			const std::optional<Stated> st = e.instrument ? stated(view, e.quantity, e.value) : std::nullopt; // (the truth's: exact)
			if (!st || !(st->resolution > 0.0)) {
				continue;
			}
			nudged.notebook[i].value = e.value + 0.5 * st->resolution;
			double moved = answer;
			std::string no;
			if (evaluate(r.answer, nudged, moved, no)) {
				spread += std::fabs(moved - answer);
			}
			nudged.notebook[i].value = e.value;
		}
		if (spread > allowed) {
			warnings.push_back("the report's \"" + r.label + "\": its tolerance " + number(allowed) + " is tighter than its readings support (" + number(spread) + ")");
		}
	}
	return {};
}

VerifyRun run_in(VerifyMode mode, const std::string &bench, const std::string &tutorial, const VerifyOptions &options, const std::string &id = {}) {
	VerifyRun run;
	run.mode = mode;
	if (options.stop != nullptr && options.stop->load()) {
		run.why = "stopped"; // (Stage 237) none starts after a stop
		return run;
	}
	std::unique_ptr<Pupil> p = Pupil::open(bench, tutorial, mode != VerifyMode::Free, run.why);
	if (p == nullptr) {
		return run;
	}
	p->stop = options.stop;
	const int steps = p->tutorial().steps;
	if (mode == VerifyMode::Strict && !options.from.empty()) { // (Stage 299) a part, from a point
		std::string point = options.from;
		try {
			const nlohmann::json j = nlohmann::json::parse(options.from);
			run.first_line = j.value("lines", 0);
			if (j.contains("point")) {
				point = j.at("point").dump();
			}
		} catch (const std::exception &e) {
			run.why = std::string("a verify point: ") + e.what();
			return run;
		}
		if (!p->from_point(point, run.why)) {
			return run;
		}
		run.part = true;
	}
	if (mode == VerifyMode::Strict && options.last_step >= 0) {
		p->last_step = options.last_step;
		run.part = true;
	}
	const auto own_take = options.take_at_of.find(id); // (Stage 462)
	const std::vector<VerifyOptions::At> &take_at = own_take != options.take_at_of.end() ? own_take->second : options.take_at;
	std::vector<bool> taken(take_at.size(), false);
	// (Stage 316) the record's lines so far: a line a step passed, but none for a step its tutorial passed together with
	// the one before it (its wait met as that one's ended: no frame of its own), so not the steps' count
	int lines = run.first_line;
	if (mode == VerifyMode::Strict && options.end_at.step >= 0) {
		run.part = true;
		if (!options.end_at.mid) {
			p->last_step = options.end_at.step;
		}
	}
	// (Stage 299) where the run stands at each frame of a wait: told, a point taken, a part ended
	const auto stands = [&](const VerifyOptions::At &at) {
		if (options.on_at) {
			options.on_at(id, at);
		}
		for (size_t k = 0; k < take_at.size(); ++k) {
			if (!taken[k] && take_at[k] == at) {
				taken[k] = true;
				if (options.on_point) {
					options.on_point(id, at.step, at.mid ? lines : lines + 1, p->point(at.mid));
				}
			}
		}
	};
	if (mode == VerifyMode::Strict && (options.on_at || !take_at.empty() || (options.end_at.step >= 0 && options.end_at.mid))) {
		p->at_wait = [&]() {
			const VerifyOptions::At at{ p->tutorial().step, p->ui->lab().ticks(), true };
			stands(at);
			if (options.end_at.mid && options.end_at == at) {
				run.end_digest = p->ui->lab().digest();
				return true;
			}
			return false;
		};
	}
	// (Stage 204) the golden record: after each step, its digest and what instruments read
	const bool recording = options.record && mode == VerifyMode::Strict;
	const auto passed = [&](int step, const std::string &title) {
		if (options.progress) {
			options.progress(std::string(verify_mode_name(mode)) + ": step " + std::to_string(step + 1) + " of " + std::to_string(steps) + " passed"); // (Stage 237)
		}
		if (mode == VerifyMode::Strict && options.end_at.step == step && !options.end_at.mid) {
			run.end_digest = p->ui->lab().digest(); // (Stage 299) a part's end, a step's
		}
		if (mode == VerifyMode::Strict && (options.on_at || !take_at.empty())) {
			stands(VerifyOptions::At{ step, p->ui->lab().ticks(), false }); // (Stage 299)
		} else if (options.on_point && mode == VerifyMode::Strict) { // (Stage 299: every step's point)
			options.on_point(id, step, lines + 1, p->point()); // (the record's lines so far, this step's passing with them)
		}
		++lines;
		if (!recording) {
			return;
		}
		const int i = run.first_line + static_cast<int>(run.digests.size());
		const std::string what = "step " + std::to_string(step + 1) + ": " + title;
		const nlohmann::json line = { { "i", i }, { "do", what }, { "step", p->ui->lab().step() }, { "digest", p->ui->lab().digest() } };
		run.digests.push_back(line.dump());
		run.readings.push_back(record_line(i, what, record_readings_json(record_readings(p->ui->lab().view()))));
	};
	if (options.progress) {
		options.progress(std::string(verify_mode_name(mode)) + ": playing");
	}
	std::function<void(const Lab &, int, const std::string &, int)> strict_waits; // (Stage 399)
	if (mode == VerifyMode::Strict && options.on_wait) {
		strict_waits = [&options](const Lab &lab, int step, const std::string &title, int what) { options.on_wait(lab, step, title, static_cast<VerifyOptions::Wait>(what)); };
	}
	const bool played = mode == VerifyMode::Person ? play_as_person(*p, options.wait_s, run.why, &run.gestures, passed)
			: mode == VerifyMode::Keys			   ? play_by_keys(*p, options.wait_s, run.why, &run.gestures, passed)
												   : follow_through(*p, options.wait_s, run.why, &run.gestures, passed, strict_waits);
	run.seconds = seconds_of_ticks(p->ui->lab().ticks());
	run.screen_s = p->screen_s; // (Stage 229)
	run.reading_s = reading_seconds(tutorial);
	const bool whole = !p->ended && (!run.part || p->tutorial().state != TutorialView::Running || p->tutorial().step >= steps); // (Stage 299: a part ends short of it)
	if (played && whole) {
		run.why = ended_well(*p, run.warnings);
	}
	if (recording && played && whole && run.why.empty()) {
		// the report: each truth and answer, read to its tolerance (a move within it leaves a student's verdict as it was)
		const LabView view = p->ui->lab().view();
		ConvergeReadings report;
		for (const TutorialReport &r : p->ui->tutorial()->report()) {
			const auto add = [&](const std::string &name, const std::string &expression, double resolution, bool relative) {
				double value = 0.0;
				std::string no;
				if (!expression.empty() && evaluate(expression, view, value, no)) {
					report[name] = ConvergeReading{ value, resolution, relative };
				}
			};
			if (r.choices.empty()) {
				add("report: " + r.label + " truth", r.truth, r.tolerance, r.relative);
				add("report: " + r.label + " answer", r.answer, r.tolerance, r.relative);
			}
			for (const TutorialChoice &c : r.choices) {
				add("report: " + r.label + " " + c.label, c.truth, 1.0, false); // (above 0 it holds: a whole one moves it)
			}
		}
		const int i = run.first_line + static_cast<int>(run.digests.size());
		run.digests.push_back(nlohmann::json{ { "i", i }, { "do", "the report" }, { "step", p->ui->lab().step() }, { "digest", p->ui->lab().digest() } }.dump());
		run.readings.push_back(record_line(i, "the report", record_readings_json(report)));
	}
	run.ok = played && run.why.empty();
	if (options.keep_end && mode == VerifyMode::Strict && played) {
		run.end = p->ui->lab().copy(); // (Stage 240)
	}
	return run;
}

// (Stage 203) the lints a bench and its tutorial are held to before playing: a vessel that holds something on a bench
// read by instruments has a label; every item a gesture names is on the bench, or made by a gesture before it (a part
// from the drawer: its kind and a count)
void lint(const nlohmann::json &bench, const nlohmann::json &tutorial, std::vector<std::string> &problems) {
	using json = nlohmann::json;
	std::vector<std::string> ids;
	for (const json &i : bench.value("items", json::array())) {
		const std::string id = i.value("id", "");
		ids.push_back(id);
		const bool holds = i.contains("contents") || i.contains("one_of") || i.contains("layers") || i.contains("sides");
		if (bench.value("readings", "truth") == "instruments" && i.value("kind", "vessel") == "vessel" && holds && i.value("label", "").empty()) {
			problems.push_back("item \"" + id + "\" holds something on a bench read by instruments, and has no label (its readout shows the label, not what it holds)");
		}
	}
	static const char *const naming[] = { "item", "blank", "cap", "cell", "clip", "collar", "divider", "flame", "light", "lock", "nm", "outlet", "plunger", "probe", "pump", "record",
		"screw", "snuff", "stir", "tare", "valve", "volts", "port", "sense", "jack" };
	std::map<std::string, int> drawn; // parts made from the drawer, by kind
	const auto named = [&](const std::string &target, size_t step) {
		const size_t colon = target.find(':');
		if (colon == std::string::npos) {
			return;
		}
		const std::string prefix = target.substr(0, colon);
		if (prefix == "drawer") {
			++drawn[target.substr(colon + 1)];
			return;
		}
		if (std::none_of(std::begin(naming), std::end(naming), [&](const char *n) { return prefix == n; })) {
			return;
		}
		const std::string rest = target.substr(colon + 1);
		const std::string id = rest.substr(0, rest.find_first_of(prefix == "jack" ? ":@." : ":@"));
		if (std::find(ids.begin(), ids.end(), id) != ids.end()) {
			return;
		}
		for (const auto &[kind, count] : drawn) {
			const std::string tail = id.size() > kind.size() && id.compare(0, kind.size(), kind) == 0 ? id.substr(kind.size()) : std::string();
			if (!tail.empty() && tail.size() < 6 && std::all_of(tail.begin(), tail.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); }) && std::stoi(tail) <= count) {
				return;
			}
		}
		problems.push_back("step " + std::to_string(step + 1) + ": the gesture \"" + target + "\" names \"" + id + "\", not on the bench");
	};
	const json steps = tutorial.value("steps", json::array());
	for (size_t k = 0; k < steps.size(); ++k) {
		const json play = steps[k].value("play", json::array());
		for (const json &g : play.is_array() ? play : json::array()) {
			if (g.contains("click") && g.at("click").is_string()) {
				named(g.at("click").get<std::string>(), k);
			}
			if (g.contains("drag") && g.at("drag").is_array()) {
				for (const json &t : g.at("drag")) {
					if (t.is_string()) {
						named(t.get<std::string>(), k);
					}
				}
			}
		}
	}
}

// (Stage 203) a bench's unknowns: each content's amount given as a range [lo, hi] (an item's contents, layers, sides),
// each item's one_of
struct Unknown {
	nlohmann::json::json_pointer at; // the range's array, or the item
	bool list = false;
	size_t entries = 0;
	double lo = 0.0, hi = 0.0;
	std::string name;
};

std::vector<Unknown> unknowns_of(const nlohmann::json &bench) {
	using json = nlohmann::json;
	std::vector<Unknown> out;
	const auto contents = [&](const json &c, const json::json_pointer &at, const std::string &id) {
		if (!c.is_object()) {
			return;
		}
		for (const auto &[species, amount] : c.items()) {
			for (const char *unit : { "mol", "g" }) {
				if (amount.is_object() && amount.contains(unit) && amount.at(unit).is_array() && amount.at(unit).size() == 2) {
					Unknown u;
					u.at = at / species / unit;
					u.lo = amount.at(unit).at(0).get<double>();
					u.hi = amount.at(unit).at(1).get<double>();
					u.name = id + "." + species + "." + unit;
					out.push_back(u);
				}
			}
		}
	};
	const json items = bench.value("items", json::array());
	for (size_t k = 0; k < items.size(); ++k) {
		const json &i = items[k];
		const json::json_pointer at = json::json_pointer("/items") / k;
		const std::string id = i.value("id", "");
		if (i.contains("contents")) {
			contents(i.at("contents"), at / "contents", id);
		}
		if (i.contains("layers") && i.at("layers").is_array()) {
			for (size_t l = 0; l < i.at("layers").size(); ++l) {
				contents(i.at("layers")[l], at / "layers" / l, id);
			}
		}
		if (i.contains("sides") && i.at("sides").is_object()) {
			for (const char *side : { "left", "right" }) {
				if (i.at("sides").contains(side) && i.at("sides").at(side).is_array()) {
					for (size_t l = 0; l < i.at("sides").at(side).size(); ++l) {
						contents(i.at("sides").at(side)[l], at / "sides" / side / l, id);
					}
				}
			}
		}
		if (i.contains("one_of") && i.at("one_of").is_array() && !i.at("one_of").empty()) {
			Unknown u;
			u.at = at;
			u.list = true;
			u.entries = i.at("one_of").size();
			u.name = id;
			out.push_back(u);
		}
	}
	return out;
}

// an unknown pinned: a range to `value`, a list to its entry `entry`
void pin(nlohmann::json &bench, const Unknown &u, double value, size_t entry) {
	if (u.list) {
		nlohmann::json &item = bench.at(u.at);
		nlohmann::json chosen = item.at("one_of").at(entry);
		item.erase("one_of");
		item["contents"] = std::move(chosen);
	} else {
		bench.at(u.at) = value;
	}
}

// (Stage 203) the sweep: each unknown at each of its points, the others at their middle or first entry, played strict
std::vector<VerifyRun> swept(const std::string &bench_text, const std::string &tutorial, const VerifyOptions &options) {
	std::vector<VerifyRun> runs;
	nlohmann::json bench;
	try {
		bench = nlohmann::json::parse(bench_text, nullptr, true, true);
	} catch (const std::exception &) {
		return runs;
	}
	const std::vector<Unknown> unknowns = unknowns_of(bench);
	for (size_t k = 0; k < unknowns.size(); ++k) {
		const Unknown &u = unknowns[k];
		const size_t points = u.list ? u.entries : 3;
		for (size_t point = 0; point < points; ++point) {
			nlohmann::json b = bench;
			for (size_t other = 0; other < unknowns.size(); ++other) {
				if (other != k) {
					pin(b, unknowns[other], 0.5 * (unknowns[other].lo + unknowns[other].hi), 0);
				}
			}
			const double value = point == 0 ? u.lo : point == 1 ? 0.5 * (u.lo + u.hi) : u.hi;
			pin(b, u, value, point);
			VerifyRun r = run_in(VerifyMode::Strict, b.dump(), tutorial, options);
			r.point = u.list ? u.name + " as its entry " + std::to_string(point + 1) + " of " + std::to_string(points)
							 : u.name + (point == 0 ? " at its low end " : point == 1 ? " at its middle " : " at its high end ") + number(value);
			runs.push_back(std::move(r));
		}
	}
	return runs;
}

} // namespace

bool verify(std::string_view catalogue_json, const std::function<std::optional<std::string>(const std::string &path)> &read, const std::vector<std::string> &ids,
		const VerifyOptions &options, std::vector<Verified> &out, std::string &why) {
	using json = nlohmann::json;
	out.clear();
	json catalogue;
	try {
		catalogue = json::parse(catalogue_json, nullptr, true, true);
	} catch (const std::exception &e) {
		why = std::string("the catalogue is not JSON: ") + e.what();
		return false;
	}
	if (!catalogue.is_object() || catalogue.value("format", "") != "chem-experiments/1" || !catalogue.contains("experiments") || !catalogue.at("experiments").is_array()) {
		why = "the catalogue is not a \"chem-experiments/1\"";
		return false;
	}
	for (const std::string &id : ids) {
		bool found = false;
		for (const json &e : catalogue.at("experiments")) {
			found = found || (e.is_object() && e.value("id", "") == id);
		}
		if (!found) {
			why = "the catalogue has no experiment \"" + id + "\"";
			return false;
		}
	}
	// (Stage 772) with ids given, those entries alone, and none of the trust page's files: a replay reads what it plays,
	// so its result is kept while another experiment changes; the whole catalogue is chem_tool_verify's (--static)
	const std::function<std::optional<std::string>(const std::string &)> &every = read;
	std::function<std::optional<std::string>(const std::string &)> read_own = read;
	std::string own_json;
	// (Stage 865) a bench to open the screen on: the first of the entries played, or, where none of them has one (a scene
	// of the optics alone: prism, tubes), the whole catalogue's first
	const auto first_bench = [&read](const json &entries) -> std::optional<std::string> {
		for (const json &e : entries) {
			if (e.is_object() && e.contains("bench") && !e.at("bench").is_null()) {
				return file_of(e, "bench", read);
			}
		}
		return std::nullopt;
	};
	const json whole = catalogue.at("experiments");
	if (!ids.empty()) {
		json own = json::array();
		for (const json &e : catalogue.at("experiments")) {
			if (std::find(ids.begin(), ids.end(), e.is_object() ? e.value("id", "") : std::string()) != ids.end()) {
				own.push_back(e);
			}
		}
		catalogue["experiments"] = std::move(own);
		own_json = catalogue.dump();
		read_own = [&every](const std::string &path) -> std::optional<std::string> {
			static constexpr std::string_view TRUST[] = { "simplifications.json", "sources.json", "instruments.json", "times.json", "shares.json" };
			return every && std::find(std::begin(TRUST), std::end(TRUST), path) == std::end(TRUST) ? every(path) : std::nullopt;
		};
	}
	const std::string_view opened = ids.empty() ? catalogue_json : std::string_view(own_json);
	const json &list = catalogue.at("experiments");
	// the catalogue opened whole, as a screen opens it (its own checks: each entry's files opened)
	const bool any = std::any_of(list.begin(), list.end(), [](const json &e) { return e.is_object() && e.contains("bench") && !e.at("bench").is_null(); });
	const std::optional<std::string> first = first_bench(any ? list : whole);
	if (!first) {
		why = "the catalogue names no bench that can be read";
		return false;
	}
	std::unique_ptr<Ui> screen = Ui::open(*first, why);
	if (screen == nullptr || !screen->experiments(opened, why, read_own)) {
		why = "the catalogue: " + why;
		return false;
	}
	for (const json &e : list) {
		const std::string id = e.value("id", "");
		if (!ids.empty() && std::find(ids.begin(), ids.end(), id) == ids.end()) {
			continue;
		}
		Verified v;
		v.id = id;
		const bool has_bench = e.contains("bench") && !e.at("bench").is_null(), has_tutorial = e.contains("tutorial") && !e.at("tutorial").is_null();
		const std::string bench_path = named(e, "bench"), tutorial_path = named(e, "tutorial");
		std::optional<std::string> bench, tutorial;
		if (has_bench) {
			bench = file_of(e, "bench", read);
			if (!bench) {
				v.problems.push_back("the bench " + bench_path + " cannot be read");
			} else if (std::string no; Lab::open(*bench, no) == nullptr) {
				v.problems.push_back("the bench " + bench_path + ": " + no);
			}
		}
		if (has_tutorial) {
			tutorial = file_of(e, "tutorial", read);
			if (!tutorial) {
				v.problems.push_back("the tutorial " + tutorial_path + " cannot be read");
			}
		}
		if (v.problems.empty() && bench) {
			// (Stage 214, GAME_SPEC §13.10) the bench as the screen opens it: the entry's and its tutorial's limits joined
			// into it
			std::string no;
			const std::string joined = entry_bench(e, *bench, tutorial ? *tutorial : std::string(), no);
			if (joined.empty()) {
				v.problems.push_back("its limits: " + no);
			} else {
				bench = joined;
			}
		}
		if (v.problems.empty() && bench && tutorial) {
			try {
				lint(json::parse(*bench, nullptr, true, true), json::parse(*tutorial, nullptr, true, true), v.problems);
			} catch (const std::exception &e) {
				v.problems.push_back(std::string("not JSON: ") + e.what());
			}
		}
		if (v.problems.empty() && bench && tutorial) {
			for (const VerifyMode mode : options.modes) {
				v.runs.push_back(run_in(mode, *bench, *tutorial, options, id));
			}
			if (options.unknowns) {
				for (VerifyRun &r : swept(*bench, *tutorial, options)) {
					v.runs.push_back(std::move(r));
				}
			}
		}
		v.ok = v.problems.empty();
		for (const VerifyRun &r : v.runs) {
			v.ok = v.ok && r.ok;
			for (const std::string &w : r.warnings) {
				if (std::find(v.warnings.begin(), v.warnings.end(), w) == v.warnings.end()) {
					v.warnings.push_back(w);
				}
			}
		}
		out.push_back(std::move(v));
	}
	return true;
}

std::string golden_text(const std::vector<std::string> &lines) {
	std::string out;
	for (const std::string &l : lines) {
		out += l + "\n";
	}
	return out;
}

namespace {
// (Stage 299) lines [first, first + count) of a record's text
std::string lines_of(std::string_view text, int first, size_t count) {
	std::string out;
	int i = 0;
	size_t at = 0;
	while (at < text.size() && out.size() < text.size()) {
		const size_t end = text.find('\n', at);
		const size_t stop = end == std::string_view::npos ? text.size() : end + 1;
		if (i >= first && static_cast<size_t>(i - first) < count) {
			out += text.substr(at, stop - at);
		}
		++i;
		at = stop;
	}
	return out;
}
} // namespace

int golden_compare(const VerifyRun &run, std::string_view whole_digests, std::string_view whole_readings, std::string &report) {
	const std::string part_digests = run.part ? lines_of(whole_digests, run.first_line, run.digests.size()) : std::string();
	const std::string part_readings = run.part ? lines_of(whole_readings, run.first_line, run.readings.size()) : std::string();
	const std::string_view digests = run.part ? std::string_view(part_digests) : whole_digests;
	const std::string_view readings = run.part ? std::string_view(part_readings) : whole_readings;
	const bool same = golden_text(run.digests) == digests;
	if (same && golden_text(run.readings) == readings) {
		report = "the same, digest for digest";
		return 0;
	}
	const RecordDifference d = record_compare(readings, golden_text(run.readings));
	// (Stage 912) the digests this run's and the readings another build's: a merge took the record's two files from two sides
	const std::string stale = same ? "its digests are this run's and its readings another build's (make verify-record): " : "";
	if (!d.comparable) {
		report = stale + "its record is not to be compared with this run's: " + d.why;
		return 1;
	}
	char head[160];
	std::snprintf(head, sizeof head, "%s (%zu readings moved, the most by %.3g of its resolution)\n", d.beyond == 0 ? (same ? "every reading within its resolution of the record's" : "a digest moved, every reading within its resolution of the record's") : "A READING MOVED BEYOND ITS RESOLUTION",
			d.moved.size(), d.worst);
	// (Stage 463) CHEM_RECORD_ROWS=n: n rows of the readings that moved, not the first few (a behaviour change's evidence)
	const char *rows = std::getenv("CHEM_RECORD_ROWS");
	report = stale + head + (rows != nullptr && std::atoi(rows) > 0 ? record_table(d, static_cast<size_t>(std::atoi(rows))) : record_table(d));
	return d.beyond == 0 ? 3 : 1;
}

std::string verified_json(const std::vector<Verified> &verified) {
	using json = nlohmann::json;
	json out = json::object();
	json list = json::array();
	bool ok = true;
	for (const Verified &v : verified) {
		json runs = json::array();
		for (const VerifyRun &r : v.runs) {
			json run = { { "mode", verify_mode_name(r.mode) }, { "ok", r.ok }, { "why", r.why }, { "gestures", r.gestures }, { "seconds", r.seconds }, { "screen_s", r.screen_s }, { "reading_s", r.reading_s } };
			if (!r.point.empty()) {
				run["point"] = r.point;
			}
			runs.push_back(std::move(run));
		}
		list.push_back({ { "id", v.id }, { "ok", v.ok }, { "problems", v.problems }, { "warnings", v.warnings }, { "runs", runs } });
		ok = ok && v.ok;
	}
	out["ok"] = ok;
	out["experiments"] = std::move(list);
	return out.dump();
}

} // namespace lab
