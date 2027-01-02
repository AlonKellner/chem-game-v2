// Names and their cards on the screen (Stage 1254, GAME_SPEC §13.26; docs/roadmap/COMPENDIUM.md row b, Screen's review):
// a lesson's names painted as runs (the name in the accent, its formula a grey subscript after it), each a name of the
// screen. The pointer's rest of REST_S on one opens its card beside it, on the side away from the panel it is read in;
// the card fades in and out over FOCUS_FADE_S, turning back from where it is (SM1, NC1); it is held while the pointer
// is on its word, on it, or between the two, pinned by a press (a press elsewhere, or Esc, lets it go), and one card is
// open at a level: a new one shuts the last. A substance's card names its elements, each a name whose card opens over it
// (nested: the first stays while the pointer is in the second).
#include "ui_impl.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace lab {

static_assert(cards::FADE_S - Ui::Impl::FOCUS_FADE_S < 1e-6 && Ui::Impl::FOCUS_FADE_S - cards::FADE_S < 1e-6, "a card fades as the focus outline does");

namespace {

uint32_t faded(uint32_t colour, float share) {
	const float a = static_cast<float>(colour & 0xffu) * std::clamp(share, 0.0f, 1.0f);
	return (colour & 0xffffff00u) | static_cast<uint32_t>(std::lround(a));
}

// the rectangle over two
Rect spanning(const Rect &a, const Rect &b) {
	const float l = std::min(a.x, b.x), t = std::min(a.y, b.y), r = std::max(a.x + a.w, b.x + b.w), bt = std::max(a.y + a.h, b.y + b.h);
	return Rect{ l, t, r - l, bt - t };
}

constexpr float FORMULA_PX = 30.0f, TILE = 96.0f, FORMULA_LINE_PX = 18.0f;

// (Stage 1423) an element's colour in a structure's labels (carbon and hydrogen the card's ink)
uint32_t atom_ink(std::string_view symbol) {
	static constexpr std::pair<std::string_view, uint32_t> INKS[] = { { "O", 0xff8070ffu }, { "N", 0x80a8ffffu }, { "S", 0xe8c850ffu }, { "P", 0xf0a050ffu }, { "F", 0xa0e0a0ffu },
		{ "Cl", 0x80d080ffu }, { "Br", 0xd09070ffu }, { "I", 0xc090e0ffu } };
	for (const auto &[s, ink] : INKS) {
		if (s == symbol) {
			return ink;
		}
	}
	return cards::INK;
}

std::string charge_said(int charge) {
	if (charge == 0) {
		return {};
	}
	const int n = charge < 0 ? -charge : charge;
	return (n > 1 ? std::to_string(n) : std::string()) + (charge > 0 ? "+" : "\xE2\x88\x92");
}

} // namespace

// (Stage 1254, Screen's review) a name's box for the pointer: its run's, NAME_PAD_Y more above and under (a name easier
// to rest on; where a lesson's close lines' names meet, by a pixel or two, the one painted first is the one named)
auto Ui::Impl::hover_box(const typeset::Run &r, const typeset::Placed &p) -> Rect {
	const typeset::Box b = typeset::box_of(r, p);
	return Rect{ b.x, b.y - cards::NAME_PAD_Y, b.w, b.h + 2.0f * cards::NAME_PAD_Y };
}

// (§13.26) a lesson in runs where it names any (its names kept, "{name:<species>|<words>}"), else as it always was: lines
// the card's own pitch apart, wrapped by measured width
auto Ui::Impl::paint_lesson(const std::string &marked, const std::string &plain, size_t chars, float x, float &y, float width, uint32_t color, float size, float gap) -> void {
	if (marked.empty()) {
		for (const std::string &l : wrapped(plain, chars)) {
			text(x, y, l, color, size);
			y += size + gap;
		}
		return;
	}
	typeset::Inks inks;
	inks.text = color;
	inks.name = cards::ACCENT;
	inks.formula = color == INK ? cards::FORMULA : 0x7c848cffu; // (under a dim line's words, a step darker)
	const std::vector<typeset::Run> runs = typeset::markup(marked, table_of(view.table), inks);
	for (const std::vector<typeset::Run> &line : typeset::wrap(runs, size, width)) {
		for (const typeset::Placed &p : typeset::lay(line, x, y, size)) {
			const typeset::Run &r = line[p.run];
			if (!r.text.empty()) {
				text_in(p.x, p.y, r.text, r.color, p.size, r.face);
			}
			if (!r.hover.empty()) {
				name_spots.push_back(NameSpot{ r.hover, hover_box(r, p), 0 });
			}
		}
		y += size + gap;
	}
	for (std::string &l : wrapped(plain, chars)) {
		tutor_plain.push_back(std::move(l)); // (the tree's rows read its words, as before)
	}
}

