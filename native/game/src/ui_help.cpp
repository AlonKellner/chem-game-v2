// the puzzles' help (Stage 1171, GAME_SPEC §13.7 Puzzles): hints one at a time, the walk-through after a question, and a
// section's summary once its puzzles are all solved. One layout is painted, pressed, located and read.
#include "lab/look_b.hpp"
#include "ui_impl.hpp"

namespace lab {

namespace {

constexpr float HELP_X = 700, HELP_Y = 72, HELP_W = 540; // between Supplies' panel and the details', under its button
constexpr float HELP_UNDER_NEXT = NEXT_SOLVED.y + NEXT_SOLVED.h + 6 - HELP_Y; // (Stage 1941) further down by this while the next puzzle's button stands over it
constexpr float CARD_X = 660, CARD_Y = 140, CARD_W = 620; // a section's summary's
constexpr float HELP_LINE = 20, HELP_PAD = 12;
constexpr size_t HELP_CHARS = 62, CARD_CHARS = 70; // wrapped at these, at size 16

uint32_t faded(uint32_t colour, float share) {
	const float a = static_cast<float>(colour & 0xffu) * std::clamp(share, 0.0f, 1.0f);
	return (colour & 0xffffff00u) | static_cast<uint32_t>(std::lround(a));
}

} // namespace

auto Ui::Impl::puzzle_shown() const -> bool {
	return shown_k >= 0 && shown_k < static_cast<int>(catalogue.size()) && catalogue[static_cast<size_t>(shown_k)].puzzle;
}

auto Ui::Impl::section_solved(const std::string &section) const -> bool {
	bool any = false;
	for (const Experiment &e : puzzles) {
		if (e.section == section) {
			if (done.count(e.id) == 0) {
				return false;
			}
			any = true;
		}
	}
	const SectionView *s = section_of(section);
	return any && s != nullptr && !(s->summary.empty() && s->explain.empty());
}

// the help's parts as they stand now: none while something else is over the lab
auto Ui::Impl::help_layout() const -> std::vector<HelpPart> {
	return help_layout_as(help_fold.shown());
}

// (Stage 1382) a puzzle's card folded to its tab (`open` false: the tab alone) or open under it; a section's summary is
// never folded (it comes once, as its last puzzle is solved, and is shut by its own button)
auto Ui::Impl::help_layout_as(bool open) const -> std::vector<HelpPart> {
	std::vector<HelpPart> out;
	if (menu || shown_scene || replaying || side_by || notebook_open || debug_shown() || panel || draft.edit != Draft::None || scanning() >= 0 || !keep_question.empty() || mini_asking) {
		return out;
	}
	const SectionView *section = summary_of.empty() ? nullptr : section_of(summary_of);
	const Experiment *e = puzzle_shown() ? &catalogue[static_cast<size_t>(shown_k)] : nullptr;
	const bool sequence = e != nullptr && puzzles_in_order; // (Stage 1435) next and previous, on the puzzle's card
	const std::string given = section == nullptr && e != nullptr ? ref_given_words() : std::string(); // (Stage 1486) "given: a table of densities"
	if (section == nullptr && (e == nullptr || (e->hints.empty() && e->explain.empty() && !sequence && given.empty()))) {
		return out;
	}
	const float x = section != nullptr ? CARD_X : HELP_X, w = section != nullptr ? CARD_W : HELP_W;
	const float top = section != nullptr ? CARD_Y : HELP_Y + (next_modal() ? 0.0f : next_alpha * HELP_UNDER_NEXT); // (Stage 1941: eased, as the button fades)
	float y = top + HELP_PAD;
	out.push_back(HelpPart{}); // the card itself, sized at the end
	if (section == nullptr) { // (Stage 1382) its tab, first (Stage 1941: a question mark's button in the top row): the card stands under it
		HelpPart tab;
		tab.name = "booknote:help";
		tab.label = "help";
		tab.value = help_fold.told();
		tab.button = true;
		tab.at = HELP_BUTTON;
		out.push_back(tab);
		if (!open) {
			out.front().at = tab.at;
			return out;
		}
	}
	const auto words = [&](std::string name, std::string label, const std::vector<std::string> &paragraphs, uint32_t color) {
		HelpPart p;
		p.name = std::move(name);
		p.label = std::move(label);
		for (const std::string &s : paragraphs) {
			p.value += (p.value.empty() ? "" : " ") + s;
			for (const std::string &l : wrapped(s, section != nullptr ? CARD_CHARS : HELP_CHARS)) {
				p.lines.emplace_back(l, color);
			}
		}
		p.at = Rect{ x + HELP_PAD, y, w - 2 * HELP_PAD, HELP_LINE * static_cast<float>(p.lines.size()) };
		y += p.at.h + 8;
		out.push_back(std::move(p));
	};
	float bx = x + HELP_PAD;
	const auto button_at = [&](std::string name, std::string label, float width, std::string value) {
		HelpPart p;
		p.name = std::move(name);
		p.label = std::move(label);
		p.value = std::move(value);
		p.button = true;
		p.at = Rect{ bx, y, width, 30 };
		bx += width + 8;
		out.push_back(std::move(p));
	};
	const auto row_end = [&] {
		if (bx > x + HELP_PAD) {
			y += 38;
			bx = x + HELP_PAD;
		}
	};
	if (section != nullptr) {
		std::vector<std::string> said{ section->summary };
		if (summary_more) {
			said.push_back(section->explain);
		}
		words("", "", { section->title }, GUIDE);
		words("summary:card", section->title, said, INK);
		if (!summary_more && !section->explain.empty()) {
			button_at("summary:more", "more", 80, "");
		}
		button_at("summary:close", "close", 80, "");
		row_end();
	} else {
		words("", "", { e->title }, GUIDE); // (Stage 1365) its place and title: "45. Green"
		if (sequence) { // (Stage 1435, §13.7 "In sequence") where each goes, or why it is locked
			const int before = puzzle_beside(shown_k, -1), after = puzzle_beside(shown_k, 1);
			const std::string lock_before = puzzle_lock(before);
			button_at("puzzle:previous", "previous", 100,
					before < 0 ? "the first puzzle" : lock_before.empty() ? "open: " + catalogue[static_cast<size_t>(before)].title : lock_before);
			button_at("puzzle:next", "next", 80,
					after < 0 ? "the last puzzle" : done.count(e->id) == 0 ? "locked: solve this one first" : "open: " + catalogue[static_cast<size_t>(after)].title);
			row_end();
		}
		if (!given.empty()) { // (Stage 1486, Screen) what the puzzle gives, where its givens are told, and a link that opens the page
			words("given:text", "given", { given }, INK);
			button_at("given:open", "open the tables", 160, "opens the reference's page of the first table given");
			row_end();
		}
		const auto seen = hints_seen.find(e->id);
		const int shown = std::min(seen == hints_seen.end() ? 0 : seen->second, static_cast<int>(e->hints.size()));
		const auto asked = walk_seen.find(e->id);
		const Walk walk = asked == walk_seen.end() ? Walk::Shut : asked->second;
		if (shown < static_cast<int>(e->hints.size())) {
			button_at("hint", "hint", 70, text_of("%.0f of %.0f shown", shown, static_cast<double>(e->hints.size())));
		}
		if (walk == Walk::Shut && !e->explain.empty()) {
			button_at("walkthrough", "walk-through", 130, "");
		}
		row_end();
		if (shown > 0) {
			std::vector<std::string> said;
			for (int k = 0; k < shown; ++k) {
				said.push_back(text_of("hint %.0f of %.0f: ", k + 1, static_cast<double>(e->hints.size())) + e->hints[static_cast<size_t>(k)]);
			}
			words("hint:shown", "hints", said, INK);
		}
		if (walk == Walk::Asked) {
			words("walkthrough:text", "walk-through", { "This shows the solution. Show it?" }, WARN);
			button_at("walkthrough:show", "show", 80, "");
			button_at("walkthrough:no", "not now", 100, "");
			row_end();
		} else if (walk == Walk::Shown) {
			words("walkthrough:text", "walk-through", { e->explain }, INK);
		}
	}
	out.front().at = Rect{ x, top, w, y - top + HELP_PAD - 8 };
	return out;
}

auto Ui::Impl::help_at(float x, float y) const -> bool {
	const std::vector<HelpPart> parts = help_layout();
	return !parts.empty() && (parts.front().at.has(x, y) || (parts.size() > 1 && parts[1].name == "booknote:help" && parts[1].at.has(x, y))); // (Stage 1941: its button stands apart)
}

// a press on the card (the screen's own point) is the card's
auto Ui::Impl::help_press(float x, float y) -> bool {
	if (carrying || drag >= 0 || making >= 0) { // (its own guard, not hand_busy's: it leaves `laying` out, so while a tube is laid a press on the card is the card's and the tube goes on being laid, as before Stage 1670)
		return false; // with something in hand, a press is where it goes
	}
	const std::vector<HelpPart> parts = help_layout();
	if (parts.empty() || !help_at(x, y)) {
		return false;
	}
	if (parts.size() > 1 && parts[1].name == "booknote:help" && help_fold.press(parts[1].at, x, y, a11y_clock)) {
		return true; // (Stage 1382) its tab: pinned, or let go
	}
	const std::string id = puzzle_shown() ? catalogue[static_cast<size_t>(shown_k)].id : std::string();
	for (const HelpPart &p : parts) {
		if (!p.button || !p.at.has(x, y)) {
			continue;
		}
		if (p.name == "hint") {
			++hints_seen[id];
		} else if (p.name == "walkthrough") {
			walk_seen[id] = Walk::Asked;
		} else if (p.name == "walkthrough:show") {
			walk_seen[id] = Walk::Shown;
		} else if (p.name == "walkthrough:no") {
			walk_seen[id] = Walk::Shut;
		} else if (p.name == "given:open") { // (Stage 1486) the reference's first table given
			ref_open_given();
			return true;
		} else if (p.name == "summary:more") {
			summary_more = true;
		} else if (p.name == "summary:close") {
			summary_of.clear();
		} else if (p.name == "puzzle:previous" || p.name == "puzzle:next") { // (Stage 1435)
			const int other = puzzle_beside(shown_k, p.name == "puzzle:next" ? 1 : -1);
			std::string why;
			if (other < 0) {
				message = p.name == "puzzle:next" ? "this is the last puzzle" : "this is the first puzzle";
			} else if (p.name == "puzzle:next" && done.count(id) == 0) {
				message = "next is locked: solve this one first";
			} else if (!open_in_order(other, why)) {
				message = why;
			}
			return true; // (the card is another puzzle's now)
		}
		break;
	}
	return true;
}

// where the list offers a section's summary again: by its title, on the first row of it in sight
auto Ui::Impl::summary_row_button(int j) const -> std::optional<Rect> {
	if (!menu || menu_replays || menu_settings || menu_packs || j < 0 || j >= static_cast<int>(menu_shown.size())) {
		return std::nullopt;
	}
	const std::optional<Rect> row = menu_row(j);
	const Experiment &e = catalogue[static_cast<size_t>(menu_shown[static_cast<size_t>(j)])];
	if (!row || !e.puzzle || !section_solved(e.section)) {
		return std::nullopt;
	}
	for (int before = 0; before < j; ++before) {
		if (menu_row(before) && catalogue[static_cast<size_t>(menu_shown[static_cast<size_t>(before)])].section == e.section) {
			return std::nullopt;
		}
	}
	return menu_headed() ? Rect{ row->x + row->w - 84, row->y - SECTION_H + 2, 76, SECTION_H - 4 } : Rect{ row->x + row->w - 430, row->y + 6, 76, 24 }; // (Stage 1865: in its heading)
}

auto Ui::Impl::help_rect(std::string_view what, Rect &out) const -> bool {
	for (const HelpPart &p : help_layout()) {
		if (!p.name.empty() && p.name == what) {
			out = p.at;
			return true;
		}
	}
	if (what.substr(0, 8) == "summary:") {
		for (int j = 0; j < static_cast<int>(menu_shown.size()); ++j) {
			const std::optional<Rect> b = summary_row_button(j);
			if (b && catalogue[static_cast<size_t>(menu_shown[static_cast<size_t>(j)])].section == what.substr(8)) {
				out = *b;
				return true;
			}
		}
	}
	return false;
}

auto Ui::Impl::help_names() const -> std::vector<std::string> {
	std::vector<std::string> out;
	for (const HelpPart &p : help_layout()) {
		if (!p.name.empty()) {
			out.push_back(p.name);
		}
	}
	for (const SectionView &s : sections) {
		out.push_back("summary:" + s.id);
	}
	return out;
}

// (Stage 1382) the pointer over its tab opens the card; gone from the card's reach, it folds
auto Ui::Impl::help_follow(float x, float y) -> void {
	const std::vector<HelpPart> open = help_layout_as(true);
	if (open.size() < 2 || open[1].name != "booknote:help") {
		return;
	}
	help_fold.follow(open[1].at, open.front().at, x, y, a11y_clock, notes_clock);
}

auto Ui::Impl::help_rest() -> void {
	if (!help_fold.resting) {
		return;
	}
	const std::vector<HelpPart> open = help_layout_as(true);
	if (open.size() < 2 || open[1].name != "booknote:help") {
		help_fold.resting = false;
		return;
	}
	help_fold.rest(open[1].at, note_px, note_py, a11y_clock, notes_clock);
}

auto Ui::Impl::paint_help() -> void {
	const std::vector<HelpPart> help_now = help_layout();
	if (help_now.empty()) {
		return;
	}
	const bool folds = help_now.size() > 1 && help_now[1].name == "booknote:help";
	// (Stage 1382, SM1) a puzzle's card comes in and goes over Fold::FADE_S, its tab always there
	const double fade = folds ? help_fold.fade(a11y_clock) : 1.0;
	const double card_seen = folds ? (help_fold.shown() ? fade : 1.0 - fade) : 1.0;
	const std::vector<HelpPart> parts = folds && card_seen > 0.0 ? help_layout_as(true) : help_now;
	const size_t painted_from = list.commands.size(), card_from = painted_from;
	if (!folds || card_seen > 0.0) {
		card(parts.front().at, PANEL_FILL, look_b::corner_of(parts.front().at.h), static_cast<int>(CARD_SHADOW)); // (Stage 1968: its shadow, as the other panels)
		outline(parts.front().at, GRID, 1);
		for (const HelpPart &p : parts) {
			if (p.name == "booknote:help") {
				continue;
			}
			if (p.button) {
				button(p.at, p.label, false, 16);
				continue;
			}
			float y = p.at.y + 15;
			for (const auto &[line, color] : p.lines) {
				text(p.at.x, y, line, color, 16);
				y += HELP_LINE;
			}
		}
	}
	for (size_t k = card_from; k < list.commands.size() && card_seen < 1.0; ++k) {
		uint32_t &c = list.commands[k].color;
		c = (c & ~0xffu) | static_cast<uint32_t>(std::lround(static_cast<double>(c & 0xffu) * card_seen));
	}
	if (folds) {
		look_b_from(painted_from); // (Stage 1918)
		// (Stage 1941) a white square beside the bars, blue while its card is open, as the clock's
		const Rect &r = help_now[1].at;
		const bool on = help_fold.shown();
		const uint32_t ink = on ? look_b::HEADING_INK : look_b::LINK;
		constexpr float MARK = 34.0f;
		card(r, on ? look_b::HEADING : look_b::CARD, look_b::corner_of(r.h), 8);
		bold(r.cx() - 0.5f * static_cast<float>(typeset::width("?", MARK, typeset::Face::Bold)), r.cy() + 0.36f * MARK, "?", ink, MARK);
		if (help_fold.pinned) {
			circle(r.x + r.w - 9.0f, r.y + 9.0f, 3.0f, ink); // (pinned open, as a booknote's)
		}
		return;
	}
	look_b_from(painted_from); // (Stage 1918)
}

} // namespace lab

