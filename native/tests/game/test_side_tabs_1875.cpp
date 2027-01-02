// The tabs on the screen's sides and the tables' panel in look B (Stage 1875, GAME_SPEC §13.1): white tabs, the open one blue and told as
// open; every page of the panel read against what it stands on, by a hand at a person's pace.
#include "look_b_read.hpp"
#include "reference_hand.hpp"

#include <string>
#include <vector>

namespace {

namespace b = lab::look_b;

// the fill last painted under a point of the draw list
uint32_t ground_at(const lab::DrawList &d, float x, float y) {
	uint32_t c = 0u;
	for (const lab::DrawCommand &r : d.commands) {
		if (r.type == lab::DrawCommand::Rect && (r.color & 0xffu) == 0xffu && x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h) {
			c = r.color;
		}
	}
	return c;
}

bool on(lab::Ui &ui, const std::string &name) {
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name == name) {
			return (e.state & lab::a11y::On) != 0;
		}
	}
	FAIL("no element " << name);
	return false;
}

// (1 x 1 px at the tab's corner: its own colour, clear of its words)
uint32_t tab_colour(refbody::Hand &h, const std::string &name) {
	for (const lab::a11y::Element &e : h.ui->elements()) {
		if (e.name == name) {
			return ground_at(h.ui->draw(), e.x + 3.0f, e.y + 3.0f);
		}
	}
	FAIL("no element " << name);
	return 0u;
}

} // namespace

TEST_CASE("side tabs: white at rest, blue and told as on while their panel is open, white again after, by a hand at a person's pace (Stage 1875)") {
	refbody::Hand h;
	for (const std::string tab : { "booknote:supplies", "booknote:storage", "booknote:details", "booknote:tables" }) {
		CHECK_MESSAGE(tab_colour(h, tab) == b::CARD, tab);
		CHECK_MESSAGE(!on(*h.ui, tab), tab);
		h.press(tab);
		h.pause(0.8);
		CHECK_MESSAGE(tab_colour(h, tab) == b::HEADING, tab);
		CHECK_MESSAGE(on(*h.ui, tab), tab);
		h.press(tab);
		h.glide(960.0f, 500.0f, 0.5); // (to the bench: off every panel, the storage's wide and low one too)
		h.pause(1.5);
		CHECK_MESSAGE(tab_colour(h, tab) == b::CARD, tab);
		CHECK_MESSAGE(!on(*h.ui, tab), tab);
	}
}

TEST_CASE("side tabs: every page of the tables' panel can be read: each word against what it stands on, and the page chosen is told as on (Stage 1875)") {
	refbody::Hand h;
	h.press("booknote:tables");
	h.pause(0.8);
	std::vector<std::string> pages;
	for (const lab::a11y::Element &e : h.ui->elements()) {
		if (e.name.rfind("tables:", 0) == 0) {
			pages.push_back(e.name);
		}
	}
	REQUIRE(pages.size() >= 4);
	for (const std::string &page : pages) {
		h.press(page);
		h.pause(0.8); // (its fade over)
		CHECK_MESSAGE(on(*h.ui, page), page);
		float x = 0.0f, y = 0.0f;
		REQUIRE(h.seen(page, x, y));
		const lab::DrawList &d = h.ui->draw();
		lab::DrawCommand panel{};
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Rect && c.color == b::CARD && c.w > 300.0f && x >= c.x && x < c.x + c.w && y >= c.y && y < c.y + c.h) {
				panel = c;
			}
		}
		REQUIRE_MESSAGE(panel.w > 0.0f, page);
		look_b_read::readable(d, panel.x, panel.y, panel.w, page);
	}
}

