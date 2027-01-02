// A vessel's HUD labels (GAME_SPEC §13.10, R-LESSON-2; docs/TDD_1245_LABEL_TYPES.md) (Stage 1245): the same size at
// every zoom, above the vessel's mouth, tied to it by a thin line, clear of one another, a stack going up a tier.
#include "ui_impl.hpp"
#include "ui_kinds.hpp"

#include "lab/label_types.hpp"


#include <algorithm>
#include <cmath>
#include <map>

namespace lab {

namespace {

constexpr float H = 30.0f, TEXT = 16.0f, CHAR = 0.55f * TEXT, SIGN = 30.0f, PAD = 10.0f, TICK = 26.0f, GOAL_TAB = 50.0f, GOAL_TAIL = 52.0f;
constexpr float LINE = 19.0f; // (Stage 1826) the step of a plate's next line
constexpr float SECOND = 18.0f; // (Stage 1246) a wrong guess's second line
constexpr float LEAD = 24.0f, BETWEEN = 6.0f; // the line's least length above the mouth; the gap within a stack
constexpr float APART = 10.0f, HELD = 8.0f; // the gap between two stacks and about a line; a label's reach past its line
constexpr float SPEED = 1500.0f; // px/s: a label's most as it eases to a new place
constexpr float LOW = 0.25f; // its share of itself while the pour bar is held
constexpr size_t SHOWN_MOST = 40; // characters drawn (a goal's name may be longer: its element says all of it)

size_t characters(const std::string &s) {
	return static_cast<size_t>(std::count_if(s.begin(), s.end(), [](char c) { return (static_cast<unsigned char>(c) & 0xc0) != 0x80; }));
}

// (Stage 1790) a plain label that names what is in a vessel, not only its glassware ("flask", "a clear cup"); an empty one names nothing
bool names_a_content(const std::string &s) {
	static const char *const GLASS[] = { "flask", "tube", "cup", "beaker", "pan", "dish", "funnel with paper", "measuring glass", "density jar", "a clear cup", "a tall glass", "pipette (a few drops)" };
	return !s.empty() && std::none_of(std::begin(GLASS), std::end(GLASS), [&](const char *g) { return s == g; });
}

// (Stage 1799) where a goal's label hangs: the RECTANGLE (a sized mark) its on_mark term names, else its own item
template <class V> std::string goal_anchor(const V &view, const Goal &g) {
	if (!g.sort.place.empty()) { // (Stage 1825)
		return g.sort.place;
	}
	for (const GoalTerm &t : g.terms) {
		if (t.quantity.what == "on_mark") {
			for (const ItemView &i : view.items) {
				if (i.id == t.quantity.measure && i.kind == "mark" && (i.w > 1 || i.h > 1)) {
					return i.id;
				}
			}
		}
	}
	return g.item;
}

std::string label_text(const labels::Type &t, const std::string &s) {
	std::string out = s;
	if (characters(out) > SHOWN_MOST) {
		size_t n = 0, k = 0;
		for (; k < out.size(); ++k) { // (to where its character SHOWN_MOST - 3 begins)
			if ((static_cast<unsigned char>(out[k]) & 0xc0) != 0x80 && n++ == SHOWN_MOST - 3) {
				break;
			}
		}
		out = out.substr(0, k) + "...";
	}
	return t.asks ? out + "?" : out;
}

// (Stage 1790) a plate's words before its first ":" or ",": "dye" of "dye: the one to keep"
std::string plate_head(const std::string &s) {
	const size_t at = s.find_first_of(":,");
	std::string out = at == std::string::npos ? s : s.substr(0, at);
	while (!out.empty() && out.back() == ' ') {
		out.pop_back();
	}
	return out;
}

float width_of(const labels::Type &t, const std::string &s) {
	const std::string shown = label_text(t, s);
	// (Stage 1790) the words end inside the card: the wider of the estimate and the typeset line, with a margin
	const float text = std::max(CHAR * static_cast<float>(characters(shown)), static_cast<float>(typeset::width(shown, TEXT)) + 2.0f);
	if (t.shape == labels::Shape::Disc) {
		return std::max(H + 2.0f, text + 2.0f * PAD);
	}
	if (t.ticked && t.sign == labels::Sign::Target) { // (Stage 1772) a goal's look: its tab (the sign and #n), the words, the share
		return GOAL_TAB + 9.0f + text + PAD + GOAL_TAIL;
	}
	return SIGN + text + PAD + (t.ticked ? TICK : 0.0f);
}

// (Stage 1826) a plate's lines ("\n" between them), and its width: its widest line
std::vector<std::string> plate_lines(const std::string &s) {
	std::vector<std::string> out;
	size_t from = 0;
	for (size_t at = s.find('\n'); at != std::string::npos; at = s.find('\n', from)) {
		out.push_back(s.substr(from, at - from));
		from = at + 1;
	}
	out.push_back(s.substr(from));
	return out;
}

float plate_width(const labels::Type &t, const std::string &s) {
	float w = 0.0f;
	for (const std::string &l : plate_lines(s)) {
		w = std::max(w, width_of(t, l));
	}
	return w;
}

// (Stage 1826) a plate's words set in at most n lines, none wider than the limit (a word alone on a line may be); empty where
// more lines are needed
std::string wrap_at(const labels::Type &t, const std::string &text, float limit, size_t n) {
	std::vector<std::string> lines{ std::string() };
	for (size_t at = 0; at < text.size();) {
		const size_t end = std::min(text.find(' ', at), text.size());
		const std::string word = text.substr(at, end - at);
		const std::string with = lines.back().empty() ? word : lines.back() + " " + word;
		if (lines.back().empty() || width_of(t, with) <= limit) {
			lines.back() = with;
		} else if (lines.size() < n) {
			lines.push_back(word);
		} else {
			return std::string();
		}
		at = end + 1;
	}
	std::string out;
	for (const std::string &l : lines) {
		if (width_of(t, l) > limit + 0.01f) {
			return std::string();
		}
		out += (out.empty() ? "" : "\n") + l;
	}
	return out;
}

// a plate too wide for its room is set in two to four lines before it is cut; empty where four do not hold it
std::string wrap_plate(const labels::Type &t, const std::string &text, float room) {
	for (size_t n = 2; n <= 4; ++n) {
		if (const std::string out = wrap_at(t, text, room, n); !out.empty()) {
			return out;
		}
	}
	return std::string();
}

// (Stage 1790) a plate's words cut to a width: the whole line; its head (before ":" or ","); its words to the last whole one
// that fits, then "..."; at the least the first word and "..." (never a blank plate)
std::string fit_plate(const labels::Type &t, const std::string &text, float room, const std::string &strong = std::string()) {
	if (width_of(t, text) <= room) {
		return text;
	}
	if (strong.empty()) { // (a marked word stays on one line; Stage 1945, F18: the marks are stripped before this, so the word itself says it)
		const std::string wrapped = wrap_plate(t, text, room);
		if (!wrapped.empty()) {
			return wrapped;
		}
	}
	const std::string head = plate_head(text);
	if (width_of(t, head) <= room) {
		return head;
	}
	std::string best;
	for (size_t at = head.find(' ');; at = head.find(' ', at + 1)) {
		const std::string with = head.substr(0, at) + "...";
		if (!best.empty() && width_of(t, with) > room) {
			break;
		}
		best = with;
		if (at == std::string::npos) {
			break;
		}
	}
	return best;
}

uint32_t faded(uint32_t color, float alpha) {
	return (color & 0xffffff00u) | static_cast<uint32_t>(std::lround(static_cast<float>(color & 0xffu) * alpha));
}

} // namespace

bool Ui::Impl::label_covered(const Rect &r) const {
	const auto meets = [&](const Rect &o) { return r.x < o.x + o.w && o.x < r.x + r.w && r.y < o.y + o.h && o.y < r.y + r.h; };
	for (const Drawer d : { Drawer::Circuit, Drawer::Supplies, Drawer::Storage, Drawer::Details, Drawer::Tables }) {
		if (drawer_shown(d) && meets(panel_open(d))) {
			return true;
		}
	}
	for (const auto &[region, at] : a11y_regions()) {
		if (region != "panel" && meets(at)) { // (the pair's chips fade it: `ringed`)
			return true;
		}
	}
	return false;
}

const Ui::Impl::HudLabel *Ui::Impl::hud_label(std::string_view name) const {
	for (const HudLabel &l : hud_labels) {
		if (l.name == name) {
			return l.gone || l.ringed || label_covered(l.rect()) ? nullptr : &l;
		}
	}
	return nullptr;
}

// (Stage 1781) the parts of the screen a label is kept clear of (GAME_SPEC §13.5): `label_covered`'s, and the checklist's rows
auto Ui::Impl::label_keep_clear() const -> std::vector<Rect> {
	std::vector<Rect> out;
	for (const Drawer d : { Drawer::Circuit, Drawer::Supplies, Drawer::Storage, Drawer::Details, Drawer::Tables }) {
		if (drawer_shown(d)) {
			out.push_back(panel_open(d));
		}
	}
	for (const auto &[region, at] : a11y_regions()) {
		if (region != "panel") {
			out.push_back(at);
		}
	}
	if (goal_strip_told() && !goal_chips.empty()) {
		Rect all = goal_chip_rect(0);
		for (std::size_t k = 1; k < goal_chips.size(); ++k) {
			const Rect r = goal_chip_rect(k);
			const float x1 = std::max(all.x + all.w, r.x + r.w), y1 = std::max(all.y + all.h, r.y + r.h);
			all.x = std::min(all.x, r.x);
			all.y = std::min(all.y, r.y);
			all.w = x1 - all.x;
			all.h = y1 - all.y;
		}
		out.push_back(all);
	}
	if (view_button_shown()) {
		out.push_back(view_rect()); // (Stage 1790) the view's buttons: no label stands on them
	}
	if (fit_button_shown()) {
		out.push_back(fit_rect());
	}
	return out;
}

// Each vessel's labels wanted now, placed level by level (the nearest the mouths first, so a stack goes up where it
// would collide), then each label eased toward its place
auto Ui::Impl::follow_labels() -> void {
	const bool puzzle_open = !strip_title().empty(); // (Stage 1790) a puzzle's plain labels name what a vessel holds; an experiment's keep to their lists
	struct Worn {
		int item = 0;
		float ax = 0.0f, ay = 0.0f;
		bool carried = false;
		std::string carrier; // (Stage 1790) what it stands on: its labels hang from that one's foot
		std::vector<HudLabel> labels;
		float room_l = 0.0f, room_r = 0.0f; // (Stage 1790) where its plate may stand: between its neighbours' lines
		bool behind = false; // under a panel: no plate
		bool rect = false; // (Stage 1799) a rectangle's: a vessel standing in it is not one its labels keep from
		int cut = 0; // how many times its plate has been cut shorter for want of room
	};
	if (const Lab *now = lab ? lab.held.get() : nullptr; now != hud_labels_of) {
		hud_labels_of = now;
		hud_labels.clear();
		hud_labels_at = -1.0;
	}
	std::vector<Worn> vessels;
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		const bool carried = i == drag && (carrying || moved);
		const bool rectangle = v.kind == "mark" && (v.w > 1 || v.h > 1); // (Stage 1799) a mark of a rectangle is named and pointed to like a vessel
		const bool tap = v.kind == "water_tap"; // (Stage 1854) a tap wears its goals' labels and its sink's name, under the sink
		if ((v.kind != "vessel" && v.kind != "balloon" && !rectangle && !tap) || (!carried && (v.place != "bench" && v.place != "under" && v.place != "on")) || !visible(i) || hidden(i)) {
			continue;
		}
		Worn w{ i, 0.0f, 0.0f, carried, std::string(), {} };
		w.rect = rectangle;
		std::array<int, labels::TYPES.size()> count{};
		// in the table's order, the first nearest the vessel
		for (int type = 0; type < static_cast<int>(labels::TYPES.size()); ++type) {
			const labels::Type &t = labels::TYPES[static_cast<size_t>(type)];
			const auto wear = [&](const std::string &text, bool met) {
				HudLabel l;
				const int n = ++count[static_cast<size_t>(type)];
				l.name = "label:" + v.id + ":" + std::string(t.name) + (n > 1 ? ":" + std::to_string(n) : std::string());
				l.item = v.id;
				l.text = text;
				if (const size_t a = text.find("**"); a != std::string::npos) { // (Stage 1799) a word in bold red: "acid, **dangerous**"
					if (const size_t b = text.find("**", a + 2); b != std::string::npos) {
						l.strong = text.substr(a + 2, b - a - 2);
						l.text = text.substr(0, a) + l.strong + text.substr(b + 2);
					}
				}
				l.type = type;
				l.met = met;
				l.w = width_of(t, text);
				l.h = t.shape == labels::Shape::Disc ? H + 2.0f : H;
				w.labels.push_back(std::move(l));
			};
			if (t.ticked) { // the goals that judge it where it stands (Stage 1169)
				for (const Goal &g : view.goals) {
					if (goal_anchor(view, g) == v.id) {
						wear((goal_number(g) > 0 ? "#" + std::to_string(goal_number(g)) + " " : std::string()) + goal_words(g), g.met);
						w.labels.back().goal = g.id;
						// (Stage 1644) lost: the word goes on a second line, so the label grows for it as a wrong guess does.
						// NOT WHILE THE HAND CARRIES: the mark and its reason appear together, at the first frame the hand
						// is empty, or the player reads a verdict with no reason beside it on the vessel still in their hand
						const bool lost = g.lost && lost_shown();
						w.labels.back().lost = lost;
						// (Stage 1772) the tail's 52 px only while it has something to say (a share over 0, done, lost); the width eases to it (SM1, below)
						// where the goal has a row, its eased shares say how much of the tail is wanted (one look, one pace); with none (author mode) the goal's own state does
						if (goal_has_row(g)) {
							const GoalLook row = goal_look_of(g, Rect{}, 1.0f, TEXT, GOAL_TAB);
							const float wanted = std::min(1.0f, row.met + row.lost + row.share); // a sum: as a percent's share falls and "done" rises at one rate it stays 1, the width never dips (the review's major)
							w.labels.back().w -= GOAL_TAIL * (1.0f - std::min(1.0f, wanted));
						} else if (!g.met && !lost && chip_share_to(g) <= 0.0f) {
							w.labels.back().w -= GOAL_TAIL;
						}
						w.labels.back().lost_says = g.lost_says;
					}
				}
			}
			if (tap) { // and, in a puzzle, its sink's name: what is poured away goes in there
				if (puzzle_open && t.name == "given") {
					wear("sink", false);
					w.labels.back().signless = true;
					w.labels.back().w -= SIGN - 6.0f;
				}
				continue;
			}
			for (const VesselLabel &l : v.labels) {
				if (l.type == t.name) {
					wear(l.text, false);
					if (t.asks && view.solved) { // (Stage 1246) its answer: a tick, or a cross and what was held
						HudLabel &h = w.labels.back();
						h.answered = true;
						h.right = l.right;
						h.judged = std::any_of(view.goals.begin(), view.goals.end(), [&](const Goal &g) { return g.sort.judged && std::find(g.sort.in.begin(), g.sort.in.end(), v.id) != g.sort.in.end(); });
						h.w += h.judged ? 0.0f : TICK;
						if (!l.right || h.judged) {
							h.held = held_words(v.started, true); // (Stage 1292: as the bench was opened)
							const std::string under = "it held " + held_words(v.started, false);
							h.w = std::max(h.w, SIGN + CHAR * static_cast<float>(characters(label_text(t, under))) + PAD);
							h.h += SECOND;
						}
					}
				}
			}
			if (rectangle && t.name == "given" && !v.label.empty()) { // (Stage 1799) its name, an ordinary label at its foot
				wear(v.label, false);
				w.labels.back().signless = true;
				w.labels.back().w -= SIGN - 6.0f;
			}
			if (puzzle_open && !rectangle && t.name == "given" && v.labels.empty() && names_a_content(v.label)) { // (Stage 1790) the item's plain label, where no `labels` list stands
				wear(v.label, false);
			}
			if (t.name == "own" && !v.second_label.empty()) { // (Stage 1170's)
				wear(v.second_label, false);
			}
		}
		if (w.labels.empty()) {
			continue;
		}
		std::reverse(w.labels.begin(), w.labels.end()); // (Stage 1790) the plate (the player's own, the puzzle's) nearest the foot, the goal's under it
		const auto first_goal = std::find_if(w.labels.begin(), w.labels.end(), [](const HudLabel &l) { return !l.goal.empty(); });
		std::reverse(first_goal, std::find_if(first_goal, w.labels.end(), [](const HudLabel &l) { return l.goal.empty(); })); // (Stage 1841) several goals of one vessel read down as the list does
		// its mouth on the screen, where it is seen (a carried one's by its own picture's ease, Stage 578)
		const Rect r = on_screen(tap ? tap_sink(seen_now(i)) : seen_now(i)); // (Stage 1854: a tap's foot is its sink's)
		w.ax = r.cx();
		w.ay = r.y + r.h; // (Stage 1790) the vessel's FOOT: its labels stand under it, the arrow pointing up
		if (v.place == "on" && v.on >= 0 && v.on < static_cast<int>(view.items.size())) { // a funnel on a flask: the flask's foot (the lab's own `on`)
			const ItemView &cv = view.items[static_cast<size_t>(v.on)];
			if (cv.kind == "vessel" && visible(v.on) && !hidden(v.on)) {
				const Rect cr = on_screen(seen(v.on));
				if (cr.y + cr.h > w.ay) {
					w.ay = cr.y + cr.h;
					w.carrier = cv.id;
				}
			}
		}
		if (!VIEWED.has(w.ax, r.y + r.h / 2)) { // (Stage 1790: its middle, where it is seen; the foot may stand at the edge)
			continue; // (past the view)
		}
		vessels.push_back(std::move(w));
	}
	// each vessel's labels one stack with one line to its mouth; the stacks placed from the left. A stack over its own
	// mouth keeps its line straight and crossing no label; one that cannot stand there is in its short form (a goal's tab alone)
	// or at an edge, its leader slanting (Stage 1781)
	std::stable_sort(vessels.begin(), vessels.end(), [](const Worn &a, const Worn &b) { return a.ax < b.ax; });
	// (Stage 1909) two things at one foot (a jar in its rectangle, a funnel on its flask, a cup under a tap): a rectangle's name comes first
	const auto one_foot = [](const Worn &a, const Worn &b) { return std::abs(a.ax - b.ax) <= 24.0f; };
	for (size_t k = 0; k + 1 < vessels.size(); ++k) {
		if (vessels[k + 1].rect && !vessels[k].rect && one_foot(vessels[k], vessels[k + 1])) {
			std::swap(vessels[k], vessels[k + 1]);
		}
	}
	struct Line {
		float x, from, to; // a placed stack's line: down from its foot to its mouth
	};
	// (Stage 1781, the user's: every goal has a label on screen) what a label may not lie under, that placing knows
	// of: the checklist, the help tab or card, the open drawers and the other panels `label_covered` hides a label for. A
	// stack is put beside or above these as beside another stack, so a label is never given to the cover
	const std::vector<Rect> fixed = label_keep_clear(); // (a line may pass behind these, a label may not stand on them)
	std::vector<Rect> placed;
	std::vector<Line> lines;
	const float bot = VIEWED.y + VIEWED.h - 4.0f, left = VIEWED.x + BOOKNOTE_W, right = VIEWED.x + VIEWED.w - BOOKNOTE_W;
	// (Stage 1790) every vessel on the screen, labelled or not: a label stands under its OWN, on no other
	std::vector<std::pair<std::string, Rect>> bodies;
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &mv = view.items[static_cast<size_t>(i)];
		if ((mv.kind == "vessel" || mv.kind == "balloon") && (mv.place == "bench" || mv.place == "under" || mv.place == "on") && visible(i) && !hidden(i) && i != drag) {
			bodies.push_back({ mv.id, on_screen(seen(i)) });
		}
	}
	// (Stage 1790) the places of the bench's controls (a balance, a burner, a stand...: whatever is not a vessel): a label
	// under a foot leaves them free, found from their own rectangles, so that a press on one is never on a label
	// (the pointer resting on a control must not be inside a label's chip ring: a label stands a ring's reach clear of it)
	constexpr float RING_REACH = 30.0f;
	std::vector<Rect> controls;
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &mv = view.items[static_cast<size_t>(i)];
		if (mv.kind != "vessel" && mv.kind != "balloon" && mv.kind != "mark" && (mv.place == "bench" || mv.place == "under") && visible(i) && !hidden(i) && i != drag) {
			controls.push_back(on_screen(seen(i)));
		}
	}
	// (Stage 1790) a row gives way together: when any stack could stand only at an edge, every goal label of the screen is put in
	// its short form and all are placed again
	const size_t panels = fixed.size() - (view_button_shown() ? 1 : 0) - (fit_button_shown() ? 1 : 0); // (the panels; the view's buttons are last)
	int stage = 0; // 0 whole; 1 the goals short
	// (Stage 1790) a vessel behind a panel, a drawer or the checklist has no name plate (nor mark) and no leader for it (its goals keep theirs);
	// each plate's room lies between the lines of the vessels beside it, and a plate too long for it is cut at a whole word
	for (Worn &v : vessels) {
		for (HudLabel &l : v.labels) {
			l.full_w = l.w;
			l.plate = l.goal.empty() && labels::TYPES[static_cast<size_t>(l.type)].sign == labels::Sign::Flask;
		}
		for (size_t f = 0; f < panels; ++f) {
			const Rect &o = fixed[f];
			if (v.ax > o.x && v.ax < o.x + o.w && v.ay > o.y && v.ay < o.y + o.h) {
				std::erase_if(v.labels, [](const HudLabel &l) { return l.goal.empty(); }); // (its goals keep theirs)
				v.behind = true;
			}
		}
	}
	std::erase_if(vessels, [](const Worn &v) { return v.labels.empty(); });
	constexpr float ROW = 160.0f; // feet no further apart than this in height stand in one row (as far as a label hangs under a foot, below)
	for (size_t k = 0; k < vessels.size(); ++k) {
		Worn &v = vessels[k];
		float lx = left, rx = right;
		for (const Worn &o : vessels) {
			if (o.behind || std::abs(o.ay - v.ay) > ROW) {
				continue; // (Stage 1921) a vessel of another row: its line is nowhere near this one's plates
			}
			if (o.ax < v.ax - 24.0f) {
				lx = std::max(lx, o.ax);
			}
			if (o.ax > v.ax + 24.0f) {
				rx = std::min(rx, o.ax);
			}
		}
		v.room_l = lx + HELD;
		v.room_r = rx - HELD;
	}
	constexpr int MOST_PASSES = 14;
	for (int pass = 0; pass <= MOST_PASSES; ++pass) {
	std::vector<size_t> failed;
	placed.clear();
	lines.clear();
	for (size_t k = 0; k < vessels.size(); ++k) {
		Worn &v = vessels[k];
		// its goal labels in full, or in their short form (the number and the sign, a tab wide): the words stay in the checklist and
		// on the pointer; a vessel behind a drawer or the checklist has the short form at the edge it lies behind
		const Rect *behind = nullptr;
		for (size_t f = 0; f < panels; ++f) {
			const Rect &o = fixed[f];
			if (v.ax > o.x && v.ax < o.x + o.w && v.ay > o.y && v.ay < o.y + o.h) {
				behind = &o;
			}
		}
		for (HudLabel &l : v.labels) {
			if (l.plate) { // (Stage 1790) its words fit its room; a crowded one's room is cut, a whole word at a time
				float share = 1.0f; // (each cut takes a quarter off the room: no libm in the lab)
				for (int c = 0; c < v.cut; ++c) {
					share *= 0.75f;
				}
				const labels::Type &pt = labels::TYPES[static_cast<size_t>(l.type)];
				// (Stage 1826) a cut takes its quarter off the plate's own width where its room is wider than it
				const float room = std::max(60.0f, std::min(v.room_r - v.room_l, width_of(pt, l.text)) * share);
				l.shown = fit_plate(pt, l.text, room, l.strong);
				l.h = H + LINE * static_cast<float>(plate_lines(l.shown).size() - 1);
			}
		}
		float x = v.ax, foot = 0.0f, wide = 0.0f, tall = -BETWEEN;
		bool shorten = behind != nullptr || stage >= 1;
		bool loose = false; // (nothing clear even at an edge: the rule of a vessel's middle above is dropped, and told by the tests)
		// (Stage 1909) the one placed second stands under the first, their lines one; else beside it, its line slanting. That is its
		// place, not a want of one: nothing is cut for it
		const bool paired = std::any_of(vessels.begin(), vessels.end(), [&](const Worn &o) { return &o != &v && !o.behind && one_foot(o, v); });
		bool beside = false;
		// what stands in a rectangle reads down: the rectangle's name (and goal), then its own, before any place at their side
		bool straight = !v.rect && std::any_of(vessels.begin(), vessels.end(), [&](const Worn &o) { return o.rect && !o.behind && one_foot(o, v); });
		bool edge = false; // no place over its mouth clear of the cover: the short form at the cover's nearest edge
		for (;; shorten = true) {
			wide = 0.0f;
			tall = -BETWEEN;
			float goal_wide = 0.0f; // (the goal labels': what may not cover another mouth)
			for (HudLabel &l : v.labels) {
				l.shortened = shorten && !l.goal.empty();
				const labels::Type &lt = labels::TYPES[static_cast<size_t>(l.type)];
				const float w = l.shortened ? std::min(l.full_w, GOAL_TAB) : l.plate ? plate_width(lt, l.shown) : l.full_w;
				wide = std::max(wide, w);
				goal_wide = l.goal.empty() ? goal_wide : std::max(goal_wide, w);
				tall += l.h + BETWEEN;
			}
			const float half = wide / 2;
			float lo = behind ? behind->x + behind->w + half + 2.0f : edge ? left + half : std::max(left + half, v.ax + HELD - half);
			float hi = behind ? right - half : edge ? right - half : std::min(right - half, v.ax - HELD + half);
			if (beside) {
				lo = std::max(left, v.room_l) + half;
				hi = std::min(right, v.room_r) - half;
			} else if (!behind && !edge && v.room_r - v.room_l >= wide) { // (between its neighbours' lines)
				lo = std::max(lo, v.room_l + half);
				hi = std::min(hi, v.room_r - half);
			}
			const float home = std::clamp(v.ax, lo, std::max(lo, hi));
			const float foot0 = std::min(v.ay + LEAD, bot - tall); // (the stack's top)
			foot = foot0;
			x = home;
			bool found = false;
			for (;;) {
				const auto clear = [&](float c) {
					const Rect r{ c - half, foot, wide, tall };
					if (c < lo - 0.01f || c > hi + 0.01f) {
						return false;
					}
					for (const Rect &o : fixed) {
						if (r.x < o.x + o.w - 0.01f && o.x < r.x + r.w - 0.01f && r.y < o.y + o.h - 0.01f && o.y < r.y + r.h - 0.01f) {
							return false; // on the checklist, a card, a drawer
						}
					}
					for (const Rect &ctl : controls) {
						const Rect o{ ctl.x - RING_REACH, ctl.y - RING_REACH, ctl.w + 2.0f * RING_REACH, ctl.h + 2.0f * RING_REACH };
						if (r.x < o.x + o.w - 0.01f && o.x < r.x + r.w - 0.01f && r.y < o.y + o.h - 0.01f && o.y < r.y + r.h - 0.01f) {
							return false; // on a control's place
						}
					}
					for (size_t p = 0; p < placed.size(); ++p) {
						const Rect &o = placed[p];
						const bool across = r.x < o.x + o.w + APART - 0.01f && o.x < r.x + r.w + APART - 0.01f;
						if (across && r.y < o.y + o.h + APART - 0.01f && o.y < r.y + r.h + APART - 0.01f) {
							return false; // on a stack
						}
						if (!behind && !edge && !beside && !one_foot(vessels[p], v) && v.ax > o.x - HELD / 2 && v.ax < o.x + o.w + HELD / 2 && o.y < foot && o.y + o.h > v.ay) {
							return false; // its line through a stack
						}
					}
					if (!behind) {
						for (const auto &[bid, br] : bodies) { // never under another vessel: not on it, nor under its middle
							if (bid == v.labels.front().item || bid == v.carrier) {
								continue;
							}
							const float mid = br.x + br.w / 2.0f, foot_of = br.y + br.h;
							if (r.x < br.x + br.w && br.x < r.x + r.w && r.y < br.y + br.h && br.y < r.y + r.h) {
								return false;
							}
							if (!loose && !v.rect && mid > r.x && mid < r.x + r.w && foot_of < r.y + 1.0f && r.y - foot_of < 160.0f) {
								return false;
							}
						}
					}
					if (!behind && !edge) {
						if (!std::none_of(lines.begin(), lines.end(), [&](const Line &n) { return n.x > r.x - HELD / 2 && n.x < r.x + r.w + HELD / 2 && n.to > r.y && n.from < r.y + r.h; })) {
							return false;
						}
					}
					return true;
				};
				// the free place nearest its vessel's middle, beside the stacks and lines in its way
				found = clear(home);
				x = home;
				const auto try_at = [&](float c) {
					if (clear(c) && (!found || std::abs(c - v.ax) < std::abs(x - v.ax))) {
						found = true;
						x = c;
					}
				};
				if (!found && !straight) {
					for (const Rect &o : placed) {
						try_at(o.x - APART - half);
						try_at(o.x + o.w + APART + half);
					}
					for (const Rect &o : fixed) {
						try_at(o.x - APART - half);
						try_at(o.x + o.w + APART + half);
					}
					for (const Line &n : lines) {
						try_at(n.x - HELD / 2 - half);
						try_at(n.x + HELD / 2 + half);
					}
					for (const auto &[bid, br] : bodies) {
						try_at(br.x - APART - half);
						try_at(br.x + br.w + APART + half);
					}
				}
				if (found) {
					break;
				}
				float lower = bot - tall; // the next tier: under the nearest of the stacks' bottoms above it
				for (const Rect &o : placed) {
					if (o.y + o.h + APART > foot + 0.01f) {
						lower = std::min(lower, o.y + o.h + APART);
					}
				}
				for (const Rect &o : fixed) { // on a card or the checklist, to the first tier clear of its bottom
					if (o.y < foot + tall - 0.01f && o.y + o.h > foot + 0.01f && o.y + o.h + 1.0f > foot + 0.01f) {
						lower = std::min(lower, o.y + o.h + 1.0f);
					}
				}
				if (lower <= foot + 0.01f) {
					break; // (no tier left)
				}
				foot = lower;
			}
			if (found) {
				break;
			}
			if (straight) {
				straight = false;
				continue;
			}
			if (shorten && paired && !beside && !edge && !behind) {
				beside = true;
				continue;
			}
			if (shorten && !edge && !behind) {
				beside = false;
				edge = true;
				continue;
			}
			if (shorten && !loose) {
				loose = true;
				continue;
			}
			if (shorten) {
				x = home; // (no room at all, short form and all: left over its mouth on the lowest tier)
				foot = foot0;
				break;
			}
		}
		if (edge || loose) {
			failed.push_back(k);
		}
		const float half = wide / 2;
		placed.push_back(Rect{ x - half, foot, wide, tall });
		lines.push_back(Line{ v.ax, v.ay, foot });
		float under = foot; // (the top of the next label)
		for (HudLabel &l : v.labels) {
			if (l.shortened) {
				l.w = std::min(l.full_w, GOAL_TAB);
			} else if (l.plate) {
				l.w = plate_width(labels::TYPES[static_cast<size_t>(l.type)], l.shown);
			} else {
				l.w = l.full_w;
			}
			// each over the line, however narrow; one behind a drawer stands at its edge, the leader running on behind it
			const float reach = behind || edge || beside ? 1.0e6f : std::max(0.0f, l.w / 2 - HELD);
			l.dx = std::clamp(x, v.ax - reach, v.ax + reach) - v.ax;
			l.dy = under + l.h - v.ay;
			l.ax = v.ax;
			l.ay = v.ay;
			under += l.h + BETWEEN;
		}
	}
	if (failed.empty() || pass == MOST_PASSES) {
		break;
	}
	if (stage == 0) {
		stage = 1; // the goals short first
	} else { // then the plates of the vessels that failed, and those beside them, are cut
		// (Stage 1799) the widest plate among the failed is cut alone first: a neighbour's cut comes only when no failed plate is left to shorten,
		// so a plate that fits once the widest is cut is not cut for it ("second dye" stays whole beside "dye: yellow below pH 6, ...")
		const auto plate_w = [&](size_t k) {
			float w = 0.0f;
			for (const HudLabel &l : vessels[k].labels) {
				if (l.plate && plate_width(labels::TYPES[static_cast<size_t>(l.type)], l.shown) > 0.0f) {
					w = std::max(w, plate_width(labels::TYPES[static_cast<size_t>(l.type)], l.shown));
				}
			}
			return w;
		};
		size_t widest = failed.front();
		for (const size_t k : failed) { // (the widest of those not yet cut three times)
			const bool open_k = vessels[k].cut < 3, open_w = vessels[widest].cut < 3;
			widest = (open_k && !open_w) || (open_k == open_w && plate_w(k) > plate_w(widest)) ? k : widest;
		}
		if (plate_w(widest) > 0.0f && vessels[widest].cut < 3) {
			++vessels[widest].cut;
		} else {
			// (Stage 1921) beside it is where the two plates could meet: in its row, and no further off than both are wide
			const auto widest_of = [](const Worn &v) {
				float w = 0.0f;
				for (const HudLabel &l : v.labels) {
					w = std::max(w, l.full_w);
				}
				return w;
			};
			bool any = false;
			for (const size_t k : failed) {
				for (size_t j = k > 0 ? k - 1 : 0; j <= std::min(k + 1, vessels.size() - 1); ++j) {
					const Worn &a = vessels[k], &b = vessels[j];
					if (std::abs(a.ay - b.ay) <= ROW && std::abs(a.ax - b.ax) <= widest_of(a) + widest_of(b)) {
						++vessels[j].cut;
						any = any || std::any_of(b.labels.begin(), b.labels.end(), [](const HudLabel &l) { return l.plate; });
					}
				}
			}
			if (!any) {
				break; // (nothing to cut that would make room)
			}
		}
	}
	}
	// eased: from where each was held toward its place, and its fade (SM1: nothing on the screen at once)
	const bool first = hud_labels_at < 0.0;
	const float dt = first ? 0.0f : static_cast<float>(std::max(0.0, a11y_clock - hud_labels_at));
	hud_labels_at = a11y_clock;
	const float share = static_cast<float>(1.0 - chem::portable::exp(-3.0 * static_cast<double>(dt) / FOCUS_FADE_S));
	const float fade = dt / FOCUS_FADE_S;
	const auto toward = [](float from, float to, float most) { return from + std::clamp(to - from, -most, most); };
	const bool bar = pour_bar().has_value();
	const bool faint = !bar && faint_bars(); // (Stage 1745: the faint pair stands: the held vessel's own label gives way, as in a running pour; the target's stays)
	const std::optional<ChipRing> ring = chips_shown() ? std::optional<ChipRing>(chip_ring()) : std::nullopt;
	std::vector<HudLabel> before = std::move(hud_labels);
	hud_labels.clear();
	for (Worn &w : vessels) {
		for (HudLabel &l : w.labels) {
			const bool low = (bar && (w.item == drag || w.item == pour_over)) || (faint && w.item == drag);
			if (l.shortened && !l.goal.empty() && goal_lit(l.goal) > 0.0f) {
				l.w = l.full_w; // (Stage 1781) a short form under the pointer grows to its words (eased below, as any width)
			}
			l.lit = false;
			if (l.plate && l.shown != l.text) { // (Stage 1790) a plate's whole line, while the pointer is on the plate or on its vessel
				bool on = l.rect().has(pointer_screen_x, pointer_screen_y);
				for (const auto &[bid, br] : bodies) {
					on = on || (bid == l.item && br.has(pointer_screen_x, pointer_screen_y));
				}
				if (on) {
					l.lit = true;
					l.w = l.full_w;
					l.h = H; // (Stage 1826) the whole line, on one row)
				}
			}
			const auto was = std::find_if(before.begin(), before.end(), [&](const HudLabel &b) { return b.name == l.name; });
			const bool marked = l.answered || (l.met && labels::TYPES[static_cast<size_t>(l.type)].ticked);
			float alpha = first ? 1.0f : 0.0f, tick = marked ? 1.0f : 0.0f, lost_share = l.lost ? 1.0f : 0.0f;
			if (was != before.end()) {
				const float ex = l.dx - was->dx, ey = l.dy - was->dy;
				const float far = std::sqrt(ex * ex + ey * ey);
				const float step = std::min(far * share, SPEED * dt);
				l.dx = far > 0.5f ? was->dx + ex * step / far : l.dx;
				l.dy = far > 0.5f ? was->dy + ey * step / far : l.dy;
				alpha = was->alpha;
				tick = first ? tick : toward(was->tick, tick, fade);
				lost_share = first ? lost_share : toward(was->lost_share, lost_share, fade); // (Stage 1644, SM1)
				l.w = toward(was->w, l.w, SPEED * dt); // (SM1: a label widens to its answer, not at once)
				l.h = toward(was->h, l.h, SPEED / 10.0f * dt);
				before.erase(was);
			}
			l.tick = tick;
			l.lost_share = lost_share;
			const Rect r = l.rect();
			const auto meets = [&](const Rect &o) { return o.w > 0.0f && r.x < o.x + o.w && o.x < r.x + r.w && r.y < o.y + o.h && o.y < r.y + r.h; };
			l.ringed = ring && (meets(ring->head) || std::any_of(ring->chips.begin(), ring->chips.end(), [&](const auto &c) { return meets(c.second); }));
			// (Stage 1246) under the focused label's ring: faded, still told and still a stop
			const LabelRing *mine = open_ring();
			bool under = false;
			if (mine != nullptr && mine->label != l.name) {
				const ChipRing &chips = mine->last;
				under = std::any_of(chips.chips.begin(), chips.chips.end(), [&](const auto &c) { return meets(c.second); }) || meets(chips.head);
			}
			// (Stage 1798, the Judge) a plate the hover bar or its titles meet eases away, as under a ring, and back
			const bool bar_over = std::any_of(hud_bars_last.begin(), hud_bars_last.end(), [&](const std::pair<int, Bar> &b) {
				return meets(b.second.zone());
			});
			const bool card_over = slot_card.open && slot_card.at.w > 0.0f && meets(slot_card.at); // (an open second card: no plate or goal label is painted over it)
			l.ringed = l.ringed || bar_over || card_over;
			l.alpha = toward(alpha, l.ringed || under ? 0.0f : low ? LOW : 1.0f, fade);
			hud_labels.push_back(std::move(l));
		}
	}
	// (Stage 1246) the rings: the open one laid out about its label as it stands, a closed one fading where it was
	for (LabelRing &worn_ring : label_rings) {
		const auto at = std::find_if(hud_labels.begin(), hud_labels.end(), [&](const HudLabel &l) { return l.name == worn_ring.label; });
		worn_ring.open = worn_ring.open && at != hud_labels.end() && !hand_full() && !panel && draft.edit == Draft::None && a11y_layer() == 0;
		if (worn_ring.open) {
			worn_ring.last = label_chip_ring(*at);
		}
		worn_ring.alpha = toward(worn_ring.alpha, worn_ring.open ? 1.0f : 0.0f, fade);
	}
	std::erase_if(label_rings, [](const LabelRing &r) { return !r.open && r.alpha <= 0.0f; });
	for (HudLabel &l : before) { // no longer worn: faded out where it was
		l.alpha = toward(l.alpha, 0.0f, fade);
		l.gone = true;
		if (l.alpha > 0.0f) {
			hud_labels.push_back(std::move(l));
		}
	}
}

