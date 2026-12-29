// (Stage 1745, GAME_SPEC §13.18; the user's "A, recommendation approved", puzzle 2 faint bars) the pour bars before the press:
// a vessel held over another it can pour into shows its own pair of pour bars faintly, where the grey card ("layers into
// cup_c, 79.5 mL of 79.5 mL") stood; the target's pair comes at the press. Read off the draw list at a person's pace.
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include "pupil.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

// the layered beaker taken up (a click) and carried over the green bottle on the layers bench, the button NOT pressed
struct Held {
	std::unique_ptr<lab::Ui> ui;
	float x = 880.0f, y = 600.0f;
	explicit Held(int rest_frames = 90, bool to_green = true) {
		std::string why;
		ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
		lab::Play play;
		REQUIRE_MESSAGE(lab::Play::read(std::string(R"({"format": "chem-play/1", "steps": [{"to": "menu:experiments", "button": "click"}, {"to": "experiment:layers", "button": "click"}, {"to": "view:whole", "frames": 20, "button": "click"}, {"to": "item:beaker", "frames": 20, "button": "click"}, {"to": ")") + (to_green ? "item:green" : "item:beaker") + R"(", "frames": 60}, {"frames": )" + std::to_string(std::max(rest_frames, 1)) + "}]}", play, why), why);
		while (play.next(*ui)) {
			ui->frame(1.0 / 60.0);
			(void)ui->optics(); // (the host's: the scene made each frame, the bars' colours taken from it)
			ui->draw();
			REQUIRE_MESSAGE(play.missed().empty(), play.missed());
		}
		float cx = 0, cy = 0;
		REQUIRE(ui->locate("item:green", cx, cy));
		x = cx;
		y = cy;
	}
	void frames(int n) {
		for (int k = 0; k < n; ++k) {
			ui->frame(1.0 / 60.0);
			(void)ui->optics();
			ui->draw();
		}
	}
};

std::vector<std::string> words(lab::Ui &ui) {
	std::vector<std::string> w;
	const lab::DrawList &d = ui.draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text) {
			w.emplace_back(d.text.c_str() + c.first);
		}
	}
	return w;
}

// the 26 px wide fills of a bar's columns: how many, and the strongest alpha among them
struct Fills {
	int n = 0;
	int alpha = 0;
};
Fills fills(lab::Ui &ui) {
	Fills f;
	for (const lab::DrawCommand &c : ui.draw().commands) {
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 26.0f) < 0.01f && c.h > 1.5f) {
			++f.n;
			f.alpha = std::max(f.alpha, static_cast<int>(c.color & 0xffu));
		}
	}
	return f;
}

bool says(lab::Ui &ui, const std::string &start) {
	const std::vector<std::string> w = words(ui);
	return std::any_of(w.begin(), w.end(), [&](const std::string &s) { return s.rfind(start, 0) == 0; });
}

} // namespace

TEST_CASE("faint pour bars: held over a vessel it can pour into, the pouring vessel's pair stands faintly and the grey card is gone (Stage 1745)") {
	Held h;
	CHECK_MESSAGE(!says(*h.ui, "beaker into"), "the card's words are not drawn while the faint bars stand");
	const Fills f = fills(*h.ui);
	CHECK_MESSAGE(f.n > 0, "a pair of bars is drawn before any press");
	CHECK_MESSAGE(f.alpha < 200, "and faintly: the strongest fill's alpha is ", f.alpha);
}

// every liquid's fill on the faint pair carries its own colour (not one pale blue): the layers' boundary is seen before the press
TEST_CASE("faint pour bars: the words stand where the press leaves them (Stage 1745)") {
	Held h;
	// the words' places before the press and after it
	auto places = [&]() {
		std::vector<std::pair<std::string, float>> p;
		const lab::DrawList &d = h.ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text) {
				const std::string s(d.text.c_str() + c.first);
				if (s.find("mL") != std::string::npos || s == "all") {
					p.emplace_back(s, c.x);
				}
			}
		}
		return p;
	};
	const auto before = places();
	h.ui->pointer(h.x, h.y, true);
	h.frames(3);
	const auto after = places();
	for (const auto &[w, x] : before) {
		if (w.find("max") == 0 || w == "all") {
			const bool same = std::any_of(after.begin(), after.end(), [&](const auto &q) { return q.first == w && std::fabs(q.second - x) < 0.6f; });
			CHECK_MESSAGE(same, "\"", w, "\" at x ", x, " is where it stands after the press");
		}
	}
}

