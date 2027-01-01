// (Stage 1745, GAME_SPEC §13.18; the user's "A, recommendation approved", puzzle 2 faint bars) the pour bars before the press:
// a vessel held over another it can pour into shows its own pair of pour bars faintly, where the grey card ("layers into
// cup_c, 79.5 mL of 79.5 mL") stood; the target's pair comes at the press. Read off the draw list at a person's pace.
#include "lab/play.hpp"
#include "lab/screen_replay.hpp"
#include "lab/ui.hpp"

#include "pupil.hpp"

#include "part.hpp"
#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

// the layered beaker taken up (a click) and carried over the green bottle on the layers bench, the button NOT pressed
struct Held {
	std::unique_ptr<lab::Ui> ui;
	float x = 880.0f, y = 600.0f;
	explicit Held(int rest_frames = 90, bool to_green = true, const std::string &exp = "layers", const std::string &from = "beaker", const std::string &to = "green", bool puzzle = false, bool record = false, bool whole = true, bool lift = true) {
		std::string why;
		ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
		if (record) {
			ui->record("test"); // (Stage 1745: a journal is kept, replayed by a test)
		}
		if (puzzle) {
			REQUIRE_MESSAGE(ui->puzzles(pupil::puzzles_from_one(), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
			ui->frame(1.0 / 60.0);
		}
		lab::Play play;
		REQUIRE_MESSAGE(lab::Play::read(std::string(R"({"format": "chem-play/1", "steps": [{"to": "menu:experiments", "button": "click"}, )") + (puzzle ? R"({"to": "menu:puzzles", "button": "click"}, )" : "") + R"({"to": "experiment:)" + exp + R"(", "button": "click"}, )" + std::string(whole ? R"({"to": "view:whole", "frames": 20, "button": "click"}, )" : "") + (lift ? R"({"to": "item:)" + from + R"(", "frames": 20, "button": "click"}, {"to": ")" + (to_green ? "item:" + to : "item:" + from) + R"(", "frames": 60}, {"frames": )" + std::to_string(std::max(rest_frames, 1)) + "}" : std::string(R"({"frames": 90})")) + "]}", play, why), why);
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
	int sum = 0; // (the fills' alphas summed: the nearness crossfade moves the strongest bar, not the pair's whole)
};
Fills fills(lab::Ui &ui) {
	Fills f;
	for (const lab::DrawCommand &c : ui.draw().commands) {
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 26.0f) < 0.01f && c.h > 1.5f) {
			++f.n;
			f.alpha = std::max(f.alpha, static_cast<int>(c.color & 0xffu));
			f.sum += static_cast<int>(c.color & 0xffu);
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

// (review of 041e9fc22, minor; Judge: smoothness is the user's rule) the wedges' and the word "all"'s alpha follow the press without a frame's jump: read off the
// draw list from the frame of the press, the three-point polygons' strongest alpha and the words' "all"
TEST_CASE("faint pour bars: the wedges and the word 'all' ease with the press, no frame jumps (Stage 1745)") {
	Held h;
	const auto read = [&](int &wedge, int &word) {
		wedge = 0;
		word = -1;
		const lab::DrawList &d = h.ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Polygon && c.count == 3) { // (a wedge's outline: 5 px across, 9 px down: the bar's own, no other triangle's)
				const float *q = d.points.data() + 2 * c.first;
				const float w = std::max({ q[0], q[2], q[4] }) - std::min({ q[0], q[2], q[4] }), t = std::max({ q[1], q[3], q[5] }) - std::min({ q[1], q[3], q[5] });
				if (std::fabs(w - 5.0f) < 0.01f && std::fabs(t - 9.0f) < 0.01f) {
					wedge = std::max(wedge, static_cast<int>(c.color & 0xffu));
				}
			}
			if (c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first) == "all") {
				word = std::max(word, static_cast<int>(c.color & 0xffu));
			}
		}
	};
	int wedge = 0, word = 0;
	read(wedge, word);
	CHECK_MESSAGE(word >= 0, "the word 'all' stands on the faint pair before the press");
	bool seen_word = false;
	int pw = wedge, pword = word, worst_wedge = 0, worst_word = 0, top_wedge = 0;
	h.ui->pointer(h.x, h.y, true);
	for (int k = 0; k < 40; ++k) {
		h.frames(1);
		read(wedge, word);
		worst_wedge = std::max(worst_wedge, std::abs(wedge - pw));
		seen_word = seen_word || word >= 0;
		if (word >= 0 && pword >= 0) {
			worst_word = std::max(worst_word, std::abs(word - pword));
		}
		top_wedge = std::max(top_wedge, wedge);
		pw = wedge;
		pword = word;
	}
	CHECK_MESSAGE(top_wedge >= 200, "the wedges reach near whole after the press: ", top_wedge); // (a case that saw no wedge would pass on nothing)
	CHECK_MESSAGE(seen_word, "the word 'all' was seen after the press");
	CHECK_MESSAGE(worst_wedge <= 40, "the wedges' alpha moved by ", worst_wedge, " in one frame (strongest ", top_wedge, ")");
	CHECK_MESSAGE(worst_word <= 40, "the word 'all' alpha moved by ", worst_word, " in one frame");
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
			float gone = -1.0f, level0 = static_cast<float>(fills(*h.ui).sum);
			const float per = v / 60.0f;
			for (float s = per; s < 1500.0f && gone < 0.0f; s += per) {
				h.ui->pointer(rx + dirs[d][0] * s, ry + dirs[d][1] * s, false);
				h.frames(1);
				if (static_cast<float>(fills(*h.ui).sum) < level0 - 4.0f || fills(*h.ui).n == 0) {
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
// the source pair's own words: "N mL left" (N) and its held total ("166 mL": the vessel's print scale), as a hand reads them
int word_number(lab::Ui &ui, const char *tail) {
	int found = -1;
	const lab::DrawList &d = ui.draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text) {
			const std::string t(d.text.c_str() + c.first);
			if (t.size() > std::strlen(tail) && t.compare(t.size() - std::strlen(tail), std::strlen(tail), tail) == 0) {
				found = std::atoi(t.c_str());
			}
		}
	}
	return found;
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
	{
		// (Judge) at 40 % of the printed scale the source's own words say "100 mL left" (the printed scale: its 166 mL are 154 true, so the steps
		// are 23-24 true mL for each 25 printed; no snap in it), and the target's words say the true volume: what it held and what was poured
		Held h;
		const Scale s = faint_scale(*h.ui);
		const double held = [&] {
			for (const lab::ItemView &v : h.ui->lab().view().items) {
				if (v.id == "beaker") {
					return v.held_ml();
				}
			}
			return -1.0;
		}();
		const float y = s.foot + (s.top - s.foot) * 0.4f - 5.0f;
		h.ui->pointer(s.x, y, false);
		h.frames(8);
		h.ui->pointer(s.x, y, true);
		h.frames(30);
		const int source_left = word_number(*h.ui, " mL left");
		CHECK_MESSAGE(std::abs(source_left - 100) <= 1, "the source's words at 40 % of the scale: ", source_left, " mL left");
		// the printed words are the true volumes times each vessel's print scale (the source 1.0341, the target 0.9622): the pour's true volume is
		// what the source's printed "100 mL left" leaves of it, and the target's words are what it then holds, printed
		double from_scale = 1.0, into_scale = 1.0, into_true = 0.0;
		for (const lab::ItemView &v : h.ui->lab().view().items) {
			if (v.id == "beaker") {
				from_scale = v.print_scale;
			}
			if (v.id == "green") {
				into_scale = v.print_scale;
				into_true = v.held_ml();
			}
		}
		const double poured_true = held - source_left / from_scale;
		CHECK_MESSAGE(std::fabs(left_words(*h.ui) - (into_true + poured_true) * into_scale) <= 1.0, "the target's words ", left_words(*h.ui), " against ", (into_true + poured_true) * into_scale, " (poured ", poured_true, " true of ", held, ")");
	}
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
	float sx = 0, sy = 0;
	REQUIRE(h.ui->locate("item:beaker", sx, sy));
	const bool set_down = std::fabs(sx - bx) < 120.0f && std::fabs(sy - by) < 120.0f;
	CHECK_MESSAGE(set_down, "the beaker was set down near the press (", bx, ",", by, "): it stands at ", sx, ",", sy);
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

// (11) Stage 1745, ruled by Judge: the HELD vessel's own label gives way while the faint pair stands (as in a running pour); the target's
// and the goal labels stay
TEST_CASE("faint pour bars: the held vessel's own label fades while the pair is faint, the others stay (Stage 1745)") {
	Held h(90, true, "pour_apart", "layers", "cup_c", true, false, false); // (Stage 1790: the puzzle's opening view, as a player pours; a plate hangs at the foot and the whole view puts every one under a chip)
	// (Judge 01-01) every label of a bench vessel that no chip meets (a ringed label is not told): markers A, B, C too
	std::vector<std::string> clear;
	for (const lab::a11y::Element &e : h.ui->elements()) {
		if (e.name.rfind("label:", 0) == 0 && e.name.rfind("label:layers:", 0) != 0 && e.w > 0.0f) {
			clear.push_back(e.name);
		}
	}
	REQUIRE_MESSAGE(!clear.empty(), "a bench label that no chip meets");
	// (Judge 01-01) the tree leaves a ringed label out: the labels of the view before the lift (the held vessel's aside) must each be
	// told here and whole, or lie under a chip; at most one (B) is missing
	Held before(90, true, "pour_apart", "layers", "cup_c", true, false, false, false);
	std::vector<std::pair<std::string, lab::a11y::Element>> was;
	for (const lab::a11y::Element &e : before.ui->elements()) {
		if (e.name.rfind("label:", 0) == 0 && e.name.rfind("label:layers:", 0) != 0 && e.w > 0.0f) {
			was.emplace_back(e.name, e);
		}
	}
	REQUIRE_MESSAGE(was.size() >= 6, "the view before the lift tells the plates, markers and goal labels: ", was.size());
	int missing = 0;
	for (const auto &[name, r] : was) {
		bool told = false;
		for (const std::string &c : clear) {
			told = told || c == name;
		}
		bool under = false;
		for (const lab::a11y::Element &c : h.ui->elements()) {
			if (c.name.rfind("panel:", 0) == 0 && c.w > 0.0f) {
				under = under || (r.x < c.x + c.w && c.x < r.x + r.w && r.y < c.y + c.h && c.y < r.y + r.h);
			}
		}
		if (!told) {
			CHECK_MESSAGE(under, name, " is gone and no chip lies on it");
			++missing;
		}
	}
	CHECK_MESSAGE(missing <= 1, "at most marker B is left out: ", missing);
	// the label's card: the shape drawn on its own rectangle (a marker is its sign alone, with no words to measure)
	const auto card_alpha = [](lab::Ui &ui, const std::string &name) {
		float x = 0, y = 0, w = 0, h = 0;
		bool told = false;
		for (const lab::a11y::Element &e : ui.elements()) {
			if (e.name == name && e.w > 0.0f) {
				x = e.x;
				y = e.y;
				w = e.w;
				h = e.h;
				told = true;
			}
		}
		int a = -1;
		if (told) {
			for (const lab::DrawCommand &c : ui.draw().commands) {
				if (((c.type == lab::DrawCommand::Rect && std::fabs(c.x - x) < 1.5f && std::fabs(c.y - y) < 1.5f && std::fabs(c.w - w) < 1.5f) || (c.type == lab::DrawCommand::Circle && std::fabs(c.x - (x + w / 2)) < 1.5f && std::fabs(c.y - (y + h / 2)) < 1.5f))) {
					a = std::max(a, static_cast<int>(c.color & 0xffu));
				}
			}
		}
		return a;
	};
	const int mine = card_alpha(*h.ui, "label:layers:given");
	int other = 1000;
	for (const std::string &n : clear) {
		other = std::min(other, card_alpha(*h.ui, n));
	}
	CHECK_MESSAGE(other > 200, "a bench label stays whole: ", other); // (Stage 1790: the faintest of them)
	CHECK_MESSAGE(mine < other, "the held vessel's own label is faded: ", mine, " against ", other);
	CHECK_MESSAGE(mine < 200, "the held vessel's own label is faded under 200: ", mine);
	h.ui->key(lab::Ui::KeyEscape);
	h.frames(60);
	CHECK_MESSAGE(card_alpha(*h.ui, "label:layers:given") > 200, "and whole again once it is put back: ", card_alpha(*h.ui, "label:layers:given"));
}

// (13) Escape and a choice's own press are never a height
TEST_CASE("faint pour bars: Escape puts the vessel back as today, and a press on the choice 'cancel' is that choice, never a height (Stage 1745)") {
	{
		Held h;
		h.ui->key(lab::Ui::KeyEscape);
		h.frames(40);
		CHECK_MESSAGE(fills(*h.ui).n == 0, "the pair is gone after Escape");
		const std::vector<std::string> w = words(*h.ui);
		CHECK_FALSE(std::any_of(w.begin(), w.end(), [](const std::string &t) { return t.find(" after") != std::string::npos; }));
	}
	// (Judge's request 1974) 'cancel' is on the screen while the pair is faint: a press on it closes the choices as on main (test_actions.cpp:
	// "cancelled: closed, still in hand"), the pair goes, nothing pours, and both vessels keep their amounts
	{
		Held h;
		float cx = 0, cy = 0, ix = 0, iy = 0;
		REQUIRE(h.ui->locate("panel:cancel", cx, cy));
		const auto held_ml = [&](const char *id) {
			for (const lab::ItemView &v : h.ui->lab().view().items) {
				if (v.id == id) {
					return v.held_ml();
				}
			}
			return -1.0;
		};
		const double beaker = held_ml("beaker"), green = held_ml("green");
		h.ui->pointer(cx, cy, false);
		h.frames(4);
		h.ui->pointer(cx, cy, true);
		h.frames(2);
		h.ui->pointer(cx, cy, false);
		h.frames(120);
		float ox = 0, oy = 0;
		CHECK_FALSE(h.ui->locate("panel:cancel", ox, oy));
		CHECK_FALSE(h.ui->locate("panel:pour", ox, oy));
		CHECK_MESSAGE(fills(*h.ui).n == 0, "the pair is gone after cancel");
		CHECK_MESSAGE(h.ui->locate("held:beaker", ix, iy), "the vessel stays in hand");
		CHECK_MESSAGE(held_ml("beaker") == doctest::Approx(beaker), "no pour began: the beaker keeps its amount");
		CHECK_MESSAGE(held_ml("green") == doctest::Approx(green), "and the target keeps its");
	}
}

// (9) the rails (Stage 1736) are not in the faint state: no more 6 px wide fills than the same bench with nothing held
TEST_CASE("faint pour bars: the faint pair has no rails (Stage 1745)") {
	const auto rails = [](lab::Ui &ui) {
		int n = 0;
		for (const lab::DrawCommand &c : ui.draw().commands) {
			if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 6.0f) < 0.01f && c.h > 4.0f) {
				++n;
			}
		}
		return n;
	};
	Held h;
	const int held = rails(*h.ui);
	h.ui->key(lab::Ui::KeyEscape);
	h.frames(60);
	const int bare = rails(*h.ui);
	CHECK_MESSAGE(held <= bare, held, " rail fills held and faint against ", bare, " with nothing held");
}

// (1, Judge's fault) a STILL press on the layers column reads the layers column's own scale: at the layers' boundary in puzzle 2 it pours
// the whole upper layer, where the mL column's scale at that height would read some other volume
namespace {
// the faint pair's two columns' fills (26 px wide), left to right, and the poured volume of a still press at (x, y) held 12 s
double held_ml(lab::Ui &ui, const std::string &id) {
	for (const lab::ItemView &v : ui.lab().view().items) {
		if (v.id == id) {
			return v.held_ml();
		}
	}
	return -1.0;
}
struct Columns {
	float ml = 0.0f, layers = 0.0f; // the columns' centres
	float top = 1e9f, boundary = 1e9f, foot = 0.0f; // the layers column: its fills' top, the upper fill's foot, its foot
};
Columns columns(lab::Ui &ui) {
	Columns k;
	std::vector<lab::DrawCommand> col;
	for (const lab::DrawCommand &c : ui.draw().commands) {
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 26.0f) < 0.01f && c.h > 1.5f) {
			col.push_back(c);
		}
	}
	float left = 1e9f, right = 0.0f;
	for (const lab::DrawCommand &c : col) {
		left = std::min(left, c.x);
		right = std::max(right, c.x);
	}
	k.ml = left + 13.0f;
	k.layers = right + 13.0f;
	for (const lab::DrawCommand &c : col) {
		if (c.x > right - 1.0f) {
			k.top = std::min(k.top, c.y);
			k.boundary = std::min(k.boundary, c.y + c.h);
			k.foot = std::max(k.foot, c.y + c.h);
		}
	}
	return k;
}
double poured_by_press(float x, float y_frac_of_layers, bool at_boundary, double *left_out = nullptr) {
	Held h(90, true, "pour_apart", "layers", "cup_c", true);
	const Columns k = columns(*h.ui);
	const double before = held_ml(*h.ui, "layers");
	const float y = at_boundary ? k.boundary : k.foot - y_frac_of_layers * (k.foot - k.top);
	const float px = x < 0.0f ? k.ml : k.layers; // x < 0: the mL column
	h.ui->pointer(px, y, false);
	h.frames(30);
	h.ui->pointer(px, y, true);
	h.frames(900);
	const double after = held_ml(*h.ui, "layers");
	if (left_out != nullptr) {
		*left_out = after;
	}
	return before - after;
}
} // namespace