auto Ui::Impl::card_laid(const cards::Content &c, float x, float y, float w) const -> CardLaid {
	CardLaid out;
	const float pad = CARD_PAD;
	float at = y + pad;
	const float inner = w - 2.0f * pad;
	const auto lines = [&](const std::vector<cards::Line> &all) {
		for (const cards::Line &l : all) {
			for (const std::vector<typeset::Run> &line : typeset::wrap(l.runs, l.size, inner)) {
				at += 1.05f * l.size; // (to its baseline: the face's ascender)
				for (const typeset::Placed &p : typeset::lay(line, x + pad, at, l.size)) {
					out.runs.push_back(typeset::Laid{ line[p.run], p });
				}
				at += 0.45f * l.size;
			}
		}
	};
	if (c.head) { // (Stage 1699, the user 2026-12-24 and 12-27) a compound's card: its page's head (names, formula, picture) by the page's own code, then its "made of"
		out.head = &head_of(c.page, true);
		out.head_at = Rect{ x + pad, y + pad, inner, out.head->height };
		at += out.head->height;
		out.picture = Rect{ x + pad, y + pad, inner, out.head->height };
		for (const PagePart &part : out.head->parts) { // (its structure's box where the head draws one: the tree's "card:structure:" finds it there)
			if (part.kind == PagePart::Picture && !part.name.empty() && (out.structure = card_structure(c)) != nullptr) {
				out.picture = Rect{ out.head_at.x + part.r.x, out.head_at.y + part.r.y, part.r.w, part.r.h };
			}
		}
		at += 4.0f;
		lines(c.under);
		out.h = at + pad - y;
		return out;
	}
	lines(c.over);
	if (c.element != nullptr || !c.formula.empty()) { // (Stage 1367: a sign's panel has none)
		at += 6.0f;
		out.structure = card_structure(c);
		out.picture = Rect{ x + CARD_PAD, at, inner, c.element != nullptr ? TILE : out.structure != nullptr ? structures::CARD_BOX_H : 80.0f };
		at += out.picture.h + 6.0f;
		if (out.structure != nullptr) { // (Stage 1423, Screen's review) its formula on a line of its own under its picture
			lines(std::vector<cards::Line>{ cards::Line{ c.formula, FORMULA_LINE_PX } });
		}
	}
	lines(c.under);
	out.h = at + CARD_PAD - y;
	return out;
}

auto Ui::Impl::names_shown() const -> std::vector<NameSpot> {
	std::vector<NameSpot> out;
	for (const NameSpot &s : name_spots) {
		float x = s.box.x, y = s.box.y;
		if (from_panel(x, y)) { // (a panel's where it is open; shut, not on the screen)
			out.push_back(NameSpot{ s.name, Rect{ x, y, s.box.w, s.box.h }, 0, s.clear });
		}
	}
	for (const typeset::Laid &l : shown_text.laid) { // Ui::show_text's names, where they lie now (§13.25: on the screen)
		if (l.run.hover.starts_with("name:") || l.run.hover.starts_with("element:")) {
			out.push_back(NameSpot{ l.run.hover, hover_box(l.run, l.at), 0 });
		}
	}
	for (const SignBadge &b : sign_badges) { // (Stage 1367, §13.24) a vessel's reaction signs: each badge's box exactly
		if (b.takes()) {
			out.push_back(NameSpot{ b.name, b.box, 0 });
		}
	}
	for (const NameCard &c : name_cards) {
		cards::Content content;
		if (!c.open || c.level > 0 || !card_content(c.name, content)) { // (a nested card's words are no names of the screen)
			continue;
		}
		for (const typeset::Laid &l : card_laid(content, c.at.x, c.at.y, c.at.w).runs) {
			if (!l.run.hover.empty()) {
				out.push_back(NameSpot{ l.run.hover, hover_box(l.run, l.at), c.level + 1 });
			}
		}
	}
	return out;
}

