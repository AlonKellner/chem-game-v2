#include "lab/play.hpp"
#include "schema_check.hpp"

#include "lab/glassware.hpp"
#include "lab/verify.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <mutex>
#include <thread>

namespace lab {

namespace {

const ItemView *item_of(const LabView &v, const std::string &id) {
	for (const ItemView &x : v.items) {
		if (x.id == id) {
			return &x;
		}
	}
	return nullptr;
}

} // namespace

bool in_reach(const ItemView &x) {
	return x.place == "bench" || x.place == "on" || x.place == "under" || x.place == "in" || x.place == "circuit";
}

bool paper_drained(const ItemView &f) {
	const glass::Vessel *g = f.kind == "vessel" && !f.glassware.empty() ? glass::find(f.glassware, f.nominal_ml) : nullptr;
	return g != nullptr && g->paper_herzberg_s > 0.0 && !(f.liquid_ml > std::max(g->drained_ml(f.solid_ml), g->holds_ml + f.pores_ml) + g->holds_ml * f.more_papers + 0.1);
}

bool paper_over_funnel(const ItemView &a, const ItemView &b) {
	const glass::Vessel *paper = a.kind == "vessel" && !a.glassware.empty() ? glass::find(a.glassware, a.nominal_ml) : nullptr;
	const glass::Vessel *cone = b.kind == "vessel" && !b.glassware.empty() ? glass::find(b.glassware, b.nominal_ml) : nullptr;
	return paper != nullptr && cone != nullptr && paper->is_paper() && cone->takes_paper() && in_reach(b);
}

bool paper_to_take(const ItemView &f) {
	const glass::Vessel *g = f.kind == "vessel" && !f.glassware.empty() ? glass::find(f.glassware, f.nominal_ml) : nullptr;
	return g != nullptr && g->takes_paper() && f.holds < 0 && !f.clamped && (f.place == "bench" || f.place == "on") && paper_drained(f);
}

bool pours_into(const ItemView &a, const ItemView &b) {
	const glass::Vessel *g = a.kind == "vessel" && !a.glassware.empty() ? glass::find(a.glassware, a.nominal_ml) : nullptr;
	const bool residue = g != nullptr && a.solid_ml > 0.0 && paper_drained(a); // (Stage 59: a funnel's residue, scraped; Stage 773: wet)
	return g != nullptr && (!g->outlet || residue) && b.kind == "vessel" && !b.condenser && in_reach(b) && !paper_over_funnel(a, b); // (an outlet's: a drop, Stage 52; a paper: set in it, Stage 1858)
}

bool carried_onto_vessel(Ui &ui, const std::string &id, const std::string &to) {
	return to.rfind("item:", 0) == 0 && carried_onto_vessel(ui.lab().view(), id, to);
}

bool carried_onto_vessel(const LabView &v, const std::string &id, const std::string &to) {
	if (to.rfind("item:", 0) != 0) {
		return false;
	}
	const ItemView *a = item_of(v, id), *b = item_of(v, to.substr(5));
	return a != nullptr && b != nullptr && pours_into(*a, *b);
}

// (Stage 241) the boxes the cabinet holds past its supplies: the signal parts and the glass tubing
constexpr int DRAWN_BOXES = 7;

// (Stage 241) a name the cabinet may hold out of sight: a supply's (or an item's), a part's box, the tubing's
static bool in_cabinet(std::string_view what) {
	return what.substr(0, 5) == "item:" || what.substr(0, 7) == "drawer:" || what == "tubing:new";
}

// (Stage 679, GAME_SPEC §13.1) the panels behind their booknotes: a name in a shut one is reached by the pointer over its
// booknote, as a hand opens it (`down`: with what is in hand held); one the open panels cover, by the pointer moved off
// them first (an empty place of the top bar: they shut)
static bool behind_booknote(Ui &ui, std::string_view what, bool down) {
	float x = 0.0f, y = 0.0f;
	for (const char *note : { "booknote:supplies", "booknote:storage", "booknote:details", "booknote:clock" }) {
		float bx = 0.0f, by = 0.0f;
		if (ui.locate(note, bx, by)) {
			ui.pointer(bx, by, down);
			ui.hand_rests(BOOKNOTE_REST_S); // (Stage 1326: its panel opens once the hand rests on it)
			if (ui.locate(what, x, y)) {
				return true;
			}
		}
	}
	return false;
}

// (Stage 679) the points a glide from (x, y) goes by to reach a name a hand cannot go straight to: one laid out in a
// panel's space, by the panel's booknote and into the panel beside it (in sight there or scrolled to after); one the open
// panels cover, by an empty place of the top bar (they shut); none where it is in sight from there
std::vector<float> way_by_note(Ui &ui, std::string_view what, float x, float y, bool down) {
	float px = 0.0f, py = 0.0f;
	if (what.empty() || (!ui.place_of(what, px, py) && !(scroll_to(ui, what) && ui.place_of(what, px, py)))) {
		return {}; // (a cabinet's item laid out once its tab is shown and scrolled to)
	}
	if (px >= 3000.0f) {
		const int k = static_cast<int>(px / 4000.0f);
		const char *note = k == 1 ? "booknote:supplies" : k == 2 ? "booknote:storage" : k == 3 ? "booknote:details" : k == 5 ? "booknote:clock" : nullptr;
		float bx = 0.0f, by = 0.0f;
		if (note != nullptr && ui.locate(note, bx, by)) {
			// (into the panel beside it, on the side it opens to: a split screen's details open left of their note mid-screen)
			ui.pointer(bx, by, down);
			ui.hand_rests(BOOKNOTE_REST_S); // (Stage 1326)
			const bool right = !ui.locate(what, px, py) || px > bx;
			ui.pointer(x, y, down);
			if (k == 5) {
				return { bx, by, bx, by + 60.0f }; // (Stage 779: the clock's menu opens under its pill)
			}
			return { bx, by, right ? bx + 90.0f : bx - 90.0f, by };
		}
		return {};
	}
	ui.pointer(x, y, down);
	if (ui.locate(what, px, py)) {
		return {};
	}
	ui.pointer(1450.0f, 32.0f, down);
	return ui.locate(what, px, py) ? std::vector<float>{ 1450.0f, 32.0f } : std::vector<float>{};
}

static bool off_panels(Ui &ui, std::string_view what, bool down) {
	float x = 0.0f, y = 0.0f;
	ui.pointer(1450.0f, 32.0f, down);
	return ui.locate(what, x, y);
}

bool bring_into_sight(Ui &ui, std::string_view what) {
	float x = 0.0f, y = 0.0f;
	(void)scroll_to(ui, what);
	return ui.locate(what, x, y) || behind_booknote(ui, what, false) || off_panels(ui, what, false);
}

bool tap(Ui &ui, const std::string &what, std::string &missed) {
	float x = 0, y = 0;
	if ((what.rfind("valve:", 0) == 0 || what.rfind("collar:", 0) == 0 || what.rfind("stir:", 0) == 0) && !ui.locate(what, x, y) &&
			!behind_booknote(ui, what, false) && !off_panels(ui, what, false)) {
		// an item's controls are shown for the item chosen (Stage 22): it is chosen first (Stage 679: not where the item is
		// chosen already and its controls are in a shut panel)
		const std::string item = what.substr(what.find(':') + 1);
		if (!tap(ui, "item:" + item.substr(0, item.find('@')), missed)) {
			return false;
		}
	}
	if (what.rfind("fill:", 0) == 0 && !ui.locate(what, x, y)) {
		// (Stage 1412) a standing vessel's fill bar is shown once a hand has rested on the vessel: there first, a moment
		const std::string vessel = "item:" + what.substr(5, what.find('@') == std::string::npos ? std::string::npos : what.find('@') - 5);
		if (!ui.locate(vessel, x, y)) {
			missed = vessel;
			return false;
		}
		ui.pointer(x, y, false);
		for (int k = 0; k < 24; ++k) {
			ui.frame(1.0 / 60.0);
		}
	}
	if (what.rfind("experiment:", 0) == 0 || what.rfind("trust:", 0) == 0 || !ui.locate(what, x, y)) {
		scroll_to(ui, what); // a row of the list scrolled out of sight is scrolled to, as a hand does (Stage 78; its trust button, 223; Stage 241: the cabinet's, in its tab; Stage 290: the bench's past the view)
	}
	if (!ui.locate(what, x, y)) {
		missed = what;
		return false;
	}
	if (what.rfind("item:", 0) == 0) {
		// (Stage 1028) a hand comes to it first: where it finds itself in a panel there (the details the right button
		// opened for what was chosen before, open while the pointer is in them), it leaves the panels, as a hand does, and
		// comes back to it, shut
		ui.pointer(x, y, false);
		if (!ui.locate(what, x, y) && !off_panels(ui, what, false)) {
			missed = what;
			return false;
		}
		ui.locate(what, x, y);
	}
	const int mods = what.rfind("item:", 0) == 0 ? Ui::ModRight : 0; // an item is chosen by the right button (Stage 27)
	ui.pointer(x, y, false, mods);
	ui.pointer(x, y, true, mods);
	ui.pointer(x, y, false, mods);
	return true;
}

bool drag(Ui &ui, const std::string &what, const std::string &to, std::string &missed, TutorialGesture::Button button) {
	float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
	if (!ui.locate(to, x1, y1)) {
		scroll_to(ui, to); // (Stage 290) where it goes, past the view: the view whole first, before anything is in hand
	}
	if (!ui.locate(what, x0, y0)) {
		scroll_to(ui, what); // (Stage 241) a part's box or a supply's in a tab not shown, or scrolled away; (Stage 290) past the view
	}
	if (!ui.locate(what, x0, y0)) {
		missed = what;
		return false;
	}
	if (what.rfind("item:", 0) == 0) {
		ui.pointer(x0, y0, false);
		ui.pointer(x0, y0, true);
		ui.pointer(x0, y0, false);
		if (!ui.locate(to, x1, y1) && !behind_booknote(ui, to, false) && !off_panels(ui, to, false)) { // (Stage 679)
			missed = to;
			return false;
		}
		ui.locate(to, x1, y1);
		const int mods = (button == TutorialGesture::Unnamed ? carried_onto_vessel(ui, what.substr(5), to) : button == TutorialGesture::Right) ? Ui::ModRight : 0;
		ui.pointer(x1, y1, false, mods);
		ui.pointer(x1, y1, true, mods);
		ui.pointer(x1, y1, false, mods);
		return true;
	}
	ui.pointer(x0, y0, false);
	ui.pointer(x0, y0, true);
	// (Stage 679) where it goes, found once it is in hand, as a hand finds it: what it took out of a panel has shut the
	// panel (the bench it covered seen again); behind a booknote, over the booknote with it; under a panel open, the
	// pointer off the panels first
	bool by_note = false;
	if (!ui.locate(to, x1, y1)) {
		by_note = behind_booknote(ui, to, true) || off_panels(ui, to, true);
	}
	if (!ui.locate(to, x1, y1)) {
		ui.pointer(x0, y0, false);
		missed = to;
		return false;
	}
	if (what.rfind("plunger:", 0) == 0) {
		// (Stage 79) a physical control: what the hand does with it takes the lab's time, so the hand moves it over a
		// second and holds it there half a second more
		for (int k = 1; k <= 60; ++k) {
			ui.pointer(x0 + (x1 - x0) * static_cast<float>(k) / 60.0f, y0 + (y1 - y0) * static_cast<float>(k) / 60.0f, true);
			ui.frame(1.0 / 60.0);
		}
		for (int k = 0; k < 30; ++k) {
			ui.frame(1.0 / 60.0);
		}
		ui.pointer(x1, y1, false);
		return true;
	}
	if (!by_note) {
		ui.pointer((x0 + x1) / 2, (y0 + y1) / 2, true);
	}
	ui.pointer(x1, y1, true);
	ui.pointer(x1, y1, false);
	return true;
}

bool perform(Ui &ui, const TutorialGesture &g, std::string &missed) {
	if (!g.type.empty()) {
		// (Stage 234: a recorded typing's keys, as a play's: "\n" Enter, "\b" Backspace, "\x1b" Escape)
		for (const char c : g.type) {
			if (c == '\n') {
				ui.key(Ui::KeyEnter);
			} else if (c == '\b') {
				ui.key(Ui::KeyBackspace);
			} else if (c == '\x1b') {
				ui.key(Ui::KeyEscape);
			} else {
				ui.key(Ui::KeyText, static_cast<uint32_t>(static_cast<unsigned char>(c)));
			}
		}
		return true;
	}
	return g.drag ? drag(ui, g.what, g.to, missed, g.button) : tap(ui, g.what, missed);
}

std::string busiest(Ui &ui, std::string_view at) {
	const LabView view = ui.lab().view();
	std::string best;
	double most[3] = { -1.0, -1.0, -1.0 };
	for (const ItemView &v : view.items) {
		const std::string name = "item:" + v.id + std::string(at);
		float x = 0.0f, y = 0.0f;
		// (Stage 679) on the bench and in the view, though an open panel covers it now: a hand moves off the panel to it
		if (v.kind != "vessel" || v.place == "cabinet" || v.place == "trash" || v.place == "outbox" || !ui.place_of(name, x, y) || x >= 3000.0f || ui.past_view(name)) {
			continue;
		}
		const double stand = static_cast<double>(std::count_if(view.items.begin(), view.items.end(), [&](const ItemView &o) { return o.stands_in == v.id; }));
		const double now[3] = { stand, v.liquid_ml + v.solid_ml, v.nominal_ml };
		if (std::lexicographical_compare(std::begin(most), std::end(most), std::begin(now), std::end(now))) {
			std::copy(std::begin(now), std::end(now), std::begin(most));
			best = name;
		}
	}
	return best;
}

bool scroll_to(Ui &ui, std::string_view what) {
	float x = 0.0f, y = 0.0f;
	if (ui.locate(what, x, y)) {
		return true;
	}
	// (Stage 679) under an open panel, or in a shut one
	if (off_panels(ui, what, false) || behind_booknote(ui, what, false)) {
		return true;
	}
	// (Stage 290) a name of the bench the view does not show: its "whole" pressed, as a hand does (Stage 679: and one a
	// booknote on the screen's edge covers, in a view closer than the whole)
	float vx = 0.0f, vy = 0.0f, px = 0.0f, py = 0.0f;
	const bool covered = ui.place_of(what, px, py) && px < 3000.0f;
	if ((ui.past_view(what) || covered) && ui.locate("view:whole", vx, vy)) {
		ui.pointer(vx, vy, false);
		ui.pointer(vx, vy, true);
		ui.pointer(vx, vy, false);
		if (ui.locate(what, x, y)) {
			return true;
		}
	}
	float wx = 0.0f, wy = 0.0f;
	const bool part = in_cabinet(what) && what.substr(0, 5) != "item:"; // (Stage 241: the parts' boxes, in the cabinet)
	if (in_cabinet(what) && ui.locate("booknote:supplies", wx, wy)) {
		ui.pointer(wx, wy, false); // (Stage 679) Supplies opened, to be looked through
		ui.hand_rests(BOOKNOTE_REST_S); // (Stage 1326)
	}
	if (in_cabinet(what) && ui.locate("cabinet:scroll", wx, wy)) {
		// an item scrolled out of the cabinet's sight: the wheel over the cabinet, a row a notch, down then up, no more
		// notches than there are items to scroll past each way
		const int most = static_cast<int>(ui.lab().view().items.size() + ui.lab().view().supplies.size()) + DRAWN_BOXES + 2; // (Stage 220: the supplies too)
		const auto scrolled = [&] {
			for (const float notch : { 0.8f, 1.25f }) {
				for (int turned = 0; turned < (notch < 1.0f ? most : 2 * most); ++turned) {
					ui.zoom(wx, wy, notch);
					if (ui.locate(what, x, y)) {
						return true;
					}
				}
			}
			return false;
		};
		if (scrolled()) {
			return true;
		}
		// (Stage 241) not in the tab shown: the tab it is in, pressed (a part's, or every supply's), and scrolled to again
		float tx = 0.0f, ty = 0.0f;
		if (!ui.locate(part ? "tab:parts" : "tab:all", tx, ty)) {
			return false;
		}
		ui.pointer(tx, ty, false);
		ui.pointer(tx, ty, true);
		ui.pointer(tx, ty, false);
		return ui.locate(what, x, y) || scrolled();
	}
	if (!ui.locate("experiments:scroll", wx, wy)) {
		return false;
	}
	for (const float notch : { 0.8f, 1.25f }) { // down to the end, then up to the start
		for (int turned = 0; turned < 10000; ++turned) {
			float bx = 0.0f, by = 0.0f, ax = 0.0f, ay = 0.0f;
			if (!ui.locate("experiments:bar", bx, by)) {
				return false; // (every row left in sight: none to scroll to)
			}
			ui.zoom(wx, wy, notch);
			if (ui.locate(what, x, y)) {
				return true;
			}
			ui.locate("experiments:bar", ax, ay);
			if (ay == by) {
				break; // (at its end)
			}
		}
	}
	return false;
}

bool Play::read(std::string_view text, Play &out, std::string &why) {
	using json = nlohmann::json;
	const json j = json::parse(text, nullptr, false);
	if (j.is_discarded() || !j.is_object() || !j.contains("format") || j.at("format") != "chem-play/1" || !j.contains("steps") || !j["steps"].is_array()) {
		why = "not a \"chem-play/1\" with steps";
		return false;
	}
	// (Stage 143, GAME_SPEC §13.8) of its format, or refused before anything of it is read
	if (!schema::check(j, *schema::table("chem-play/1"), why)) {
		why = "the play's " + why;
		return false;
	}
	Play play;
	play.whole_room_ = j.value("whole_room", false);
	for (const json &s : j["steps"]) {
		Step step;
		if (!s.is_object()) {
			why = "a step is not an object";
			return false;
		}
		for (const auto &[key, value] : s.items()) {
			if (key == "to" && value.is_string()) {
				step.to = value.get<std::string>();
			} else if (key == "to" && value.is_array() && value.size() == 2 && value[0].is_number() && value[1].is_number()) {
				step.placed = true;
				step.x = value[0].get<float>();
				step.y = value[1].get<float>();
			} else if (key == "frames" && value.is_number_integer() && value.get<int>() >= 1) {
				step.frames = value.get<int>();
			} else if (key == "button" && value.is_string()) {
				const std::string b = value.get<std::string>();
				step.button = b == "click" ? Click : (b == "right" ? Right : (b == "down" ? Down : (b == "up" ? Up : -1)));
				if (step.button < 0) {
					why = "a step's button is \"" + b + "\": click, right, down or up";
					return false;
				}
			} else if (key == "mark" && value.is_string()) {
				step.mark = value.get<std::string>();
			} else if (key == "do" && value.is_object()) {
				step.command = value.dump();
			} else if (key == "zoom" && value.is_number() && value.get<double>() > 0.0) {
				step.zoom = value.get<float>();
			} else if (key == "pan" && value.is_array() && value.size() == 2 && value[0].is_number() && value[1].is_number()) {
				step.pan_x = value[0].get<float>(); // (Stage 330)
				step.pan_y = value[1].get<float>();
			} else if (key == "rest" && value.is_boolean()) {
				step.rest = value.get<bool>(); // (Stage 187)
			} else if (key == "middle" && value.is_boolean()) {
				step.middle = value.get<bool>(); // (Stage 537)
			} else if (key == "shot" && value.is_string()) {
				step.shot = value.get<std::string>();
			} else if (key == "type" && value.is_string()) {
				step.typed = value.get<std::string>(); // (Stage 58)
			} else if (key == "key" && value.is_string()) {
				// (Stage 262) a key by its name
				static const std::pair<const char *, Ui::Key> keys[] = { { "tab", Ui::KeyTab }, { "backtab", Ui::KeyBackTab }, { "up", Ui::KeyUp },
					{ "down", Ui::KeyDown }, { "left", Ui::KeyLeft }, { "right", Ui::KeyRight }, { "enter", Ui::KeyEnter }, { "space", Ui::KeyText },
					{ "menu", Ui::KeyMenu }, { "escape", Ui::KeyEscape }, { "backspace", Ui::KeyBackspace } };
				for (const auto &[name, k] : keys) {
					if (value.get<std::string>() == name) {
						step.key = k;
						step.space = k == Ui::KeyText;
					}
				}
				if (step.key < 0) {
					why = "a step's key is \"" + value.get<std::string>() + "\": not a key the play presses";
					return false;
				}
			} else if (key == "until" && value.is_string()) {
				step.until = value.get<std::string>();
			} else if (key == "arrows_to" && value.is_string()) {
				step.arrows_to = value.get<std::string>();
			} else if (key == "person" && value.is_number() && value.get<double>() > 0.0) {
				step.person = value.get<double>(); // (Stage 311)
			} else if (key == "to_wait" && value.is_boolean()) {
				step.to_wait = value.get<bool>(); // (Stage 537)
			} else {
				why = "a step's \"" + key + "\" is not read";
				return false;
			}
		}
		if (step.middle && (step.to.empty() || step.zoom > 0.0f)) {
			why = "a step's \"middle\" is with a \"to\" and without \"zoom\"";
			return false;
		}
		if (step.to_wait && step.person <= 0.0) {
			why = "a step's \"to_wait\" is with a \"person\"";
			return false;
		}
		if ((!step.until.empty() && step.key < 0) || (!step.until.empty() && !step.arrows_to.empty())) {
			why = "a step's \"until\" is with a \"key\" and without \"arrows_to\"";
			return false;
		}
		if ((step.key >= 0 || !step.arrows_to.empty()) && (!step.to.empty() || step.placed || step.button != Keep || !step.typed.empty())) {
			why = "a step of keys has no \"to\", \"button\" or \"type\"";
			return false;
		}
		if (step.person > 0.0 && (step.key >= 0 || !step.arrows_to.empty() || !step.to.empty() || step.placed || step.button != Keep || !step.typed.empty() || step.zoom > 0.0f || !step.command.empty())) {
			why = "a person's step has no gestures of its own: its pupil makes them";
			return false;
		}
		play.steps_.push_back(std::move(step));
	}
	out = std::move(play);
	return true;
}

bool Play::next(Ui &ui, double seconds) {
	if (over()) {
		mark_.clear();
		if (begun_ && whole_room_) {
			ui.set_whole_room(false); // (Stage 1769) the room held whole is the play's own: a person after it is held to the level's bounds again
			whole_room_ = false;
		}
		return false;
	}
	if (!begun_) {
		begun_ = true;
		ui.set_whole_room(whole_room_);
	}
	const Step &step = steps_[at_];
	shot_.clear();
	if (frame_ == 0 && step.rest && ui.view_moving() && waited_ < WAIT_MOST) {
		// (Stage 187) the view still moving: a frame given, unmarked, before the step begins
		++waited_;
		mark_.clear();
		if (pointing_) {
			ui.pointer(x_, y_, down_);
		}
		return true;
	}
	waited_ = 0;
	if (step.person > 0.0) {
		return person_frame(ui, step, seconds); // (Stage 311)
	}
	if (!step.until.empty() || !step.arrows_to.empty()) {
		// (Stage 262) a key pressed a press every `frames` frames until the focus is where the step says
		if (frame_ == 0 && presses_ == 0 && !step.command.empty()) {
			std::string why;
			if (!ui.lab().command(step.command, why) && refused_.empty()) {
				refused_ = step.command + ": " + why;
			}
		}
		const std::string &target = step.until.empty() ? step.arrows_to : step.until;
		if (frame_ == 0 && (reached(ui, step) || presses_ >= KEYS_MOST)) {
			if (presses_ >= KEYS_MOST && !reached(ui, step) && missed_.empty()) {
				missed_ = target;
			}
			presses_ = 0;
			++at_;
			return next(ui, seconds);
		}
		mark_ = step.mark;
		if (++frame_ < step.frames) {
			return true;
		}
		frame_ = 0;
		++presses_;
		int key = step.key;
		if (!step.arrows_to.empty()) {
			// the arrow along the farther direction from the focus to the thing (Stage 290: where each lies, as at 1x: the
			// view follows the focus, a thing past it comes into it as the arrows go)
			float fx = 0.0f, fy = 0.0f, tx = 0.0f, ty = 0.0f;
			if (!ui.place_of(ui.focused(), fx, fy) || !ui.place_of(target, tx, ty)) {
				if (missed_.empty()) {
					missed_ = target;
				}
				presses_ = KEYS_MOST;
				return true;
			}
			const float dx = tx - fx, dy = ty - fy;
			key = std::abs(dx) >= std::abs(dy) ? (dx < 0 ? Ui::KeyLeft : Ui::KeyRight) : (dy < 0 ? Ui::KeyUp : Ui::KeyDown);
		}
		ui.key(static_cast<Ui::Key>(key), step.space ? static_cast<uint32_t>(' ') : 0u);
		return true;
	}
	if (frame_ == 0 && !step.command.empty()) {
		std::string why;
		if (!ui.lab().command(step.command, why) && refused_.empty()) {
			refused_ = step.command + ": " + why;
		}
	}
	pointing_ = pointing_ || !step.to.empty() || step.placed || step.button != Keep; // (Stage 278)
	if (frame_ == 0) {
		// where the step goes is looked up as it starts: the thing may have just come onto the screen
		from_x_ = to_x_ = x_;
		from_y_ = to_y_ = y_;
		via_.clear();
		rested_ = false;
		if (!step.placed && !step.to.empty() && step.to.rfind("busiest", 0) != 0) {
			via_ = way_by_note(ui, step.to, x_, y_, down_);
		}
		if (step.placed) {
			to_x_ = step.x;
			to_y_ = step.y;
		} else if (const std::string named = step.to.rfind("busiest", 0) == 0 ? busiest(ui, std::string_view(step.to).substr(7)) : step.to;
				!step.to.empty() && !(!named.empty() && scroll_to(ui, named) && ui.locate(named, to_x_, to_y_))) {
			to_x_ = x_;
			to_y_ = y_;
			if (missed_.empty()) {
				missed_ = step.to;
			}
		}
	}
	++frame_;
	const float f = static_cast<float>(frame_) / static_cast<float>(step.frames);
	if (via_.empty()) {
		x_ = from_x_ + (to_x_ - from_x_) * f;
		y_ = from_y_ + (to_y_ - from_y_) * f;
	} else { // (Stage 679) by its points, a like share of the step's frames each leg
		std::vector<float> way{ from_x_, from_y_ };
		way.insert(way.end(), via_.begin(), via_.end());
		way.push_back(to_x_);
		way.push_back(to_y_);
		const size_t legs = way.size() / 2 - 1;
		const float s = f * static_cast<float>(legs);
		const size_t i = std::min(legs - 1, static_cast<size_t>(s));
		const float t = s - static_cast<float>(i);
		x_ = way[2 * i] + (way[2 * i + 2] - way[2 * i]) * t;
		y_ = way[2 * i + 1] + (way[2 * i + 3] - way[2 * i + 1]) * t;
		if (!rested_ && i >= 1) { // (Stage 1326) at its first point, a jump's rest (the lab's time standing): a booknote's panel opens
			ui.pointer(way[2], way[3], down_);
			ui.hand_rests(BOOKNOTE_REST_S);
			rested_ = true;
		}
	}
	if (float mx = 0.0f, my = 0.0f; step.middle && ui.locate("view:middle", mx, my)) {
		// (Stage 537) the view moved under the pointer, the thing with it: by as much a frame as is left of the way
		const float left = static_cast<float>(step.frames - frame_ + 1);
		const float dx = (mx - to_x_) / left, dy = (my - to_y_) / left;
		ui.pan(dx, dy);
		to_x_ = x_ = to_x_ + dx;
		to_y_ = y_ = to_y_ + dy;
	}
	mark_ = step.mark;
	if (step.zoom > 0.0f) {
		ui.zoom(x_, y_, step.zoom);
	}
	if (step.pan_x != 0.0f || step.pan_y != 0.0f) {
		ui.pan(step.pan_x, step.pan_y); // (Stage 330)
	}
	if (frame_ < step.frames) {
		if (pointing_) {
			ui.pointer(x_, y_, down_);
		}
		return true;
	}
	shot_ = step.shot;
	switch (step.button) {
	case Click:
	case Right:
		ui.pointer(x_, y_, down_); // arrive, then press: a press where the pointer was not is a drag begun elsewhere
		ui.pointer(x_, y_, true, step.button == Right ? Ui::ModRight : 0);
		ui.pointer(x_, y_, false, step.button == Right ? Ui::ModRight : 0);
		down_ = false;
		break;
	case Down:
		ui.pointer(x_, y_, down_);
		down_ = true;
		ui.pointer(x_, y_, true);
		break;
	case Up:
		down_ = false;
		ui.pointer(x_, y_, false);
		break;
	default:
		if (pointing_) {
			ui.pointer(x_, y_, down_);
		}
	}
	for (const char c : step.typed) {
		// (Stage 220) a line's end Enter, a backspace Backspace, an escape Escape; the rest the text typed
		if (c == '\n') {
			ui.key(Ui::KeyEnter);
		} else if (c == '\b') {
			ui.key(Ui::KeyBackspace);
		} else if (c == '\x1b') {
			ui.key(Ui::KeyEscape);
		} else {
			ui.key(Ui::KeyText, static_cast<uint32_t>(static_cast<unsigned char>(c)));
		}
	}
	if (step.key >= 0) {
		ui.key(static_cast<Ui::Key>(step.key), step.space ? static_cast<uint32_t>(' ') : 0u); // (Stage 262)
	}
	frame_ = 0;
	++at_;
	return true;
}

// ------------------------------------------------------------- (Stage 311) a person's step

namespace {
struct Stopped {}; // thrown in the pupil's thread at the frame it asks for once its run is stopped: no gesture after it
} // namespace

// The pupil (lab/verify.hpp, the one `chem_tool verify` plays) on a thread of its own, lent the play's screen. The two
// take turns: the pupil acts only inside a frame's `next`, while that waits for it, and gives the turn back when it
// asks for a frame; so the screen is used by one thread at a time. Each frame it asks for is owed, and paid by the
// frames' own seconds before it acts again.
struct Play::PersonRun {
	Pupil pupil;
	std::thread thread;
	std::mutex m;
	std::condition_variable cv;
	bool pupil_turn = false, finished = false, passed = false, waiting = false;
	double owed_s = 0.0, spent_s = 0.0;
	std::atomic<bool> stop{ false };
	std::string why;