TEST_CASE("faint pour bars: a still press on the layers column at the layers' boundary pours the whole upper layer (Stage 1745)") {
	double left_layers = 0.0, left_ml = 0.0;
	const double on_layers = poured_by_press(1.0f, 0.0f, true, &left_layers);
	const double on_ml = poured_by_press(-1.0f, 0.0f, true, &left_ml);
	CHECK_MESSAGE(std::fabs(left_layers - 50.0) < 0.6, "the layers column at the boundary leaves the lower layer's 50 mL: ", left_layers, " left, ", on_layers, " poured");
	CHECK_MESSAGE(on_layers > 29.0, "the whole upper layer is poured: ", on_layers);
	CHECK_MESSAGE(on_ml < 1.0, "the mL column at that height reads its own scale (above what is held: nothing): ", on_ml, " poured");
}

// the height sweep on both columns: the higher the press, the less is poured; each column its own scale
TEST_CASE("faint pour bars: the height sweep on the layers column and on the mL column pours less the higher it is pressed (Stage 1745)") {
	for (const bool layers : { true, false }) {
		double prev = 1e9;
		std::string row;
		for (int k = 0; k <= 4; ++k) {
			const double poured = poured_by_press(layers ? 1.0f : -1.0f, static_cast<float>(k) / 4.0f, false);
			row += " " + std::to_string(k * 25) + "%:" + std::to_string(poured).substr(0, 5);
			CHECK_MESSAGE(poured <= prev + 0.3, (layers ? "layers" : "mL"), " column at ", k * 25, " % poured ", poured, " after ", prev);
			prev = poured;
		}
		std::printf("\n%s column, a press at 0/25/50/75/100 %% of its height poured:%s\n", layers ? "layers" : "mL", row.c_str());
	}
}