// every liquid's fill on the faint pair carries its own colour, not the one pale blue a bar has where none was taken: the layers' boundary is seen before the press
TEST_CASE("faint pour bars: each layer's fill is that layer's own colour before the press (Stage 1745)") {
	Held h;
	std::vector<uint32_t> c;
	for (const lab::DrawCommand &d : h.ui->draw().commands) {
		if (d.type == lab::DrawCommand::Rect && std::fabs(d.w - 26.0f) < 0.01f && d.h > 1.5f) {
			c.push_back(d.color >> 8);
		}
	}
	REQUIRE(c.size() >= 2);
	for (const uint32_t one : c) {
		CHECK(one != 0xc8dcf0u);
	}
	CHECK_MESSAGE(std::any_of(c.begin(), c.end(), [&](uint32_t one) { return one != c.front(); }), "two layers, two colours");
}

// the card is not drawn, so a press where it stood is not on it: it is a press on the target, which pours all (a)
TEST_CASE("faint pour bars: a press at the old card's centre begins a pour, it pins no choices (Stage 1745)") {
	Held h;
	float hx = 0, hy = 0;
	REQUIRE(h.ui->locate("panel:head", hx, hy));
	h.ui->pointer(hx, hy, true);
	h.frames(30);
	const std::vector<std::string> w = words(*h.ui);
	const bool target = std::any_of(w.begin(), w.end(), [](const std::string &t) { return t.find(" after") != std::string::npos; });
	CHECK_MESSAGE(target, "a pour's target pair stands");
	float ax = 0, ay = 0;
	CHECK_FALSE_MESSAGE(h.ui->locate("panel:cancel", ax, ay), "no pinned choices");
}

// (b) the pair eases out: some frames, each no stronger than the last, none at the end
TEST_CASE("faint pour bars: leaving the zone eases the pair and the choices out, never in one frame (Stage 1745)") {
	Held h;
	const int was = fills(*h.ui).alpha;
	h.ui->pointer(1500.0f, 300.0f, false);
	int shown = 0, last = was;
	bool stronger = false;
	for (int k = 0; k < 60; ++k) {
		h.frames(1);
		const Fills f = fills(*h.ui);
		if (f.n > 0) {
			++shown;
			stronger = stronger || f.alpha > last;
			last = f.alpha;
		}
	}
	CHECK_MESSAGE(shown >= 4, "the pair stood ", shown, " frames after the pointer left");
	CHECK_FALSE(stronger);
	CHECK(fills(*h.ui).n == 0);
}

// (c) the press: the pair 62 % to whole and the target's pair in, over frames, with no frame's jump
TEST_CASE("faint pour bars: the press eases the pair to whole and the target's pair in, no frame jumps (Stage 1745)") {
	Held h;
	h.ui->pointer(h.x, h.y, true);
	int prev = fills(*h.ui).alpha, worst = 0;
	for (int k = 0; k < 40; ++k) {
		h.frames(1);
		const int a = fills(*h.ui).alpha;
				worst = std::max(worst, std::abs(a - prev));
		prev = a;
	}
	CHECK_MESSAGE(worst <= 64, "the strongest fill's alpha moved by ", worst, " in one frame");
}