auto Ui::Impl::paint_labels() -> void {
	follow_labels();
	const int was = room_paint;
	room_paint = 0; // (the screen's own pixels: the same size at every zoom)
	const auto drawn_now = [&](const HudLabel &l) { return l.alpha > 0.0f && !label_covered(l.rect()); };
	// a line a vessel, from its lowest label straight down to its mouth (bent only while the stack eases over)
	std::string lined;
	for (const HudLabel &l : hud_labels) {
		if (drawn_now(l) && l.item != lined) {
			lined = l.item;
			const Rect r = l.rect();
			line(std::clamp(l.ax, r.x + 4.0f, r.x + r.w - 4.0f), r.y, l.ax, l.ay, faded(0x555555ffu, l.alpha), 1);
			circle(l.ax, l.ay, 2.5f, faded(0x555555ffu, l.alpha));
			line(l.ax, l.ay, l.ax - 4.0f, l.ay + 7.0f, faded(0x555555ffu, l.alpha), 1); // the arrow, pointing up at the vessel
			line(l.ax, l.ay, l.ax + 4.0f, l.ay + 7.0f, faded(0x555555ffu, l.alpha), 1);
		}
	}
	std::vector<const HudLabel *> order; // (Stage 1781) the label the pointer is on, grown from its tab, over the others
	for (const HudLabel &l : hud_labels) {
		if ((l.goal.empty() && !l.lit) || (!l.goal.empty() && goal_lit(l.goal) <= 0.0f)) {
			order.push_back(&l);
		}
	}
	for (const HudLabel &l : hud_labels) {
		if (l.lit || (!l.goal.empty() && goal_lit(l.goal) > 0.0f)) {
			order.push_back(&l);
		}
	}
	for (const HudLabel *lp : order) {
		const HudLabel &l = *lp;
		if (!drawn_now(l) || (!relabel_of.empty() && relabel_at == l.name)) {
			continue; // (Stage 1246: typed in: the field in its place)
		}
		const labels::Type &t = labels::TYPES[static_cast<size_t>(l.type)];
		const uint32_t fill = faded(t.fill, l.alpha), edge = faded(t.edge, l.alpha), ink = faded(t.ink, l.alpha), white = faded(0xffffffffu, l.alpha);
		const Rect r = l.rect();
		// (Stage 1644) THE FIRST ROW IS A ROW, whatever else the label carries: min(h, H) and not h. A lost label has a
		// second line as a held one does, and read as the whole card the name and the box dropped out of the top row and
		// the word "lost" sat on the bottom outline. Reading `lost` here was worse still: the gate on the empty hand turns
		// it off at a pick-up while the height is still easing, so the name and its box leapt 9 px at every pick-up on a
		// failed bench (SM1: nothing on the bench changes at once). For a plain label h IS H, so nothing else moves; a
		// MARKER (Shape::Disc) is H + 2 high, and min(h, H) puts its first row's middle where a plain label's sits,
		// which is what the row is for -- it is the whole card that is taller, not the row
		const float x = r.x, y = r.y, w = r.w, h = r.h, cy = y + std::min(h, H) / 2;
		const float sx0 = x + SIGN / 2; // the sign's middle
		if (t.ticked && t.sign == labels::Sign::Target && !l.goal.empty()) { // (Stage 1772) the goal's look, and the arrow
			for (const Goal &g : view.goals) {
				if (g.id == l.goal) {
					GoalLook k = goal_look_of(g, r, l.alpha, TEXT, GOAL_TAB);
					if (!goal_has_row(g)) { // the label's own eased share stands where the strip has no chip (author mode); with a row, the row's (Stage 1772: one look, one pace)
						k.met = l.tick;
						k.lost = l.lost_share;
					}
					k.number = goal_number(g);
					k.arrow = t.shape == labels::Shape::ArrowTag;
					k.words_alpha = l.full_w > GOAL_TAB + 1.0f ? std::clamp((r.w - GOAL_TAB) / (l.full_w - GOAL_TAB), 0.0f, 1.0f) : 1.0f;
					k.words = label_text(t, l.text.substr(l.text.find(' ') == std::string::npos || l.text[0] != '#' ? 0 : l.text.find(' ') + 1));
					paint_goal_look(k);
					break;
				}
			}
			continue;
		}
		// its outline and what fills it
		switch (t.shape) {
		case labels::Shape::Card:
			rect_fill(r, fill);
			outline(r, edge, 2);
			break;
		case labels::Shape::ArrowTag:
			rect_fill(r, fill);
			outline(r, edge, 2);
			// (Stage 1790: no pointer under the tag: the leader's arrow runs up from it to the vessel's foot)
			break;
		case labels::Shape::Pill:
			circle(x + h / 2, cy, h / 2, fill);
			circle(x + w - h / 2, cy, h / 2, fill);
			rect_fill(Rect{ x + h / 2, y, w - h, h }, fill);
			break;
		case labels::Shape::Disc: {
			// (Stage 1644, found in review, and my earlier answer mended only the comment) THE DISC IS CENTRED ON
			// ITSELF, not on the first row. A marker is H + 2 high and its circles have radius h / 2, so drawn about
			// `cy` -- the first row's middle, y + 15 -- they spanned y - 1 to y + 31 of a rect running y to y + 32:
			// a pixel proud at the top, and on a drawn-out disc the round ends out of line with the straight part.
			const float dy = y + h / 2; // (its own middle, so the ends and the bar agree at every height of the ease)
			if (w <= h + 0.5f) {
				circle(r.cx(), dy, h / 2, edge);
				circle(r.cx(), dy, h / 2 - 2, fill);
			} else { // (a longer mark: the disc drawn out)
				circle(x + h / 2, dy, h / 2, edge);
				circle(x + w - h / 2, dy, h / 2, edge);
				rect_fill(Rect{ x + h / 2, y, w - h, h }, edge);
				circle(x + h / 2, dy, h / 2 - 2, fill);
				circle(x + w - h / 2, dy, h / 2 - 2, fill);
				rect_fill(Rect{ x + h / 2, y + 2, w - h, h - 4 }, fill);
			}
			break;
		}
		case labels::Shape::Folded: {
			constexpr float FOLD = 9.0f;
			polygon({ x, y, x + w - FOLD, y, x + w, y + FOLD, x + w, y + h, x, y + h }, fill);
			polygon({ x + w - FOLD, y, x + w, y + FOLD, x + w - FOLD, y + FOLD }, faded(0xd8c890ffu, l.alpha));
			line(x, y, x + w - FOLD, y, edge, 1.5f);
			line(x + w - FOLD, y, x + w, y + FOLD, edge, 1.5f);
			line(x + w, y + FOLD, x + w, y + h, edge, 1.5f);
			line(x + w, y + h, x, y + h, edge, 1.5f);
			line(x, y + h, x, y, edge, 1.5f);
			break;
		}
		}
		// its texture
		switch (t.texture) {
		case labels::Texture::Solid:
			break;
		case labels::Texture::Hatched: // slanted strokes, and the edge dashed
			for (float k = x + h / 2; k + 10.0f <= x + w - h / 2; k += 9.0f) {
				line(k, y + h - 3, k + 10.0f, y + 3, faded(t.edge, 0.3f * l.alpha), 1);
			}
			for (float k = x + h / 2; k < x + w - h / 2; k += 10.0f) {
				const float end = std::min(k + 6.0f, x + w - h / 2);
				line(k, y, end, y, edge, 2);
				line(k, y + h, end, y + h, edge, 2);
			}
			for (int k = 0; k < 4; ++k) { // the ends' dashes
				const double a = PI * (0.5 + (k + 0.15) / 4.0), b = PI * (0.5 + (k + 0.75) / 4.0);
				const float ca = static_cast<float>(chem::portable::cos(a)) * h / 2, sa = static_cast<float>(chem::portable::sin(a)) * h / 2;
				const float cb = static_cast<float>(chem::portable::cos(b)) * h / 2, sb = static_cast<float>(chem::portable::sin(b)) * h / 2;
				line(x + h / 2 + ca, cy - sa, x + h / 2 + cb, cy - sb, edge, 2);
				line(x + w - h / 2 - ca, cy - sa, x + w - h / 2 - cb, cy - sb, edge, 2);
			}
			break;
		case labels::Texture::Dotted:
			for (float py_ = y + 5; py_ < y + h - 2; py_ += 8.0f) {
				for (float px_ = x + 5; px_ < x + w - 2; px_ += 8.0f) {
					circle(px_, py_, 1.0f, faded(t.edge, 0.35f * l.alpha));
				}
			}
			break;
		case labels::Texture::Ruled:
			for (float k = y + 8; k < y + h - 2; k += 7.0f) {
				line(x + 3, k, x + w - 3, k, faded(t.edge, 0.35f * l.alpha), 1);
			}
			break;
		}
		// its sign and its text
		std::string words = label_text(t, l.text);
		if (l.plate && !l.shown.empty() && r.w + 0.5f < width_of(t, l.text)) { // (Stage 1790) the words cut to the plate's room
			words = label_text(t, l.shown);
		}
		float tx = l.signless ? x + (w - static_cast<float>(typeset::width(words, TEXT))) / 2.0f : x + SIGN; // (Stage 1799) a place's name: in the middle
		if (!l.signless) switch (t.sign) {
		case labels::Sign::Flask:
			rect_fill(Rect{ x, y, SIGN - 6, h }, edge);
			{
				const float m = x + (SIGN - 6) / 2;
				line(m - 3, cy - 9, m + 3, cy - 9, white, 1.5f);
				line(m - 2, cy - 9, m - 2, cy - 2, white, 1.5f);
				line(m + 2, cy - 9, m + 2, cy - 2, white, 1.5f);
				line(m - 2, cy - 2, m - 8, cy + 8, white, 1.5f);
				line(m + 2, cy - 2, m + 8, cy + 8, white, 1.5f);
				line(m - 8, cy + 8, m + 8, cy + 8, white, 1.5f);
			}
			break;
		case labels::Sign::Question:
			circle(sx0, cy, 10, edge);
			text(sx0 - 4, cy + 5, "?", white, TEXT);
			break;
		case labels::Sign::Target:
			circle(sx0, cy, 9, edge);
			circle(sx0, cy, 7, white);
			circle(sx0, cy, 3, edge);
			break;
		case labels::Sign::Letter: // the text itself, bold, in the middle
			tx = r.cx() - CHAR * static_cast<float>(characters(words)) / 2;
			text(tx + 0.7f, cy + 6, words, ink, TEXT);
			break;
		case labels::Sign::Pencil:
			line(sx0 - 6, cy + 6, sx0 + 7, cy - 7, faded(0x555555ffu, l.alpha), 5);
			polygon({ sx0 - 10, cy + 10, sx0 - 8, cy + 4, sx0 - 4, cy + 8 }, ink);
			break;
		}
		if (const size_t at = l.strong.empty() ? std::string::npos : words.find(l.strong); at != std::string::npos) { // (Stage 1799) a marked word: bold, red
			const std::string before = words.substr(0, at);
			text(tx, cy + 6, before, ink, TEXT);
			const float sx = tx + static_cast<float>(typeset::width(before, TEXT));
			const uint32_t red = faded(0xc0262cffu, l.alpha);
			bold(sx, cy + 6, l.strong, red, TEXT);
			text(sx + static_cast<float>(typeset::width(l.strong, TEXT)) + 1.0f, cy + 6, words.substr(at + l.strong.size()), ink, TEXT);
		} else {
			float row = cy + 6; // (Stage 1826) a wrapped plate: a line under a line
			for (const std::string &part : plate_lines(words)) {
				text(tx, row, part, ink, TEXT);
				row += LINE;
			}
		}
		if (!l.held.empty()) { // (Stage 1246) under a wrong guess, what was held
			std::string under = "it held " + held_words(view.items[static_cast<size_t>(item_index(l.item))].started, false);
			text(x + SIGN, cy + 6 + SECOND, label_text(labels::TYPES[0], under), faded(t.ink, l.alpha * l.tick), TEXT);
		}
		if (l.answered && !l.judged) {
			const Rect box{ x + w - TICK, cy - 8, 16, 16 };
			rect_fill(box, faded(0xffffffffu, l.alpha * l.tick));
			outline(box, faded(t.edge, l.alpha * l.tick), 2);
			if (l.right) {
				const uint32_t green = faded(0x1a8a3affu, l.alpha * l.tick);
				line(box.x + 3, box.y + 8, box.x + 7, box.y + 13, green, 3);
				line(box.x + 7, box.y + 13, box.x + 15, box.y + 2, green, 3);
			} else {
				const uint32_t red = faded(0xc0262cffu, l.alpha * l.tick);
				line(box.x + 3, box.y + 3, box.x + 13, box.y + 13, red, 3);
				line(box.x + 13, box.y + 3, box.x + 3, box.y + 13, red, 3);
			}
		}
	}
	room_paint = was;
}

