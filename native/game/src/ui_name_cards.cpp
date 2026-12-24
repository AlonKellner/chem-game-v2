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

constexpr uint32_t CARD_FILL = 0x2b2f36ffu, CARD_EDGE = 0x5a6270ffu;
constexpr float FORMULA_PX = 30.0f, TILE = 96.0f;

} // namespace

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
				const typeset::Box b = typeset::box_of(r, p);
				name_spots.push_back(NameSpot{ r.hover, Rect{ b.x, b.y, b.w, b.h }, 0 });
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
	float at = y + CARD_PAD;
	const float inner = w - 2.0f * CARD_PAD;
	const auto lines = [&](const std::vector<cards::Line> &all) {
		for (const cards::Line &l : all) {
			for (const std::vector<typeset::Run> &line : typeset::wrap(l.runs, l.size, inner)) {
				at += 1.05f * l.size; // (to its baseline: the face's ascender)
				for (const typeset::Placed &p : typeset::lay(line, x + CARD_PAD, at, l.size)) {
					out.runs.push_back(typeset::Laid{ line[p.run], p });
				}
				at += 0.45f * l.size;
			}
		}
	};
	lines(c.over);
	at += 6.0f;
	out.picture = Rect{ x + CARD_PAD, at, inner, c.element != nullptr ? TILE : 80.0f };
	at += out.picture.h + 6.0f;
	lines(c.under);
	out.h = at + CARD_PAD - y;
	return out;
}

auto Ui::Impl::names_shown() const -> std::vector<NameSpot> {
	std::vector<NameSpot> out;
	for (const NameSpot &s : name_spots) {
		float x = s.box.x, y = s.box.y;
		if (from_panel(x, y)) { // (a panel's where it is open; shut, not on the screen)
			out.push_back(NameSpot{ s.name, Rect{ x, y, s.box.w, s.box.h }, 0 });
		}
	}
	for (const NameCard &c : name_cards) {
		cards::Content content;
		if (!c.open || c.level != 0 || !cards::content_of(c.name, table_of(view.table), content)) {
			continue;
		}
		for (const typeset::Laid &l : card_laid(content, c.at.x, c.at.y, c.at.w).runs) {
			if (!l.run.hover.empty()) {
				const typeset::Box b = typeset::box_of(l.run, l.at);
				out.push_back(NameSpot{ l.run.hover, Rect{ b.x, b.y, b.w, b.h }, 1 });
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
	if (!cards::content_of(word.name, table_of(view.table), content)) {
		return;
	}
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
		for (const Drawer d : { Drawer::Circuit, Drawer::Supplies, Drawer::Storage, Drawer::Details }) {
			if (card.drawer == Drawer::None && drawer_shown(d) && panel_open(d).has(word.box.cx(), word.box.cy())) {
				card.drawer = d;
				away = panel_open(d);
			}
		}
	} else {
		for (const NameCard &c : name_cards) {
			if (c.open && c.level == word.level - 1) {
				away = c.at;
				card.drawer = c.drawer;
			}
		}
	}
	const float w = word.name.starts_with("element:") ? ELEMENT_CARD_W : CARD_W;
	const float h = card_laid(content, 0.0f, 0.0f, w).h;
	const bool to_left = away.cx() >= 960.0f;
	float x = to_left ? away.x - CARD_GAP - w : away.x + away.w + CARD_GAP;
	if (x < 4.0f || x + w > 1916.0f) {
		x = to_left ? away.x + away.w + CARD_GAP : away.x - CARD_GAP - w; // (no room on that side: the other)
	}
	x = std::clamp(x, 4.0f, 1916.0f - w);
	const float y = std::clamp(word.box.y - CARD_PAD, ROOM.y + 4.0f, 1076.0f - h);
	card.at = Rect{ x, y, w, h };
	// (one card a side) the details the right button opened and holds, where this card opens on their side over the room
	if (word.level == 0 && details_by_right && card.drawer != Drawer::Details && card.at.cx() >= 960.0f) {
		details_by_right = false;
		right_notes.hover = right_notes.pinned == Drawer::Details ? Drawer::Details : Drawer::None;
	}
	name_cards.push_back(std::move(card));
}

auto Ui::Impl::names_follow() -> void {
	const double now = a11y_clock;
	const std::vector<NameSpot> words = names_shown();
	const NameSpot *under = nullptr;
	for (auto it = words.rbegin(); it != words.rend() && under == nullptr; ++it) { // (a card's over the text under it)
		under = it->box.has(name_px, name_py) ? &*it : nullptr;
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
	for (NameCard &c : name_cards) { // a word gone (its step past, its panel shut, its card shut): its card goes
		const bool there = std::any_of(words.begin(), words.end(), [&](const NameSpot &s) { return s.name == c.name && s.level == c.level; });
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
			if (!it->box.has(x, y)) {
				continue;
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
			if (it->open && it->at.has(x, y)) {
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
	const double now = a11y_clock;
	for (int level : { 1, 0 }) {
		for (const NameCard &c : name_cards) {
			if (c.level != level || c.share(now) <= 0.0f || !c.at.has(x, y)) {
				continue;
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
			if (c.level != level || a <= 0.0f || !cards::content_of(c.name, table_of(view.table), content)) {
				continue;
			}
			const CardLaid laid = card_laid(content, c.at.x, c.at.y, c.at.w);
			rect_fill(c.at, faded(CARD_FILL, a));
			outline(c.at, faded(CARD_EDGE, a), 1);
			if (c.pinned) {
				circle(c.at.x + c.at.w - 10.0f, c.at.y + 10.0f, 3.0f, faded(INK, a)); // (pinned, as a booknote shows it)
			}
			for (const typeset::Laid &l : laid.runs) {
				if (!l.run.text.empty()) {
					text_in(l.at.x, l.at.y, l.run.text, faded(l.run.color, a), l.at.size, l.run.face);
				}
			}
			const Rect &p = laid.picture;
			if (content.element != nullptr) { // an element's tile, as a periodic table has it
				const Rect tile{ p.x, p.y, TILE, TILE };
				outline(tile, faded(CARD_EDGE, a), 1);
				text_in(tile.x + 8.0f, tile.y + 18.0f, std::to_string(content.element->z), faded(cards::DIM, a), 13.0f, typeset::Face::Regular);
				const float sw = static_cast<float>(typeset::width(content.element->symbol, 36.0f, typeset::Face::Bold));
				text_in(tile.cx() - sw / 2.0f, tile.cy() + 13.0f, content.element->symbol, faded(cards::ACCENT, a), 36.0f, typeset::Face::Bold);
				const float mw = static_cast<float>(typeset::width(content.element->mass, 12.0f));
				text_in(tile.cx() - mw / 2.0f, tile.y + tile.h - 9.0f, content.element->mass, faded(cards::DIM, a), 12.0f, typeset::Face::Regular);
			} else { // (row e's structure later: the formula, large, in its place)
				outline(p, faded(CARD_EDGE, a), 1);
				const float fw = static_cast<float>(typeset::width_of(content.formula, FORMULA_PX));
				for (const typeset::Placed &q : typeset::lay(content.formula, p.cx() - fw / 2.0f, p.cy() + 0.36f * FORMULA_PX, FORMULA_PX)) {
					const typeset::Run &r = content.formula[q.run];
					text_in(q.x, q.y, r.text, faded(r.color, a), q.size, r.face);
				}
			}
		}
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