TEST_CASE("side tabs: Supplies under each of its tabs, its search typed in, and Storage are white cards, each word read against what it stands on (Stage 1878)") {
	refbody::Hand h("data/benches/lab.json");
	const auto panel_at = [&](const std::string &inside) {
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(h.seen(inside, x, y), inside);
		const lab::DrawList &d = h.ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Rect && c.color == b::CARD && c.w > 150.0f && c.h > 150.0f && x >= c.x && x < c.x + c.w && y >= c.y && y < c.y + c.h) {
				look_b_read::readable(d, c.x, c.y, c.w, inside);
				return;
			}
		}
		FAIL("no white card under " << inside);
	};
	h.press("booknote:supplies");
	h.pause(0.8);
	std::vector<std::string> tabs;
	for (const lab::a11y::Element &e : h.ui->elements()) {
		if (e.name.rfind("tab:", 0) == 0) {
			tabs.push_back(e.name);
		}
	}
	REQUIRE(tabs.size() >= 2);
	for (const std::string &tab : tabs) {
		h.press(tab);
		h.pause(0.5);
		CHECK_MESSAGE(on(*h.ui, tab), tab);
		panel_at(tab);
	}
	const auto edged = [&](const std::string &field) { // (white on white, the field is seen by its edge alone)
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(h.seen(field, x, y), field);
		const lab::DrawList &d = h.ui->draw();
		bool edge = false;
		for (const lab::DrawCommand &c : d.commands) {
			edge = edge || (c.type == lab::DrawCommand::Outline && c.h < 60.0f && x >= c.x && x < c.x + c.w && y >= c.y && y < c.y + c.h && look_b_read::luminance(c.color) < 0.3);
		}
		CHECK_MESSAGE(edge, field);
	};
	edged("search:supplies");
	h.press("search:supplies");
	for (const char c : std::string("salt")) {
		h.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
		h.pause(0.15);
	}
	panel_at("search:supplies");
	h.press("booknote:supplies");
	h.glide(960.0f, 1000.0f, 0.5);
	h.pause(1.5);
	h.press("booknote:storage");
	h.pause(0.8);
	panel_at("search:storage");
	edged("search:storage");
}

TEST_CASE("side tabs: on a substance's page each bond of its structure can be seen: 4.5 to 1 against what it stands on, by a hand at a person's pace (Stage 1875)") {
	refbody::Hand h;
	h.remember(R"({"format": "chem-progress/1", "done": [], "met": ["phenolphthalein_aq"]})");
	h.press("booknote:tables");
	h.pause(0.8);
	h.press("tables:compounds");
	h.pause(0.8);
	h.press("compendium:phenolphthalein_aq");
	h.glide(700.0f, 900.0f, 0.5); // (off it: no card over the page)
	h.pause(1.0);
	lab::a11y::Element at{};
	for (const lab::a11y::Element &e : h.ui->elements()) {
		at = e.name == "page:structure:phenolphthalein_aq" ? e : at;
	}
	REQUIRE(at.w > 0.0f);
	const lab::DrawList &d = h.ui->draw();
	int bonds = 0;
	for (size_t k = 0; k < d.commands.size(); ++k) {
		const lab::DrawCommand &c = d.commands[k];
		const float x = (c.x + c.w) / 2.0f, y = (c.y + c.h) / 2.0f; // (a line: from x, y to w, h)
		if (c.type != lab::DrawCommand::Line || x < at.x || x > at.x + at.w || y < at.y || y > at.y + at.h) {
			continue;
		}
		uint32_t ground = 0;
		for (size_t g = 0; g < k; ++g) {
			const lab::DrawCommand &r = d.commands[g];
			if (r.type == lab::DrawCommand::Rect && (r.color & 0xffu) == 0xffu && x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h) {
				ground = r.color;
			}
		}
		if (ground == 0) {
			continue; // (the room's own lines, under the panel)
		}
		const double one = look_b_read::luminance(c.color), two = look_b_read::luminance(ground);
		CHECK_MESSAGE((std::max(one, two) + 0.05) / (std::min(one, two) + 0.05) >= 4.5, "a bond of colour " << c.color << " on " << ground);
		++bonds;
	}
	CHECK(bonds >= 20);
}