auto Ui::Impl::names_pointer(float x, float y) -> void {
	name_px = x;
	name_py = y;
}

auto Ui::Impl::open_card(const NameSpot &word) -> void {
	const double now = a11y_clock;
	for (const NameCard &c : name_cards) {
		if (c.open && c.name == word.name && c.level == word.level) {
			return; // (open already)
		}
	}
	cards::Content content;
	if (!card_content(word.name, content)) {
		return;
	}
	meet_card(word.name); // (Stage 1277, §13.27) a card opened is read: what it names, met
	// one card at a level (the side's): the one open there, and any over it, shut
	for (NameCard &c : name_cards) {
		if (c.open && c.level >= word.level) {
			c.from = c.share(now);
			c.since = now;
			c.open = false;
			c.pinned = false;
		}
	}
	for (NameCard &c : name_cards) {
		if (!c.open && c.name == word.name && c.level == word.level) { // fading out: turned back from where it is (SM1)
			c.from = c.share(now);
			c.since = now;
			c.open = true;
			return;
		}
	}
	NameCard card;
	card.name = word.name;
	card.anchor = word.box;
	card.level = word.level;
	card.since = now;
	// beside its word, on the side away from what it is read in: the panel it is in (level 0), or its card (1)
	Rect away = word.box;
	if (word.level == 0) {
		for (const Drawer d : { Drawer::Circuit, Drawer::Supplies, Drawer::Storage, Drawer::Details, Drawer::Tables }) {
			if (card.drawer == Drawer::None && drawer_shown(d) && panel_open(d).has(word.box.cx(), word.box.cy())) {
				card.drawer = d;
				away = panel_open(d);
			}
		}
		if (const Rect shown_in = ref_panel_at(word.box.cx(), word.box.cy()); card.drawer == Drawer::None && shown_in.w > 0.0f) {
			away = shown_in; // (Stage 1277) a name in the notebook (the compendium's rows): its card beside the notebook; (Stage 1649) or the reference tab
		}
	} else {
		for (const NameCard &c : name_cards) {
			if (c.open && c.level == word.level - 1) {
				away = c.at;
				card.drawer = c.drawer;
			}
		}
	}
	const float w = word.name.starts_with("element:") || word.name.starts_with("mixture:") ? ELEMENT_CARD_W : word.name.starts_with("sign:") ? signs::PANEL_W : NAME_CARD_W;
	const float h = card_laid(content, 0.0f, 0.0f, w).h;
	if (const SignBadge *b = word.level == 0 ? sign_badge(word.name) : nullptr; b != nullptr) {
		card.at = sign_card_place(*b, w, h); // (Stage 1367) a sign's panel: on the screen, never over its vessel
		name_cards.push_back(std::move(card));
		return;
	}
	if (word.clear.w > 0.0f) { // (Stage 1814) the goal's row and its line stay readable: under them, or past their end where the screen has no room there
		const float under = word.clear.y + word.clear.h + CARD_GAP;
		const bool room = under + h <= 1076.0f;
		card.at = Rect{ std::clamp(room ? word.box.x : word.clear.x + word.clear.w + CARD_GAP, 4.0f, 1916.0f - w), room ? under : 1076.0f - h, w, h };
		name_cards.push_back(std::move(card));
		return;
	}
	const bool to_left = away.cx() >= 960.0f;
	float x = to_left ? away.x - CARD_GAP - w : away.x + away.w + CARD_GAP;
	if (x < 4.0f || x + w > 1916.0f) {
		x = to_left ? away.x + away.w + CARD_GAP : away.x - CARD_GAP - w; // (no room on that side: the other)
	}
	x = std::clamp(x, 4.0f, 1916.0f - w);
	const float top = ROOM.y + 4.0f, bottom = 1076.0f;
	const float y = std::clamp(word.box.y - CARD_PAD, top, bottom - h);
	card.at = Rect{ x, y, w, h };
	// (Stage 1423, Screen's review: a card 40 px taller with its structure) never over a vessel on the bench, as a sign's
	// panel is never over its vessel (a word on the screen, not in a panel): where the side it opens on would meet one, the other side, then over its word, then
	// under it, each on the screen and off its word; none free, the side as before
	std::vector<Rect> vessels;
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		if ((v.place == "bench" || v.place == "under") && visible(i) && !hidden(i)) {
			vessels.push_back(on_screen(seen_now(i)));
		}
	}
	const auto meets = [](const Rect &a, const Rect &b) { return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h; };
	const auto free = [&](const Rect &r) {
		return r.x >= 4.0f && r.x + r.w <= 1916.0f && r.y >= top && r.y + r.h <= bottom && !meets(r, word.box) &&
				std::none_of(vessels.begin(), vessels.end(), [&](const Rect &v) { return meets(r, v); });
	};
	const bool by_word = word.level == 0 && card.drawer == Drawer::None && !(ref_panel_at(word.box.cx(), word.box.cy()).w > 0.0f); // (a panel's word's card stays beside its panel)
	if (by_word && !free(card.at)) {
		const float other = to_left ? away.x + away.w + CARD_GAP : away.x - CARD_GAP - w, under_x = std::clamp(word.box.x - CARD_PAD, 4.0f, 1916.0f - w);
		for (const Rect &r : { Rect{ other, y, w, h }, Rect{ under_x, word.box.y - CARD_GAP - h, w, h }, Rect{ under_x, word.box.y + word.box.h + CARD_GAP, w, h } }) {
			if (free(r)) {
				card.at = r;
				break;
			}
		}
	}
	// (one card a side) the details the right button opened and holds, where this card opens on their side over the room
	if (word.level == 0 && details_by_right && card.drawer != Drawer::Details && card.at.cx() >= 960.0f) {
		details_by_right = false;
		right_notes.hover = right_notes.pinned == Drawer::Details ? Drawer::Details : Drawer::None;
	}
	name_cards.push_back(std::move(card));
}