// (3, Judge's ruling) a press takes the height anywhere in the pair's rectangle between the bars' top and foot, the words included
TEST_CASE("faint pour bars: a press on the word '100' reads the height it stands at, as the column there does (Stage 1745)") {
	const int by_column = pressed_at(0.4f);
	Held h;
	float wx = 0.0f, wy = 0.0f;
	const lab::DrawList &d = h.ui->draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first) == "100") {
			wx = c.x + 6.0f;
			wy = c.y - 5.0f;
		}
	}
	REQUIRE(wx > 0.0f);
	h.ui->pointer(wx, wy, false);
	h.frames(1); // (pressed at once: the hand has not moved a pixel since it came)
	h.ui->pointer(wx, wy, true);
	h.frames(30);
	const int by_word = left_words(*h.ui);
	const bool near_column = by_word > 0 && std::abs(by_word - by_column) <= 3;
	CHECK_MESSAGE(near_column, "on the word: ", by_word, " after; on the column at that height: ", by_column);
	CHECK_MESSAGE(by_word < 340, "not all of it (all is 340 and more): ", by_word);
}

// (8) the "pour it all (hold: by hand)" button held is the same bars: the pair whole, the target's in, all of it as a press today
TEST_CASE("faint pour bars: the 'pour it all (hold: by hand)' button held brings the same bars (Stage 1745)") {
	Held h;
	float bx = 0, by = 0;
	REQUIRE(h.ui->locate("panel:pour", bx, by));
	h.ui->pointer(bx, by, false);
	h.frames(6);
	h.ui->pointer(bx, by, true);
	h.frames(40);
	CHECK_MESSAGE(left_words(*h.ui) > 0, "the target's pair is in after the button is held");
	CHECK_MESSAGE(fills(*h.ui).alpha >= 200, "and the bars are whole: ", fills(*h.ui).alpha);
	const bool all_of_it = left_words(*h.ui) >= 330;
	CHECK_MESSAGE(all_of_it, "all of it is the aim as at a press at the foot: ", left_words(*h.ui));
}

