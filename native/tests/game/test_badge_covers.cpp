// Stage 1525: a reaction sign's badge drawn over a vessel beside its own covers that vessel for the hand (GAME_SPEC
// §13.24; main's person walk of the copper-ammonia lesson, verify_golden.ammine.person). The beaker's badges stand past its
// top-right corner, over the water bottle beside it; a press there is the sign's (Stage 1367), so a hand that goes for the
// bottle goes for the part of it the badges leave seen, as it does past a name's open card (Stage 1254). Played at a
// person's pace from the lesson's own step 5.
#include "lab/a11y.hpp"
#include "lab/tutorial.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <string>
#include <vector>

namespace {

const lab::a11y::Element *element(const std::vector<lab::a11y::Element> &tree, const std::string &name) {
	for (const lab::a11y::Element &e : tree) {
		if (e.name == name) {
			return &e;
		}
	}
	return nullptr;
}

bool in_badge(const std::vector<lab::Ui::SignView> &signs, float x, float y) {
	for (const lab::Ui::SignView &s : signs) {
		if (s.takes && x >= s.x && x < s.x + s.w && y >= s.y && y < s.y + s.h) {
			return true;
		}
	}
	return false;
}

// the copper-ammonia lesson played as its own gestures up to its step 5 ("Water"): the ammonia poured into the crystals'
// beaker, its signs lit and wholly shown
void to_water_step(pupil::Pupil &p) {
	p.frames(2);
	for (int guard = 0; guard < 200 && p.ui->tutorial()->view().step < 4; ++guard) {
		const int step = p.ui->tutorial()->view().step;
		for (const lab::TutorialGesture &g : std::vector<lab::TutorialGesture>(p.ui->tutorial()->gestures())) {
			p.play(g);
			if (p.ui->tutorial()->view().step != step) {
				break;
			}
		}
		p.frames(1);
		if (p.ui->tutorial()->view().step == step && p.ui->tutorial()->waiting()) {
			p.resume();
			p.watch([&] { return p.ui->tutorial()->view().step != step; }, 36000.0, 0.25);
		}
	}
	REQUIRE(p.ui->tutorial()->view().step == 4);
	p.frames(240); // (the badges' fade in, 2 s, and some)
}

// a hand's frame: the pointer where it is, the screen's frame and its picture
struct Hand {
	lab::Ui &ui;
	float x = 300.0f, y = 300.0f;
	void frame(bool down = false, int mods = 0) {
		ui.pointer(x, y, down, mods);
		ui.frame(1.0 / 60.0);
		ui.draw();
	}
	void glide(float tx, float ty, double seconds) {
		const float ax = x, ay = y;
		const int n = std::max(1, static_cast<int>(std::lround(seconds * 60.0)));
		for (int k = 1; k <= n; ++k) {
			const double t = static_cast<double>(k) / n;
			const float s = static_cast<float>(t * t * t * (10.0 - 15.0 * t + 6.0 * t * t));
			x = ax + (tx - ax) * s;
			y = ay + (ty - ay) * s;
			frame();
		}
	}
	void click(int mods = 0) {
		frame(true, mods);
		frame(false, mods);
	}
};

} // namespace

TEST_CASE("badges cover: at a person's pace, at the copper-ammonia lesson's step 5 the beaker's badges lie over the water, and a hand goes for the bottle's part they leave, takes it up and pours (Stage 1525)") {
	pupil::Pupil p("data/benches/ammine.json", "data/tutorials/ammine.json");
	to_water_step(p);
	// (Stage 1838: a vessel's badges stand only while it is pointed at: the hand rests on the beaker first)
	Hand hand{ *p.ui };
	{
		float rx = 0.0f, ry = 0.0f;
		REQUIRE(p.ui->locate("item:beaker", rx, ry));
		hand.x = rx;
		hand.y = ry;
		for (int k = 0; k < 150; ++k) {
			hand.frame();
		}
	}
	const std::vector<lab::Ui::SignView> signs = p.ui->signs();
	const std::vector<lab::a11y::Element> tree = p.ui->elements();
	const lab::a11y::Element *water = element(tree, "item:water");
	REQUIRE(water != nullptr);
	// the case itself: a badge of the beaker's drawn over the bottle
	bool over = false;
	for (const lab::Ui::SignView &s : signs) {
		over = over || (s.vessel == "beaker" && s.takes && s.x < water->x + water->w && water->x < s.x + s.w && s.y < water->y + water->h && water->y < s.y + s.h);
	}
	REQUIRE_MESSAGE(over, "no badge of the beaker's over the water: the case is gone");
	// where the hand goes for the water: a point no badge holds, and the water's
	float wx = 0.0f, wy = 0.0f;
	REQUIRE(p.ui->locate("item:water", wx, wy));
	CHECK_FALSE(in_badge(signs, wx, wy));
	CHECK(p.ui->name_at(wx, wy) == "item:water");
	// at a person's pace: there, a press takes it up; over the beaker, the right button's press opens the pour
	hand.glide(wx, wy, 0.6);
	hand.click();
	{
		const std::vector<lab::a11y::Element> now = p.ui->elements();
		const lab::a11y::Element *w = element(now, "item:water");
		REQUIRE(w != nullptr);
		CHECK((w->state & lab::a11y::Held) != 0);
	}
	float bx = 0.0f, by = 0.0f;
	REQUIRE(p.ui->locate("item:beaker", bx, by));
	hand.glide(bx, by, 0.6);
	hand.click(lab::Ui::ModRight);
	float px = 0.0f, py = 0.0f;
	CHECK(p.ui->locate("panel:pour", px, py));
}