// (Stage 1712) a word of the tables' panel where a chip, a ring, a field or a bar is painted over it: what lies in front has the pointer there
auto Ui::Impl::word_behind(const NameSpot &s, float x, float y) const -> bool {
	return s.level == 0 && hit_open(Drawer::Tables).has(x, y) && over_tables(x, y);
}

auto Ui::Impl::names_follow() -> void {
	const double now = a11y_clock;
	const std::vector<NameSpot> words = names_shown();
	const NameSpot *under = nullptr;
	for (auto it = words.rbegin(); it != words.rend() && under == nullptr; ++it) { // (a card's over the text under it)
		under = it->box.has(name_px, name_py) && !word_behind(*it, name_px, name_py) ? &*it : nullptr;
	}
	const std::string on = under == nullptr ? std::string() : under->name + "#" + std::to_string(under->level);
	if (on != name_resting) {
		name_resting = on;
		name_rest_since = now;
	}
	if (under != nullptr && now - name_rest_since >= cards::REST_S - 1e-9) {
		open_card(*under);
	}
	const auto shut = [&](NameCard &c) {
		if (c.open) {
			c.from = c.share(now);
			c.since = now;
			c.open = false;
			c.pinned = false;
		}
	};
	for (NameCard &c : name_cards) {
		// a word gone (its step past, its panel shut, its card shut), or moved from where its card was opened (Screen's
		// review: a panel scrolled or slid; the hold over word and card never a stale strip): its card goes
		const bool there = std::any_of(words.begin(), words.end(), [&](const NameSpot &s) {
			return s.name == c.name && s.level == c.level && cards::follows(c.anchor.x, c.anchor.y, s.box.x, s.box.y);
		});
		if (!there) {
			shut(c);
		}
	}
	const auto holds = [&](const NameCard &c) { return c.pinned || spanning(c.anchor, c.at).has(name_px, name_py); };
	for (int level : { 1, 0 }) {
		for (NameCard &c : name_cards) {
			if (!c.open || c.level != level) {
				continue;
			}
			const bool over_it = std::any_of(name_cards.begin(), name_cards.end(), [&](const NameCard &o) { return o.open && o.level == level + 1 && holds(o); });
			if (c.name.starts_with("sign:")) { // (Stage 1367, Screen's review) a sign's panel: the pointer leaving its fold unpins it
				const bool in = spanning(c.anchor, c.at).has(name_px, name_py);
				if (c.pinned && c.entered && !in && !over_it) {
					c.pinned = false;
				}
				c.entered = c.entered || in;
				if (cards::Content content; card_content(c.name, content)) {
					c.at.h = card_laid(content, c.at.x, c.at.y, c.at.w).h; // (its words' lines as they are now)
				}
			}
			if (!holds(c) && !over_it) {
				shut(c);
			}
		}
	}
	std::erase_if(name_cards, [&](const NameCard &c) { return !c.open && c.share(now) <= 0.0f; });
}