// (review of 636fc47d0, blocker) a press on the target away from where the pointer rested, then a hand's 1-3 px tremor, still pours all of it (Stage 381)
TEST_CASE("faint pour bars: a press off the rest point and a tremor of 1 to 3 px pours all of it, as on main (Stage 1745)") {
	for (const float tremor : { 1.0f, 3.0f }) {
		Held h;
		const float qx = h.x, qy = h.y + 28.0f; // (on the cup, below the pair's foot, more than 6 px from the rest)
		h.ui->pointer(qx, qy, false);
		h.frames(3);
		h.ui->pointer(qx, qy, true);
		h.frames(2);
		h.ui->pointer(qx, qy + tremor, true);
		h.frames(900);
		const double left = held_ml(*h.ui, "beaker");
		CHECK_MESSAGE(left < 0.5, "tremor ", tremor, " px: ", left, " mL left in the beaker");
	}
}

// (review of e3dad6247, blocker) the pointer rests on the bars, comes back to the target and presses within a few frames: the cup is still
// easing off its hold, and a 1-3 px tremor must still pour all of it
TEST_CASE("faint pour bars: a press soon after leaving the bars and a tremor still pours all of it (Stage 1745)") {
	for (const float tremor : { 1.0f, 3.0f }) {
		Held h(90, true, "pour_apart", "layers", "cup_c", true);
		const Columns c = columns(*h.ui);
		h.ui->pointer(c.ml, c.boundary, false);
		h.frames(30);
		const float qx = h.x, qy = h.y + 28.0f;
		h.ui->pointer(qx, qy, false);
		h.frames(2);
		h.ui->pointer(qx, qy, true);
		h.frames(1);
		h.ui->pointer(qx, qy + tremor, true);
		h.frames(900);
		CHECK_MESSAGE(held_ml(*h.ui, "layers") < 0.5, "tremor ", tremor, " px: ", held_ml(*h.ui, "layers"), " mL left");
	}
}

