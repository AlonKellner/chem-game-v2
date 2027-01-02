// Reaction signs on the screen (Stage 1367, GAME_SPEC §13.24; the user's answers to inbox questions 1085 and 1115; Screen's
// review of the mock-up): each running net process of a vessel on the bench (Stage 1165's ItemView::reactions) a badge
// beside the vessel's top-right corner, outside its glass (its mouth takes a pour's stream and the bar's foot), a row of
// three and a "+n"; its ring by its heat and a mark in it (a flame: it gives heat; a tick down: it takes it; "?": not
// known). A badge fades in and out over signs::FADE_S as its process starts and stops (SM1), and over HAND_FADE_S as its
// vessel is taken up and set down or leaves the view; it keeps its slot, so none moves along its row. Its panel is a
// card of Stage 1254's (ui_name_cards.cpp): a rest opens it, a press pins it, the pointer leaving its badge, its panel and
// the gap between unpins it; its names open their own cards over it. A press on a badge is the sign's, never its
// vessel's: the badge's box is exactly the badge.
#include "ui_impl.hpp"

#include <algorithm>
#include <cmath>
#include <string>

namespace lab {

namespace {

uint32_t faded(uint32_t colour, float share) {
	const float a = static_cast<float>(colour & 0xffu) * std::clamp(share, 0.0f, 1.0f);
	return (colour & 0xffffff00u) | static_cast<uint32_t>(std::lround(a));
}

uint32_t ring_of(signs::Heat h) {
	return h == signs::Heat::Gives ? signs::GIVES : h == signs::Heat::Takes ? signs::TAKES : signs::UNKNOWN;
}

} // namespace

auto Ui::Impl::sign_badge(std::string_view name) const -> const SignBadge * {
	for (const SignBadge &b : sign_badges) {
		if (b.name == name) {
			return &b;
		}
	}
	return nullptr;
}

auto Ui::Impl::card_content(std::string_view name, cards::Content &out) const -> bool {
	if (!name.starts_with("sign:")) {
		return cards::content_of(name, table_of(view.table), out);
	}
	const SignBadge *b = sign_badge(name);
	if (b == nullptr) {
		return false;
	}
	const int i = item_index(b->vessel);
	const std::string where = "the " + (i >= 0 && !view.items[static_cast<size_t>(i)].label.empty() ? view.items[static_cast<size_t>(i)].label : a11y::words_of(b->vessel));
	return signs::content_of(b->sign, where, b->lit, view.products_hidden, table_of(view.table), out, view.secret); // (a secret bench: no names)
}

auto Ui::Impl::follow_signs() -> void {
	if (const Lab *now = lab ? lab.held.get() : nullptr; now != signs_of) {
		signs_of = now;
		sign_badges.clear();
		sign_more.clear();
		signs_at = -1.0;
	}
	// (a frame's part of the fades, at most three 60 Hz frames': frames the screen spent elsewhere, a command's own run,
	// stall a fade, never jump it)
	const double dt = signs_at < 0.0 ? 0.0 : std::clamp(a11y_clock - signs_at, 0.0, 0.05);
	signs_at = a11y_clock;
	constexpr float D = signs::BADGE_PX, GAP = signs::BADGE_GAP;
	std::vector<bool> met(sign_badges.size(), false);
	std::vector<SignMore> more;
	const int hovered = hovered_item(); // (Stage 1978: once a frame; once for each vessel, the keys' runs took 2.7 times as long)
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		if (v.kind != "vessel") {
			continue;
		}
		const bool carried = i == drag && (carrying || moved);
		const bool standing = (v.place == "bench" || v.place == "under") && visible(i) && !hidden(i);
		// (Stage 1838, the user 2027-01-01: "only the title should be visible by default ... hovering should open the full info") a vessel's signs stand
		// only while it is pointed at (or the pointer is on one of its badges, as last placed), in a pour, or in the hand
		bool pointed = hovered == i || i == drag || v.pours_into >= 0;
		for (const ItemView &o : view.items) {
			pointed = pointed || o.pours_into == i;
		}
		for (const SignBadge &b : sign_badges) {
			pointed = pointed || (b.vessel == v.id && b.box.has(screen_px, screen_py));
		}
		for (const SignMore &m : sign_more) {
			pointed = pointed || (m.vessel == v.id && m.box.has(screen_px, screen_py));
		}
		for (const Tags::Zone &z : tags.zones) { // (its title and its open readings are it too)
			pointed = pointed || (z.id == v.id && i != drag && screen_px >= z.x && screen_px < z.x + z.w && screen_py >= z.y && screen_py < z.y + z.h);
		}
		// its top-right corner on the screen, where it is seen (a carried one's by its own picture's ease, Stage 578)
		const Rect r = on_screen(seen_now(i));
		std::vector<const ReactionSign *> order; // (those running first: a stopped one never takes a running one's badge)
		for (const bool running : { true, false }) {
			for (const ReactionSign &one : v.reactions) {
				if (one.running == running) {
					order.push_back(&one);
				}
			}
		}
		// (Stage 1531) badges to signs by the most reactions shared, the largest overlap first over every pair: a net process that
		// regroups (its parts re-join or split) keeps the badge of the part that carries most of it, whichever sign is read first
		struct Pair {
			size_t shared, sign, badge;
		};
		std::vector<Pair> pairs;
		for (size_t k = 0; k < order.size(); ++k) {
			const std::string key = signs::key_of(*order[k]);
			for (size_t b = 0; b < sign_badges.size(); ++b) {
				if (sign_badges[b].vessel != v.id || met[b]) {
					continue;
				}
				size_t shared = sign_badges[b].key == key ? order[k]->reactions.size() + 1 : 0;
				for (const std::string &id_of : order[k]->reactions) {
					shared += std::find(sign_badges[b].sign.reactions.begin(), sign_badges[b].sign.reactions.end(), id_of) != sign_badges[b].sign.reactions.end() ? 1 : 0;
				}
				if (shared > 0) {
					pairs.push_back(Pair{ shared, k, b });
				}
			}
		}
		std::stable_sort(pairs.begin(), pairs.end(), [](const Pair &x, const Pair &y) { return x.shared > y.shared; });
		std::vector<long> badge_of(order.size(), -1);
		std::vector<bool> badge_taken(sign_badges.size(), false);
		for (const Pair &p : pairs) {
			if (badge_of[p.sign] < 0 && !badge_taken[p.badge]) {
				badge_of[p.sign] = static_cast<long>(p.badge);
				badge_taken[p.badge] = true;
			}
		}
		for (size_t sk = 0; sk < order.size(); ++sk) {
			const ReactionSign &s = *order[sk];
			const std::string key = signs::key_of(s);
			auto at = badge_of[sk] >= 0 ? sign_badges.begin() + badge_of[sk] : sign_badges.end();
			if (at == sign_badges.end()) {
				if (!s.running) {
					continue;
				}
				// the least slot of its vessel's none holds (a slot freed only once its badge has faded out)
				int slot = 0;
				while (std::any_of(sign_badges.begin(), sign_badges.end(), [&](const SignBadge &b) { return b.vessel == v.id && b.slot == slot; })) {
					++slot;
				}
				SignBadge b;
				b.name = "sign:" + v.id + ":" + std::to_string(slot);
				b.vessel = v.id;
				b.key = key;
				b.slot = slot;
				sign_badges.push_back(std::move(b));
				met.push_back(false);
				at = sign_badges.end() - 1;
			}
			met[static_cast<size_t>(at - sign_badges.begin())] = true;
			at->key = key;
			at->sign = s;
			at->named.follow(s, a11y_clock);
			at->sign.main = at->named.main;
			at->sign.backward = at->named.backward;
			at->lit = s.running;
		}
		int past = 0;
		float past_share = 0.0f;
		for (size_t k = 0; k < sign_badges.size(); ++k) {
			SignBadge &b = sign_badges[k];
			if (b.vessel != v.id) {
				continue;
			}
			if (!met[k]) {
				b.lit = false; // (gone from the view's signs: stopped, fading with its last words)
			}
			met[k] = true;
			b.vessel_at = r;
			b.box = Rect{ r.x + r.w + static_cast<float>(std::min(b.slot, signs::SHOWN_MOST)) * (D + GAP), r.y, D, D };
			b.up = standing && pointed && !carried && VIEWED.has(b.box.cx(), b.box.cy()) && !under_panel(b.box.cx(), b.box.cy(), false);
			if (b.slot >= signs::SHOWN_MOST && b.lit) {
				++past;
				past_share = std::max(past_share, b.hand_share);
			}
		}
		if (past > 0) {
			more.push_back(SignMore{ v.id, past, Rect{ r.x + r.w + static_cast<float>(signs::SHOWN_MOST) * (D + GAP), r.y, D + 8.0f, D }, past_share });
		}
	}
	for (size_t k = 0; k < sign_badges.size(); ++k) {
		SignBadge &b = sign_badges[k];
		if (!met[k]) { // (its vessel gone from the bench's items)
			b.lit = false;
			b.up = false;
		}
		b.lit_share = signs::toward(b.lit_share, b.lit, dt, signs::FADE_S);
		b.hand_share = signs::toward(b.hand_share, b.up, dt, signs::HAND_FADE_S);
	}
	std::erase_if(sign_badges, [](const SignBadge &b) { return !b.lit && (b.lit_share <= 0.0f || b.hand_share <= 0.0f); });
	sign_more = std::move(more);
}