auto Ui::Impl::names_press(float x, float y, bool may_take) -> bool {
	if (may_take) {
		const std::vector<NameSpot> words = names_shown();
		for (auto it = words.rbegin(); it != words.rend(); ++it) {
			if (!it->box.has(x, y) || word_behind(*it, x, y)) {
				continue;
			}
			if (kb_pressing && it->name != kb_focus) {
				continue; // (Stage 1525) a press the keyboard sends is its focus's: a badge or a word over it takes none of it
			}
			if (const int z = it->level == 0 ? pt_at_screen(x, y) : 0; z > 0) { // (Stage 1411, §13.33) an open slot of the periodic table: its page
				pt_open(z);
				names_unpin();
				return true;
			}
			if (it->name.starts_with("name:") || it->name.starts_with("element:") || it->name.starts_with("mixture:")) { // (Stage 1730: a mixture's too) (Stage 1699, the user 2026-12-27: "A click on a compound name should open the compendium page, always"; Stage 1714, 2026-12-28: the same for an element's name) its page, at once: no pin
				open_page(it->name.starts_with("name:") ? it->name.substr(5) : it->name);
				names_unpin();
				return true;
			}
			open_card(*it); // (a press opens it at once, pinned; a press on its word again lets it go)
			for (NameCard &c : name_cards) {
				if (c.open && c.name == it->name && c.level == it->level) {
					c.pinned = !c.pinned;
				}
			}
			return true;
		}
		for (auto it = name_cards.rbegin(); it != name_cards.rend(); ++it) {
			if (it->open && it->at.has(x, y) && !(kb_pressing && kb_focus != "card:" + it->name)) { // (Stage 1525: the keyboard's, its focus's)
				it->pinned = true;
				return true;
			}
		}
	}
	names_unpin();
	return false;
}

auto Ui::Impl::names_unpin() -> bool {
	bool any = false;
	for (NameCard &c : name_cards) {
		any = any || c.pinned;
		c.pinned = false;
	}
	return any;
}

auto Ui::Impl::card_covers(float x, float y) const -> bool {
	return std::any_of(name_cards.begin(), name_cards.end(), [&](const NameCard &c) { return c.open && c.at.has(x, y); });
}

// (Stage 1525, §13.24) a badge drawn over another vessel takes the press there (Stage 1367: the badge's box is exactly the
// badge), so that part of the vessel is not the hand's: as names_shown gives the badges to names_press
auto Ui::Impl::badge_covers(float x, float y) const -> bool {
	return std::any_of(sign_badges.begin(), sign_badges.end(), [&](const SignBadge &b) { return b.takes() && b.box.has(x, y); });
}

// (Stage 1254, Screen's review; Stage 1191's search for the right button's held details) the part of a name's area that
// is seen, nearest its middle: of a few across it, one `covered` leaves and name_at still names; false where none is
auto Ui::Impl::part_seen(std::string_view what, const Rect &area, float &x, float &y, const std::function<bool(float, float)> &covered) const -> bool {
	bool seen = false;
	float best = std::numeric_limits<float>::infinity();
	const float mx = x, my = y;
	for (int j = 1; j < 8; ++j) {
		for (int i = 1; i < 8; ++i) {
			float sx0 = area.x + area.w * static_cast<float>(i) / 8.0f, sy0 = area.y + area.h * static_cast<float>(j) / 8.0f;
			const bool in = in_view(sx0, sy0);
			to_screen(sx0, sy0);
			const float off = (sx0 - mx) * (sx0 - mx) + (sy0 - my) * (sy0 - my); // (squared: only compared)
			if (off >= best || (in && !in_view(sx0, sy0)) || under_panel(sx0, sy0, false) || covered(sx0, sy0) || name_at(sx0, sy0, {}) != what) {
				continue;
			}
			best = off;
			seen = true;
			x = sx0;
			y = sy0;
		}
	}
	return seen;
}

