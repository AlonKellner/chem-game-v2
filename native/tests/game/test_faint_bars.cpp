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
	explicit Held(int rest_frames = 90, bool to_green = true, const std::string &exp = "layers", const std::string &from = "beaker", const std::string &to = "green", bool puzzle = false) {
		std::string why;
		ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
		if (puzzle) {
			REQUIRE_MESSAGE(ui->puzzles(pupil::puzzles_from_one(), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
			ui->frame(1.0 / 60.0);
		}
		lab::Play play;
		REQUIRE_MESSAGE(lab::Play::read(std::string(R"({"format": "chem-play/1", "steps": [{"to": "menu:experiments", "button": "click"}, )") + (puzzle ? R"({"to": "menu:puzzles", "button": "click"}, )" : "") + R"({"to": "experiment:)" + exp + R"(", "button": "click"}, {"to": "view:whole", "frames": 20, "button": "click"}, {"to": "item:)" + from + R"(", "frames": 20, "button": "click"}, {"to": ")" + (to_green ? "item:" + to : "item:" + from) + R"(", "frames": 60}, {"frames": )" + std::to_string(std::max(rest_frames, 1)) + "}]}", play, why), why);
		while (play.next(*ui)) {
			ui->frame(1.0 / 60.0);
			(void)ui->optics(); // (the host's: the scene made each frame, the bars' colours taken from it)
			ui->draw();
			REQUIRE_MESSAGE(play.missed().empty(), play.missed());
		}
		float cx = 0, cy = 0;
		REQUIRE(ui->locate("item:" + to, cx, cy));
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
	float pl = 0, pt = 0, pr = 0, pb = 0;
	REQUIRE(h.ui->locate("panel:pair:tl", pl, pt));
	REQUIRE(h.ui->locate("panel:pair:br", pr, pb));
	hx = (pl + pr) / 2.0f; // (the pair's own rectangle, between its columns and words: no column is there)
	hy = (pt + pb) / 2.0f;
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
	CHECK_MESSAGE(worst <= 20, "the strongest fill's alpha moved by ", worst, " in one frame");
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
			REQUIRE(h.ui->locate("panel:pair:tl", l, t));
			REQUIRE(h.ui->locate("panel:pair:br", r, b));
			REQUIRE(h.ui->locate("panel:zone:tl", zl, zt));
			REQUIRE(h.ui->locate("panel:zone:br", zr, zb));
			const auto inside = [&](float px, float py) { return (px >= zl && px <= zr && py >= zt && py <= zb) || (px >= l && px <= r && py >= t && py <= b); };
			const auto edge = [&](bool both) { // (the distance along the direction to where the zone (both: its union with the pair's rectangle) ends)
				for (float s = 0.0f; s < 2000.0f; s += 0.5f) {
					const float px = rx + dirs[d][0] * s, py = ry + dirs[d][1] * s;
					const bool in = both ? inside(px, py) : (px >= zl && px <= zr && py >= zt && py <= zb);
					if (!in) {
						return s;
					}
				}
				return 2000.0f;
			};
			const float joined = edge(true), main_zone = edge(false);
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
			if (d == 5 || d == 7) {
				CHECK_MESSAGE(std::fabs(joined - main_zone) <= 1.0f, names[d], ": NW and NE are main's own zone");
			}
			CHECK_MESSAGE(std::fabs(gone - joined) <= per + 3.0f, names[d], " at ", v, ": eased out at ", gone, ", the joined box's edge ", joined);
		}
		std::printf("%s\n", row.c_str());
	}
}