auto Ui::Impl::signs_moving() const -> bool {
	return std::any_of(sign_badges.begin(), sign_badges.end(), [](const SignBadge &b) {
		return b.lit_share != (b.lit ? 1.0f : 0.0f) || b.hand_share != (b.up ? 1.0f : 0.0f);
	});
}

auto Ui::Impl::sign_card_place(const SignBadge &b, float w, float h) const -> Rect {
	const float top = ROOM.y + 4.0f, bottom = 1076.0f, left = 4.0f, right = 1916.0f;
	const Rect &v = b.vessel_at, &a = b.box;
	float row_end = a.x + a.w; // (its vessel's row: beside it, the panel covers none of its badges)
	for (const SignBadge &o : sign_badges) {
		if (o.vessel == b.vessel && o.slot < signs::SHOWN_MOST) {
			row_end = std::max(row_end, o.box.x + o.box.w);
		}
	}
	for (const SignMore &m : sign_more) {
		if (m.vessel == b.vessel) {
			row_end = std::max(row_end, m.box.x + m.box.w);
		}
	}
	const auto meets = [&](const Rect &p) { return p.x < v.x + v.w && v.x < p.x + p.w && p.y < v.y + v.h && v.y < p.y + p.h; };
	// over its badge, from its left: the vessel under it, never covered
	Rect p{ std::clamp(a.x - CARD_PAD, left, right - w), a.y - CARD_GAP - h, w, h };
	if (p.y >= top) {
		return p;
	}
	// at the top edge: beside its row, then beside its vessel's other side
	p = Rect{ row_end + CARD_GAP, std::clamp(a.y - CARD_PAD, top, bottom - h), w, h };
	if (p.x + w <= right && !meets(p)) {
		return p;
	}
	p.x = v.x - CARD_GAP - w;
	if (p.x >= left && !meets(p)) {
		return p;
	}
	// else under its vessel
	return Rect{ std::clamp(a.x - CARD_PAD, left, right - w), std::clamp(std::max(v.y + v.h, a.y + a.h) + CARD_GAP, top, bottom - h), w, h };
}