// ---- (Stage 1246) the ring of actions about a focused label: Stage 738's ring (`ring_about`), its chips the type's

auto Ui::Impl::open_ring() const -> const LabelRing * {
	for (const LabelRing &r : label_rings) {
		if (r.open) {
			return &r;
		}
	}
	return nullptr;
}

auto Ui::Impl::close_ring() -> void {
	for (LabelRing &r : label_rings) {
		r.open = false;
	}
}

auto Ui::Impl::ring_names(const HudLabel &l) const -> std::vector<std::string> {
	std::vector<std::string> out;
	for (const std::string_view action : labels::TYPES[static_cast<size_t>(l.type)].actions) {
		if (!action.empty()) {
			out.push_back(l.name + ":" + std::string(action));
		}
	}
	return out;
}

auto Ui::Impl::ring_words(const HudLabel &l, const std::string &action) const -> std::string {
	if (action == "counts") {
		return "what counts";
	}
	if (action == "answer") {
		return !l.answered ? "a guess, to check" : l.judged ? "what it held" : l.right ? "right" : "wrong";
	}
	return action; // ("progress", "edit", "remove")
}

auto Ui::Impl::ring_value(const HudLabel &l, const std::string &action) const -> std::string {
	if (action == "answer") {
		return !l.answered ? std::string() : l.judged ? "it held " + l.held : l.right ? "right" : "wrong: it held " + l.held;
	}
	for (const Goal &g : view.goals) {
		if (g.id != l.goal || goal_anchor(view, g) != l.item) {
			continue;
		}
		if (action == "progress") {
			// (Stage 1644, found in the second review) a lost goal reads "lost" here too, on the screen and in the
			// tree: "0 %" is what a goal not yet begun reads, and the changelog says a lost goal is drawn as lost in
			// every place a goal is drawn. Behind `lost_shown()`, as every other telling of the loss is.
			if (g.lost && lost_shown()) {
				return "lost";
			}
			return goal_state(g); // (Stage 1758) the one telling: "met", "NN %", "open" (what the row and the card say)
		}
		if (action == "counts") {
			if (goal_asks_name(g) || !g.sort.place.empty()) {
				return goal_words(g);
			}
			std::string out;
			for (const GoalTerm &t : g.terms) {
				out += (out.empty() ? "" : "; ") + term_name(t) + " " + op_name(t.comparison.op) + " " + shown(t.quantity, t.comparison.a);
			}
			if (g.for_s > 0.0) {
				out += text_of("; held for %g s", g.for_s);
			}
			if (g.kept) { // (Stage 1802)
				out += "; once is enough";
			}
			if (const std::string first = goal_waits_for(g); !first.empty()) { // (Stage 1829)
				out += "; after: " + first;
			}
			return out;
		}
	}
	return {};
}