// (review of 636fc47d0, major) a press let go between two frames leaves no aim for the next press: it pours all
TEST_CASE("faint pour bars: a tap on a height does not leave its aim for the next press (Stage 1745)") {
	Held h(90, true, "pour_apart", "layers", "cup_c", true);
	const Columns c = columns(*h.ui);
	h.ui->pointer(c.ml, c.boundary, false);
	h.frames(6);
	h.ui->pointer(c.ml, c.boundary, true);
	h.ui->pointer(c.ml, c.boundary, false); // (let go before a frame: a trackpad tap)
	h.frames(60);
	h.ui->pointer(h.x, h.y + 28.0f, false);
	h.frames(6);
	h.ui->pointer(h.x, h.y + 28.0f, true);
	h.frames(900);
	CHECK_MESSAGE(held_ml(*h.ui, "layers") < 0.5, "the next press pours all: ", held_ml(*h.ui, "layers"), " mL left");
}

// (Stage 1745, Judge 2026-12-29, sweep A) BY POINTER: a press anywhere in the faint pair's rectangle and 12 px round it does what the bars
// showed. What the pour goes for is the source's own "N mL left", read 10 frames into the press (button held; "all": 0; no pour begun: -1).
// Over a 4 px grid and every pixel within 3 px of each edge, in shards that run beside each other (one probe: the lab put back from its resume
// point, the vessel carried over the target again, the press: 0.08 s). It holds: a pour begins exactly where the rectangle is (the pair's
// left - 128, 240 wide, from 8 px above the bars' top to 8 px under their foot); in each line the higher the press the more is left, a press
// above the top is the top's and at or below the foot is all of it.
namespace {
struct Sweep {
	Held h;
	std::string rp;
	std::string exp, from, to;
	float ml_left = 0, foot = 0;
	std::vector<std::array<float, 4>> chips; // the choices' buttons (drawn over the pair where they meet it: their press is theirs)
	Sweep(const std::string &e, const std::string &f, const std::string &t, bool puzzle) : h(30, true, e, f, t, puzzle), exp(e), from(f), to(t) {
		const Columns k = columns(*h.ui);
		ml_left = k.ml - 14.0f;
		foot = k.foot;
		rp = h.ui->resume_point();
		for (const lab::a11y::Element &el : h.ui->elements()) {
			if (el.name.rfind("panel:", 0) == 0 && el.name.rfind("panel:slider@", 0) != 0) {
				chips.push_back({ el.x, el.y, el.x + el.w, el.y + el.h });
			}
		}
	}
	bool on_chip(float x, float y) const {
		return std::any_of(chips.begin(), chips.end(), [&](const auto &r) { return x >= r[0] && x < r[2] && y >= r[1] && y < r[3]; });
	}
	// -1: no pour began; else the source's "N mL left" (0: all of it)
	int at(float x, float y, bool *held_out = nullptr) {
		std::string why;
		REQUIRE(h.ui->resume(rp, why));
		lab::Play play;
		REQUIRE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"to": "item:)" + from + R"(", "frames": 4, "button": "click"}, {"to": "item:)" + to + R"(", "frames": 16}, {"frames": 24}]})", play, why));
		while (play.next(*h.ui)) {
			h.ui->frame(1.0 / 60.0);
		}
		h.ui->pointer(x, y, false);
		h.ui->frame(1.0 / 60.0);
		h.ui->pointer(x, y, true);
		for (int j = 0; j < 10; ++j) {
			h.ui->frame(1.0 / 60.0);
		}
		(void)h.ui->optics();
		h.ui->draw();
		float ix = 0, iy = 0;
		if (held_out != nullptr) {
			*held_out = h.ui->locate("held:" + from, ix, iy);
		}
		// the layers column writes "N% of the layer" where the mL column writes "N mL left"; the target's "N mL after" says either began
		const int percent = word_number(*h.ui, "% of the layer");
		if (percent >= 0) {
			return percent;
		}
		if (left_words(*h.ui) < 0) {
			return -1;
		}
		const int left = word_number(*h.ui, " mL left");
		return left < 0 ? 0 : left;
	}
};
std::vector<float> grid(float lo, float hi, const std::vector<float> &edges) {
	std::vector<float> v;
	REQUIRE((std::isfinite(lo) && std::isfinite(hi) && std::fabs(lo) < 1.0e5f && std::fabs(hi) < 1.0e5f && hi - lo < 2000.0f)); // (a layout that is not a screen's is no grid to walk)
	for (float t = std::ceil(lo / 4.0f) * 4.0f; t <= hi; t += 4.0f) {
		v.push_back(t);
	}
	for (const float e : edges) {
		for (int k = -3; k <= 3; ++k) {
			v.push_back(e + static_cast<float>(k));
		}
	}
	std::sort(v.begin(), v.end());
	v.erase(std::unique(v.begin(), v.end()), v.end());
	return v;
}
std::string at_text(float x, float y) {
	char b[64];
	std::snprintf(b, sizeof b, "at %.1f, %.1f", static_cast<double>(x), static_cast<double>(y));
	return b;
}
// (parted: `// ctest: parts 48`) the lines x = ... of the grid round the pair's rectangle, each swept from the top to the foot
void sweep_pair(const std::string &exp, const std::string &from, const std::string &to, bool puzzle) {
	const Part share = part(); // (`// ctest: parts 48`: each entry the lines of the grid that are its share; alone, all of them)
	Sweep sw(exp, from, to, puzzle);
	const float x0 = sw.ml_left - 128.0f, x1 = x0 + 240.0f; // the rectangle: [x0, x1) by [y0, y1)
	const float y0 = sw.foot - 300.0f - 8.0f, y1 = sw.foot + 8.0f;
	const std::vector<float> xs = grid(x0 - 12.0f, x1 + 12.0f, { x0, x1 }), ys = grid(y0 - 12.0f, y1 + 12.0f, { y0, y1 });
	int probes = 0, poured_n = 0;
	int bad = 0;
	if (sw.at((x0 + x1) / 2.0f, y0 + 150.0f) < 0) { // (no pair stands here, as on a build without the faint bars: nothing to walk)
		FAIL_CHECK("a press at the faint pair's middle pours nothing: the pair is not there");
		return;
	}
	const auto held = [&](bool good, const std::string &said) {
		CHECK_MESSAGE(good, said);
		bad += good ? 0 : 1;
	};
	for (size_t i = 0; i < xs.size() && bad < 3; ++i) { // (three lines that fail are told, and the rest is not walked)
		if (!share.mine(i)) {
			continue;
		}
		const float x = xs[i];
		const bool in_x = x >= x0 && x < x1;
		int prev = -2;   // the line's "left" one probe lower
		int at_top = -2; // what the line leaves at the top of the bars
		int resets = 0;
		std::string line;
		for (size_t j = ys.size(); j-- > 0;) { // from the foot upward
			const float y = ys[j];
			const bool inside = in_x && y >= y0 && y < y1;
			if (sw.on_chip(x, y)) {
				continue; // (a choice's button: its press is its own)
			}
			const int r = sw.at(x, y);
			++probes;
			// (a pixel exactly on an edge is the edge's own: the screen's float round trip decides it, so neither answer is held; one pixel either side is)
			const bool on_edge = x == x0 || x == x1 || y == y0 || y == y1;
			held((on_edge || ((r >= 0) == inside)), (at_text(x, y) + (inside ? " inside the rectangle: a pour begins" : " outside it: none does") + " (got " + std::to_string(r) + ")"));
			if (r < 0) {
				continue;
			}
			++poured_n;
			if (y >= sw.foot) {
				held(r == 0, (at_text(x, y) + ": at or under the foot all of it is poured, got " + std::to_string(r) + " left"));
			}
			if (prev != -2 && r < prev) {
				// (the mL column: never; the layers column's "% of the layer" starts again at the boundary of a layer, once: two layers)
				++resets;
				held(resets <= (x < sw.ml_left + 30.0f ? 0 : 1), (at_text(x, y) + ": the higher the press the more is left: " + std::to_string(r) + " after " + std::to_string(prev) + " lower"));
			}
			if (y < sw.foot - 300.0f) {
				held(r == at_top, (at_text(x, y) + ": above the bars' top the press is the top's: " + std::to_string(r) + " against " + std::to_string(at_top)));
			} else {
				at_top = r;
			}
			prev = r;
		}
	}
	std::printf("\nsweep A %s (rectangle %.1f..%.1f by %.1f..%.1f): part %d of %d, %d probes, %d poured\n", exp.c_str(), static_cast<double>(x0), static_cast<double>(x1), static_cast<double>(y0), static_cast<double>(y1), share.index + 1, share.count, probes, poured_n);
}
} // namespace