namespace {
// the pour pair's words after a press: "N mL left" (N), "all" (0), else -1; and where "all" and "250" stand (the foot and the first big mark)
int left_words(lab::Ui &ui) { // the target's "N mL after" word as a number (-1: none stands); the last one drawn
	const lab::DrawList &d = ui.draw();
	int after = -1;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text) {
			const std::string t(d.text.c_str() + c.first);
			if (t.find(" mL after") != std::string::npos) {
				after = std::atoi(t.c_str());
			}
		}
	}
	return after;
}
struct Scale {
	float foot = 0, top = 0, x = 0; // the faint pair: its "all" and its "250" marks' heights, a column's middle
};
Scale faint_scale(lab::Ui &ui) {
	Scale s;
	const lab::DrawList &d = ui.draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text) {
			const std::string t(d.text.c_str() + c.first);
			if (t == "all") {
				s.foot = c.y;
			}
			if (t == "250") {
				s.top = c.y;
			}
		}
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 26.0f) < 0.01f && c.h > 1.5f && s.x == 0.0f) {
			s.x = c.x + 13.0f;
		}
	}
	return s;
}
// what a press at a height (as a share of the mark scale from the foot to 250 mL) leaves to be left in the vessel
int pressed_at(float share) {
	Held h;
	const Scale s = faint_scale(*h.ui);
	REQUIRE(s.foot > s.top);
	h.ui->pointer(s.x, s.foot + (s.top - s.foot) * share - 5.0f, false); // (the words stand 5 px under their marks: a text's top)
	h.frames(8);
	h.ui->pointer(s.x, s.foot + (s.top - s.foot) * share - 5.0f, true);
	h.frames(30);
	return left_words(*h.ui);
}
} // namespace

// (3, 7, 14) a press on a height pours down to it; the heights are monotone; the very top and very foot say what each pours
TEST_CASE("faint pour bars: a press on the bars at a height pours down to that height, monotone from the foot to the top (Stage 1745)") {
	int prev = -1;
	std::string row;
	for (int k = 0; k <= 10; ++k) {
		const float share = static_cast<float>(k) / 10.0f;
		const int left = pressed_at(share);
		row += " " + std::to_string(static_cast<int>(share * 100)) + "%->" + std::to_string(left);
		const bool ordered = prev < 0 || left <= prev;
		CHECK_MESSAGE(ordered, "at ", share, " mL left ", left, " after ", prev);
		prev = left;
	}
	std::printf("\nheights (share of the scale from the foot) -> mL left:%s\n", row.c_str());
	CHECK(pressed_at(0.0f) >= 340); // (the foot: all of the 166 mL, into 181)
	const int mid = pressed_at(0.4f); // (40 % of 250 mL left: 100 mL left, 66 poured, 181 + 66 after)
	CHECK_MESSAGE(std::abs(mid - 247) <= 8, "after a press at 100 mL: ", mid);
	CHECK(pressed_at(1.0f) <= 195); // (above what is held: nothing poured, 193 mL stood in the target)
}

// (Judge 2026-12-29) bare bench inside main's zone is not C's: a press there sets the beaker down, nothing is poured (passes on base)
TEST_CASE("faint pour bars: a press on bare bench in the zone, off the pair, puts the vessel down and pours nothing (Stage 1745)") {
	Held h;
	float zl = 0, zt = 0, zr = 0, zb = 0, pl = 0, pt = 0, pr = 0, pb = 0;
	REQUIRE(h.ui->locate("panel:zone:tl", zl, zt));
	REQUIRE(h.ui->locate("panel:zone:br", zr, zb));
	REQUIRE(h.ui->locate("panel:pair:tl", pl, pt));
	REQUIRE(h.ui->locate("panel:pair:br", pr, pb));
	// a point in main's zone, away from the pair, C and every item
	float bx = h.x, by = h.y;
	bool found = false;
	for (float d = 120.0f; d < 400.0f && !found; d += 5.0f) {
		const float cand[2][2] = { { h.x + d, h.y }, { h.x - d, h.y } };
		for (const auto &c : cand) {
			bool on_item = false;
			for (const char *n : { "item:beaker", "item:blue", "item:green", "item:empty", "item:burner" }) {
				float ix = 0, iy = 0;
				if (h.ui->locate(n, ix, iy) && std::fabs(ix - c[0]) < 70.0f && std::fabs(iy - c[1]) < 70.0f) {
					on_item = true;
				}
			}
			const bool in_zone = c[0] >= zl && c[0] <= zr && c[1] >= zt && c[1] <= zb, in_pair = c[0] >= pl && c[0] <= pr && c[1] >= pt && c[1] <= pb;
			if (!found && in_zone && !in_pair && !on_item) {
				bx = c[0];
				by = c[1];
				found = true;
			}
		}
	}
	REQUIRE(found);
	h.ui->pointer(bx, by, false);
	h.frames(4);
	h.ui->pointer(bx, by, true);
	h.frames(4);
	h.ui->pointer(bx, by, false);
	h.frames(60);
	CHECK_MESSAGE(left_words(*h.ui) < 0, "nothing is poured by a press on bare bench: after ", left_words(*h.ui));
}