// the box over the ring: a text cut on the label in full, what a pressed chip reads, what a wrong guess held
auto Ui::Impl::ring_lines(const HudLabel &l, const std::string &read) const -> std::vector<std::string> {
	std::vector<std::string> out;
	const auto add = [&](const std::string &s) {
		for (std::string &line : wrapped(s, 34)) {
			out.push_back(std::move(line));
		}
	};
	if (characters(l.text) > SHOWN_MOST) {
		add(l.text);
	}
	if (read == "counts") { // (a line each: its terms, its hold)
		const std::string counts = ring_value(l, "counts");
		for (size_t at = 0; at < counts.size();) {
			const size_t end = std::min(counts.find("; ", at), counts.size());
			add(counts.substr(at, end - at));
			at = end + 2;
		}
	} else if (read == "progress") {
		add("progress: " + ring_value(l, "progress"));
	}
	if (l.answered && (!l.right || l.judged)) {
		add("it held " + l.held);
	}
	return out;
}

auto Ui::Impl::label_chip_ring(const HudLabel &l) const -> ChipRing {
	std::vector<std::pair<std::string, float>> chips;
	for (const std::string &name : ring_names(l)) {
		const std::string words = ring_words(l, name.substr(name.rfind(':') + 1));
		chips.emplace_back(name, std::clamp(8.4f * static_cast<float>(words.size()) + 28.0f, 96.0f, 300.0f));
	}
	// its box's room kept for all it may read, so a chip stays where it is as one is pressed (SM1)
	const size_t lines = std::max(ring_lines(l, "counts").size(), ring_lines(l, "progress").size());
	return ring_about(l.rect(), chips, 300.0f, lines == 0 ? 0.0f : 12.0f + 18.0f * static_cast<float>(lines));
}