// ctest: parts 48
TEST_CASE("faint pour bars: sweep A by pointer on the layers bench (Stage 1745)") { sweep_pair("layers", "beaker", "green", false); }
// ctest: parts 48
TEST_CASE("faint pour bars: sweep A by pointer on puzzle pour_apart (Stage 1745)") { sweep_pair("pour_apart", "layers", "cup_c", true); }

// (Stage 1745, Judge 2026-12-29, sweep B) BY KEYS: with the pair standing, each element of the tree (what locate and names_now offer) is pressed by
// Enter and by each arrow, from the same standing; each does what it did when the grey card stood there. The choices' buttons keep their
// own (pour and gentle pour all of it, cancel keeps the vessel in hand and pours nothing, the rest pour nothing); the slider (a key on it
// pins the choices and moves it, never a pour, never the vessel put down) is the one the faint pair had left without a press; nothing else
// pours or changes what the vessel holds, and each element offered has a place on the screen.
TEST_CASE("faint pour bars: sweep B by keys, every element of the tree pressed by Enter and the arrows (Stage 1745)") {
	Sweep sw("layers", "beaker", "green", false);
	const auto stand = [&] {
		std::string why;
		REQUIRE(sw.h.ui->resume(sw.rp, why));
		lab::Play play;
		REQUIRE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"to": "item:beaker", "frames": 4, "button": "click"}, {"to": "item:green", "frames": 16}, {"frames": 24}]})", play, why));
		while (play.next(*sw.h.ui)) {
			sw.h.ui->frame(1.0 / 60.0);
		}
		sw.h.frames(2);
	};
	stand();
	const std::vector<lab::a11y::Element> tree = sw.h.ui->elements();
	REQUIRE(tree.size() > 20);
	int pressed = 0, sliders = 0;
	for (const lab::a11y::Element &e : tree) {
		stand();
		float ex = 0, ey = 0;
		const bool family = e.name.back() == ':'; // (a grid's family: its cells are the places)
		CHECK_MESSAGE((family || (sw.h.ui->locate(e.name, ex, ey) && ex >= 0.0f && ex <= 1920.0f && ey >= 0.0f && ey <= 1080.0f)), ("offered, with no place on the screen: " + e.name));
		for (const lab::Ui::Key key : { lab::Ui::KeyEnter, lab::Ui::KeyRight, lab::Ui::KeyLeft, lab::Ui::KeyUp, lab::Ui::KeyDown }) {
			stand();
			const double before = held_ml(*sw.h.ui, "beaker");
			sw.h.ui->focus(e.name);
			sw.h.ui->key(key);
			sw.h.frames(40);
			++pressed;
			float ix = 0, iy = 0;
			const bool held = sw.h.ui->locate("held:beaker", ix, iy), slider = sw.h.ui->locate("panel:slider@0.5", ix, iy);
			const double after = held_ml(*sw.h.ui, "beaker");
			const bool all = (e.name == "panel:pour" || e.name == "panel:gentle") && key == lab::Ui::KeyEnter;
			const std::string what = e.name + " by key " + std::to_string(static_cast<int>(key));
			CHECK_MESSAGE(all == (after < before - 1.0), (what + ": the vessel's liquid " + std::to_string(before) + " -> " + std::to_string(after)));
			if (e.name.rfind("panel:slider@", 0) == 0) {
				++sliders;
				CHECK_MESSAGE((held && slider), (what + ": pins the choices and keeps the vessel in hand (held " + std::to_string(held) + ", slider " + std::to_string(slider) + ")"));
			}
		}
	}
	CHECK(sliders == 5);
	// the bench's squares under, beside and at the edge of the pair (a key's press is never the pair's: on an empty one the vessel is put down
	// and nothing pours; on one a vessel stands on, as on main)
	const lab::a11y::Element *bench = nullptr;
	for (const lab::a11y::Element &e : tree) {
		bench = e.name == "square:" ? &e : bench;
	}
	REQUIRE(bench != nullptr);
	const float qx0 = sw.ml_left - 128.0f, qx1 = qx0 + 240.0f, qy0 = sw.foot - 308.0f, qy1 = sw.foot + 8.0f;
	int squares = 0, put_down = 0;
	for (int c = 0; c < bench->cols; ++c) {
		for (int r = 0; r < bench->rows; ++r) {
			const std::string name = "square:" + std::to_string(c) + "," + std::to_string(r);
			float sx = 0, sy = 0;
			if (c % 2 != 0 || r % 2 != 0) {
				continue; // (every other square each way: 40 px apart)
			}
			if (!sw.h.ui->locate(name, sx, sy) || sx < qx0 - 60.0f || sx > qx1 + 60.0f || sy < qy0 - 60.0f || sy > qy1 + 60.0f) {
				continue;
			}
			stand();
			const bool empty = sw.h.ui->covered(name).empty();
			const double before = held_ml(*sw.h.ui, "beaker");
			sw.h.ui->focus(name);
			sw.h.ui->key(lab::Ui::KeyEnter);
			sw.h.frames(40);
			++squares;
			float ix = 0, iy = 0;
			const bool held = sw.h.ui->locate("held:beaker", ix, iy);
			const double after = held_ml(*sw.h.ui, "beaker");
			const bool inside = sx >= qx0 && sx < qx1 && sy >= qy0 && sy < qy1; // (beside it a vessel's own reach is main's: a press there pours as it did)
			if (empty && inside) {
				CHECK_MESSAGE(!(after < before - 1.0), (name + " (" + std::to_string(sx) + ", " + std::to_string(sy) + "), empty: a key pours nothing: " + std::to_string(before) + " -> " + std::to_string(after)));
				// (the press and its release come in one call: a pour begun would be let go before a frame, so the volume cannot show it; the hand does:
				// the vessel is out of it and stands over that square: a put-down falls to the bench's face, so x only)
				CHECK_MESSAGE(!held, (name + ": the vessel is put down, not kept in hand"));
				float vx = 0, vy = 0;
				const bool stands = sw.h.ui->locate("item:beaker", vx, vy);
				CHECK_MESSAGE((stands && std::fabs(vx - sx) < 80.0f), (name + ": the vessel stands over that square (it falls to the bench's face), at " + std::to_string(vx) + ", " + std::to_string(vy)));
				++put_down;
			}
		}
	}
	CHECK_MESSAGE(squares >= 8, (std::to_string(squares) + " squares under or beside the pair"));
	CHECK_MESSAGE(put_down >= 1, "a vessel held by keys is put down on an empty square inside the pair");
	std::printf("\nsweep B: %zu elements, %d key presses, %d squares (%d put down)\n", tree.size(), pressed, squares, put_down);
}

