// (Stage 1513, GAME_SPEC §13.5 "The goal strip"; the user's q1559: B, the corner stack, dark chips, a percent, only the
// goals handed in) a bench's handed-in game goals on the HUD: a chip each, stacked in the room's top-left corner, its
// target sign, its name, its way (a bar, or counted by terms where the bench keeps what a term reads, or a box) and its
// state in words. A press opens Storage at its slot: Storage stays the one road a thing is handed in by.
#include "ui_impl.hpp"

#include <algorithm>
#include "chem/math.hpp"

#include <cmath>

namespace lab {

namespace {

uint32_t faded(uint32_t colour, float share) {
	const float a = static_cast<float>(colour & 0xffu) * std::clamp(share, 0.0f, 1.0f);
	return (colour & 0xffffff00u) | static_cast<uint32_t>(std::lround(a));
}

uint32_t mix(uint32_t a, uint32_t b, float t) {
	t = std::clamp(t, 0.0f, 1.0f);
	uint32_t out = 0;
	for (int s = 0; s < 32; s += 8) {
		const float ca = static_cast<float>((a >> s) & 0xffu), cb = static_cast<float>((b >> s) & 0xffu);
		out |= static_cast<uint32_t>(std::lround(ca + (cb - ca) * t)) << s;
	}
	return out;
}

constexpr uint32_t TRACK = 0x3a4048ffu, STEEL = 0x8fa6bdffu, SIGN_BLUE = 0x8fb8e0ffu, TICK_BOX = 0x1a8a3affu;
constexpr std::size_t NAME_MOST = 36; // characters on the chip; the tree says all of it

} // namespace

// the goals it shows: the bench's game goals handed in to a slot (no item: a vessel's own goal is on its label), in order
auto Ui::Impl::strip_goals() const -> std::vector<const Goal *> {
	std::vector<const Goal *> out;
	for (const Goal &g : view.goals) {
		if (g.game && g.item.empty() && !author_goals()) {
			out.push_back(&g);
		}
	}
	return out;
}

// where the stack begins: the room's top-left corner, right of a left panel that is open
// (Stage 1574) its top: 76, or under the shadow lab's switch while a pair stands (it covered "both": Playtest's find)
auto Ui::Impl::goal_strip_y() const -> float {
	if (lab && lab.held->ideal() != nullptr) {
		const Rect s = shadow_rect(0);
		return std::max(76.0f, s.y + s.h + 8.0f);
	}
	return 76.0f;
}

auto Ui::Impl::goal_strip_x() const -> float {
	float x = 12.0f;
	for (const Drawer d : { Drawer::Supplies, Drawer::Circuit }) {
		if (drawer_shown(d)) {
			const Rect p = panel_open(d);
			x = std::max(x, p.x + p.w + 12.0f);
		}
	}
	if (debug_open) {
		x = std::max(x, 656.0f);
	}
	return x;
}

auto Ui::Impl::goal_chip_rect(std::size_t k) const -> Rect {
	const std::size_t row = k % GOAL_CHIPS_A_COLUMN, column = k / GOAL_CHIPS_A_COLUMN;
	return Rect{ goal_strip_shown_x + static_cast<float>(column) * (GOAL_CHIP_W + 12.0f), goal_strip_shown_y + static_cast<float>(row) * (GOAL_CHIP_H + 6.0f), GOAL_CHIP_W, GOAL_CHIP_H };
}

// whether the bench keeps what a goal's terms read from a player (§13.10, Stage 1517's classes): then it is counted by
// terms met, never shown as an amount
auto Ui::Impl::goal_counted(const Goal &g, const std::string &held) const -> bool {
	if (!view.limits.card_values) {
		return true;
	}
	if (!view.secret) {
		return false;
	}
	return std::any_of(g.terms.begin(), g.terms.end(), [&](const GoalTerm &t) {
		const std::string kept = secret_class(t.quantity);
		return !kept.empty() && view.limits.hides(held, kept);
	});
}

auto Ui::Impl::held_in_slot(int slot) const -> std::string {
	for (const ItemView &v : view.items) {
		if (v.place == "outbox" && v.slot == slot) {
			return v.id;
		}
	}
	return {};
}

// a goal's way as the strip shows it, 0 to 1: its progress (the lab's); its terms met of all, counted; a box's, 0 or 1
auto Ui::Impl::goal_way(const Goal &g, int &met_terms) const -> float {
	const std::string held = held_in_slot(g.slot);
	met_terms = 0;
	for (const GoalTerm &t : g.terms) {
		const std::optional<double> now = held.empty() ? std::nullopt : measure(view, Quantity{ held, t.quantity.what, t.quantity.measure });
		met_terms += now && meets(t.comparison, *now, std::nullopt) ? 1 : 0;
	}
	if (g.met) {
		met_terms = static_cast<int>(g.terms.size());
		return 1.0f;
	}
	if (g.shown == "box") {
		return 0.0f;
	}
	if (goal_counted(g, held)) {
		return g.terms.empty() ? 0.0f : static_cast<float>(met_terms) / static_cast<float>(g.terms.size());
	}
	return static_cast<float>(std::clamp(g.progress, 0.0, 1.0));
}

// its state in words, as the tree says it and the chip shows it: open, NN %, n of m terms met, not met (a box), met
auto Ui::Impl::goal_state(const Goal &g) const -> std::string {
	const std::string held = held_in_slot(g.slot);
	if (g.met) {
		return "met";
	}
	if (held.empty()) {
		return "open";
	}
	if (g.shown == "box") {
		return "not met";
	}
	int met_terms = 0;
	const float way = goal_way(g, met_terms);
	if (goal_counted(g, held)) {
		return std::to_string(met_terms) + " of " + std::to_string(g.terms.size()) + " terms met";
	}
	return std::to_string(static_cast<int>(std::floor(way * 100.0f))) + " %";
}

// each frame: the chips follow their goals (a fill eased toward its way, most of it in 0.15 s, at most a whole bar in
// 0.5 s; met crossfaded over 0.25 s), the stack fades with Storage and eases to its corner (SM1: nothing at once)
auto Ui::Impl::ease_goal_strip(double seconds) -> void {
	const float dt = static_cast<float>(std::clamp(seconds, 0.0, 0.05));
	const std::vector<const Goal *> goals = strip_goals();
	if (const Lab *now = lab ? lab.held.get() : nullptr; now != goal_chips_of) { // a bench just opened shows it at once
		goal_chips_of = now;
		goal_chips.clear();
		goal_strip_shown_x = goal_strip_x();
		goal_strip_shown_y = goal_strip_y();
		goal_strip_alpha = drawer_shown(Drawer::Storage) ? 0.0f : 1.0f;
		for (const Goal *g : goals) {
			int n = 0;
			GoalChip c;
			c.id = g->id;
			c.fill = goal_way(*g, n);
			c.met = g->met ? 1.0f : 0.0f;
			goal_chips.push_back(c);
		}
		return;
	}
	const float target_alpha = drawer_shown(Drawer::Storage) || spoil_shown() != nullptr ? 0.0f : 1.0f;
	const float fade = dt / 0.15f;
	goal_strip_alpha = target_alpha > goal_strip_alpha ? std::min(target_alpha, goal_strip_alpha + fade) : std::max(target_alpha, goal_strip_alpha - fade);
	const float to_x = goal_strip_x();
	const float k = 1.0f - static_cast<float>(chem::portable::pow(0.05, static_cast<double>(dt) / 0.15)); // most of the way in 0.15 s
	const float step = std::clamp((to_x - goal_strip_shown_x) * k, -1500.0f * dt, 1500.0f * dt);
	goal_strip_shown_x = std::fabs(to_x - goal_strip_shown_x) < 0.25f ? to_x : goal_strip_shown_x + step;
	const float to_y = goal_strip_y(); // (Stage 1574) eased the same way
	const float step_y = std::clamp((to_y - goal_strip_shown_y) * k, -1500.0f * dt, 1500.0f * dt);
	goal_strip_shown_y = std::fabs(to_y - goal_strip_shown_y) < 0.25f ? to_y : goal_strip_shown_y + step_y;
	std::vector<GoalChip> next;
	for (const Goal *g : goals) {
		auto it = std::find_if(goal_chips.begin(), goal_chips.end(), [&](const GoalChip &c) { return c.id == g->id; });
		GoalChip c = it != goal_chips.end() ? *it : GoalChip{ g->id, 0.0f, 0.0f };
		int n = 0;
		const float way = goal_way(*g, n);
		const float fill_step = std::clamp((way - c.fill) * k, -dt / 0.5f, dt / 0.5f);
		c.fill = std::fabs(way - c.fill) < 0.002f ? way : c.fill + fill_step;
		const float met_to = g->met ? 1.0f : 0.0f;
		c.met = met_to > c.met ? std::min(met_to, c.met + dt / 0.25f) : std::max(met_to, c.met - dt / 0.25f);
		next.push_back(c);
	}
	goal_chips = std::move(next);
}

auto Ui::Impl::goal_strip_moving() const -> bool {
	const float target_alpha = drawer_shown(Drawer::Storage) || spoil_shown() != nullptr ? 0.0f : 1.0f;
	if (goal_strip_alpha != target_alpha || goal_strip_shown_x != goal_strip_x() || goal_strip_shown_y != goal_strip_y()) {
		return !goal_chips.empty();
	}
	const std::vector<const Goal *> goals = strip_goals();
	for (std::size_t k = 0; k < goal_chips.size() && k < goals.size(); ++k) {
		int n = 0;
		if (goal_chips[k].fill != goal_way(*goals[k], n) || goal_chips[k].met != (goals[k]->met ? 1.0f : 0.0f)) {
			return true;
		}
	}
	return false;
}

// whether the strip is told and pressed: drawn, and not faded out under Storage or a card
auto Ui::Impl::goal_strip_on() const -> bool {
	return !goal_chips.empty() && goal_strip_alpha > 0.5f && !menu && !drawer_shown(Drawer::Storage) && spoil_shown() == nullptr;
}

// whether the strip is told (in the tree, its chips located and pressed): on, or, under the keys, Storage opened only by
// their passing (not pinned): a chip come to by Tab shuts it, as any name outside a panel does (Stage 679), so the ring
// reaches every chip whichever panel the keys passed through
auto Ui::Impl::goal_strip_told() const -> bool {
	if (goal_strip_on()) {
		return true;
	}
	return !goal_chips.empty() && kb_shown && !menu && spoil_shown() == nullptr && left_notes.pinned != Drawer::Storage;
}

auto Ui::Impl::paint_goal_strip() -> void {
	if (goal_chips.empty() || goal_strip_alpha <= 0.0f || menu) {
		return;
	}
	const std::vector<const Goal *> goals = strip_goals();
	const float a = goal_strip_alpha;
	for (std::size_t k = 0; k < goal_chips.size() && k < goals.size(); ++k) {
		const Goal &g = *goals[k];
		const GoalChip &c = goal_chips[k];
		const Rect r = goal_chip_rect(k);
		inset_box(r, a, INSET_FILL, mix(INSET_EDGE, GOOD, c.met));
		// its target sign, the one a goal's label wears on a vessel (label_types: goal, Sign::Target)
		const float sx = r.x + 16.0f, sy = r.y + 16.0f;
		circle(sx, sy, 8.0f, faded(SIGN_BLUE, a));
		circle(sx, sy, 6.0f, faded(INSET_FILL, a));
		circle(sx, sy, 3.0f, faded(SIGN_BLUE, a));
		std::string words = g.name;
		if (words.size() > NAME_MOST) {
			words = words.substr(0, NAME_MOST - 1) + "\u2026";
		}
		text(r.x + 30.0f, r.y + 21.0f, words, faded(INK, a), 14);
		// its way: a bar, or a segment a term where the bench keeps what they read, or a box's empty or full bar
		const Rect bar{ r.x + 10.0f, r.y + 34.0f, 224.0f, 8.0f };
		const uint32_t fill_colour = faded(mix(STEEL, GOOD, c.met), a);
		const std::string held = held_in_slot(g.slot);
		if (g.shown != "box" && goal_counted(g, held) && !g.terms.empty()) {
			const float n = static_cast<float>(g.terms.size()), gap = 4.0f, seg = (bar.w - gap * (n - 1.0f)) / n;
			for (std::size_t t = 0; t < g.terms.size(); ++t) {
				const Rect s{ bar.x + static_cast<float>(t) * (seg + gap), bar.y, seg, bar.h };
				rect_fill(s, faded(TRACK, a));
				const float own = std::clamp(c.fill * n - static_cast<float>(t), 0.0f, 1.0f); // (segments fill in turn)
				if (own > 0.0f) {
					rect_fill(Rect{ s.x, s.y, s.w * own, s.h }, fill_colour);
				}
			}
		} else {
			rect_fill(bar, faded(TRACK, a));
			if (c.fill > 0.0f) {
				rect_fill(Rect{ bar.x, bar.y, bar.w * c.fill, bar.h }, fill_colour);
			}
		}
		// its state at the right, in words (colour is never alone): open, NN %, n of m, not met, met with a tick box
		const std::string state = goal_state(g);
		const bool short_of = state != "open" && !g.met;
		const float wx = r.x + r.w - 70.0f;
		if (c.met > 0.0f) {
			const Rect box{ wx, r.y + 29.0f, 16.0f, 16.0f };
			rect_fill(box, faded(TICK_BOX, a * c.met));
			line(box.x + 3.0f, box.y + 8.0f, box.x + 7.0f, box.y + 12.0f, faded(0xffffffffu, a * c.met), 2.0f);
			line(box.x + 7.0f, box.y + 12.0f, box.x + 13.0f, box.y + 4.0f, faded(0xffffffffu, a * c.met), 2.0f);
			text(wx + 22.0f, r.y + 42.0f, "met", faded(GOOD, a * c.met), 13);
		}
		if (c.met < 1.0f) {
			// (met and still crossfading: the words it had as its way reached the end)
			const std::size_t n = g.terms.size();
			const std::string shown = !g.met ? state : g.shown == "box" ? std::string("not met") : goal_counted(g, held) ? std::to_string(n) + " of " + std::to_string(n) : std::string("100 %");
			const std::size_t cut = shown.find(" terms");
			text(wx, r.y + 42.0f, cut == std::string::npos ? shown : shown.substr(0, cut), faded(short_of || g.met ? INK : DIM, a * (1.0f - c.met)), 13);
		}
	}
}

// a press on a chip: Storage opened, pinned, at the goal's slot (where it is handed in)
auto Ui::Impl::goal_strip_press(float x, float y) -> bool {
	if (!goal_strip_told()) {
		return false;
	}
	// a panel opened over the corner is in front at once, while the strip eases aside (the debug panel, Supplies, a
	// circuit): a press on it is the panel's
	if ((debug_open && DEBUG.has(x, y)) || (drawer_shown(Drawer::Supplies) && panel_open(Drawer::Supplies).has(x, y)) || (drawer_shown(Drawer::Circuit) && panel_open(Drawer::Circuit).has(x, y))) {
		return false;
	}
	const std::vector<const Goal *> goals = strip_goals();
	for (std::size_t k = 0; k < goal_chips.size() && k < goals.size(); ++k) {
		if (goal_chip_rect(k).has(x, y)) {
			open_goal_slot(goals[k]->slot);
			return true;
		}
	}
	return false;
}

auto Ui::Impl::open_goal_slot(int slot) -> void {
	left_notes.pinned = Drawer::Storage;
	const std::vector<int> slots = shown_slots();
	const auto at = std::find(slots.begin(), slots.end(), slot);
	if (at != slots.end()) {
		const int i = static_cast<int>(at - slots.begin());
		if (i < storage_from || i >= storage_from + SHOWN_SLOTS) {
			storage_from = std::clamp(i, 0, storage_most_from());
		}
	}
}

auto Ui::Impl::goal_chip_of(const std::string &name, Rect &r) const -> const Goal * {
	if (!goal_strip_told() || name.rfind("goals:", 0) != 0) {
		return nullptr;
	}
	const std::string id = name.substr(6);
	const std::vector<const Goal *> goals = strip_goals();
	for (std::size_t k = 0; k < goal_chips.size() && k < goals.size(); ++k) {
		if (goals[k]->id == id) {
			r = goal_chip_rect(k);
			return goals[k];
		}
	}
	return nullptr;
}


// (Stage 1663, GAME_SPEC §13.26) WHAT THE LAB HELD BACK, over the room. `message` -- a refusal's reason, and the line
// this stage adds -- is painted in one place only, paint_readout (ui_readout.cpp), and that is the Details panel,
// which is shut unless it is hovered, pinned, opened or the debug view is on. A shut panel's commands leave the draw
// list, so the words were set and nothing at all was painted: Watch found it by reading and showed it by playing
// (message() reads the line at the first frame after every press while the drawn text never holds "packed", 240
// frames, thread on and off). It is not this stage's fault alone -- every refusal's reason on main is invisible the
// same way -- and Screen is building one notice line for all of them as their own stage. They asked me not to wait,
// so this draws its own, and becomes a call to theirs when it exists.
auto Ui::Impl::ease_held_back(double seconds) -> void {
	// A BENCH OF ITS OWN: words held back by the last bench say nothing about this one. (Watch played it: shake, wait,
	// reset, and the old line stood on the fresh bench at half strength or more for 172 frames. The very fault 1644
	// had an hour before, in the very same file, and I did not think to look for it here.)
	if (const Lab *whose = lab ? lab.held.get() : nullptr; whose != held_back_of) { // (not `bench`: Impl holds one)
		held_back_of = whose;
		held_back_shown.clear();
		held_back_for_s = 0.0;
		held_back_alpha = 0.0f;
	}
	const std::string &now = lab_view.held_back; // (not `held`: Impl has a field of that name, and -Wshadow is an error)
	held_back_shown = now.empty() ? held_back_shown : now; // (kept while it eases out, as the lost card's words are)
	// A TIME OF ITS OWN, and not the cap's. The cap passes about a second after the press, and a line that goes with
	// it stands at half strength or more for about a second -- for eight words. Watch asked for this and was right to:
	// when the line followed the cap I moved the test's "still there two seconds on" to "half a second after it
	// appears", which is a check loosened to fit the code, the very thing this session keeps being caught at. So the
	// line is held three seconds from the last telling, and only then eases out.
	held_back_for_s = now.empty() ? std::max(0.0, held_back_for_s - seconds) : HELD_BACK_S;
	const float want = held_back_for_s > 0.0 ? 1.0f : 0.0f; // (not `to`: Impl has one, and -Wshadow is an error here)
	// half a second each way: SM1, nothing appears at once. The step is clamped as the goal strip's is (Watch, by
	// reading): after a hitch of half a second a raw `seconds` would put the line up in one frame, ease or no ease.
	const float step = static_cast<float>(std::clamp(seconds, 0.0, 0.05)) / 0.5f;
	held_back_alpha = want > held_back_alpha ? std::min(want, held_back_alpha + step) : std::max(want, held_back_alpha - step);
	if (held_back_alpha <= 0.0f && now.empty()) {
		held_back_shown.clear();
	}
}

auto Ui::Impl::paint_held_back() -> void {
	if (held_back_alpha <= 0.0f || held_back_shown.empty() || menu) {
		return;
	}
	// OVER the bench, not under it: the bench runs from y 440 to 1040 (glassware.hpp: BENCH_H_PX 600) and the screen
	// is 1080 high, so a baseline at 1040 + 48 was off the bottom of it -- the words were drawn where nobody could
	// read them, and the foot of the screen is the replay strip's besides. Watch worked that out from the numbers
	// while my test was passing on it. Above the bench is clear of the goal strip (y 76) and the pills (y 16 to 56).
	const float y = BENCH.y - 20.0f;
	const float w = 9.0f * static_cast<float>(held_back_shown.size()); // (the font's own width is not asked of here)
	const Rect box{ BENCH.x + (BENCH.w - w) / 2.0f - 16.0f, y - 22.0f, w + 32.0f, 36.0f };
	rect_fill(box, faded(INSET_FILL, 0.85f * held_back_alpha));
	text(box.x + 16.0f, y, held_back_shown, faded(WARN, held_back_alpha), 16);
}

} // namespace lab