auto Ui::Impl::ring_chip(std::string_view name) const -> std::optional<Rect> {
	const LabelRing *ring = open_ring();
	const HudLabel *l = ring != nullptr ? hud_label(ring->label) : nullptr;
	if (l != nullptr) {
		for (const auto &[n, r] : label_chip_ring(*l).chips) {
			if (n == name) {
				return r;
			}
		}
	}
	return std::nullopt;
}

auto Ui::Impl::label_at(float x, float y) const -> bool {
	const LabelRing *ring = open_ring();
	const HudLabel *l = ring != nullptr ? hud_label(ring->label) : nullptr;
	if (l == nullptr) {
		return false;
	}
	const ChipRing chips = label_chip_ring(*l);
	return std::any_of(chips.chips.begin(), chips.chips.end(), [&](const auto &c) { return c.second.has(x, y); });
}

auto Ui::Impl::label_leave(float x, float y) -> void {
	const LabelRing *ring = open_ring();
	if (ring == nullptr) {
		return;
	}
	const HudLabel *l = hud_label(ring->label);
	if (l == nullptr || !label_chip_ring(*l).zone.has(x, y)) {
		close_ring();
	}
}

auto Ui::Impl::labels_take() const -> bool {
	return !(hand_full() || drag >= 0 || panel || draft.edit != Draft::None || menu || a11y_layer() != 0);
}