// (Stage 1745, Judge 2026-12-30) a key's press is recorded as the keys' (MOD_KEYS beside MOD_SCREEN), and a replay gives it back: the slider pinned by a key,
// replayed, stands as it did; an older journal has no such bit
TEST_CASE("faint pour bars: a key's press on the hidden slider is the keys' in a journal, and replays to the same bench (Stage 1745)") {
	Held h(30, true, "layers", "beaker", "green", false, true);
	h.frames(30);
	float ix = 0, iy = 0;
	REQUIRE(h.ui->locate("panel:slider@0.5", ix, iy));
	h.ui->focus("panel:slider@0.5");
	h.ui->key(lab::Ui::KeyRight);
	h.frames(30);
	const bool pinned = h.ui->locate("panel:slider@0.5", ix, iy) && h.ui->locate("held:beaker", ix, iy);
	CHECK(pinned);
	h.ui->mark_journal();
	const std::string journal = h.ui->take_journal();
	CHECK_MESSAGE(journal.find("\"p\"") != std::string::npos, "a press is recorded");
	std::string why;
	std::unique_ptr<lab::ScreenReplay> rep = lab::ScreenReplay::open(journal, why, [](lab::Ui &ui) {
		std::string w;
		(void)ui.experiments(pupil::read("data/experiments.json"), w, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); });
	});
	REQUIRE_MESSAGE(rep != nullptr, why);
	CHECK_MESSAGE(rep->verify(), rep->difference());
	lab::Ui &back = rep->ui();
	back.frame(1.0 / 60.0);
	(void)back.optics();
	back.draw();
	CHECK_MESSAGE((back.locate("panel:slider@0.5", ix, iy) && back.locate("held:beaker", ix, iy)), "replayed: the choices are pinned and the vessel in hand, as played");
}

