// (Stage 1722: now a LIST of rows, GAME_SPEC §13.5 "The goal list"; a row each, its #n, label and small bar, a card on hover)
// (Stage 1513, GAME_SPEC §13.5 "The goal strip"; the user's q1559: B, the corner stack, dark chips, a percent, only the
// goals handed in) a bench's handed-in game goals on the HUD: a chip each, stacked in the room's top-left corner, its
// target sign, its name, its way (a bar, or counted by terms where the bench keeps what a term reads, or a box) and its
// state in words. A press opens Storage at its slot: Storage stays the one road a thing is handed in by.
#include <cstring>
#include "lab/names.hpp"
#include "ui_impl.hpp"

#include "lab/look_b.hpp"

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

constexpr uint32_t LOOK_BLUE = 0x1f6ba5ffu, LOOK_GREEN = 0x1d8a3affu, LOOK_RED = 0xc0262cffu, LOOK_ORANGE = 0xe8832aff, LOOK_INK = 0x1e1e1effu, LOOK_TRACK = 0xd9e5f0ffu;
constexpr uint32_t SIGN_BLUE = 0x8fb8e0ffu;
constexpr float ROW_TEXT_X = 48.0f, ROW_TEXT_SIZE = 13.0f, ROW_TAIL = 64.0f, ROW_TAB = 40.0f, PART_TEXT_SIZE = 12.0f; // the words start 48 px in (the tab, 40, and 8); the tail (the percent, "done" or "lost") takes the last 64

} // namespace

auto Ui::Impl::goal_plain(const Goal &g) const -> bool {
	const bool level = goal_of_level(g); // (Stage 1783: it has a way, as a vessel's)
	return g.shown == "box" || (g.item.empty() && g.slot <= 0 && !level && g.sort.place.empty() /* (Stage 1825: it has a way, a vessel at a time) */) || (view.secret && (level || !g.item.empty()) && goal_counted(g, g.item));
}

// (Stage 1783, GAME_SPEC §13.5 "A goal of the level") a goal of what every vessel holds together
auto Ui::Impl::goal_of_level(const Goal &g) const -> bool {
	return of_level(table_of(view.table), g);
}

// the goals it shows: the bench's game goals handed in to a slot (no item: a vessel's own goal is on its label), in order
auto Ui::Impl::strip_goals() const -> std::vector<const Goal *> {
	std::vector<const Goal *> out;
	for (const Goal &g : view.goals) {
		if (g.game && !author_goals()) { // (Stage 1722: every game goal is a row, a vessel's and a person's too: its #n is on its target; a press opens Storage only for a goal of a slot)
			out.push_back(&g);
		}
	}
	return out;
}

// where the stack begins: the room's top-left corner, right of a left panel that is open
// (Stage 1574) its top: 76, or under the shadow lab's switch while a pair stands (it covered "both": Playtest's find)
// (Stage 1790) the open puzzle's number and title stand above the checklist: its row begins TITLE_H lower
constexpr float TITLE_H = 28.0f;
// (Stage 1859) under the pointer: the name's letters grow from TITLE_SIZE to TITLE_GROWN, on a white card TITLE_CARD_H tall, its section's
// title over them at SECTION_SIZE. The foot of the name's line stays where it is: it grows up, away from the checklist
constexpr float TITLE_SIZE = 17.0f, TITLE_GROWN = 25.0f, SECTION_SIZE = 15.0f, TITLE_CARD_H = 52.0f, TITLE_PAD = 8.0f;
auto Ui::Impl::strip_title() const -> std::string {
	if (!lab || shown_k < 0 || shown_k >= static_cast<int>(catalogue.size()) || !catalogue[static_cast<size_t>(shown_k)].puzzle) {
		return {};
	}
	return catalogue[static_cast<size_t>(shown_k)].title; // ("12. Title": the place in the sequence, Stage 1648)
}

auto Ui::Impl::strip_section() const -> std::string {
	const SectionView *s = strip_title().empty() ? nullptr : section_of(catalogue[static_cast<size_t>(shown_k)].section);
	return s != nullptr ? s->title : std::string();
}

auto Ui::Impl::title_size() const -> float {
	return TITLE_SIZE + (TITLE_GROWN - TITLE_SIZE) * title_grown();
}

auto Ui::Impl::title_rect(float grown) const -> Rect {
	const std::string title = strip_title();
	const auto wide = [](const std::string &s, float size) { return static_cast<float>(typeset::width(s, size, typeset::Face::Bold)); };
	const float foot = goal_strip_shown_y - 4.0f;
	const Rect rest{ goal_strip_shown_x, foot - 22.0f, wide(title, TITLE_SIZE) + 8.0f, 22.0f };
	const Rect card{ goal_strip_shown_x - 4.0f, foot - TITLE_CARD_H + 2.0f, std::max(wide(title, TITLE_GROWN), wide(strip_section(), SECTION_SIZE)) + 2.0f * TITLE_PAD, TITLE_CARD_H };
	const auto between = [grown](float a, float b) { return a + (b - a) * grown; };
	return Rect{ between(rest.x, card.x), between(rest.y, card.y), between(rest.w, card.w), between(rest.h, card.h) };
}

auto Ui::Impl::title_hovered() const -> bool {
	if (!goal_strip_on() || hand_carry_on || pouring || strip_title().empty()) {
		return false;
	}
	return title_rect(title_grown()).has(pointer_screen_x, pointer_screen_y);
}

// (Stage 1790) the open puzzle's name over its checklist; (Stage 1859) grown under the pointer, its section's over it
auto Ui::Impl::paint_strip_title() -> void {
	const std::string title = strip_title();
	if (title.empty()) {
		return;
	}
	const float a = goal_strip_alpha, grown = title_grown();
	const float base = goal_strip_shown_y - 10.0f, left = goal_strip_shown_x + 4.0f;
	if (grown > 0.0f) {
		const Rect r = title_rect(grown);
		card(r, faded(0xffffffffu, a * grown), look_b::corner_of(r.h));
		bold(left, base - 26.0f, strip_section(), faded(LOOK_BLUE, a * grown), SECTION_SIZE);
	}
	bold(left, base, title, faded(LOOK_INK, a), title_size()); // (the checklist's own dark ink: white was unreadable on the grey room)
}