	void run() {
		{
			std::unique_lock lock(m);
			cv.wait(lock, [&] { return pupil_turn; });
		}
		std::string because;
		bool ok = false;
		try {
			ok = !stop && play_as_person(pupil, 21600.0, because); // (verify's longest wait on a step: six hours of the lab)
			if (stop) {
				because = "stopped";
			}
		} catch (const Stopped &) {
			because = "stopped";
		} catch (const std::exception &e) {
			because = e.what();
		}
		std::lock_guard lock(m);
		finished = true;
		passed = ok;
		why = ok ? std::string() : because;
		pupil_turn = false;
		cv.notify_all();
	}
	// the play's side: the pupil acts until it asks for its next frame, or ends
	void turn() {
		std::unique_lock lock(m);
		pupil_turn = true;
		cv.notify_all();
		cv.wait(lock, [&] { return !pupil_turn || finished; });
	}
	// the pupil's side: a frame asked for, owed, and the turn given back until the frames have paid it
	void frame(double seconds) {
		std::unique_lock lock(m);
		if (stop) {
			throw Stopped{};
		}
		owed_s += seconds;
		waiting = seconds > 1.0 / 60.0 + 1.0e-9;
		pupil_turn = false;
		cv.notify_all();
		cv.wait(lock, [&] { return pupil_turn; });
		if (stop) {
			throw Stopped{};
		}
	}
	~PersonRun() {
		if (thread.joinable()) {
			{
				std::lock_guard lock(m);
				stop = true;
				pupil_turn = true;
			}
			cv.notify_all();
			thread.join();
		}
		(void)pupil.ui.release(); // the screen is the play's, lent: never the pupil's to close
	}
};

bool Play::person_frame(Ui &ui, const Step &step, double seconds) {
	if (person_ == nullptr) {
		person_ended_.clear();
		if (ui.tutorial() == nullptr) {
			person_ended_ = "no tutorial open";
			frame_ = 0;
			++at_;
			return next(ui, seconds);
		}
		auto run = std::make_shared<PersonRun>();
		PersonRun *r = run.get();
		r->pupil.ui.reset(&ui);
		r->pupil.stop = &r->stop;
		r->pupil.on_frame = [r](double s) { r->frame(s); };
		r->thread = std::thread([r] { r->run(); });
		person_ = std::move(run);
	}
	PersonRun &r = *person_;
	if (r.spent_s >= step.person && (!step.to_wait || r.waiting || r.spent_s >= step.person * TO_WAIT_MOST)) {
		r.stop = true; // its seconds spent: the turn below ends it
	}
	if (r.owed_s <= 1.0e-9 || r.stop) {
		r.turn();
	}
	if (r.finished) {
		person_ended_ = r.passed ? std::string() : r.why;
		person_.reset();
		frame_ = 0;
		++at_;
		return next(ui, seconds);
	}
	r.owed_s -= seconds;
	r.spent_s += seconds;
	mark_ = (step.mark.empty() ? std::string("person") : step.mark) + (r.waiting ? ": waiting" : ": acting");
	return true;
}

// (Stage 262) whether the focus is where a step of keys goes: on the name, in the group, or on a square the thing stands on
bool Play::reached(Ui &ui, const Step &step) const {
	const std::string &target = step.until.empty() ? step.arrows_to : step.until;
	const std::string focus = ui.focused();
	if (focus.empty()) {
		return false;
	}
	if (focus == target) {
		return true;
	}
	if (focus.rfind("square:", 0) == 0) {
		float x = 0.0f, y = 0.0f;
		if (ui.locate(focus, x, y) && ui.name_at(x, y) == target) {
			return true;
		}
	}
	if (!step.until.empty()) {
		for (const a11y::Element &e : ui.elements()) {
			if ((e.state & a11y::Focused) != 0 && e.group == target) {
				return true;
			}
		}
	}
	return false;
}

} // namespace lab