TEST_CASE("badges cover: at the copper-ammonia lesson's step 5 every item on the bench has a part a press reaches, the badges shown (Stage 1525)") {
	pupil::Pupil p("data/benches/ammine.json", "data/tutorials/ammine.json");
	to_water_step(p);
	const std::vector<lab::Ui::SignView> signs = p.ui->signs();
	REQUIRE_FALSE(signs.empty());
	for (const lab::a11y::Element &e : p.ui->elements()) {
		if (!e.name.starts_with("item:")) {
			continue;
		}
		// on the screen: a point across its box the screen names it at, or a badge holds (a vessel covered whole by badges
		// is on the screen, and is the case this looks for); only one with neither is out of the view, as the lesson leaves it
		bool shown = false;
		for (int j = 1; j < 8 && !shown; ++j) {
			for (int i = 1; i < 8 && !shown; ++i) {
				const float sx = e.x + e.w * static_cast<float>(i) / 8.0f, sy = e.y + e.h * static_cast<float>(j) / 8.0f;
				shown = p.ui->name_at(sx, sy) == e.name || in_badge(signs, sx, sy);
			}
		}
		if (!shown) {
			continue;
		}
		CAPTURE(e.name);
		float x = 0.0f, y = 0.0f;
		REQUIRE(p.ui->locate(e.name, x, y));
		CHECK_FALSE(in_badge(signs, x, y));
		CHECK(p.ui->name_at(x, y) == e.name);
	}
}

TEST_CASE("badges cover: at a person's pace, at the copper-ammonia lesson's step 5 the keyboard's Enter on the water's square takes the water up, the beaker's badge over it taking none of the press (Stage 1525)") {
	pupil::Pupil p("data/benches/ammine.json", "data/tutorials/ammine.json");
	to_water_step(p);
	// the water's square: the bench's square whose focus stands for it (§13.18: the bench a grid, one stop for Tab, its squares
	// by the arrows), the one nearest the bottle's middle
	std::string target;
	{
		const std::vector<lab::a11y::Element> tree = p.ui->elements();
		const lab::a11y::Element *w = element(tree, "item:water");
		REQUIRE(w != nullptr);
		float best = 1e30f;
		for (int c = 0; c < 80; ++c) { // (the squares are no elements of the tree: the bench is one, the keyboard's by name)
			for (int r = 0; r < 60; ++r) {
				const std::string name = "square:" + std::to_string(c) + "," + std::to_string(r);
				p.ui->focus(name);
				float sx = 0.0f, sy = 0.0f;
				if (p.ui->focused() != name || p.ui->focus_means() != "item:water" || !p.ui->locate(name, sx, sy)) {
					continue;
				}
				const float dx = sx - (w->x + w->w / 2), dy = sy - (w->y + w->h / 2);
				if (dx * dx + dy * dy < best) {
					best = dx * dx + dy * dy;
					target = name;
				}
			}
		}
		REQUIRE_MESSAGE(!target.empty(), "no square of the bench stands for the water");
		p.ui->focus("");
	}
	// as a keyboard player: Tab to the bench (one stop), then the arrows square by square to the water's
	for (int k = 0; k < 600 && !p.ui->focused().starts_with("square:"); ++k) {
		p.ui->key(lab::Ui::KeyTab);
		p.frames(1);
	}
	REQUIRE(p.ui->focused().starts_with("square:"));
	const auto square = [](const std::string &name, int &c, int &r) {
		const size_t comma = name.find(',');
		c = std::stoi(name.substr(7, comma - 7));
		r = std::stoi(name.substr(comma + 1));
	};
	int tc = 0, tr = 0;
	square(target, tc, tr);
	for (int k = 0; k < 400 && p.ui->focused() != target; ++k) {
		int c = 0, r = 0;
		square(p.ui->focused(), c, r);
		p.ui->key(c < tc ? lab::Ui::KeyRight : c > tc ? lab::Ui::KeyLeft : r < tr ? lab::Ui::KeyDown : lab::Ui::KeyUp);
		p.frames(1);
		REQUIRE(p.ui->focused().starts_with("square:"));
	}
	REQUIRE(p.ui->focused() == target);
	REQUIRE(p.ui->focus_means() == "item:water");
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(2);
	const std::vector<lab::a11y::Element> now = p.ui->elements();
	const lab::a11y::Element *w = element(now, "item:water");
	REQUIRE(w != nullptr);
	CHECK((w->state & lab::a11y::Held) != 0);
	for (const lab::Ui::NameCardView &c : p.ui->name_cards()) {
		CHECK_FALSE(c.pinned); // (no sign's panel pinned by the keyboard's press)
	}
}