auto Ui::Impl::goal_strip_y() const -> float {
	const float title = strip_title().empty() ? 0.0f : TITLE_H;
	if (lab && lab.held->ideal() != nullptr) {
		const Rect s = shadow_rect(0);
		return std::max(76.0f + title, s.y + s.h + 8.0f + (title > 0.0f ? TITLE_CARD_H : 0.0f)); // (Stage 1859: the name clear of the switch, its card too)
	}
	return 76.0f + title;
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

auto Ui::Impl::goal_rows_h(std::size_t first, std::size_t end) const -> float {
	float sum = 0.0f;
	for (std::size_t n = first; n < end; ++n) {
		sum += GOAL_CHIP_H + GOAL_ROW_GAP + (n < goal_chips.size() ? goal_chips[n].part_room * GOAL_PART_H : 0.0f);
	}
	return sum;
}

auto Ui::Impl::goal_chip_rect(std::size_t k) const -> Rect {
	const std::size_t row = k % GOAL_CHIPS_A_COLUMN, column = k / GOAL_CHIPS_A_COLUMN;
	const float w = goal_chip_w();
	return Rect{ goal_strip_shown_x + static_cast<float>(column) * (w + 12.0f), goal_strip_shown_y + goal_rows_h(k - row, k), w, GOAL_CHIP_H };
}

// (Stage 1722, the review) a quantity that is only so or not: on a mark, in the hand, worn
static bool yes_no(const Quantity &q) {
	return q.what == "on_mark" || q.what == "in_hand" || q.what == "worn" || q.what == "worn_throughout";
}

// (Stage 1722, the inbox's ruling on request 1986) the list is as wide as its widest label, drawn in the screen's own font
// (typeset::width), and never under GOAL_CHIP_W: no row's words are cut
auto Ui::Impl::goal_chip_w() const -> float {
	float most = 0.0f;
	for (const Goal *g : strip_goals()) {
		most = std::max(most, static_cast<float>(typeset::width(goal_row_words(*g, true), ROW_TEXT_SIZE)));
		if (g->terms.size() > 1 && !view.secret && !goal_plain(*g)) { // (Stage 1814) room for any of its under lines, whole
			for (const GoalTerm &t : g->terms) {
				most = std::max(most, static_cast<float>(typeset::width(part_name(t) + part_words(*g, t), PART_TEXT_SIZE)) - ROW_TAIL + 16.0f);
			}
		}
	}
	return std::max(GOAL_CHIP_W, std::ceil(ROW_TEXT_X + most + ROW_TAIL));
}

// (Stage 1758) a term's name as the player reads it: no " (g)" unit after it (the value says its own) and no phase mark
// ("(s)", "(l)", "(aq)", "(g)") inside it
auto Ui::Impl::term_plain(const GoalTerm &t) const -> std::string {
	std::string w = term_name(t);
	for (bool cut = true; cut;) { // trailing " (unit)" groups
		cut = false;
		if (!w.empty() && w.back() == ')') {
			const size_t open = w.rfind(" (");
			if (open != std::string::npos && w.find(')', open) == w.size() - 1) {
				w.erase(open);
				cut = true;
			}
		}
	}
	for (const char *mark : { "(aq)", "(s)", "(l)", "(g)" }) {
		for (size_t at; (at = w.find(mark)) != std::string::npos;) {
			w.erase(at, std::strlen(mark));
		}
	}
	// the substance by its name where data/names.json has one ("water", not "H2O"); the formula stays where it has none
	if (const SubstanceName *n = name_of(t.quantity.what); n != nullptr && !t.quantity.what.empty()) {
		std::string head = what_name(t.quantity.what);
		for (const char *mark : { "(aq)", "(s)", "(l)", "(g)" }) {
			for (size_t at; (at = head.find(mark)) != std::string::npos;) {
				head.erase(at, std::strlen(mark));
			}
		}
		if (!head.empty() && w.compare(0, head.size(), head) == 0) {
			w = n->first() + w.substr(head.size());
		}
	}
	if (w.size() > 7 && w.compare(w.size() - 7, 7, " amount") == 0) {
		w.erase(w.size() - 7); // ("chloride ion amount": the unit says amount)
	}
	return w;
}

// (Stage 1758) THE SHARE: the way a goal stands as a whole percent, never 100 while it is open. Where a term has no way
// to go (a box, a piece of gear, a limit it began within) it counts 0 or 100 in `progress`; none where
//  the bench keeps what its terms read (a moving figure would tell), or where nothing is there to judge yet.
auto Ui::Impl::goal_share(const Goal &g) const -> std::optional<int> {
	if (g.met || (g.lost && lost_shown()) || !g.sort.place.empty() /* (Stage 1825: its words count) */ || !goal_judged(g) || goal_plain(g) || goal_counted(g, goal_held(g))) {
		return std::nullopt;
	}
	int met_terms = 0;
	return std::min(99, static_cast<int>(std::floor(goal_way(g, met_terms) * 100.0f)));
}

// (Stage 1814) what a vessel holds, g: what the line's first change is judged by
static double grams_held(const ItemView &v) {
	double g = 0.0;
	for (const SubstanceView &x : v.contents) {
		g += x.phase == 'g' || x.wall ? 0.0 : x.g;
	}
	return g;
}

auto Ui::Impl::goal_grams(const Goal &g) const -> double {
	const int i = item_index(goal_held(g));
	return i >= 0 ? grams_held(view.items[static_cast<std::size_t>(i)]) : 0.0;
}

// (Stage 1814, GAME_SPEC §13.5 "A goal of several parts") the part its row tells under it: the one furthest from met, once the
// goal's vessel holds anything and has changed since the bench was opened (no puzzle opens with the line standing). The part told
// stays told until it is met or another is clearly further off: two about as far do not take turns. Nothing on a bench that keeps
// what it holds secret: that there is something else in a cup, or how much, is what such a puzzle asks
auto Ui::Impl::goal_part(const Goal &g) const -> int {
	const std::string held = goal_held(g);
	if (g.met || g.lost || g.shares.size() != g.terms.size() || view.secret || !goal_judged(g) || goal_plain(g) || goal_counted(g, held)) {
		return -1;
	}
	const double now = goal_grams(g);
	const auto first = goal_first_g.find(g.id);
	bool begun = g.item.empty() || (first != goal_first_g.end() && std::fabs(now - first->second) > 0.01 + 0.01 * first->second);
	for (const GoalTerm &t : g.terms) { // (and after a load, or where only a part of it changed: a term's reading from where it began)
		const std::optional<double> v = begun ? std::nullopt : measure(view, Quantity{ held, t.quantity.what, t.quantity.measure });
		begun = begun || (v && t.started && std::fabs(*v - t.from) > 0.01 * std::max(std::fabs(t.comparison.a), std::fabs(t.from)));
	}
	if (!begun || (now <= 0.0 && !goal_of_level(g))) {
		return -1;
	}
	int furthest = -1;
	for (std::size_t k = 0; k < g.shares.size(); ++k) {
		if (g.shares[k] < 1.0 && (furthest < 0 || g.shares[k] < g.shares[static_cast<std::size_t>(furthest)])) {
			furthest = static_cast<int>(k);
		}
	}
	for (const GoalChip &c : goal_chips) {
		if (c.id == g.id && c.part >= 0 && furthest >= 0 && c.part < static_cast<int>(g.shares.size())) {
			const double told = g.shares[static_cast<std::size_t>(c.part)];
			if (told < 1.0 && told < 1.5 * g.shares[static_cast<std::size_t>(furthest)] + 0.02) {
				return c.part;
			}
		}
	}
	return furthest;
}

// (Stage 1814) a part's name as its line says it: with its state where the substance has more than one in the lab (salt, solid or dissolved)
auto Ui::Impl::part_name(const GoalTerm &t) const -> std::string {
	const chem::SpeciesTable &table = table_of(view.table);
	const chem::SpeciesId id = table.find(t.quantity.what);
	const SubstanceName *n = name_of(t.quantity.what);
	if (!table.has(id) || n == nullptr || n->species.size() < 2) {
		return term_plain(t);
	}
	static const char *const STATE[] = { "solid", "liquid", "gas", "dissolved" };
	const chem::Phase p = table.species(id).phase;
	return term_plain(t) + ", " + STATE[p == chem::Phase::Solid ? 0 : p == chem::Phase::Liquid ? 1 : p == chem::Phase::Gas ? 2 : 3];
}

// (Stage 1816) a figure as a goal writes it, without the zeros that say nothing: "2.100 g" is "2.1 g", "40.0 C" is "40 C"
auto Ui::Impl::plain_zeros(std::string s) -> std::string {
	const std::size_t dot = s.find('.');
	if (dot == std::string::npos) {
		return s;
	}
	std::size_t end = dot + 1;
	while (end < s.size() && s[end] >= '0' && s[end] <= '9') {
		++end;
	}
	std::size_t keep = end;
	while (keep > dot + 1 && s[keep - 1] == '0') {
		--keep;
	}
	s.erase(keep == dot + 1 ? dot : keep, end - (keep == dot + 1 ? dot : keep));
	return s;
}

// (Stage 1968) words in lines no wider than `w` as they are drawn, a figure kept with its unit
auto Ui::Impl::lines_within(const std::string &words, float w, float size) -> std::vector<std::string> {
	std::vector<std::string> out;
	size_t at = 0;
	while (at < words.size()) {
		size_t end = words.find(' ', at);
		if (end != std::string::npos && words[at] >= '0' && words[at] <= '9' && words.find(' ', end + 1) == std::string::npos) {
			end = std::string::npos; // "0.039 mol"
		}
		const std::string word = words.substr(at, end == std::string::npos ? end : end - at);
		at = end == std::string::npos ? words.size() : end + 1;
		if (!out.empty() && typeset::width(out.back() + " " + word, size) <= static_cast<double>(w)) {
			out.back() += " " + word;
		} else {
			out.push_back(word);
		}
	}
	return out;
}

auto Ui::Impl::part_words(const Goal &g, const GoalTerm &t) const -> std::string {
	const Comparison &c = t.comparison;
	if (yes_no(t.quantity) || t.quantity.what == "labelled" || t.quantity.what == "colour") {
		return ": not yet";
	}
	std::string asked = shown(t.quantity, c.a), now;
	if (const std::optional<double> v = measure(view, Quantity{ goal_held(g), t.quantity.what, t.quantity.measure })) {
		now = *v == 0.0 && c.a > 0.0 ? "none" : shown(t.quantity, *v);
		if (now == asked && !meets(c, *v, std::nullopt)) { // (a hair past it: never "0.04 g now, at most 0.04 g")
			now = (c.op == Comparison::AtMost || c.op == Comparison::Below ? "just over " : "just under ") + now;
		}
	}
	asked = plain_zeros(asked);
	if (c.op == Comparison::Between || c.op == Comparison::Outside) {
		asked += " and " + plain_zeros(shown(t.quantity, c.b));
	}
	return ": " + (now.empty() ? std::string() : now + " now, ") + op_name(c.op) + " " + asked;
}

// (Stage 1758, review) the strength the row's percent eases toward: from the way's first 1 %
auto Ui::Impl::chip_share_to(const Goal &g) const -> float {
	int n = 0;
	return goal_share(g) && goal_way(g, n) >= 0.01f ? 1.0f : 0.0f;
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

// (Stage 1760, GAME_SPEC §13.5 "A label of the player's") a secret bench's goal that asks for a name: its terms say the name, and
// what the thing is made of, so the slot and the label's ring tell its own words and its state alone
auto Ui::Impl::goal_asks_name(const Goal &g) const -> bool {
	return view.secret && std::any_of(g.terms.begin(), g.terms.end(), [](const GoalTerm &t) { return t.quantity.what == "labelled"; });
}

auto Ui::Impl::goal_held(const Goal &g) const -> std::string {
	return !g.item.empty() ? g.item : g.slot > 0 ? held_in_slot(g.slot) : std::string();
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
	const std::string held = goal_held(g);
	const bool there = !held.empty() || goal_of_level(g);
	met_terms = 0;
	for (const GoalTerm &t : g.terms) {
		const std::optional<double> now = !there ? std::nullopt : measure(view, Quantity{ held, t.quantity.what, t.quantity.measure });
		met_terms += now && meets(t.comparison, *now, std::nullopt) ? 1 : 0;
	}
	if (g.met) {
		met_terms = static_cast<int>(g.terms.size());
		return 1.0f;
	}
	// (Stage 1644, found in review) and a LOST goal's way is none. A goal counted by terms reads its way from the
	// present readings and never looks at `progress`, so with a vessel back in the slot a lost goal's segments filled
	// again as the bar healed -- against the card's own "Waiting does not take it back". The comment beside the bar
	// said this was already so because progress is 0; that was true of a progress goal alone.
	if (g.lost) {
		met_terms = 0;
		return 0.0f;
	}
	if (!g.sort.place.empty()) { // (Stage 1825) how many stand there, and nothing of which
		return static_cast<float>(std::min(g.sort.standing.size(), g.sort.right.size())) / static_cast<float>(g.sort.right.size());
	}
	if (goal_plain(g)) {
		return 0.0f;
	}
	if (goal_counted(g, held)) {
		return g.terms.empty() ? 0.0f : static_cast<float>(met_terms) / static_cast<float>(g.terms.size());
	}
	return static_cast<float>(std::clamp(g.progress, 0.0, 1.0));
}

// (Stage 1722) the row's words: its label (an amount, what must be left out) where the bench has one, else its name
auto Ui::Impl::goal_number(const Goal &g) const -> int {
	int n = 0;
	for (const Goal *s : strip_goals()) {
		++n;
		if (s->id == g.id) {
			return n;
		}
	}
	return 0;
}

auto Ui::Impl::goal_words(const Goal &g) const -> std::string {
	const std::string &own = g.label.empty() ? g.name : g.label;
	if (!g.sort.place.empty()) { // (Stage 1825) "salt water: 2 of 3"
		return own + ": " + std::to_string(g.sort.judged ? g.sort.in.size() : g.sort.standing.size()) + " of " + std::to_string(g.sort.right.size());
	}
	return own;
}

// (Stage 1854, GAME_SPEC §13.5) its row's words: a limit on the water used at a tap says what has gone so far, "no more than
// 100 mL of water used: 67 mL" (a limit has no percent until it is broken). `widest`: as wide as it can become, so the row keeps its width
auto Ui::Impl::goal_row_words(const Goal &g, bool widest) const -> std::string {
	const std::string own = goal_words(g);
	if (g.terms.size() != 1 || g.terms[0].quantity.what != "water" || g.terms[0].quantity.measure != "spent_g" || g.terms[0].comparison.op != Comparison::AtMost) {
		return own;
	}
	if (widest) {
		return own + ": 8888 mL";
	}
	const std::optional<double> gone = measure(view, Quantity{ g.item, "water", "spent_g" }); // (1 g of water is 1 mL, to the whole mL shown)
	return gone ? own + text_of(": %.0f mL", *gone) : own;
}

// its state in words, as the tree says it and the chip shows it: open, NN %, n of m terms met, not met (a box), met,
// lost (Stage 1644: never to be met again)
auto Ui::Impl::goal_state(const Goal &g, bool with_loss) const -> std::string {
	const std::string held = goal_held(g);
	if (g.met) {
		return "met";
	}
	// (Stage 1644, Watch's frame-by-frame play) with_loss false: the words it would wear if it were not lost, which is
	// what the chip crossfades OUT of as the red "lost" comes in. Asking for them with the loss in gave "lost" twice
	// over, once in ink at full strength beside the red one, for fourteen frames.
	if (with_loss && g.lost && lost_shown()) {
		return "lost"; // (Stage 1644) it can never be met again: said in the tree exactly as it is drawn on the chip
	}
	if (!g.sort.place.empty() && !g.sort.judged) { // (Stage 1825)
		return std::to_string(g.sort.standing.size()) + " of " + std::to_string(g.sort.right.size()) + " there";
	}
	if (!goal_judged(g)) {
		return "open";
	}
	if (goal_plain(g)) {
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
		title_hover_a = 0.0f;
		goal_strip_alpha = drawer_shown(Drawer::Storage) ? 0.0f : 1.0f;
		goal_first_g.clear(); // (Stage 1814) what each goal's vessel held as the bench opened
		for (const Goal *g : goals) {
			goal_first_g[g->id] = goal_grams(*g);
		}
		for (const Goal *g : goals) {
			int n = 0;
			GoalChip c;
			c.id = g->id;
			c.fill = goal_way(*g, n);
			c.met = g->met ? 1.0f : 0.0f;
			c.share = chip_share_to(*g);
			c.part = goal_part(*g);
			c.part_a = c.part_room = c.part >= 0 ? 1.0f : 0.0f;
			goal_chips.push_back(c);
		}
		goal_lost_eased.clear(); // (Stage 1644) this bench's own, at once, for every game goal the screen can draw
		for (const Goal &g : view.goals) {
			goal_lost_eased[g.id] = g.lost && lost_shown() ? 1.0f : 0.0f; // (every goal, not only the game's: Stage 1698)
		}
		// (Stage 1644, found in review) AND THE CARD, which this branch used to leave standing: the same Impl is kept
		// across a reset and a choice from the list (`begin()`, ui_reports.cpp), and the easing below never runs on
		// the frame a bench opens. Before the words were remembered an empty line hid it; with `goal_lost_said` they
		// outlived their bench, so a player obeying "Start the puzzle again" met the old loss on the fresh bench.
		goal_lost_said.clear();
		goal_lost_alpha = goal_lost_line().empty() ? 0.0f : 1.0f; // (at once, as the chips are: this bench's own state)
		return;
	}
	const float target_alpha = drawer_shown(Drawer::Storage) || spoil_shown() != nullptr ? 0.0f : 1.0f;
	const float fade = dt / 0.15f;
	goal_strip_alpha = target_alpha > goal_strip_alpha ? std::min(target_alpha, goal_strip_alpha + fade) : std::max(target_alpha, goal_strip_alpha - fade);
	title_hover_a = title_hovered() ? std::min(1.0f, title_hover_a + dt / 0.2f) : std::max(0.0f, title_hover_a - dt / 0.2f); // (Stage 1859)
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
		const float share_to = chip_share_to(*g);
		c.share = share_to > c.share ? std::min(share_to, c.share + dt / 0.25f) : std::max(share_to, c.share - dt / 0.25f); // (Stage 1758) one fades as the other comes (SM1)
		const float met_to = g->met ? 1.0f : 0.0f;
		c.met = met_to > c.met ? std::min(met_to, c.met + dt / 0.25f) : std::max(met_to, c.met - dt / 0.25f);
		// (Stage 1814) its under line: another part's words fade in once these have faded out; the rows under it make room
		const int part = goal_part(*g);
		if (part != c.part && c.part_a <= 0.0f) {
			c.part = part;
		}
		const float part_to = part >= 0 && part == c.part ? 1.0f : 0.0f, room_to = part >= 0 ? 1.0f : 0.0f;
		c.part_a = part_to > c.part_a ? std::min(part_to, c.part_a + dt / 0.2f) : std::max(part_to, c.part_a - dt / 0.2f);
		c.part_room = room_to > c.part_room ? std::min(room_to, c.part_room + dt / 0.25f) : std::max(room_to, c.part_room - dt / 0.25f);
		next.push_back(c);
	}
	goal_chips = std::move(next);
	// (Stage 1644) and lost for good, crossfaded over the same 0.25 s as met, since it is the same kind of change --
	// for EVERY game goal, whether the strip draws it or Storage and the pill do (found in review: the pill crossed in
	// one frame). Never mid-carry, as the label and the line are not.
	std::map<std::string, float> lost_next;
	for (const Goal &g : view.goals) {
		const float was = lost_eased(g);
		const float lost_to = g.lost && lost_shown() ? 1.0f : 0.0f;
		lost_next[g.id] = lost_to > was ? std::min(lost_to, was + dt / 0.25f) : std::max(lost_to, was - dt / 0.25f);
	}
	goal_lost_eased = std::move(lost_next);
	std::map<std::string, float> low_next; // (Stage 1825) "too little left", over each vessel it is so of
	for (const Goal &g : view.goals) {
		for (const std::string &id : g.sort.of) {
			const auto it = sort_low_eased.find(id);
			const float had = it == sort_low_eased.end() ? 0.0f : it->second;
			const std::vector<std::string> &said = g.sort.judged ? g.sort.few : g.sort.low; // (Stage 1837) judged, over those it was wrong for
			const bool low = std::find(said.begin(), said.end(), id) != said.end();
			const float now_a = low ? std::min(1.0f, had + dt / 0.25f) : std::max(0.0f, had - dt / 0.25f);
			float &out = low_next[id]; // (two rectangles may count one vessel: where either says it, it is said)
			out = std::max(out, now_a);
		}
	}
	sort_low_eased = std::move(low_next);
	// (Stage 1644) the line under the strip eases in over 0.5 s, and is gone while a hand carries
	const float lost_to = goal_lost_line().empty() ? 0.0f : 1.0f;
	goal_lost_said = lost_to > 0.0f ? goal_lost_line() : goal_lost_said; // (kept for the fade, cleared when it is done)
	goal_lost_said = goal_lost_alpha <= 0.0f && lost_to <= 0.0f ? std::string() : goal_lost_said;
	goal_lost_alpha = lost_to > goal_lost_alpha ? std::min(lost_to, goal_lost_alpha + dt / 0.5f) : std::max(lost_to, goal_lost_alpha - dt / 0.5f);
	// (Stage 1722) the hover card: a row under the pointer takes it; the card it leaves fades out as the new one comes in (SM1)
	const std::string under = goal_hover_now();
	if (!under.empty() && under != goal_hover_id) {
		goal_hover_prev = goal_hover_id;
		goal_hover_prev_a = goal_hover_a;
		goal_hover_id = under;
		goal_hover_a = 0.0f;
	}
	goal_hover_a = !under.empty() ? std::min(1.0f, goal_hover_a + dt / 0.15f) : std::max(0.0f, goal_hover_a - dt / 0.15f);
	goal_hover_prev_a = std::max(0.0f, goal_hover_prev_a - dt / 0.15f);
	if (goal_hover_prev_a <= 0.0f) {
		goal_hover_prev.clear();
	}
	if (goal_hover_a <= 0.0f && under.empty()) {
		goal_hover_id.clear();
	}
	// a double click's view, eased: most of the way in 0.15 s, at most as fast as a zoom is wheeled; done, it is the target itself
	if (goal_view_on && goal_view_last != vw) {
		goal_view_on = false; // the player's hand moved the view: it is theirs (no pull against it)
	}
	if (goal_view_on) {
		const float view_k = 1.0f - static_cast<float>(chem::portable::pow(0.05, static_cast<double>(dt) / 0.3));
		View v = vw;
		v.scale += (goal_view_to.scale - v.scale) * view_k;
		v.x += (goal_view_to.x - v.x) * view_k;
		v.y += (goal_view_to.y - v.y) * view_k;
		if (std::fabs(v.scale - goal_view_to.scale) < 0.002f && std::fabs(v.x - goal_view_to.x) < 0.5f && std::fabs(v.y - goal_view_to.y) < 0.5f) {
			v = goal_view_to;
			goal_view_on = false;
		}
		set_view(v);
		goal_view_last = vw;
	}
}

// the vessel a row's goal is judged on (a bench goal with an item), where it stands in the room's layout
auto Ui::Impl::goal_target(const Goal &g, Rect &body) const -> bool {
	const std::string &at = g.sort.place.empty() ? g.item : g.sort.place; // (Stage 1825)
	if (at.empty()) {
		return false;
	}
	const int i = item_index(at);
	if (i < 0 || !visible(i)) {
		return false;
	}
	body = rect(i);
	return body.w > 0.0f && body.h > 0.0f;
}

// the row under the pointer: only while the strip is on and no card holds the hand
auto Ui::Impl::goal_hover_now() const -> std::string {
	if (!goal_strip_on() || hand_carry_on) {
		return std::string();
	}
	const std::vector<const Goal *> goals = strip_goals();
	for (std::size_t k = 0; k < goal_chips.size() && k < goals.size(); ++k) {
		if (goal_chip_rect(k).has(pointer_screen_x, pointer_screen_y)) {
			return goals[k]->id;
		}
	}
	for (const HudLabel &l : hud_labels) { // (Stage 1772) the label on the bench lights its row as the row lights it
		if (!l.goal.empty() && hud_label(l.name) == &l && l.alpha > 0.5f && l.rect().has(pointer_screen_x, pointer_screen_y)) {
			return l.goal;
		}
	}
	return std::string();
}

auto Ui::Impl::goal_strip_moving() const -> bool {
	if (goal_lost_alpha != (goal_lost_line().empty() ? 0.0f : 1.0f)) {
		return true; // (Stage 1644) its line easing in or out
	}
	const float target_alpha = drawer_shown(Drawer::Storage) || spoil_shown() != nullptr ? 0.0f : 1.0f;
	if (goal_view_on || goal_hover_prev_a > 0.0f || goal_hover_a != (goal_hover_now().empty() ? 0.0f : 1.0f)) {
		return true; // (Stage 1722) the hover card easing
	}
	if (title_hover_a != (title_hovered() ? 1.0f : 0.0f)) {
		return true; // (Stage 1859) the puzzle's name growing or shrinking
	}
	if (goal_strip_alpha != target_alpha || goal_strip_shown_x != goal_strip_x() || goal_strip_shown_y != goal_strip_y()) {
		// with no chips the corner card still rides that alpha (Stage 1644, found in review), so the ease is movement
		// on the screen and SM1 must be told of it; with neither chips nor card there is nothing to move
		return !goal_chips.empty() || !goal_lost_line().empty() || goal_lost_alpha > 0.0f;
	}
	const std::vector<const Goal *> goals = strip_goals();
	for (std::size_t k = 0; k < goal_chips.size() && k < goals.size(); ++k) {
		int n = 0;
		if (goal_chips[k].fill != goal_way(*goals[k], n) || goal_chips[k].met != (goals[k]->met ? 1.0f : 0.0f) || goal_chips[k].share != chip_share_to(*goals[k])) {
			return true;
		}
		if (const int part = goal_part(*goals[k]); goal_chips[k].part != part || goal_chips[k].part_a != (part >= 0 ? 1.0f : 0.0f) || goal_chips[k].part_room != (part >= 0 ? 1.0f : 0.0f)) {
			return true; // (Stage 1814)
		}
	}
	// (Stage 1644) and any game goal's lost mark still crossfading, the pill's and Storage's among them
	for (const Goal &g : view.goals) {
		if (lost_eased(g) != (g.lost && lost_shown() ? 1.0f : 0.0f)) {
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

// (Stage 1772, the user's pick "C") THE GOAL'S LOOK, one drawing for the checklist's row and the bench's label (the
// label adds only its arrow): a coloured tab with the target sign and #n, a white field with the words, the share at its
// right ("done" met, "lost" lost) and the lower edge filling up, in segments where the bench counts its terms. Met: a
// green tab with a tick; lost: red with a cross; lit (the pointer on the row or its label): an orange edge. Every change
// is a share eased by the caller (SM1), so the colours, signs and words crossfade here.
auto Ui::Impl::paint_goal_look(const GoalLook &k) -> void {
	const Rect &r = k.r;
	const float a = k.alpha, mid_y = r.y + r.h / 2.0f;
	const float sz = k.text_size;
	const uint32_t open_colour = mix(LOOK_BLUE, LOOK_GREEN, k.met);
	const uint32_t c = mix(open_colour, LOOK_RED, k.lost);
	// (Stage 1790: no pointer under the bench label's tab: its leader's arrow runs up to the vessel's foot)
	rect_fill(r, faded(0xffffffffu, a));
	// the lower edge: its track, and what has been done
	const Rect track{ r.x + k.tab + 1.0f, r.y + r.h - 5.0f, r.w - k.tab - 2.0f, 4.0f };
	if (k.terms > 1) {
		const float n = static_cast<float>(k.terms), gap = 2.0f, seg = (track.w - gap * (n - 1.0f)) / n;
		for (std::size_t t = 0; t < k.terms; ++t) {
			const Rect s{ track.x + static_cast<float>(t) * (seg + gap), track.y, seg, track.h };
			rect_fill(s, faded(LOOK_TRACK, a));
			const float own = std::clamp(k.fill * n - static_cast<float>(t), 0.0f, 1.0f);
			if (own > 0.0f) {
				rect_fill(Rect{ s.x, s.y, s.w * own, s.h }, faded(c, a));
			}
		}
	} else {
		rect_fill(track, faded(LOOK_TRACK, a));
		if (k.fill > 0.0f) {
			rect_fill(Rect{ track.x, track.y, track.w * std::clamp(k.fill, 0.0f, 1.0f), track.h }, faded(c, a));
		}
	}
	rect_fill(Rect{ r.x, r.y, k.tab, r.h }, faded(c, a));
	rounded_outline(r, faded(mix(c, LOOK_ORANGE, k.lit), a), 1.0f, 2.0f); // (square, as its fill: both say radius 1)
	// its sign: the target, giving way to the tick (met) or the cross (lost)
	const float sx = r.x + 13.0f, sr = r.h * 0.26f;
	const float target = (1.0f - k.met) * (1.0f - k.lost);
	if (target > 0.0f) {
		circle(sx, mid_y, sr, faded(0xffffffffu, a * target));
		circle(sx, mid_y, sr - 1.8f, faded(c, a * target));
		circle(sx, mid_y, sr * 0.45f, faded(0xffffffffu, a * target));
	}
	if (k.met > 0.0f && k.lost < 1.0f) {
		const float u = sr * 0.9f; const uint32_t w = faded(0xffffffffu, a * k.met * (1.0f - k.lost));
		line(sx - u, mid_y, sx - u * 0.3f, mid_y + u * 0.7f, w, 2.4f);
		line(sx - u * 0.3f, mid_y + u * 0.7f, sx + u, mid_y - u * 0.7f, w, 2.4f);
	}
	if (k.lost > 0.0f) {
		const float u = sr * 0.7f; const uint32_t w = faded(0xffffffffu, a * k.lost);
		line(sx - u, mid_y - u, sx + u, mid_y + u, w, 2.4f);
		line(sx + u, mid_y - u, sx - u, mid_y + u, w, 2.4f);
	}
	if (k.number > 0) { // (none in author mode, where the strip has no rows)
		text(r.x + 24.0f, mid_y + sz * 0.33f, "#" + std::to_string(k.number), faded(0xffffffffu, a), sz - 1.0f);
	}
	text(r.x + k.tab + 8.0f, mid_y + sz * 0.33f, k.words, faded(LOOK_INK, a * k.words_alpha), sz);
	// its tail: the share, or the word that replaces it
	const auto tail = [&](const std::string &s, float share) {
		if (share > 0.0f) {
			text(r.x + r.w - 8.0f - static_cast<float>(typeset::width(s, sz - 1.0f)), mid_y + sz * 0.33f, s, faded(c, a * share * k.words_alpha), sz - 1.0f);
		}
	};
	tail(k.keeping ? "so far" : "done", k.met);
	tail("lost", k.lost * (1.0f - k.met));
	if (k.share > 0.0f) {
		tail(std::to_string(std::min(99, static_cast<int>(std::floor(k.fill * 100.0f)))) + " %", k.share * (1.0f - k.met) * (1.0f - k.lost));
	}
}

// (Stage 1772) how far a goal's row and label are lit by the pointer on either: the eased hover share
auto Ui::Impl::goal_lit(const std::string &id) const -> float {
	return (id == goal_hover_id ? goal_hover_a : 0.0f) > (id == goal_hover_prev ? goal_hover_prev_a : 0.0f) ? goal_hover_a : (id == goal_hover_prev ? goal_hover_prev_a : 0.0f);
}

auto Ui::Impl::goal_keeping(const Goal &g) const -> bool {
	if (!g.met || g.lost || g.terms.empty()) {
		return false;
	}
	for (const GoalTerm &t : g.terms) {
		bool bar = false;
		for (int j = 0; j < 4; ++j) {
			bar = bar || t.quantity.what == GEAR[j].word;
		}
		if (!bar) {
			return false;
		}
	}
	return std::any_of(view.goals.begin(), view.goals.end(), [&](const Goal &o) { return o.id != g.id && !o.met; });
}

auto Ui::Impl::goal_has_row(const Goal &g) const -> bool {
	const std::vector<const Goal *> goals = strip_goals();
	for (std::size_t i = 0; i < goal_chips.size() && i < goals.size(); ++i) {
		if (goals[i]->id == g.id) {
			return true;
		}
	}
	return false;
}

// (Stage 1772) a goal's look as the bench's label wears it: from the chip that eases it, or at rest where it has none
auto Ui::Impl::goal_look_of(const Goal &g, const Rect &r, float alpha, float text_size, float tab) const -> GoalLook {
	GoalLook k;
	k.r = r;
	k.alpha = alpha;
	k.text_size = text_size;
	k.tab = tab;
	k.number = goal_number(g);
	k.words = goal_words(g);
	k.lit = goal_lit(g.id);
	k.lost = lost_eased(g);
	k.keeping = goal_keeping(g);
	const std::vector<const Goal *> goals = strip_goals();
	for (std::size_t i = 0; i < goal_chips.size() && i < goals.size(); ++i) {
		if (goals[i]->id == g.id) {
			k.fill = goal_chips[i].fill;
			k.met = goal_chips[i].met;
			k.share = goal_chips[i].share;
		}
	}
	if (!goal_plain(g) && goal_counted(g, goal_held(g)) && !g.terms.empty()) {
		k.terms = g.terms.size();
	}
	return k;
}

// (Stage 1799) a goal's colour, as its look paints it: open blue, green as it is met, red as it is lost (a mark's rectangle wears it)
auto Ui::Impl::goal_colour(const Goal &g) const -> uint32_t {
	const GoalLook k = goal_look_of(g, Rect{}, 1.0f, 13.0f, 40.0f);
	const float met = goal_has_row(g) ? k.met : g.met ? 1.0f : 0.0f;
	return mix(mix(LOOK_BLUE, LOOK_GREEN, met), LOOK_RED, k.lost);
}

// (Stage 1850) the rectangle round the bench's grid that the goals of the level stand on, in screen pixels: inside the grid's own edge
// by 10 px (the grid's edge is a ruled line) and within the screen
auto Ui::Impl::goal_grid_rect() const -> Rect {
	float x0 = BENCH.x, y0 = BENCH.y, x1 = BENCH.x + square() * static_cast<float>(view.cols), y1 = BENCH.y + square() * static_cast<float>(view.rows);
	to_screen(x0, y0);
	to_screen(x1, y1);
	x0 = std::max(x0, 0.0f) + 10.0f;
	y0 = std::max(y0, 0.0f) + 10.0f;
	x1 = std::min(x1, 1920.0f) - 10.0f;
	y1 = std::min(y1, 1080.0f) - 10.0f;
	return Rect{ x0, y0, std::max(x1 - x0, 0.0f), std::max(y1 - y0, 0.0f) };
}

// (Stage 1941) how far Supplies stands open as it is drawn, 0 shut to 1: what of the tags beside Storage it takes
auto Ui::Impl::supplies_over() const -> float {
	return slides(Drawer::Supplies) ? static_cast<float>(std::clamp(drawn_share[static_cast<size_t>(Drawer::Supplies)], 0.0, 1.0)) : drawer_shown(Drawer::Supplies) ? 1.0f : 0.0f;
}

// (Stage 1850) where each goal that hangs on no vessel has its label, and what it points at
auto Ui::Impl::goal_plates() const -> std::vector<GoalPlate> {
	std::vector<GoalPlate> out;
	if (!goal_strip_told() || view.cols <= 0) {
		return out;
	}
	const std::vector<const Goal *> goals = strip_goals();
	int person = 0, storage = 0;
	float base = gear_rect(0).x, under = 0.0f;
	for (int j = 0; j < 4; ++j) {
		base = std::min(base, gear_rect(j).x);
		under = std::max(under, person_bar(j).y + person_bar(j).h);
	}
	const Rect grid = goal_grid_rect();
	const Rect tab = booknote_rect(Drawer::Storage);
	for (std::size_t k = 0; k < goal_chips.size() && k < goals.size(); ++k) {
		const Goal &g = *goals[k];
		if (!g.item.empty() || !g.sort.place.empty()) {
			continue;
		}
		const float h = goal_chip_rect(k).h;
		const auto plate_w = [&](const Goal &o) { return 48.0f + static_cast<float>(typeset::width(goal_words(o), 13.0f)) + 64.0f; }; // (its words whole, as the row: the tab, the share)
		if (g.slot > 0) { // handed in to Storage (open, the drawer's own rows stand there: the storage stage's place, 01-06)
			if (drawer_shown(Drawer::Storage) || supplies_over() >= 1.0f) { // (Stage 1941) nor over Supplies' tiles: the goal's row stands beside them
				continue;
			}
			// its short form (the tab, as a label's that has no room) beside the Storage tab, the column growing UP from it (Stage 1850, the inbox: #4 and #5 lay on the first cup's title), pointing at it; the words stay in the row
			out.push_back(GoalPlate{ &g, k, Rect{ tab.x + tab.w + 10.0f, tab.y - static_cast<float>(storage) * (h + 6.0f), 54.0f, h }, tab, GoalPlate::Storage });
			++storage;
			continue;
		}
		Rect at{};
		bool any = false;
		for (const GoalTerm &t : g.terms) { // (Stage 1799) a goal of the person: the gear's icons it asks worn, or the four bars
			for (int j = 0; j < 4; ++j) {
				Rect r{};
				if (t.quantity.what == "worn" && t.quantity.measure == GEAR[j].piece) {
					r = gear_rect(j);
				} else if (t.quantity.what == GEAR[j].word) {
					r = person_bar(j);
				} else {
					continue;
				}
				const float x1 = any ? std::max(at.x + at.w, r.x + r.w) : r.x + r.w, y1 = any ? std::max(at.y + at.h, r.y + r.h) : r.y + r.h;
				at.x = any ? std::min(at.x, r.x) : r.x;
				at.y = any ? std::min(at.y, r.y) : r.y;
				at.w = x1 - at.x;
				at.h = y1 - at.y;
				any = true;
			}
		}
		if (any) { // a plate under the panel, its arrow up: side by side, #1 at the gear, #5 at the bars
			out.push_back(GoalPlate{ &g, k, Rect{ base + 6.0f + static_cast<float>(person) * 272.0f, under + 13.0f, std::max(262.0f, plate_w(g)), h }, at, GoalPlate::Person });
			++person;
		} else if (goal_of_level(g)) { // checked at no one vessel: inside the rectangle round the grid, at its top edge, under the HUD row and clear of the checklist
			const float w = std::max(262.0f, plate_w(g));
			Rect r{ grid.x + grid.w / 2.0f - w / 2.0f, std::max(grid.y, under + 8.0f), w, h };
			for (int pass = 0; pass < 24; ++pass) { // (Stage 1850, the inbox) pushed down from whatever it lies on: the checklist's rows and title, the plates set before it
				const Rect *hit = nullptr;
				std::vector<Rect> others;
				for (std::size_t j = 0; j < goal_chips.size(); ++j) {
					others.push_back(goal_chip_rect(j));
				}
				if (!strip_title().empty()) {
					others.push_back(title_rect(title_grown()));
				}
				for (const GoalPlate &o : out) {
					others.push_back(o.r);
				}
				for (const HelpPart &tabpart : help_layout_as(false)) { // (Stage 1850, the inbox's second ruling) the help tab, folded or open: its sign and number stay readable
					if (tabpart.name == "booknote:help") {
						others.push_back(tabpart.at);
					}
				}
				for (const Rect &o : others) {
					if (o.w > 0.0f && r.x < o.x + o.w && o.x < r.x + r.w && r.y < o.y + o.h && o.y < r.y + r.h) {
						hit = &o;
						break;
					}
				}
				if (hit == nullptr) {
					break;
				}
				r.y = hit->y + hit->h + 4.0f;
			}
			out.push_back(GoalPlate{ &g, k, r, grid, GoalPlate::Grid });
		}
	}
	return out;
}

auto Ui::Impl::goal_plate_of(const std::string &name, Rect &r) const -> const Goal * {
	if (name.rfind("goalplate:", 0) != 0) {
		return nullptr;
	}
	for (const GoalPlate &p : goal_plates()) {
		if (p.g->id == name.substr(10)) {
			r = p.r;
			return p.g;
		}
	}
	return nullptr;
}

// the look of a plate: the row's own state and words, on the plate's place (one look: the row's eased shares)
auto Ui::Impl::look_of_plate(const GoalPlate &p) const -> GoalLook {
	const GoalChip &c = goal_chips[p.k];
	GoalLook look;
	look.r = p.r;
	look.text_size = ROW_TEXT_SIZE;
	look.tab = ROW_TAB;
	look.number = static_cast<int>(p.k + 1);
	look.words = goal_words(*p.g);
	look.fill = c.fill;
	look.met = c.met;
	look.share = c.share;
	look.lost = lost_eased(*p.g);
	look.keeping = goal_keeping(*p.g);
	look.lit = goal_lit(p.g->id);
	if (p.kind == GoalPlate::Storage) { // the tab alone
		look.tab = 50.0f;
		look.words_alpha = 0.0f;
		look.words.clear();
		look.share = 0.0f;
	}
	if (!goal_plain(*p.g) && goal_counted(*p.g, goal_held(*p.g)) && !p.g->terms.empty()) {
		look.terms = p.g->terms.size();
	}
	return look;
}

auto Ui::Impl::paint_goal_strip() -> void {
	// (Stage 1644) why a goal is lost, FIRST and on its own guards: with no chip standing -- puzzle 2a, whose goals are
	// all on their vessels' labels -- the strip has nothing to paint and the reason still belongs at its corner
	goal_lost_draw();
	if (goal_chips.empty() || goal_strip_alpha <= 0.0f || menu) {
		return;
	}
	const std::vector<const Goal *> goals = strip_goals();
	const float a = goal_strip_alpha;
	paint_strip_title();
	for (std::size_t k = 0; k < goal_chips.size() && k < goals.size(); ++k) {
		const Goal &g = *goals[k];
		const GoalChip &c = goal_chips[k];
		const Rect r = goal_chip_rect(k);
		GoalLook look;
		look.r = r;
		look.alpha = a;
		look.text_size = ROW_TEXT_SIZE;
		look.tab = ROW_TAB;
		look.number = static_cast<int>(k + 1);
		look.words = goal_row_words(g);
		look.fill = c.fill;
		look.met = c.met;
		look.share = c.share;
		look.lost = lost_eased(g);
		look.keeping = goal_keeping(g);
		look.lit = goal_lit(g.id);
		if (!goal_plain(g) && goal_counted(g, goal_held(g)) && !g.terms.empty()) {
			look.terms = g.terms.size();
		}
		paint_goal_look(look);
		if (c.part >= 0 && c.part < static_cast<int>(g.terms.size()) && c.part_a > 0.0f) { // (Stage 1814) the part furthest from met, under its row
			const GoalTerm &t = g.terms[static_cast<std::size_t>(c.part)];
			const std::string name = part_name(t), rest = part_words(g, t);
			const Rect under{ r.x + ROW_TAB, r.y + r.h, r.w - ROW_TAB, GOAL_PART_H };
			const float pa = a * c.part_a, base = under.y + 12.5f, name_w = static_cast<float>(typeset::width(name, PART_TEXT_SIZE));
			rect_fill(under, faded(0xf3f6f9ffu, pa));
			const bool page = table_of(view.table).has(table_of(view.table).find(t.quantity.what));
			text(under.x + 8.0f, base, name, faded(page ? LOOK_BLUE : LOOK_INK, pa), PART_TEXT_SIZE);
			text(under.x + 8.0f + name_w, base, rest, faded(LOOK_INK, pa), PART_TEXT_SIZE);
			if (page && c.part_a > 0.5f && goal_strip_on()) { // a name as any other: its card on a rest, its page on a press
				name_spots.push_back(NameSpot{ "name:" + t.quantity.what, Rect{ under.x + 8.0f, under.y, name_w, under.h }, 0, Rect{ r.x, r.y, r.w, r.h + under.h } });
			}
		}
	}
	// (Stage 1850) the plates of the goals that hang on no vessel: an arrow up to the gear and the bars, an arrow to the Storage tab,
	// or standing on the rectangle round the bench's grid; all as every goal's label is drawn
	for (const GoalPlate &p : goal_plates()) {
		GoalLook l = look_of_plate(p);
		const float seen = p.kind == GoalPlate::Storage ? a * (1.0f - supplies_over()) : a; // (Stage 1941: gone as Supplies slides over it)
		l.alpha = seen;
		l.arrow = p.kind == GoalPlate::Person;
		paint_goal_look(l);
		const uint32_t col = faded(goal_colour(*p.g), seen);
		if (p.kind == GoalPlate::Person) {
			// (Stage 1804) straight up, foot and tip at one x: the plate's middle clamped into what the target and the plate share;
			// only where they share no x does it slant
			const float under = p.r.y - 13.0f;
			const float plate_mid = p.r.x + p.r.w / 2.0f;
			const float share0 = std::max(p.at.x, p.r.x) + 6.0f, share1 = std::min(p.at.x + p.at.w, p.r.x + p.r.w) - 6.0f;
			const float ax = share0 <= share1 ? std::clamp(plate_mid, share0, share1) : std::clamp(plate_mid, p.at.x + 6.0f, std::max(p.at.x + 6.0f, p.at.x + p.at.w - 6.0f));
			line(ax, p.r.y, ax, under + 2.0f, col, 1.5f);
			line(ax, under + 2.0f, ax - 4.0f, under + 8.0f, col, 1.5f);
			line(ax, under + 2.0f, ax + 4.0f, under + 8.0f, col, 1.5f);
		} else if (p.kind == GoalPlate::Storage) { // an arrow to the Storage tab, level with it
			const float ay = p.r.cy(), tipx = p.at.x + p.at.w + 2.0f;
			line(p.r.x, ay, tipx, ay, col, 1.5f);
			line(tipx, ay, tipx + 6.0f, ay - 4.0f, col, 1.5f);
			line(tipx, ay, tipx + 6.0f, ay + 4.0f, col, 1.5f);
		}
	}
	// (Stage 1722) the hover card: the goal's whole name (and its label where the row cut it), its state, beside its row;
	// the one a pointer has left is still fading out as the next comes in
	for (const auto &[hover_id, hover_a] : { std::pair<std::string, float>{ goal_hover_prev, goal_hover_prev_a }, std::pair<std::string, float>{ goal_hover_id, goal_hover_a } }) {
		if (hover_a <= 0.0f || hover_id.empty()) {
			continue;
		}
		for (std::size_t k = 0; k < goal_chips.size() && k < goals.size(); ++k) {
			if (goals[k]->id != hover_id) {
				continue;
			}
			const Goal &g = *goals[k];
			const Rect row = goal_chip_rect(k);
			const float h_a = a * hover_a;
			// and its vessel lit, in orange, eased with the card (SM1): the room's layout carried to the screen
			if (Rect body{}; goal_target(g, body)) {
				float x0 = body.x, y0 = body.y, x1 = body.x + body.w, y1 = body.y + body.h;
				to_screen(x0, y0);
				to_screen(x1, y1);
				rounded_outline(Rect{ x0 - 3.0f, y0 - 3.0f, x1 - x0 + 6.0f, y1 - y0 + 6.0f }, faded(0xf08a24ffu, h_a), 6.0f, 2.0f);
			}
			// (Stage 1722, the inbox's ruling on request 1986) the approved card: the label, each term with its limit, and what
			// is there now; a secret bench keeps its name and its state alone (an amount would tell)
			std::vector<std::string> lines;
			if (view.secret) {
				lines = wrapped(g.name, 44);
			} else {
				for (const std::string &l : wrapped(goal_words(g), 44)) {
					lines.push_back(l);
				}
				// (Stage 1758) a line a term: its name, what it asks with its unit once, and what is there now beside it
				const std::string held = goal_held(g);
				for (const GoalTerm &t : g.terms) {
					const Comparison &c = t.comparison;
					std::string limit = std::string(op_name(c.op)) + " " + shown(t.quantity, c.a);
					if (yes_no(t.quantity)) { // (the review) a thing that is or is not: "yes", not "at least 1.00"
						limit = meets(c, 1.0, std::nullopt) ? "yes" : "no"; // what the goal wants is the side that value 1 meets, or not
					}
					if ((c.op == Comparison::Between || c.op == Comparison::Outside) && !yes_no(t.quantity)) {
						limit += " and " + shown(t.quantity, c.b);
					}
					std::string now; // (the review) none where the bench hides live values (`card_values: false`)
					if (const std::optional<double> v = (held.empty() && !goal_of_level(g)) || !view.limits.card_values || (g.kept && g.met) /* (Stage 1802: done; what is there now no longer tells) */ ? std::nullopt : measure(view, Quantity{ held, t.quantity.what, t.quantity.measure })) {
						now = "now " + (yes_no(t.quantity) ? std::string(*v >= 0.5 ? "yes" : "no") : shown(t.quantity, *v));
					}
					std::vector<std::string> own = wrapped(term_plain(t) + ": " + limit, 44);
					if (!now.empty() && !own.empty() && own.back().size() + 2 + now.size() <= 44) {
						own.back() += ", " + now; // beside the limit where it fits; else a line of its own (no comma left at a line's end)
					} else if (!now.empty()) {
						own.push_back(now);
					}
					for (const std::string &l : own) {
						lines.push_back(l);
					}
				}
			}
			if (const std::string first = goal_waits_for(g); !first.empty()) { // (Stage 1829)
				for (const std::string &l : wrapped("after: " + first, 44)) {
					lines.push_back(l);
				}
			}
			lines.push_back(std::string("#") + std::to_string(k + 1) + ": " + goal_state(g, true));
			const float h = 14.0f + static_cast<float>(lines.size()) * 17.0f;
			const Rect r{ row.x + row.w + 8.0f, row.y, 330.0f, h };
			floating_card(r, h_a);
			for (std::size_t i = 0; i < lines.size(); ++i) {
				text(r.x + 10.0f, r.y + 20.0f + static_cast<float>(i) * 17.0f, lines[i], faded(i + 1 == lines.size() ? SIGN_BLUE : INK, h_a), 13);
			}
			break;
		}
	}
}

// (Stage 1644, inbox q1793 with Screen) WHY A GOAL IS LOST, under the strip, where a player is already looking: one
// block of the strip's width, the lab's own sentence wrapped at 13 px, easing in over 0.5 s as the chips do. It opens
// over nothing and wants no click -- a card was the other way, and a card over the bench while a hot beaker is in hand
// hides the strip and the marks the player is carrying it to.
//
// IT WAITS FOR AN EMPTY HAND. Nothing of it appears mid-carry: the lab says it at once (its notice), and the strip
// shows it at the first frame the hand holds nothing, so a player is never read a verdict while still acting on it.
// (Stage 1644) the words themselves, whatever is shown of them: `goal_lost_said` keeps the last ones while the fade
// runs, since a card that returns empty the moment the hand fills has nothing left to ease out with (the stage's own
// review, third round: the ease was built and then never seen, because this gate ran before it).
auto Ui::Impl::goal_waits_for(const Goal &g) const -> std::string { // (Stage 1829) the words of the goal whose turn is before its own, while that one is open
	for (const Goal &first : view.goals) {
		if (!g.after.empty() && first.id == g.after && !first.met) {
			return goal_words(first);
		}
	}
	return std::string();
}

// (Stage 1893) every lost goal's, each a line. A rectangle's words say "these", so what it is for stands before them, as it does
// before any goal's where more than one is lost; what to do is said once, in the last line
auto Ui::Impl::goal_lost_words() const -> std::string {
	const auto said = [](const Goal &g) { return g.game && g.lost && !g.lost_says.empty(); };
	const bool several = std::count_if(view.goals.begin(), view.goals.end(), said) > 1;
	const std::string again = " Start the puzzle again.";
	std::string all;
	for (const Goal &g : view.goals) {
		if (!said(g)) {
			continue;
		}
		if (!all.empty()) {
			all = (all.ends_with(again) && g.lost_says.ends_with(again) ? all.substr(0, all.size() - again.size()) : all) + "\n";
		}
		all += (several || !g.sort.of.empty() ? (g.label.empty() ? g.name : g.label) + ": " : std::string()) + g.lost_says;
	}
	return all;
}

auto Ui::Impl::goal_open_words() const -> std::string { // (Stage 1799) the reason a goal stands open, while the lost one's is none
	for (const Goal &g : view.goals) {
		if (g.game && !g.lost && !g.met && !g.open_says.empty()) {
			return g.open_says;
		}
	}
	return std::string();
}

auto Ui::Impl::goal_lost_line() const -> std::string {
	if (!lost_shown()) { // (what the lab was last told the hand holds: tell_hand's own reckoning, not the cursor's)
		return std::string();
	}
	// EVERY goal of the bench, not only the strip's chips: puzzle 2a's three goals each name a vessel, and a vessel's own
	// goal is drawn on its label, so its strip is empty. The reason still belongs at the strip's corner, which is the
	// place the game keeps for goal news whether or not a chip is standing there (measured: without this the words
	// never reach the screen in the one puzzle they were asked for).
	if (const std::string lost = goal_lost_words(); !lost.empty()) {
		return lost;
	}
	return goal_open_words(); // (Stage 1799: none lost: why one stands open) (found in review: the same loop stood twice, and goal_lost_words was called by nothing)
}

void Ui::Impl::goal_lost_draw() {
	// the words the card still shows: kept while the alpha eases out, so a pick-up fades the card instead of cutting it
	const std::string says = goal_lost_alpha > 0.0f && goal_lost_line().empty() ? goal_lost_said : goal_lost_line();
	// THE STRIP'S OWN ALPHA, with chips or without (Stage 1644, found in review). My ground for the hard 0-or-1 above
	// was simply wrong -- `ease_goal_strip` eases `goal_strip_alpha` whether or not there are chips -- and on puzzle
	// 2a, which has no chips, opening Storage cut the reason away in a single frame and shutting it brought it back
	// in one. The one-frame test did not cover opening Storage; that is a gap this line closes rather than hides.
	const float a = goal_strip_alpha * goal_lost_alpha;
	if (says.empty() || a <= 0.0f || menu) {
		return;
	}
	const std::size_t rows = std::min<std::size_t>(goal_chips.size(), GOAL_CHIPS_A_COLUMN);
	const float top = goal_strip_shown_y + goal_rows_h(0, rows) + 6.0f;
	std::vector<std::string> lines; // (wrapped at 46: about 300 px of a 13 px face, the chip less its margins)
	for (std::size_t begin = 0; begin <= says.size();) { // (Stage 1893: each lost goal's from a line of its own)
		const std::size_t end = std::min(says.find('\n', begin), says.size());
		for (std::string &l : wrapped(says.substr(begin, end - begin), 46)) {
			lines.push_back(std::move(l));
		}
		begin = end + 1;
	}
	const float h = 12.0f + static_cast<float>(lines.size()) * 17.0f;
	const Rect r{ goal_strip_shown_x, top, std::max(GOAL_CHIP_W, goal_chip_w()), h };
	// (Stage 1652, Screen's one card style) a floating card: it sits OVER the bench, where a chip sits IN the strip and
	// is an inset box. The words stay Text commands drawn inside its rect, which is what the person-paced test reads
	floating_card(r, a);
	for (std::size_t k = 0; k < lines.size(); ++k) {
		text(r.x + 10.0f, r.y + 20.0f + static_cast<float>(k) * 17.0f, lines[k], faded(goal_lost_words().empty() ? mix(INK, LOOK_BLUE, 0.6f) : INK, a), 13); // (Stage 1799) an open reason in the open colour
	}
}

// (Stage 1825, GAME_SPEC §13.5 "A sorting goal") a judged vessel's tick or cross, over its top left corner wherever it goes after; "too
// little left" over one that stands there with too little to belong; and, over a failed rectangle, the button that begins the puzzle again
auto Ui::Impl::sort_again_rect(const Goal &g) const -> Rect {
	const Rect d = drawn(item_index(g.sort.place));
	float x = d.x + d.w / 2.0f, y = d.y;
	to_screen(x, y);
	return Rect{ x - 80.0f, y - 42.0f, 160.0f, 34.0f };
}

auto Ui::Impl::sort_again_shown() const -> const Goal * {
	for (const Goal &g : view.goals) {
		if (!g.sort.place.empty() && g.lost && lost_eased(g) > 0.5f && !menu && VIEWED.has(sort_again_rect(g).cx(), sort_again_rect(g).cy())) {
			return &g;
		}
	}
	return nullptr;
}

auto Ui::Impl::paint_sorted() -> void {
	const int was = room_paint;
	room_paint = 0;
	for (const Goal &g : view.goals) {
		if (g.sort.place.empty()) {
			continue;
		}
		const float a = std::max(lost_eased(g), goal_look_of(g, Rect{}, 1.0f, 13.0f, 40.0f).met); // (eased: SM1)
		for (const std::string &id : g.sort.in) {
			const int i = item_index(id);
			if (i < 0 || a <= 0.0f || !visible(i) || hidden(i) || view.items[static_cast<size_t>(i)].place != "bench") {
				continue;
			}
			const Rect r = on_screen(seen_now(i));
			const bool good = g.sort.fits(id);
			const float cx = r.x - 8.0f, cy = r.y + 0.5f * r.h, u = 6.5f; // (at its side: clear of the tags over its mouth)
			circle(cx, cy, 14.0f, faded(0xffffffffu, a));
			circle(cx, cy, 12.0f, faded(good ? LOOK_GREEN : LOOK_RED, a));
			if (good) {
				line(cx - u, cy, cx - u * 0.3f, cy + u * 0.7f, faded(0xffffffffu, a), 3.0f);
				line(cx - u * 0.3f, cy + u * 0.7f, cx + u, cy - u * 0.7f, faded(0xffffffffu, a), 3.0f);
			} else {
				line(cx - u * 0.8f, cy - u * 0.8f, cx + u * 0.8f, cy + u * 0.8f, faded(0xffffffffu, a), 3.0f);
				line(cx + u * 0.8f, cy - u * 0.8f, cx - u * 0.8f, cy + u * 0.8f, faded(0xffffffffu, a), 3.0f);
			}
		}
		if (sort_again_shown() == &g) {
			button(sort_again_rect(g), "start again", false, 17);
		}
	}
	for (const auto &[id, a] : sort_low_eased) {
		const int i = item_index(id);
		if (i < 0 || a <= 0.0f || !visible(i) || hidden(i)) {
			continue;
		}
		const Rect r = on_screen(seen_now(i));
		const float w = static_cast<float>(typeset::width(SORT_LOW, 13.0f)) + 12.0f;
		const Rect c{ r.cx() - w / 2.0f, r.y - 26.0f, w, 22.0f };
		rect_fill(c, faded(0xffffffffu, a));
		text(c.x + 6.0f, c.y + 15.5f, SORT_LOW, faded(LOOK_INK, a), 13);
	}
	room_paint = was;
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
			// (Stage 1722) a double click on a row eases the view to its vessel, centred at the view's own scale
			const bool twice = goal_press_id == goals[k]->id && screen_ms() - goal_press_ms < 400.0;
			goal_press_id = goals[k]->id;
			goal_press_ms = twice ? -1.0e9 : screen_ms();
			if (Rect body{}; twice && goal_target(*goals[k], body)) {
				goal_view_to = view_within(view_centred_on(VIEW_ROOM, body.x + body.w / 2.0f, body.y + body.h / 2.0f, vw.scale), VIEW_ROOM);
				goal_view_on = goal_view_to != vw;
				goal_view_last = vw;
				return true;
			}
			if (goals[k]->slot > 0 && goals[k]->item.empty()) { // (Stage 1722) a row of a vessel's or a person's goal has no slot to open
				open_goal_slot(goals[k]->slot);
			}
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
// so this draws its own (Stage 1698: and it is theirs now, for every refusal).
auto Ui::Impl::ease_held_back(double seconds) -> void {
	// (Stage 1698, GAME_SPEC §13) THE NOTICE LINE: every refusal's reason, and whatever else `message` is given (the held-back
	// line of Stage 1663 among them: ui_notebook.cpp puts it there), is told here once as it is SET, by one line, eased
	// half a second each way, and held by its length, so the player reads it with the Details panel shut, which is its
	// state by default. A telling is a setting, not a change of words: the same refusal tried again after the line has
	// gone is told again (`ReasonWords::stamp`). The line's own time runs while no menu covers it (a refusal made in the list of
	// experiments is read when the list is shut), and a bench of its own begins with none (`begin()`).
	const auto hold_of = [](const std::string &words) {
		return std::min(8.0, HELD_BACK_S + std::max(0.0, static_cast<double>(words.size()) - 40.0) / 15.0);
	};
	const std::string now = lab_view.held_back; // (not `held`: Impl has a field of that name, and -Wshadow is an error)
	if (!message.empty() && message.stamp > message_stamp_seen) {
		message_stamp_seen = message.stamp;
		if (held_back_shown.empty() || held_back_alpha <= 0.0f) {
			held_back_shown = message;
			held_back_next.clear();
		} else if (message == held_back_shown) {
			held_back_next.clear(); // (the standing one again: it stays, and its time begins anew)
		} else {
			held_back_next = message; // (the standing one eases out, this one eases in after it)
		}
		held_back_for_s = hold_of(message);
	} else if (!now.empty() && now == held_back_shown && held_back_next.empty()) {
		held_back_for_s = hold_of(now); // (a cap that stands keeps its line)
	} else if (!menu) {
		held_back_for_s = std::max(0.0, held_back_for_s - seconds);
	}
	const bool handing_over = !held_back_next.empty();
	const float want = held_back_for_s > 0.0 && !handing_over && !menu ? 1.0f : 0.0f; // (under a menu it stays down, so it eases in when the list is shut) // (not `to`: Impl has one, and -Wshadow is an error here)
	// half a second each way: SM1, nothing appears at once. The step is clamped as the goal strip's is (Watch, by
	// reading): after a hitch of half a second a raw `seconds` would put the line up in one frame, ease or no ease.
	const float step = static_cast<float>(std::clamp(seconds, 0.0, 0.05)) / 0.5f;
	held_back_alpha = want > held_back_alpha ? std::min(want, held_back_alpha + step) : std::max(want, held_back_alpha - step);
	if (held_back_alpha <= 0.0f) {
		if (handing_over) {
			held_back_shown = held_back_next;
			held_back_next.clear();
			held_back_for_s = hold_of(held_back_shown);
		} else if (held_back_for_s <= 0.0) {
			held_back_shown.clear();
		}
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
	// (Stage 1698) one line, cut at a word to the bench's width with an ellipsis where a reason is longer; the whole of
	// it is in the Details panel and `message()`
	std::string line = held_back_shown;
	const size_t fits = static_cast<size_t>((BENCH.w - 64.0f) / 9.0f);
	if (line.size() > fits) {
		line = typeset::start_of(line, fits - 1);
		if (const size_t sp = line.rfind(' '); sp != std::string::npos && sp > fits / 2) {
			line.resize(sp);
		}
		line += "...";
	}
	const float w = 9.0f * static_cast<float>(line.size()); // (the font's own width is not asked of here)
	const Rect box{ BENCH.x + (BENCH.w - w) / 2.0f - 16.0f, y - 22.0f, w + 32.0f, 36.0f };
	rect_fill(box, faded(INSET_FILL, 0.85f * held_back_alpha));
	text(box.x + 16.0f, y, line, faded(WARN, held_back_alpha), 16);
}

} // namespace lab