auto Ui::Impl::label_press(float x, float y) -> bool {
	if (!labels_take()) {
		return false;
	}
	if (const LabelRing *ring = open_ring()) {
		const HudLabel *l = hud_label(ring->label);
		for (const std::string &name : l != nullptr ? ring_names(*l) : std::vector<std::string>()) {
			const std::optional<Rect> r = ring_chip(name);
			if (!r || !r->has(x, y)) {
				continue;
			}
			const std::string action = name.substr(name.rfind(':') + 1), item = l->item, label = l->name;
			const int i = item_index(item);
			if (action == "counts" || action == "progress") {
				for (LabelRing &o : label_rings) {
					o.read = o.open ? action : o.read;
				}
			} else if ((action == "edit" || action == "remove") && i >= 0 && allowed_click("relabel:" + item)) {
				close_ring();
				if (action == "remove") {
					act({ { "do", "relabel" }, { "item", item }, { "text", "" } });
					refresh();
				} else { // (Stage 1170's field, at the label)
					choose_only(i);
					relabel_of = item;
					relabel_at = label;
					relabel_text = view.items[static_cast<size_t>(i)].second_label;
				}
				kb_focus = kb_focus == name ? label : kb_focus;
			}
			return true;
		}
	}
	for (const HudLabel &l : hud_labels) {
		if (hud_label(l.name) == &l && l.rect().has(x, y)) {
			if (const LabelRing *ring = open_ring(); ring == nullptr || ring->label != l.name) {
				close_ring();
				std::erase_if(label_rings, [&](const LabelRing &r) { return r.label == l.name; });
				LabelRing made;
				made.label = l.name;
				made.last = label_chip_ring(l);
				label_rings.push_back(std::move(made));
			}
			return true;
		}
	}
	return false;
}