auto Ui::Impl::paint_signs() -> void {
	const int was = room_paint;
	room_paint = 0; // (the screen's own pixels: the same size at every zoom)
	constexpr float R = signs::BADGE_PX / 2.0f;
	for (const SignBadge &b : sign_badges) {
		const float a = b.share();
		if (a <= 0.0f || b.slot >= signs::SHOWN_MOST) {
			continue;
		}
		const signs::Heat heat = signs::heat_of(b.sign);
		const uint32_t ring = faded(ring_of(heat), a);
		const float cx = b.box.cx(), cy = b.box.cy();
		circle(cx, cy, R, ring);
		circle(cx, cy, R - 2.5f, faded(signs::FILL, a));
		switch (heat) {
		case signs::Heat::Gives: // a small flame, up
			polygon({ cx, cy - 7.5f, cx + 3.0f, cy - 2.0f, cx + 4.5f, cy + 2.0f, cx + 3.0f, cy + 5.5f, cx - 3.0f, cy + 5.5f, cx - 4.5f, cy + 2.0f, cx - 3.0f, cy - 2.0f }, ring);
			polygon({ cx, cy - 1.0f, cx + 1.8f, cy + 3.0f, cx, cy + 5.0f, cx - 1.8f, cy + 3.0f }, faded(signs::FILL, a));
			break;
		case signs::Heat::Takes: // a tick down
			line(cx, cy - 6.5f, cx, cy + 1.5f, ring, 2.0f);
			polygon({ cx - 4.5f, cy + 1.0f, cx + 4.5f, cy + 1.0f, cx, cy + 6.5f }, ring);
			break;
		case signs::Heat::Unknown: {
			const float qw = static_cast<float>(typeset::width("?", 15.0f, typeset::Face::Bold));
			text_in(cx - qw / 2.0f, cy + 5.5f, "?", ring, 15.0f, typeset::Face::Bold);
			break;
		}
		}
	}
	for (const SignMore &m : sign_more) {
		if (m.share <= 0.0f) {
			continue;
		}
		const std::string words = "+" + std::to_string(m.n);
		rect_fill(m.box, faded(signs::FILL, m.share));
		outline(m.box, faded(signs::UNKNOWN, m.share), 1);
		const float tw = static_cast<float>(typeset::width(words, 13.0f, typeset::Face::Regular));
		text_in(m.box.cx() - tw / 2.0f, m.box.cy() + 4.5f, words, faded(cards::INK, m.share), 13.0f, typeset::Face::Regular);
	}
	room_paint = was;
}

std::vector<Ui::SignView> Ui::signs() const {
	const Impl &m = *impl_;
	std::vector<SignView> out;
	for (const Impl::SignBadge &b : m.sign_badges) {
		const std::string equation = m.view.secret ? std::string(signs::SECRET_WORDS) : b.sign.equation; // (a secret bench: no names)
		out.push_back(SignView{ b.name, b.vessel, equation, b.box.x, b.box.y, b.box.w, b.box.h, b.share(), b.lit, b.takes() });
	}
	return out;
}

} // namespace lab
