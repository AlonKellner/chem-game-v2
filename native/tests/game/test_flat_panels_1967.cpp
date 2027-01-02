// Stage 1967 (GAME_SPEC §13.15, docs/TDD_1967_THE_FLAT_ROOM_UNDER_A_PANEL.md): the room painted flat, while the optical passes compile
// or where none can run, leaves an open panel whole, as the passes do: nothing of the room is painted over it.
#include "reference_hand.hpp"

#include "lab/look_b.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace {

using refbody::Box;
using refbody::Hand;
namespace b = lab::look_b;

// the largest card of the list (white, or its corners rounded) with the point in it: the panel's own, and which command it is
size_t card_at(const lab::DrawList &d, float x, float y, Box &box) {
	size_t at = d.commands.size();
	for (size_t i = 0; i < d.commands.size(); ++i) {
		const lab::DrawCommand &c = d.commands[i];
		if (c.type == lab::DrawCommand::Rect && (c.color == b::CARD || c.width >= 2.0f) && c.w > 300.0f && c.w < 1800.0f && c.h > 150.0f && Box{ c.x, c.y, c.w, c.h }.has(x, y) && c.w * c.h > box.w * box.h) {
			box = { c.x, c.y, c.w, c.h };
			at = i;
		}
	}
	return at;
}

// where a command paints: its rectangle on the screen
Box reach(const lab::DrawList &d, const lab::DrawCommand &c) {
	if (c.type == lab::DrawCommand::Polygon) {
		float l = 1e9f, t = 1e9f, r = -1e9f, f = -1e9f;
		for (int32_t k = 0; k < c.count; ++k) {
			const float px = d.points[static_cast<size_t>(c.first + k) * 2], py = d.points[static_cast<size_t>(c.first + k) * 2 + 1];
			l = std::min(l, px), r = std::max(r, px), t = std::min(t, py), f = std::max(f, py);
		}
		return { l, t, r - l, f - t };
	}
	if (c.type == lab::DrawCommand::Line) {
		return { std::min(c.x, c.w), std::min(c.y, c.h), std::fabs(c.w - c.x), std::fabs(c.h - c.y) };
	}
	return { c.x, c.y, c.w, c.h };
}

// what the room paints over an open panel: each command between the two lists' seam (what the flat room added, `from` to
// `to`) that lies over the panel and past its edge (what stands in the panel itself lies within it)
std::string over(const lab::DrawList &d, const Box &panel, size_t from, size_t to) {
	std::string out;
	for (size_t i = from; i < to && i < d.commands.size(); ++i) {
		const lab::DrawCommand &c = d.commands[i];
		const Box r = reach(d, c);
		const float l = std::max(r.x, panel.x + 1.0f), t = std::max(r.y, panel.y + 1.0f);
		const float right = std::min(r.x + r.w, panel.x + panel.w - 1.0f), foot = std::min(r.y + r.h, panel.y + panel.h - 1.0f);
		const bool meets = right >= l && foot >= t;
		const bool within = r.x >= panel.x - 1.0f && r.y >= panel.y - 1.0f && r.x + r.w <= panel.x + panel.w + 1.0f && r.y + r.h <= panel.y + panel.h + 1.0f;
		if (meets && !within) {
			out += "command " + std::to_string(i) + " of type " + std::to_string(c.type) + " at " + std::to_string(static_cast<int>(r.x)) + "," + std::to_string(static_cast<int>(r.y)) + " " +
					std::to_string(static_cast<int>(r.w)) + "x" + std::to_string(static_cast<int>(r.h)) + "; ";
		}
	}
	return out;
}

// the three ways the room is painted flat: no pass at all (none can run, or none compiled yet), and a pass whose rays'
// passes, or whose groups', are not compiled
void state(lab::Ui &ui, int which) {
	ui.set_flat(which == 0);
	ui.set_passes_ready(which != 1, which == 0);
}

} // namespace

TEST_CASE("flat panels: with no pass, or only some compiled, an open Supplies and an open Storage stand whole over the room, and so do the details, the tables and the clock's menu (Stage 1967)") {
	struct Panel {
		const char *tab, *inside;
	};
	for (const int which : { 0, 1, 2 }) {
		CAPTURE(which);
		for (const Panel &p : { Panel{ "booknote:supplies", "" }, Panel{ "booknote:storage", "" }, Panel{ "booknote:details", "" }, Panel{ "booknote:tables", "tables:elements" }, Panel{ "booknote:clock", "pause" } }) {
			const std::string tab = p.tab;
			CAPTURE(tab);
			Hand h("data/benches/fizz.json");
			state(*h.ui, which);
			h.pause(0.3);
			// the room near, so its bench's front and its glass reach under the panels
			for (int k = 0; k < 3; ++k) {
				h.ui->zoom(960.0f, 900.0f, 1.3f);
				h.pause(0.3);
			}
			const size_t shut = h.ui->draw().commands.size();
			CHECK(shut > 0);
			float x = 0.0f, y = 0.0f;
			REQUIRE(h.seen(tab, x, y));
			h.glide(x, y, 0.4);
			if (tab != "booknote:clock") {
				h.click();
			}
			h.pause(1.0);
			const lab::DrawList &d = h.ui->draw();
			Box panel;
			size_t card = d.commands.size();
			if (p.inside[0] != '\0') {
				REQUIRE(h.seen(p.inside, x, y));
				card = card_at(d, x, y, panel);
			} else {
				// (beside its tab, towards the screen's middle)
				card = card_at(d, x < 960.0f ? 90.0f : 1830.0f, y, panel);
			}
			REQUIRE(card < d.commands.size());
			const size_t above = static_cast<size_t>(d.above);
			if (which == 0 && card < above) {
				const std::string wrong = over(d, panel, card + 1, above);
				CHECK_MESSAGE(wrong.empty(), wrong);
			} else if (card < above) {
				// (over the pass: the flat bodies are the first of what is painted over it)
				const std::string wrong = over(d, panel, above, above + static_cast<size_t>(h.ui->rays_flat()));
				CHECK_MESSAGE(wrong.empty(), wrong);
			} // (a card painted after the room, whole by its place)
		}
	}
}

TEST_CASE("flat panels: a vapour that takes next to no light leaves its cup clear, where one that is deep is seen (Stage 1967)") {
	// (the iodine's faint vapour over the oil of "One cup short": its cup was white to the rim)
	std::string why;
	const std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/puzzles/one_cup_short.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->set_budget(3.0);
	ui->set_flat(true);
	for (int f = 0; f < 20; ++f) {
		ui->pointer(960.0f, 20.0f, false);
		ui->frame(1.0 / 60.0);
		ui->draw();
	}
	const lab::DrawList &d = ui->draw();
	int liquids = 0;
	for (int32_t i = 0; i < d.above; ++i) {
		const lab::DrawCommand &c = d.commands[static_cast<size_t>(i)];
		if (c.type != lab::DrawCommand::Polygon) {
			continue;
		}
		const uint32_t r = c.color >> 24 & 0xff, g = c.color >> 16 & 0xff, blue = c.color >> 8 & 0xff, alpha = c.color & 0xff;
		const bool pale = std::min({ r, g, blue }) > 220;
		const Box at = reach(d, c);
		CHECK_MESSAGE(!(pale && alpha > 0x20), "a pale body at " << at.x << "," << at.y << " " << at.w << "x" << at.h << " covers " << alpha << " of 255");
		liquids += !pale && alpha >= 0xe0 ? 1 : 0;
	}
	CHECK(liquids >= 3); // (the three cups' dyed liquids, as they were)
}