auto Ui::Impl::paint_label_ring() -> void {
	const int was = room_paint;
	room_paint = 0;
	for (const LabelRing &ring : label_rings) {
		const auto at = std::find_if(hud_labels.begin(), hud_labels.end(), [&](const HudLabel &l) { return l.name == ring.label; });
		if (ring.alpha <= 0.0f || at == hud_labels.end()) {
			continue;
		}
		const float a = ring.alpha;
		const ChipRing &r = ring.last;
		for (const auto &[name, c] : r.chips) {
			line(c.cx(), c.cy(), r.target.cx(), r.target.cy(), faded(0x3c3e425au, a), 1.5f);
		}
		const std::vector<std::string> lines = ring_lines(*at, ring.read);
		if (r.head.w > 0.0f && !lines.empty()) {
			rect_fill(r.head, faded(PANEL_FILL, a));
			outline(r.head, faded(GLASS, a), 1);
			float y = r.head.y + 20.0f;
			for (const std::string &s : lines) {
				text(r.head.x + 10, y, s, faded(INK, a), 15);
				y += 18.0f;
			}
		}
		for (const auto &[name, c] : r.chips) {
			const std::string words = ring_words(*at, name.substr(name.rfind(':') + 1));
			rect_fill(c, faded(BUTTON, a));
			outline(c, faded(GLASS, a), 1);
			text(c.cx() - 4.2f * static_cast<float>(words.size()), c.cy() + 5, words, faded(INK, a), 15);
		}
	}
	if (Rect r; !relabel_of.empty() && !relabel_at.empty() && relabel_rect(selected, r)) {
		rect_fill(r, rgba(30, 30, 30));
		outline(r, GUIDE, 2);
		text(r.x + 8, r.y + 20, "your label: " + relabel_text + "_", INK, 16);
	}
	room_paint = was;
}

} // namespace lab