// (Stage 1739 meets Stage 1745; Judge 2026-12-30) the let-go's way back eased to half a second, then a press at a height of the faint pair
// after it: the held count never rises; once the pair stands again (the hand is back, 60 frames on) the press pours down
// to its height as a first press does (100 mL at 40 % of the scale); before (the first frames: a plain press, which pours all; frames
// 1 to 27: a plain press, which pours all; 30 to 50: the hand's way back, which a press at a height does not take up) no pair is there to press
TEST_CASE("faint pour bars: a press again on a height after a let-go: 1 to 15 frames on the pair still drawn pours to the height, 27 to 30 with none drawn pours all, 40 to 50 does nothing, once the pair stands again it pours down to the height (Stage 1739, 1830)") {
	int stood = 0;
	int last_drawn = 0, first_gone = 0; // (the edge: the last gap with the last pair of bars still drawn as it goes, the first without)
	std::vector<int> gaps;
	for (int g = 1; g <= 30; ++g) {
		gaps.push_back(g);
	}
	for (const int g : { 40, 50, 59, 60, 90, 120 }) {
		gaps.push_back(g);
	}
	for (const int gap : gaps) {
		CAPTURE(gap);
		Held h;
		const Scale s = faint_scale(*h.ui);
		REQUIRE(s.foot > s.top);
		const float y_first = s.foot + (s.top - s.foot) * 0.55f - 5.0f;
		h.ui->pointer(s.x, y_first, false);
		h.frames(8);
		h.ui->pointer(s.x, y_first, true);
		h.frames(70); // (the pour runs: the let-go is of a pour in hand)
		for (int k = 0; k < gap; ++k) { // (let go, the pointer back on the vessel, as a mouse reports each frame: the hand turns back)
			h.ui->pointer(h.x, h.y, false);
			h.frames(1);
		}
		const Scale again = faint_scale(*h.ui);
		const bool standing = again.foot > again.top && again.x != 0.0f;
		const float x = standing ? again.x : s.x, y = (standing ? again.foot + (again.top - again.foot) * 0.4f : s.foot + (s.top - s.foot) * 0.4f) - 5.0f;
		double before = -1.0, scale = 1.0;
		for (const lab::ItemView &v : h.ui->lab().view().items) {
			if (v.id == "beaker") {
				before = v.held_ml();
				scale = v.print_scale;
			}
		}
		h.ui->pointer(x, y, false);
		h.frames(2);
		bool drawn = false; // (the let-go's last pair of pour bars still on the screen as it goes at the press: its "N mL left" words)
		const lab::DrawList &dl = h.ui->draw();
		for (const lab::DrawCommand &c : dl.commands) {
			if (c.type == lab::DrawCommand::Text) {
				const std::string t(dl.text.c_str() + c.first);
				drawn = drawn || (t.size() > 7 && t.compare(t.size() - 7, 7, "mL left") == 0);
			}
		}
		h.ui->pointer(x, y, true);
		double prev = 1.0e9;
		for (int f = 0; f < 200; ++f) {
			h.frames(1);
			for (const lab::ItemView &v : h.ui->lab().view().items) {
				if (v.id == "beaker") {
					CHECK_MESSAGE(v.held_ml() <= prev + 1e-6, "frame ", f, ": the beaker's held mL rose from ", prev, " to ", v.held_ml());
					prev = v.held_ml();
				}
			}
		}
		std::printf("faint-after-let-go gap %2d frames: the pair %s, held %.1f -> %.1f mL (printed %.1f)\n", gap, standing ? "stands" : "is gone", before, prev, prev * scale);
		if (standing) {
			++stood;
			CHECK_MESSAGE(std::fabs(prev * scale - 100.0) <= 3.0, "pressed at 40 % of the scale ", gap, " frames after the let-go the beaker is left with ", prev * scale, " printed mL (a first press: 100)");
		} else {
			CHECK_MESSAGE(prev <= before + 1e-6, "the press with no pair standing raised the held mL");
			if (gap <= 30) { // (the hand's way back: Stage 1830, Fl-3)
				if (drawn) { // (the last pair of bars is still drawn as it goes: a press on it at a height pours to that height, never the whole vessel)
					last_drawn = gap;
					CHECK_MESSAGE(std::fabs(prev * scale - 100.0) <= 3.0, "pressed on the pair still drawn ", gap, " frames after the let-go at 40 % of the scale the beaker is left with ", prev * scale, " printed mL (100)");
				} else { // (no pair drawn: a plain press, which pours all)
					first_gone = first_gone == 0 ? gap : first_gone;
					CHECK_MESSAGE(prev <= 0.5, "pressed ", gap, " frames after the let-go, no pair drawn, the beaker is left with ", prev, " mL (a plain press pours all)");
				}
			} else { // (40 to 50: the vessel is back in the hand: a press off any vessel to pour into pours nothing, as on main)
				CHECK_MESSAGE(before - prev <= 0.5, "pressed ", gap, " frames after the let-go the press poured ", before - prev, " mL (nothing)");
			}
		}
	}
	CHECK_MESSAGE(last_drawn >= 1, "no gap had the pair drawn");
	CHECK_MESSAGE(first_gone == last_drawn + 1, "the edge: the pair drawn to gap ", last_drawn, ", first gone at ", first_gone, " (one edge, both sides checked above)");
	CHECK_MESSAGE(stood >= 3, "the pair stood at ", stood, " of the gaps (it is back with the hand's way back, about 60 frames after the let-go)");
}
