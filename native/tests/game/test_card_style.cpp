// One look for every card that floats over the room (Stage 1652, GAME_SPEC §13.26; docs/TDD_1652_CARD_STYLE.md; the
// user's play, 2026-12-27: "many style mismatches"): the hover card beside a vessel and a name card beside a word are
// drawn with the same fill, the same rounded corners, shadow (none) and edge, and the same edge, read off the screen's own draw list
// at a person's pace (the pointer eased onto its mark, then at rest).
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include "pupil.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <string>

namespace {

// how a card is painted: its fill, its corners and shadow, and the edge drawn about it (none: edge_colour 0)
struct Look {
	bool found = false;
	uint32_t fill = 0, edge_colour = 0;
	float radius = 0.0f, edge_radius = 0.0f;
	int shadow = 0;
	float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
};

struct Person {
	std::unique_ptr<lab::Ui> ui;
	float x = 960.0f, y = 140.0f;
	explicit Person(const std::string &experiment) {
		std::string why;
		ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
		lab::Play play;
		REQUIRE_MESSAGE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"to": "menu:experiments", "button": "click"}, {"to": "experiment:)" + experiment + R"(", "button": "click"}, {"to": [960, 140], "frames": 120}]})", play, why), why);
		while (play.next(*ui)) {
			ui->frame(1.0 / 60.0);
			ui->draw();
			REQUIRE_MESSAGE(play.missed().empty(), play.missed());
		}
	}
	void frame() {
		ui->pointer(x, y, false);
		ui->frame(1.0 / 60.0);
		ui->draw();
	}
	// the pointer eased to (tx, ty) over `seconds`, then at rest for `rest` seconds
	void reach(float tx, float ty, double seconds, double rest) {
		const float ax = x, ay = y;
		const int n = std::max(1, static_cast<int>(std::lround(seconds * 60.0)));
		for (int k = 1; k <= n; ++k) {
			const double t = static_cast<double>(k) / n, s = t * t * t * (10.0 - 15.0 * t + 6.0 * t * t);
			x = ax + (tx - ax) * static_cast<float>(s);
			y = ay + (ty - ay) * static_cast<float>(s);
			frame();
		}
		for (int k = 0; k < static_cast<int>(std::lround(rest * 60.0)); ++k) {
			frame();
		}
	}
};

// the look of the card whose rectangle is (x, y, w, h), from the draw list as it stands
Look look_at(lab::Ui &ui, float x, float y, float w, float h) {
	const lab::DrawList &d = ui.draw();
	Look out;
	const auto same = [&](const lab::DrawCommand &c) { return std::fabs(c.x - x) < 0.5f && std::fabs(c.y - y) < 0.5f && std::fabs(c.w - w) < 0.5f && std::fabs(c.h - h) < 0.5f; };
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Rect && same(c) && !out.found) {
			out.found = true;
			out.fill = c.color;
			out.radius = c.width;
			out.shadow = c.count;
			out.x = c.x, out.y = c.y, out.w = c.w, out.h = c.h;
		} else if (c.type == lab::DrawCommand::Outline && same(c) && out.found && out.edge_colour == 0) {
			out.edge_colour = c.color;
			out.edge_radius = static_cast<float>(c.count);
		}
	}
	return out;
}

} // namespace

TEST_CASE("card style: at a person's pace, a vessel's hover card and a word's name card are one look: the same fill, corners, shadow and edge (Stage 1652)") {
	// the hover card: the layers bench, the pointer eased onto the beaker and at rest
	Look hover;
	{
		Person p("layers");
		float vx = 0.0f, vy = 0.0f;
		REQUIRE_MESSAGE(p.ui->locate("item:beaker", vx, vy), "the beaker on the layers bench");
		p.reach(vx, vy, 0.7, 0.8);
		const lab::DrawList &d = p.ui->draw();
		// (the card whose first text, at its top, is the vessel's name: as test_card_hand finds it)
		const lab::DrawCommand *card = nullptr;
		for (const lab::DrawCommand &t : d.commands) {
			if (t.type != lab::DrawCommand::Text || std::string(&d.text[static_cast<size_t>(t.first)]) != "beaker") {
				continue;
			}
			for (const lab::DrawCommand &c : d.commands) {
				const bool about = c.type == lab::DrawCommand::Rect && c.width >= 2.0f && c.w >= 120.0f && t.x >= c.x && t.x <= c.x + c.w && t.y >= c.y && t.y <= c.y + 48.0f;
				card = about && (card == nullptr || c.w * c.h < card->w * card->h) ? &c : card;
			}
		}
		REQUIRE_MESSAGE(card != nullptr, "a hover card for the beaker");
		hover = look_at(*p.ui, card->x, card->y, card->w, card->h);
	}
	// the name card: fizz's tutorial card names malachite; the pointer rests on the word
	Look named;
	{
		Person p("fizz");
		float nx = 0.0f, ny = 0.0f;
		REQUIRE(p.ui->locate("booknote:details", nx, ny));
		p.reach(nx, ny, 0.6, 0.2); // (rested on the tab: the details open)
		p.reach(nx - 140.0f, ny, 0.3, 0.3);
		REQUIRE_MESSAGE(p.ui->locate("name:malachite", nx, ny), "malachite named on the tutorial's card");
		// (onto the word, frame by frame: while the card fades in its surface is weaker than at rest and it has no shadow)
		float weakest = 255.0f;
		bool shadowed = false;
		for (int k = 1; k <= 36; ++k) {
			p.x += (nx - p.x) * 0.2f;
			p.y += (ny - p.y) * 0.2f;
			p.frame();
			const std::vector<lab::Ui::NameCardView> now = p.ui->name_cards();
			if (now.empty()) {
				continue;
			}
			const Look l = look_at(*p.ui, now.front().x, now.front().y, now.front().w, now.front().h);
			if (l.found) {
				weakest = std::min(weakest, static_cast<float>(l.fill & 0xffu));
				shadowed = shadowed || l.shadow > 0;
			}
		}
		CHECK_FALSE(shadowed);
		CHECK(weakest < 255.0f);
		p.reach(nx, ny, 0.3, 0.8);
		const std::vector<lab::Ui::NameCardView> cards = p.ui->name_cards();
		REQUIRE_MESSAGE(!cards.empty(), "a name card for malachite");
		named = look_at(*p.ui, cards.front().x, cards.front().y, cards.front().w, cards.front().h);
	}
	REQUIRE(hover.found);
	REQUIRE(named.found);
	CHECK(hover.fill == named.fill);
	CHECK(hover.radius == named.radius);
	CHECK(hover.shadow == named.shadow);
	CHECK(hover.edge_colour != 0);
	CHECK(hover.edge_colour == named.edge_colour);
	CHECK(hover.edge_radius == named.edge_radius);
}