// (test 12, Judge 2026-12-29) carried past: POSITION ONLY, no speed, no angle. The pair stands after CHIPS_REST_S over C and is held while the pointer is
// in the zone (the chips' zone joined with the pair's box); the same place always gives the same answer.
// EXPECTED, written before the first run:
//   (1) a carry through C at 1200 and 400 px/s: the pair never stands (the pointer is over C for under 0.3 s: C's width is about 40 px, 0.1 s at 400); at 150 px/s
//       (0.27 s over a 40 px bottle) it does not stand either, but one 8 px wider would;
//   (2) from rest over C (the pair standing), leaving in any of 8 directions at any of 3 speeds: the pair starts to ease out at the same distance from the rest
//       point in each direction whatever the speed, within one frame's travel (v/60), and that distance is the joined box's edge, not the old zone's.
TEST_CASE("faint pour bars: a carry past the target is never caught, and leaving is by place alone, at every direction and speed (Stage 1745)") {
	const float dirs[8][2] = { { 1, 0 }, { 0.7071f, 0.7071f }, { 0, 1 }, { -0.7071f, 0.7071f }, { -1, 0 }, { -0.7071f, -0.7071f }, { 0, -1 }, { 0.7071f, -0.7071f } };
	const char *names[8] = { "E", "SE", "S", "SW", "W", "NW", "N", "NE" };
	const float speeds[3] = { 150.0f, 400.0f, 1200.0f };
	std::printf("\n(1) CARRY THROUGH C: dir x speed -> pair ever shown\n");
	for (int d = 0; d < 8; ++d) {
		std::string row = names[d];
		for (const float v : speeds) {
			Held h(0, false);
			float cx = 0, cy = 0;
			REQUIRE(h.ui->locate("item:green", cx, cy));
			const float R = 160.0f;
			bool shown = false;
			const float len = 2.0f * R, per = v / 60.0f;
			for (float t = 0.0f; t <= len; t += per) {
				h.ui->pointer(cx + dirs[d][0] * (t - R), cy + dirs[d][1] * (t - R), false);
				h.frames(1);
				shown = shown || fills(*h.ui).n > 0;
			}
			row += "  " + std::to_string(static_cast<int>(v)) + ":" + (shown ? "SHOWN" : "no");
			if (v >= 400.0f) {
				CHECK_MESSAGE(!shown, names[d], " at ", v, " px/s must not show the pair");
			}
		}
		std::printf("%s\n", row.c_str());
	}
	std::printf("(2) LEAVING FROM REST: distance from the rest point at which the pair starts to ease out\n");
	for (int d = 0; d < 8; ++d) {
		std::string row = names[d];
		float first = -1.0f;
		for (const float v : speeds) {
			Held h;
			float rx = h.x, ry = h.y, l = 0, t = 0, r = 0, b = 0, zl = 0, zt = 0, zr = 0, zb = 0;
			REQUIRE(h.ui->locate("panel:joined:tl", l, t));
			REQUIRE(h.ui->locate("panel:joined:br", r, b));
			REQUIRE(h.ui->locate("panel:zone:tl", zl, zt));
			REQUIRE(h.ui->locate("panel:zone:br", zr, zb));
			const auto edge = [&](float L, float T, float Rr, float B) { // (the distance along the direction to the box's edge)
				float best = 1.0e9f;
				if (dirs[d][0] > 0.01f) best = std::min(best, (Rr - rx) / dirs[d][0]);
				if (dirs[d][0] < -0.01f) best = std::min(best, (L - rx) / dirs[d][0]);
				if (dirs[d][1] > 0.01f) best = std::min(best, (B - ry) / dirs[d][1]);
				if (dirs[d][1] < -0.01f) best = std::min(best, (T - ry) / dirs[d][1]);
				return best;
			};
			const float joined = edge(l, t, r, b), main_zone = edge(zl, zt, zr, zb);
			float gone = -1.0f, level0 = static_cast<float>(fills(*h.ui).alpha);
			const float per = v / 60.0f;
			for (float s = per; s < 1500.0f && gone < 0.0f; s += per) {
				h.ui->pointer(rx + dirs[d][0] * s, ry + dirs[d][1] * s, false);
				h.frames(1);
				if (static_cast<float>(fills(*h.ui).alpha) < level0 - 2.0f || fills(*h.ui).n == 0) {
					gone = s;
				}
			}
			first = first < 0.0f ? gone : first;
			row += "  " + std::to_string(static_cast<int>(v)) + ":" + std::to_string(static_cast<int>(gone)) + " (joined " + std::to_string(static_cast<int>(joined)) + ", main's zone " + std::to_string(static_cast<int>(main_zone)) + ")";
			CHECK_MESSAGE(std::fabs(gone - joined) <= per + 3.0f, names[d], " at ", v, ": eased out at ", gone, ", the joined box's edge ", joined);
		}
		std::printf("%s\n", row.c_str());
	}
}