namespace lab {

// (Stage 1670, GAME_SPEC §13.7 "In sequence"; the user's play note 13: "After I complete a puzzle successfully, I want the
// 'next' button to appear on screen somewhere") a solved puzzle shows its way on: a button in the room's top strip, out of
// the help card (folded to its tab, shown only to a hand that rests on it). One rule, order on or off: it stands while the
// puzzle shown is solved (`done`: its goals held once; reopened, it stands again from the start) and nothing covers the
// strip. The order switch only locks: with it off the next is open, with it on it is open because this is solved.

// the screens that are another's while they stand: no button is shown over them
auto Ui::Impl::next_modal() const -> bool {
	return menu || shown_scene || replaying || side_by || notebook_open || scanning() >= 0 || !keep_question.empty() || mini_asking || spoil_shown() != nullptr;
}

// its place: its home, or 16 px right of the goal strip's chips as they stand (their eased x, their columns), so no chip
// lies under it (Supplies open moves the strip right, over the home)
auto Ui::Impl::next_rect() const -> Rect {
	Rect r = NEXT_SOLVED;
	if (!goal_chips.empty()) {
		const float columns = static_cast<float>((goal_chips.size() + GOAL_CHIPS_A_COLUMN - 1) / GOAL_CHIPS_A_COLUMN);
		r.x = std::max(r.x, goal_strip_shown_x + columns * (goal_chip_w() + 12.0f) + 4.0f);
	}
	return r;
}

// what really lies over its place: a panel, the debug view, the editor, the chip ring: by the rects, one rule for all
auto Ui::Impl::next_under() const -> bool {
	const Rect r = next_rect();
	const auto over = [&](const Rect &o) { return r.x < o.x + o.w && o.x < r.x + r.w && r.y < o.y + o.h && o.y < r.y + r.h; };
	for (const Drawer d : { Drawer::Supplies, Drawer::Storage, Drawer::Details, Drawer::Circuit, Drawer::Tables }) {
		if (drawer_shown(d) && over(panel_open(d))) {
			return true;
		}
	}
	if (debug_shown() && over(DEBUG)) {
		return true;
	}
	if (notices_open && over(NOTICES)) { // (Stage 1722 review: an opened circuit moves the list right, under the notices panel's edge)
		return true;
	}
	if (draft.edit != Draft::None && over(EDITOR)) {
		return true;
	}
	if (panel) {
		const ChipRing ring = chip_ring();
		if (over(ring.head)) {
			return true;
		}
		for (const auto &[name, at] : ring.chips) {
			if (over(at)) {
				return true;
			}
		}
	}
	return false;
}

auto Ui::Impl::next_at(float x, float y) const -> bool {
	return next_told() && next_rect().has(x, y);
}

auto Ui::Impl::next_wanted() const -> bool {
	return puzzle_shown() && done.count(catalogue[static_cast<size_t>(shown_k)].id) != 0 && !next_modal() && !next_under();
}

auto Ui::Impl::next_told() const -> bool {
	return next_wanted() && next_alpha > 0.5f;
}

auto Ui::Impl::next_is_last() const -> bool {
	return puzzle_beside(shown_k, 1) < 0;
}

auto Ui::Impl::next_label() const -> std::string {
	return next_is_last() ? "back to the puzzles" : "next puzzle";
}

// each frame: its share toward 1 over 0.25 s while it is wanted, toward 0 over 0.15 s while a panel comes over its place
// (as the goal strip fades; SM1: nothing at once; another puzzle opened starts it from nothing)
auto Ui::Impl::ease_next(double seconds) -> void {
	const float dt = static_cast<float>(std::clamp(seconds, 0.0, 0.05));
	if (next_of != shown_k) {
		next_of = shown_k;
		next_alpha = 0.0f;
	}
	const float goal = next_wanted() ? 1.0f : 0.0f;
	next_alpha = goal > next_alpha ? std::min(goal, next_alpha + dt / 0.25f) : std::max(goal, next_alpha - dt / 0.15f);
}

auto Ui::Impl::next_moving() const -> bool {
	return next_alpha != (next_wanted() ? 1.0f : 0.0f) || next_of != shown_k;
}

auto Ui::Impl::paint_next() -> void {
	if (next_alpha <= 0.0f || next_modal() || !puzzle_shown()) {
		return;
	}
	const Rect r = next_rect();
	floating_card(r, next_alpha);
	const std::string label = next_label();
	text(r.x + (r.w - 9.0f * static_cast<float>(label.size())) / 2.0f, r.y + r.h / 2.0f + 5.0f, label, faded(INK, next_alpha), 16);
}

// said once, as a puzzle opens: its number and title, and its goals
auto Ui::Impl::speak_puzzle(int k) -> void {
	std::string goals;
	for (const Goal &g : view.goals) {
		goals += g.game ? (goals.empty() ? "" : "; ") + g.name : std::string();
	}
	spoken += (spoken.empty() ? "" : ". ") + catalogue[static_cast<size_t>(k)].title + (goals.empty() ? std::string() : ". Goals: " + goals);
}

// a press on it: the next puzzle in the catalogue's order opened (nothing locks it: this one is solved); on the last, the
// puzzles' list
auto Ui::Impl::next_press(float x, float y) -> bool {
	if (hand_busy() || !next_told() || !next_rect().has(x, y)) {
		return false;
	}
	const int after = puzzle_beside(shown_k, 1);
	if (after < 0) {
		set_menu(true); // (it opens on the list of the puzzle shown: the puzzles')
		return true;
	}
	std::string why;
	if (!open_in_order(after, why)) {
		message = why;
	} else if (!puzzles_in_order) {
		speak_puzzle(after); // (order on, open_in_order has said it)
	}
	return true;
}

} // namespace lab
