// Stage 1968 (GAME_SPEC §12.7): what an open panel holds stays inside it and reads plainly.
#include "lab/text_metrics.hpp"
#include "pupil.hpp"
#include "reference_hand.hpp"
#include <doctest/doctest.h>
#include <cmath>
#include <optional>
#include <string>

TEST_CASE("open panels: what a Storage slot asks stays inside the slot, its amounts in plain words with the unit once and no needless zeros (Stage 1968)") {
	refbody::Hand h("data/puzzles/one_cup_short.json");
	h.press("booknote:storage");
	h.pause(1.0);
	const lab::DrawList &d = h.ui->draw();
	int seen = 0;
	std::string all;
	for (const lab::DrawCommand &c : d.commands) {
		// (the slots' small print: 10 px, three slots of 100 px, 104 px apart, the first at x 68)
		if (c.type != lab::DrawCommand::Text || c.h > 10.5f || c.y < 860.0f || c.x < 68.0f || c.x > 380.0f) {
			continue;
		}
		const std::string s = d.text.c_str() + c.first;
		const float slot = 68.0f + 104.0f * static_cast<float>(static_cast<int>((c.x - 68.0f) / 104.0f));
		const double right = c.x + lab::typeset::width(s, c.h);
		CHECK_MESSAGE(right <= slot + 100.0, "'" << s << "' ends at " << right << ", its slot at " << slot + 100.0f);
		all += s + " | ";
		++seen;
	}
	MESSAGE(all);
	CHECK(seen >= 12);
	for (const char *never : { "(mol)", "(g)", "(aq)", "(l)", "H2O", "C6H12", "36.000", "0.03900", "0.00100" }) {
		CHECK_MESSAGE(all.find(never) == std::string::npos, never);
	}
	for (const char *said : { "water", "36 g", "0.039 mol" }) {
		CHECK_MESSAGE(all.find(said) != std::string::npos, said);
	}
}

TEST_CASE("open panels: the help card stands on a shadow as the other panels do, and the two come in together (Stage 1968)") {
	refbody::Hand h;
	std::string why;
	REQUIRE_MESSAGE(h.ui->puzzles(pupil::puzzles_from_one(), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
	h.ui->press("menu:experiments");
	h.pause(0.2);
	REQUIRE(h.ui->press("menu:puzzles"));
	h.pause(0.2);
	REQUIRE(h.ui->press("experiment:one_cup_short"));
	h.pause(0.5);
	float x = 0.0f, y = 0.0f;
	REQUIRE(h.seen("booknote:help", x, y));
	h.glide(960.0f, 600.0f, 0.3);
	h.pause(1.0);
	h.glide(x, y, 0.4);
	h.held = true;
	h.frame();
	h.held = false;
	int seen = 0, weak = 0;
	for (int k = 0; k < 60; ++k) {
		h.frame();
		for (const lab::DrawCommand &c : h.ui->draw().commands) { // (the help's card: 540 wide, white)
			if (c.type == lab::DrawCommand::Rect && (c.color >> 8) == 0xffffffu && std::fabs(c.w - 540.0f) < 1.0f) {
				CHECK(c.count == 14); // (the panels' reach; the host gives it the strength of the card's own alpha)
				CHECK(c.width >= 2.0f);
				++seen;
				weak += (c.color & 0xffu) < 0xffu ? 1 : 0;
			}
		}
	}
	CHECK(seen >= 40);
	CHECK(weak >= 2);
}

TEST_CASE("open panels: the glass tubing's tile is drawn in lines as the other glass is (Stage 1968)") {
	refbody::Hand h("data/puzzles/one_cup_short.json");
	h.press("booknote:supplies");
	h.pause(1.0);
	const lab::DrawList &d = h.ui->draw();
	float tx = -1.0f, ty = -1.0f; // (its name, in the middle of its tile's foot)
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first).rfind("glass", 0) == 0 && c.y > 200.0f && c.x < 560.0f) {
			tx = c.x;
			ty = c.y;
		}
	}
	REQUIRE(tx > 0.0f);
	int lines = 0;
	for (const lab::DrawCommand &c : d.commands) {
		lines += c.type == lab::DrawCommand::Line && c.color == 0x787c82ffu && c.y > ty - 90.0f && c.y < ty && c.x > tx - 40.0f && c.x < tx + 110.0f && c.y == c.h ? 1 : 0;
	}
	CHECK(lines == 2); // (its two walls, along it)
}