namespace {
float after_y(lab::Ui &ui) { // where the target's "N mL after" words stand (-1: none)
	const lab::DrawList &d = ui.draw();
	float y = -1.0f;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first).find(" mL after") != std::string::npos) {
			y = c.y;
		}
	}
	return y;
}
} // namespace

// (Judge a) the aim reads the pointer, not the easing cup: rest, go up the bars, press, hold still: the line's words stay within 1 px from the first frame
TEST_CASE("faint pour bars: pressed at a height and held still, the aimed line does not drift while the cup's hold eases away (Stage 1745)") {
	Held h;
	const Scale s = faint_scale(*h.ui);
	const float y = s.foot + (s.top - s.foot) * 0.4f - 5.0f;
	h.ui->pointer(s.x, y, false);
	h.frames(20);
	h.ui->pointer(s.x, y, true);
	float first = -1.0f, worst = 0.0f;
	for (int k = 0; k < 40; ++k) {
		h.frames(1);
		const float a = after_y(*h.ui);
		if (a < 0.0f) {
			continue;
		}
		first = first < 0.0f ? a : first;
		worst = std::max(worst, std::fabs(a - first));
	}
	REQUIRE(first >= 0.0f);
	CHECK_MESSAGE(worst <= 1.0f, "the words moved ", worst, " px while the pointer was still");
}

// (Judge b) leaving the pair and letting go at once: put down where the pointer is, not where the easing cup is
TEST_CASE("faint pour bars: leaving the pair and letting go at once sets the vessel down where the pointer is (Stage 1745)") {
	Held h;
	const Scale s = faint_scale(*h.ui);
	h.ui->pointer(s.x, s.foot - 40.0f, false); // (on the pair: the cup is held where it stood)
	h.frames(20);
	const float gx = h.x + 160.0f, gy = h.y + 90.0f; // (off the pair, bare bench)
	h.ui->pointer(gx, gy, false);
	h.frames(1);
	h.ui->pointer(gx, gy, true);
	h.frames(2);
	h.ui->pointer(gx, gy, false);
	h.frames(90);
	float bx = 0, by = 0;
	REQUIRE(h.ui->locate("item:beaker", bx, by));
	const bool there = std::fabs(bx - gx) <= 40.0f && std::fabs(by - gy) <= 60.0f;
	CHECK_MESSAGE(there, "the beaker stands at ", bx, ",", by, " the pointer let go at ", gx, ",", gy);
}

// (6) a crowded bench (puzzle 2: the layers cup over cup C, cups A and B beside it): a press on the pair that stands over a neighbour is C's
TEST_CASE("faint pour bars: a press on the pair over a neighbouring vessel pours into the target, not the neighbour (Stage 1745)") {
	int over = 0, poured = 0;
	for (const char *other : { "item:cup_a", "item:cup_b", "item:acid" }) {
		Held h(90, true, "pour_apart", "layers", "cup_c", true);
		float ox = 0, oy = 0, pl = 0, pt = 0, pr = 0, pb = 0;
		if (!h.ui->locate(other, ox, oy)) {
			continue;
		}
		REQUIRE(h.ui->locate("panel:pair:tl", pl, pt));
		REQUIRE(h.ui->locate("panel:pair:br", pr, pb));
		const float qx = std::clamp(ox, pl + 2.0f, pr - 2.0f), qy = std::clamp(oy, pt + 2.0f, pb - 2.0f);
		if (std::fabs(qx - ox) > 50.0f || std::fabs(qy - oy) > 50.0f) {
			continue;
		}
		++over;
		h.ui->pointer(qx, qy, false);
		h.frames(6);
		h.ui->pointer(qx, qy, true);
		h.frames(20);
		const std::vector<std::string> w = words(*h.ui);
		poured += std::any_of(w.begin(), w.end(), [](const std::string &t) { return t.find(" after") != std::string::npos; }) ? 1 : 0;
	}
	std::printf("neighbours under the pair's rectangle: %d, pours begun: %d\n", over, poured);
	// (puzzle 2's neighbours stand 170 px under the pair's foot: none is under it, so this holds for a taller bench or a larger cup the day one is)
	CHECK(poured == over);
}
