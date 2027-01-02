// The boxes inset in a page of the tables' panel, white with a thin edge (Stage 1948, GAME_SPEC §13.1): the structure's, the calculators', the
// reactions seen; a structure's letters in their elements' colours for white; the choice chosen, blue as an open tab. By a hand at a person's pace.
#include "look_b_read.hpp"
#include "reference_hand.hpp"

#include <set>
#include <string>

namespace {

namespace b = lab::look_b;

lab::a11y::Element told(refbody::Hand &h, const std::string &name) {
	for (const lab::a11y::Element &e : h.ui->elements()) {
		if (e.name == name) {
			return e;
		}
	}
	FAIL("no element " << name);
	return {};
}

// the opaque fill last painted under a point before the command `to`
uint32_t ground_at(const lab::DrawList &d, float x, float y, size_t to) {
	uint32_t c = 0u;
	for (size_t k = 0; k < to; ++k) {
		const lab::DrawCommand &r = d.commands[k];
		if (r.type == lab::DrawCommand::Rect && (r.color & 0xffu) == 0xffu && x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h) {
			c = r.color;
		}
	}
	return c;
}

// the tables' panel open at a substance's page
void open_page(refbody::Hand &h, const std::string &species) {
	h.remember("{\"format\": \"chem-progress/1\", \"done\": [], \"met\": [\"" + species + "\"]}");
	h.press("booknote:tables");
	h.pause(0.8);
	h.press("tables:compounds");
	h.pause(0.8);
	h.press("compendium:" + species);
	h.glide(700.0f, 900.0f, 0.5); // (off it: no card over the page)
	h.pause(1.0);
}

// every word of the panel against what it stands on, the panel the last wide white card under the page's button
void read_panel(refbody::Hand &h, const std::string &where) {
	float x = 0.0f, y = 0.0f;
	REQUIRE(h.seen("tables:compounds", x, y));
	const lab::DrawList &d = h.ui->draw();
	lab::DrawCommand panel{};
	for (const lab::DrawCommand &c : d.commands) {
		if (panel.w <= 0.0f && c.type == lab::DrawCommand::Rect && c.color == b::CARD && c.w > 300.0f && x >= c.x && x < c.x + c.w && y >= c.y && y < c.y + c.h) {
			panel = c;
		}
	}
	REQUIRE_MESSAGE(panel.w > 0.0f, where);
	look_b_read::readable(d, panel.x, panel.y, panel.w, where);
}

} // namespace

TEST_CASE("white insets: a structure stands in a white box with a thin edge, its letters in their elements' colours and each 4.5 to 1 (Stage 1948)") {
	for (const lab::look_b::AtomInk &of : b::ATOM_INKS) {
		const double ratio = 1.05 / (look_b_read::luminance(of.on_white) + 0.05);
		CHECK_MESSAGE(ratio >= 4.5, of.symbol << " on white: " << ratio);
	}
	refbody::Hand h;
	open_page(h, "phenolphthalein_aq");
	const lab::a11y::Element at = told(h, "page:structure:phenolphthalein_aq");
	REQUIRE(at.w > 0.0f);
	const lab::DrawList &d = h.ui->draw();
	CHECK(ground_at(d, at.x + 0.5f * at.w, at.y + 4.0f, d.commands.size()) == b::CARD);
	int edges = 0, letters = 0, oxygens = 0;
	for (size_t k = 0; k < d.commands.size(); ++k) {
		const lab::DrawCommand &c = d.commands[k];
		if (c.type == lab::DrawCommand::Outline && c.color == b::SECTION && std::fabs(c.x - at.x) < 1.0f && std::fabs(c.y - at.y) < 1.0f && std::fabs(c.w - at.w) < 1.0f && std::fabs(c.h - at.h) < 1.0f) {
			++edges;
			CHECK(c.width <= 1.5f);
		}
		if (c.type != lab::DrawCommand::Text || c.x < at.x || c.x > at.x + at.w || c.y < at.y || c.y > at.y + at.h) {
			continue;
		}
		const uint32_t ground = ground_at(d, c.x, c.y - 0.3f * c.h, k);
		if (ground == 0u) {
			continue; // (the room's own, under the panel)
		}
		const std::string word = d.text.c_str() + c.first;
		const double one = look_b_read::luminance(c.color), two = look_b_read::luminance(ground);
		CHECK_MESSAGE((std::max(one, two) + 0.05) / (std::min(one, two) + 0.05) >= 4.5, word << " " << c.color << " on " << ground);
		++letters;
		if (word == "O") {
			CHECK(c.color == 0xc62828ffu);
			++oxygens;
		}
	}
	CHECK(edges == 1);
	CHECK(letters >= 4);
	CHECK(oxygens >= 2);
}

TEST_CASE("white insets: down a substance's page every word stands on a light ground, its calculators' boxes too, and what is chosen is a blue tab (Stage 1948)") {
	refbody::Hand h;
	open_page(h, "acetic_acid_aq");
	h.glide(1650.0f, 700.0f, 0.5); // (over the page)
	std::set<std::string> passed;
	bool chosen_seen = false;
	for (int notch = 0; notch < 60; ++notch) {
		h.pause(0.45);
		for (const lab::a11y::Element &e : h.ui->elements()) {
			if (e.group == "page") {
				passed.insert(e.name);
			}
		}
		if (notch % 4 == 0) {
			read_panel(h, "notch " + std::to_string(notch));
		}
		float x = 0.0f, y = 0.0f;
		if (!chosen_seen && h.seen("page:predict:add:none", x, y) && h.seen("page:predict:add:acid", x, y)) {
			chosen_seen = true;
			const auto colour = [&](const std::string &name) {
				const lab::a11y::Element e = told(h, name);
				const lab::DrawList &d = h.ui->draw();
				return ground_at(d, e.x + 4.0f, e.y + 4.0f, d.commands.size());
			};
			CHECK(colour("page:predict:add:none") == b::HEADING);
			CHECK(colour("page:predict:add:acid") == b::TAB_REST);
			h.press("page:predict:add:acid");
			h.glide(1650.0f, 700.0f, 0.4);
			h.pause(0.5);
			CHECK(colour("page:predict:add:none") == b::TAB_REST);
			CHECK(colour("page:predict:add:acid") == b::HEADING);
			read_panel(h, "with an acid chosen");
		}
		h.ui->zoom(h.x, h.y, 1.0f / 1.1f);
	}
	CHECK(chosen_seen);
	CHECK(passed.count("page:predict:with") == 1);
}