auto Ui::Impl::names_moving() const -> bool {
	const double now = a11y_clock;
	if (!name_resting.empty() && now - name_rest_since < cards::REST_S + 0.05) {
		return true;
	}
	return std::any_of(name_cards.begin(), name_cards.end(), [&](const NameCard &c) {
		const float s = c.share(now);
		return !c.open || (s > 0.0f && s < 1.0f);
	});
}

auto Ui::Impl::name_holds(Drawer d, float x, float y) const -> bool {
	return std::any_of(name_cards.begin(), name_cards.end(), [&](const NameCard &c) { return c.open && c.drawer == d && (c.pinned || spanning(c.anchor, c.at).has(x, y)); });
}

auto Ui::Impl::name_card_at(float x, float y, std::string &name) const -> bool {
	for (int level : { 1, 0 }) {
		for (const NameCard &c : name_cards) {
			if (c.level != level || !c.open || !c.at.has(x, y)) {
				continue; // (Screen's review: one fading out covers nothing, as a press goes through it)
			}
			name = "card:" + c.name;
			for (const NameSpot &s : names_shown()) {
				if (s.level == level + 1 && s.box.has(x, y)) {
					name = s.name;
				}
			}
			return true;
		}
	}
	return false;
}

auto Ui::Impl::paint_name_cards() -> void {
	const double now = a11y_clock;
	for (int level : { 0, 1 }) {
		for (const NameCard &c : name_cards) {
			const float a = c.share(now);
			cards::Content content;
			if (c.level != level || a <= 0.0f || !card_content(c.name, content)) {
				continue;
			}
			const CardLaid laid = card_laid(content, c.at.x, c.at.y, c.at.w);
			floating_card(c.at, a);
			if (laid.head != nullptr) { // (Stage 1699) the page's head, drawn as the page and its preview draw it
				for (const PagePart &part : laid.head->parts) {
					paint_page_part(*laid.head, part, Rect{ laid.head_at.x + part.r.x, laid.head_at.y + part.r.y, part.r.w, part.r.h }, a);
				}
			}
			if (c.pinned) {
				circle(c.at.x + c.at.w - 10.0f, c.at.y + 10.0f, 3.0f, faded(INK, a)); // (pinned, as a booknote shows it)
			}
			for (const typeset::Laid &l : laid.runs) {
				if (!l.run.text.empty()) {
					typeset::Run run = l.run;
					run.color = faded(run.color, a);
					paint_run(run, l.at, run.tints.empty() ? atoms::Glow{} : glow_of(c.name, true)); // (Stage 1846: the open panel's equation)
				}
			}
			const Rect &p = laid.picture;
			if (laid.head != nullptr) {
				continue;
			}
			if (content.element != nullptr) { // an element's tile, as a periodic table has it
				const Rect tile{ p.x, p.y, TILE, TILE };
				outline(tile, faded(CARD_BORDER, a), 1);
				text_in(tile.x + 8.0f, tile.y + 18.0f, std::to_string(content.element->z), faded(cards::DIM, a), 13.0f, typeset::Face::Regular);
				const float sw = static_cast<float>(typeset::width(content.element->symbol, 36.0f, typeset::Face::Bold));
				text_in(tile.cx() - sw / 2.0f, tile.cy() + 13.0f, content.element->symbol, faded(cards::ACCENT, a), 36.0f, typeset::Face::Bold);
				const float mw = static_cast<float>(typeset::width(content.element->mass, 12.0f));
				text_in(tile.cx() - mw / 2.0f, tile.y + tile.h - 9.0f, content.element->mass, faded(cards::DIM, a), 12.0f, typeset::Face::Regular);
			} else if (laid.structure != nullptr) { // (Stage 1423, §13.26) its structure, its formula on the line under it
				outline(p, faded(CARD_BORDER, a), 1);
				paint_structure(*laid.structure, p, a);
			} else if (!content.formula.empty()) { // (no structure: the formula, large, in its place; Stage 1367: a sign's panel has none)
				outline(p, faded(CARD_BORDER, a), 1);
				const float fw = static_cast<float>(typeset::width_of(content.formula, FORMULA_PX));
				for (const typeset::Placed &q : typeset::lay(content.formula, p.cx() - fw / 2.0f, p.cy() + 0.36f * FORMULA_PX, FORMULA_PX)) {
					const typeset::Run &r = content.formula[q.run];
					text_in(q.x, q.y, r.text, faded(r.color, a), q.size, r.face);
				}
			}
		}
	}
}

auto Ui::Impl::card_of_structure(std::string_view species) const -> const NameCard * {
	for (const NameCard &c : name_cards) {
		if (c.open && c.name.size() == 5 + species.size() && c.name.starts_with("name:") && std::string_view(c.name).substr(5) == species) {
			cards::Content content;
			if (cards::content_of(c.name, table_of(view.table), content) && card_structure(content) != nullptr) {
				return &c;
			}
		}
	}
	return nullptr;
}

auto Ui::Impl::card_structure(const cards::Content &c) -> const structures::Picture * {
	if (c.element != nullptr || c.page.empty() || c.formula.empty()) { // (a sign's panel: none)
		return nullptr;
	}
	const structures::Picture *p = structures::picture_of(c.page);
	return p != nullptr && structures::bond_px(*p, structures::CARD_BOX_W, structures::CARD_BOX_H) >= structures::MIN_CARD_BOND_PX ? p : nullptr;
}

// (Stage 1423, §13.26; GAME_SPEC §13.28) a structure as a textbook draws it: its bonds lines (a double two, the second
// inside its ring or on the side the layout gave it; a triple three), shortened where they meet a label; its atoms other
// than carbon written, with their hydrogens on the side away from their bonds, and their charges (a bracketed ion's once,
// after its closing bracket); a part drawn once for several with its count before it
auto Ui::Impl::paint_structure(const structures::Picture &p, const Rect &box, float a) -> void {
	const float L = structures::bond_px(p, box.w, box.h);
	const float font = std::clamp(0.55f * L, 9.0f, 15.0f), small = 0.72f * font;
	const float ox = box.x + (box.w - static_cast<float>(p.w) * L) / 2.0f, oy = box.y + (box.h - static_cast<float>(p.h) * L) / 2.0f;
	const auto at = [&](const structures::Atom &t) { return std::pair{ ox + static_cast<float>(t.x) * L, oy + static_cast<float>(t.y) * L }; };
	const float stroke = std::max(1.2f, L / 18.0f);
	const uint32_t ink = faded(cards::INK, a);
	for (const structures::Bond &b : p.bonds) {
		const structures::Atom &ta = p.atoms[static_cast<size_t>(b.a)], &tb = p.atoms[static_cast<size_t>(b.b)];
		const auto [x1, y1] = at(ta);
		const auto [x2, y2] = at(tb);
		const float dx = x2 - x1, dy = y2 - y1, d = std::sqrt(dx * dx + dy * dy);
		if (!(d > 0.0f)) {
			continue;
		}
		const float ux = dx / d, uy = dy / d, nx = -uy, ny = ux;
		const float t1 = ta.shown ? 0.62f * font : 0.0f, t2 = tb.shown ? 0.62f * font : 0.0f;
		const float sx = x1 + ux * t1, sy = y1 + uy * t1, ex = x2 - ux * t2, ey = y2 - uy * t2;
		const float gap = 0.17f * L;
		const auto stroke_at = [&](float k, float s0, float e0) { line(sx + ux * s0 + nx * gap * k, sy + uy * s0 + ny * gap * k, ex - ux * e0 + nx * gap * k, ey - uy * e0 + ny * gap * k, ink, stroke); };
		if (b.order == 2 && b.side != 0) { // (its second line inside, shortened at an unlabelled end)
			stroke_at(0.0f, 0.0f, 0.0f);
			stroke_at(static_cast<float>(-b.side), ta.shown ? 0.0f : 0.14f * d, tb.shown ? 0.0f : 0.14f * d);
		} else if (b.order == 2) {
			stroke_at(-0.5f, 0.0f, 0.0f);
			stroke_at(0.5f, 0.0f, 0.0f);
		} else if (b.order == 3) {
			for (const float k : { -0.8f, 0.0f, 0.8f }) {
				stroke_at(k, 0.0f, 0.0f);
			}
		} else {
			stroke_at(0.0f, 0.0f, 0.0f);
		}
	}
	std::vector<bool> held(p.atoms.size(), false); // (an atom in brackets: its charge the bracket's)
	for (const structures::Bracket &b : p.brackets) {
		for (int i = std::max(0, b.first); i <= b.last && i < static_cast<int>(p.atoms.size()); ++i) {
			held[static_cast<size_t>(i)] = true;
		}
	}
	const auto put = [&](const std::vector<typeset::Run> &runs, float x, float base) {
		for (const typeset::Placed &q : typeset::lay(runs, x, base, font)) {
			const typeset::Run &r = runs[q.run];
			text_in(q.x, q.y, r.text, faded(r.color, a), q.size, r.face);
		}
	};
	const auto run = [](std::string text, uint32_t colour, int level = 0, bool raised = false) {
		typeset::Run r;
		r.text = std::move(text);
		r.color = colour;
		r.level = level;
		r.raised = raised;
		r.glued = true;
		return r;
	};
	for (size_t i = 0; i < p.atoms.size(); ++i) {
		const structures::Atom &t = p.atoms[i];
		if (!t.shown) {
			continue;
		}
		const auto [ax, ay] = at(t);
		const uint32_t colour = atom_ink(t.symbol);
		std::vector<typeset::Run> hs;
		if (t.hydrogens > 0) {
			hs.push_back(run("H", colour));
			if (t.hydrogens > 1) {
				hs.push_back(run(std::to_string(t.hydrogens), colour, 1));
			}
		}
		const std::vector<typeset::Run> sym{ run(t.symbol, colour) };
		const float sw = static_cast<float>(typeset::width_of(sym, font));
		std::vector<typeset::Run> line;
		float x = ax - sw / 2.0f; // (the symbol centred on its place)
		if (t.h_side == structures::Side::Left && !hs.empty()) {
			x -= static_cast<float>(typeset::width_of(hs, font));
			line = hs;
			line.push_back(sym[0]);
		} else {
			line = sym;
			line.insert(line.end(), hs.begin(), hs.end());
		}
		if (const std::string c = charge_said(t.charge); !c.empty() && !held[i]) {
			line.push_back(run(c, colour, 1, true));
		}
		put(line, x, ay + 0.36f * font);
	}
	for (const structures::Count &c : p.counts) {
		const std::string n = std::to_string(c.n);
		const float w = static_cast<float>(typeset::width(n, font));
		text_in(ox + static_cast<float>(c.x) * L - w / 2.0f, oy + static_cast<float>(c.y) * L + 0.36f * font, n, ink, font, typeset::Face::Regular);
	}
	for (const structures::Bracket &b : p.brackets) { // [ and ], the ion's charge after the closing one, at its top
		const float x0 = ox + static_cast<float>(b.x0) * L, x1 = ox + static_cast<float>(b.x1) * L;
		const float y0 = oy + static_cast<float>(b.y0) * L, y1 = oy + static_cast<float>(b.y1) * L, serif = 0.12f * L;
		for (const auto &[edge, in] : { std::pair{ x0 + 0.05f * L, 1.0f }, std::pair{ x1 - 0.05f * L, -1.0f } }) {
			line(edge, y0, edge, y1, ink, stroke);
			line(edge, y0, edge + in * serif, y0, ink, stroke);
			line(edge, y1, edge + in * serif, y1, ink, stroke);
		}
		text_in(x1 + 1.0f, y0 + 0.75f * small, charge_said(b.charge), ink, small, typeset::Face::Regular);
	}
}

std::vector<Ui::NameCardView> Ui::name_cards() const {
	const Impl &m = *impl_;
	std::vector<NameCardView> out;
	for (const Impl::NameCard &c : m.name_cards) {
		out.push_back(NameCardView{ c.name, c.at.x, c.at.y, c.at.w, c.at.h, c.share(m.a11y_clock), c.pinned, c.open, c.level });
	}
	return out;
}

} // namespace lab
