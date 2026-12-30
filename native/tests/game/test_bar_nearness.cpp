// (Stage 1757, GAME_SPEC §13.26; the user, 2026-12-29: "the bar nearest the cursor at full opacity, the other three at 50 %") the four pour bars'
// veils by the pointer's nearness, read off the draw list at a person's pace: the frames of the bars' outlines (28 x 300 px), by pair (the pouring vessel's
// above the press line) and column (the mL column left).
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
	explicit Held(int rest_frames = 90, bool to_green = true, const std::string &exp = "layers", const std::string &from = "beaker", const std::string &to = "green", bool puzzle = false, bool record = false) {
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


// the four bars' frame alphas: [0 the pouring vessel's pair, 1 the target's][0 mL column, 1 layers'] (-1: not drawn); the pair's left x and the press line come with them
struct Four {
	int a[2][2] = { { -1, -1 }, { -1, -1 } };
	float left = 0.0f, rx = 0.0f, mid = 0.0f;
};
Four four(lab::Ui &ui) {
	Four f;
	std::vector<std::array<float, 3>> o; // x, y, alpha
	for (const lab::DrawCommand &c : ui.draw().commands) {
		if (c.type == lab::DrawCommand::Outline && std::fabs(c.w - 28.0f) < 0.01f && std::fabs(c.h - 300.0f) < 0.01f) {
			o.push_back({ c.x, c.y, static_cast<float>(c.color & 0xffu) });
		}
	}
	if (o.empty()) {
		return f;
	}
	float lo = o[0][0], hi = o[0][0], top = o[0][1], bot = o[0][1];
	for (const auto &e : o) {
		lo = std::min(lo, e[0]);
		hi = std::max(hi, e[0]);
		top = std::min(top, e[1]);
		bot = std::max(bot, e[1]);
	}
	f.left = lo;
	f.rx = hi;
	f.mid = bot > top ? 0.5f * (top + 300.0f + bot) : top + 300.0f + 14.0f;
	for (const auto &e : o) {
		f.a[bot > top && e[1] > top + 1.0f ? 1 : 0][e[0] > lo + 1.0f ? 1 : 0] = static_cast<int>(e[2]);
	}
	return f;
}

constexpr int WHOLE = 255;
bool near_to(int a, float share) { return std::abs(a - static_cast<int>(std::lround(share * static_cast<float>(WHOLE)))) <= 3; }

// the pair's two columns' x, from the faint pair standing over the target
struct Cols {
	float mL = 0.0f, layers = 0.0f, mid = 0.0f;
};
Cols cols_of(Held &h) {
	const Four f = four(*h.ui);
	REQUIRE(f.a[0][0] >= 0);
	return Cols{ f.left + 14.0f, f.rx + 14.0f, f.mid };
}

} // namespace

TEST_CASE("bars by nearness: before the press the nearest column of the faint pair is 62 % and the other 31 % (Stage 1757)") {
	Held h;
	const Cols c = cols_of(h);
	h.ui->pointer(c.layers, h.y, false);
	h.frames(30);
	Four f = four(*h.ui);
	CHECK_MESSAGE(near_to(f.a[0][1], 0.62f), "nearest, layers: ", f.a[0][1]);
	CHECK_MESSAGE(near_to(f.a[0][0], 0.31f), "other column: ", f.a[0][0]);
	CHECK(f.a[1][0] < 0);
	h.ui->pointer(c.mL, h.y, false);
	h.frames(30);
	f = four(*h.ui);
	CHECK_MESSAGE(near_to(f.a[0][0], 0.62f), "nearest, mL: ", f.a[0][0]);
	CHECK_MESSAGE(near_to(f.a[0][1], 0.31f), "other column: ", f.a[0][1]);
}

TEST_CASE("bars by nearness: pressed with nothing running, the nearest bar is whole and the other three half; a running pour has all four at a quarter (Stage 1757)") {
	Held h;
	const Cols c = cols_of(h);
	h.ui->pointer(c.layers, h.y, false);
	h.frames(20);
	h.ui->pointer(c.layers, h.y, true);
	h.frames(20);
	Four f = four(*h.ui);
	const int np = 0; // (the faint pair is the source pair: the press stays on it)
	CHECK_MESSAGE(near_to(f.a[np][1], 1.0f), "nearest: ", f.a[np][1]);
	CHECK_MESSAGE(near_to(f.a[np][0], 0.5f), "other column: ", f.a[np][0]);
	CHECK_MESSAGE(near_to(f.a[1 - np][0], 0.5f), "other pair mL: ", f.a[1 - np][0]);
	CHECK_MESSAGE(near_to(f.a[1 - np][1], 0.5f), "other pair layers: ", f.a[1 - np][1]);
	bool quarter = false;
	for (int k = 0; k < 400 && !quarter; ++k) {
		h.frames(1);
		f = four(*h.ui);
		quarter = near_to(f.a[0][0], 0.25f) && near_to(f.a[0][1], 0.25f) && near_to(f.a[1][0], 0.25f) && near_to(f.a[1][1], 0.25f);
	}
	CHECK_MESSAGE(quarter, "all four at a quarter while the stream runs: ", f.a[0][0], " ", f.a[0][1], " ", f.a[1][0], " ", f.a[1][1]);
}

TEST_CASE("bars by nearness: the pointer on the target's pair makes its column the nearest, and no bar steps more than 5 % a frame (Stage 1757)") {
	Held h;
	const Cols c = cols_of(h);
	h.ui->pointer(c.mL, h.y, false);
	h.frames(20);
	h.ui->pointer(c.mL, h.y, true);
	h.frames(20);
	Four prev = four(*h.ui);
	int worst = 0;
	const auto track = [&](float x, float y, int n) {
		for (int k = 0; k < n; ++k) {
			h.ui->pointer(x, y, true);
			h.frames(1);
			const Four now = four(*h.ui);
			for (int p = 0; p < 2; ++p) {
				for (int q = 0; q < 2; ++q) {
					if (prev.a[p][q] >= 0 && now.a[p][q] >= 0) {
						worst = std::max(worst, std::abs(now.a[p][q] - prev.a[p][q]));
					}
				}
			}
			prev = now;
		}
	};
	track(c.layers, h.y, 20); // across the centre line
	const bool layers_nearest = near_to(prev.a[0][1], 1.0f) || near_to(prev.a[0][1], 0.25f);
	CHECK_MESSAGE(layers_nearest, "the layers' column nearest (or the pour has begun): ", prev.a[0][1]);
	track(c.layers, c.mid + 30.0f, 20); // down to the target's pair
	track(c.mL, c.mid + 30.0f, 20); // and across it
	track(c.mL, c.mid - 30.0f, 20); // back to the pouring vessel's
	CHECK_MESSAGE(worst <= 13, "the strongest bar's alpha moved by ", worst, " of 255 in one frame");
}

TEST_CASE("bars by nearness: at a person's pace, a pointer lying at the centre line for 60 frames, a pixel's shake and all, never flips the nearest bar, before and after the press (Stage 1757)") {
	Held h;
	const Cols c = cols_of(h);
	const float centre = 0.5f * (c.mL + c.layers);
	h.ui->pointer(centre - 8.0f, h.y, false); // (first on the mL side)
	h.frames(30);
	const auto nearest = [&](const Four &f) { return f.a[0][0] > f.a[0][1] ? 0 : f.a[0][1] > f.a[0][0] ? 1 : -1; };
	REQUIRE(nearest(four(*h.ui)) == 0);
	int flips = 0, last = 0;
	for (int phase = 0; phase < 2; ++phase) {
		for (int k = 0; k < 60; ++k) {
			h.ui->pointer(centre + static_cast<float>(k % 3 - 1) * 2.0f, h.y, phase == 1); // (a hand's shake of 2 px, inside the play)
			h.frames(1);
			const int now = nearest(four(*h.ui));
			flips += now >= 0 && now != last ? 1 : 0;
			last = now >= 0 ? now : last;
		}
	}
	CHECK_MESSAGE(flips == 0, "the nearest column flipped ", flips, " times");
}

// the largest alpha any of the four bars' frames moved by since the last reading, and how many are drawn
namespace {

struct Steps {
	Four prev;
	int worst = 0;
	bool began = false;
	std::string trace;
	void read(lab::Ui &ui) {
		const Four now = four(ui);
		trace += std::to_string(now.a[0][0]) + "," + std::to_string(now.a[0][1]) + "," + std::to_string(now.a[1][0]) + "," + std::to_string(now.a[1][1]) + " ";
		for (int p = 0; p < 2; ++p) {
			for (int q = 0; q < 2; ++q) {
				if (began && now.a[p][q] >= 0 && prev.a[p][q] >= 0) { // (a bar's coming and going is the press's own ease, press_ease; here its veil)
					worst = std::max(worst, std::abs(now.a[p][q] - prev.a[p][q]));
				}
			}
		}
		prev = now;
		began = true;
	}
};

} // namespace

TEST_CASE("bars by nearness: from the faint pair through the press into a running pour no bar steps more than 5 % a frame, and a pour begun in mid-ease reaches a quarter (Stage 1757)") {
	Held h;
	const Cols c = cols_of(h);
	Steps s;
	s.read(*h.ui);
	h.ui->pointer(c.layers, h.y, false);
	for (int k = 0; k < 20; ++k) {
		h.frames(1);
		s.read(*h.ui);
	}
	h.ui->pointer(c.layers, h.y, true); // (the press: the faint pair eases to whole, the target's comes in)
	bool quarter = false;
	for (int k = 0; k < 400; ++k) {
		h.frames(1);
		s.read(*h.ui);
		const Four f = s.prev;
		quarter = quarter || (near_to(f.a[0][0], 0.25f) && near_to(f.a[0][1], 0.25f) && near_to(f.a[1][0], 0.25f) && near_to(f.a[1][1], 0.25f));
	}
	CHECK_MESSAGE(s.worst <= 13, "the strongest step of a bar's alpha in a frame: ", s.worst, " of 255: ", s.trace);
	CHECK(quarter);
}

TEST_CASE("bars by nearness: let go, the bars ease out over a third of a second, no step over 5 % a frame, and are gone after it (Stage 1757)") {
	Held h;
	const Cols c = cols_of(h);
	h.ui->pointer(c.mL, h.y, false);
	h.frames(20);
	h.ui->pointer(c.mL, h.y, true);
	h.frames(20);
	Steps s;
	s.read(*h.ui);
	REQUIRE(s.prev.a[0][0] >= 0);
	h.ui->pointer(c.mL, h.y, false); // (let go)
	h.frames(1);
	s.read(*h.ui);
	CHECK_MESSAGE(s.prev.a[0][0] > 0, "the bars still stand in the frame after the let-go: ", s.prev.a[0][0]);
	for (int k = 0; k < 40; ++k) {
		h.frames(1);
		s.read(*h.ui);
	}
	CHECK_MESSAGE(s.worst <= 13, "the strongest step of a bar's alpha in a frame: ", s.worst, " of 255: ", s.trace);
	CHECK_MESSAGE(s.prev.a[0][0] < 0, "gone after 40 frames: ", s.prev.a[0][0]);
}

namespace {

int frames_of_bars(lab::Ui &ui) {
	int n = 0;
	for (const lab::DrawCommand &c : ui.draw().commands) {
		n += c.type == lab::DrawCommand::Outline && std::fabs(c.w - 28.0f) < 0.01f && std::fabs(c.h - 300.0f) < 0.01f ? 1 : 0;
	}
	return n;
}

} // namespace

TEST_CASE("bars by nearness: pressed again while the last pair goes, the live pair rises from the level the old one had, never a dip or a double (Stage 1757)") {
	Held h;
	const Cols c = cols_of(h);
	h.ui->pointer(c.mL, h.y, false);
	h.frames(20);
	h.ui->pointer(c.mL, h.y, true);
	h.frames(20);
	const int pair = frames_of_bars(*h.ui);
	REQUIRE(pair >= 2);
	for (const int gap : { 1, 6, 15, 30 }) {
		h.ui->pointer(c.mL, h.y, false); // (let go)
		Steps s;
		s.read(*h.ui);
		for (int k = 0; k < gap; ++k) {
			h.frames(1);
			s.read(*h.ui);
		}
		h.ui->pointer(c.mL, h.y, true); // (pressed again)
		for (int k = 0; k < 20; ++k) {
			h.frames(1);
			s.read(*h.ui);
			CHECK_MESSAGE(frames_of_bars(*h.ui) <= pair, "no double of the pair at gap ", gap, ": ", frames_of_bars(*h.ui), " frames");
		}
		CHECK_MESSAGE(s.worst <= 13, "gap ", gap, ": the strongest step of a bar's alpha in a frame: ", s.worst, " of 255: ", s.trace);
		h.frames(20);
	}
}

TEST_CASE("bars by nearness: the view moved while the last pair goes drops it at once, and it takes no press and gives no name (Stage 1757)") {
	Held h;
	const Cols c = cols_of(h);
	h.ui->pointer(c.mL, h.y, false);
	h.frames(20);
	h.ui->pointer(c.mL, h.y, true);
	h.frames(20);
	h.ui->pointer(c.mL, h.y, false); // (let go)
	h.frames(3);
	CHECK_MESSAGE(frames_of_bars(*h.ui) >= 1, "the last pair stands while it goes");
	float x = 0, y = 0;
	CHECK_MESSAGE(!h.ui->locate("pourbar", x, y), "it gives no name while it goes");
	CHECK(h.ui->take_spoken().find("mL") == std::string::npos);
	h.ui->zoom(h.x, h.y, 1.5f);
	h.frames(1);
	CHECK_MESSAGE(frames_of_bars(*h.ui) == 0, "the view moved: the kept pair is gone at once, not standing at the old place");
}

namespace {
// (Stage 1757) the strongest alpha of the target's words ("N mL after", "N mL left", "all"): the design keeps them whole; -1 none drawn
int words_alpha(lab::Ui &ui) {
	int top = -1;
	const lab::DrawList &d = ui.draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type != lab::DrawCommand::Text) {
			continue;
		}
		const std::string t = d.text.c_str() + c.first;
		if (t.find("mL after") != std::string::npos || t.find("mL left") != std::string::npos || t == "all") {
			top = std::max(top, static_cast<int>(c.color & 0xffu));
		}
	}
	return top;
}
} // namespace

TEST_CASE("bars by nearness: the faint pair's own words (\"all\") stay whole (alpha 255); the aimed words are held in test_ui.cpp's bar_writing (Stage 1757)") {
	Held h;
	const Cols c = cols_of(h);
	h.ui->pointer(c.layers, h.y, false);
	h.frames(30);
	CHECK_MESSAGE(words_alpha(*h.ui) >= 253, "the faint pair's words: ", words_alpha(*h.ui));
}

TEST_CASE("bars by nearness: the press keeps the faint pair's side: from the layers' column with the pointer up to 5 px short of the centre line, the layers' column stays nearest (Stage 1757)") {
	Held h;
	const Cols c = cols_of(h);
	h.ui->pointer(c.layers, h.y, false);
	h.frames(30);
	const float centre = 0.5f * (c.mL + c.layers);
	h.ui->pointer(centre - 3.0f, h.y, false); // (inside the play: the layers' column keeps it)
	h.frames(30);
	Four f = four(*h.ui);
	REQUIRE_MESSAGE(f.a[0][1] > f.a[0][0], "before the press the layers' column is nearest: ", f.a[0][1], " ", f.a[0][0]);
	h.ui->pointer(centre - 3.0f, h.y, true);
	h.frames(30);
	f = four(*h.ui);
	const int np = 0;
	CHECK_MESSAGE(near_to(f.a[np][1], 1.0f), "pressed: the layers' column stays whole: ", f.a[np][1]);
	CHECK_MESSAGE(near_to(f.a[np][0], 0.5f), "the mL column half: ", f.a[np][0]);
}

TEST_CASE("bars by nearness: pressed, then low on the bench under the press line, the target's pair is the nearest (Stage 1757)") {
	Held h;
	const Cols c = cols_of(h);
	h.ui->pointer(c.mL, h.y, false);
	h.frames(30);
	h.ui->pointer(c.mL, h.y, true); // (the press keeps the faint pair's side: the source pair)
	h.frames(20);
	h.ui->pointer(c.mL, c.mid + 60.0f, true); // (then low on the bench, pressed: the aim's rule makes the target's pair the nearest)
	int peak = -1, source_then = -1; // (the pour begins as the vessel comes down: all four go to a quarter; before it the target's pair is the nearest)
	for (int k = 0; k < 40; ++k) {
		const Four g = four(*h.ui);
		if (g.a[1][0] > peak) {
			peak = g.a[1][0];
			source_then = g.a[0][0];
		}
		h.frames(1);
	}
	REQUIRE_MESSAGE(peak >= 0, "the target's pair stands after the press: ", peak);
	CHECK_MESSAGE(peak >= 240, "the target's mL column rises to whole as its pair becomes the nearest: ", peak);
	CHECK_MESSAGE(source_then <= 180, "while the source's own column has gone down towards half: ", source_then);
}

TEST_CASE("bars by nearness: the faint pair going out with nothing in the hand keeps its veil, no step over 5 % (Stage 1757)") {
	Held h;
	const Cols c = cols_of(h);
	h.ui->pointer(c.mL, h.y, false);
	h.frames(30);
	Steps s;
	s.read(*h.ui);
	h.ui->key(lab::Ui::KeyEscape); // (the first shuts the chips: the vessel is still in hand)
	h.frames(1);
	s.read(*h.ui);
	h.ui->key(lab::Ui::KeyEscape); // (the second puts the vessel down: the pair eases out as it stood, nothing in the hand)
	h.frames(1);
	s.read(*h.ui);
	CHECK_MESSAGE(s.prev.a[0][0] > 0, "the pair still stands the frame after the vessel is put down: ", s.prev.a[0][0]);
	for (int k = 0; k < 40; ++k) {
		h.frames(1);
		s.read(*h.ui);
	}
	CHECK_MESSAGE(s.worst <= 13, "the strongest step of a bar's alpha in a frame: ", s.worst, " of 255: ", s.trace);
}

TEST_CASE("bars by nearness: a pointer across the centre line and pressed with no frame between: the column it stands on is the nearest (Stage 1757)") {
	Held h;
	const Cols c = cols_of(h);
	h.ui->pointer(c.layers, h.y, false);
	h.frames(30); // (the faint pair's side, last painted: the layers' column)
	h.ui->pointer(c.mL, h.y, false); // (across the centre line and pressed with no frame between: the side is the pointer's own)
	h.ui->pointer(c.mL, h.y, true);
	h.frames(30);
	const Four f = four(*h.ui);
	CHECK_MESSAGE(f.a[0][0] > f.a[0][1], "the mL column is the nearest after a press on it: ", f.a[0][0], " ", f.a[0][1]);
}

TEST_CASE("bars by nearness: pressed again low on the bench, no faint pair under the press, begins on the target's pair (Stage 1757)") {
	Held h;
	const Cols c = cols_of(h);
	h.ui->pointer(c.mL, h.y, false);
	h.frames(20);
	h.ui->pointer(c.mL, h.y, true);
	h.frames(30);
	h.ui->pointer(c.mL, h.y, false); // (let go: the pair goes, none faint under the next press)
	h.frames(2);
	h.ui->pointer(c.mL, c.mid + 60.0f, true); // (pressed again low: the aim's rule reads the pointer's height)
	int peak = -1;
	for (int k = 0; k < 40; ++k) {
		peak = std::max(peak, four(*h.ui).a[1][0]);
		h.frames(1);
	}
	CHECK_MESSAGE(peak >= 240, "the target's mL column becomes the nearest, whole: ", peak);
}

TEST_CASE("bars by nearness: a new faint pair after a pour on the layers' column begins on the mL side, a press within 5 px of the centre line is on it (Stage 1757)") {
	Held h;
	const Cols c = cols_of(h);
	h.ui->pointer(c.layers, h.y, false);
	h.frames(20);
	h.ui->pointer(c.layers, h.y, true);
	h.frames(30);
	h.ui->pointer(c.layers, h.y, false); // (let go: the side the pour had was the layers')
	h.frames(60);
	const float centre = 0.5f * (c.mL + c.layers);
	h.ui->pointer(centre - 2.0f, h.y, false); // (rests again within the play: no side is kept from the last pour)
	h.frames(40);
	h.ui->pointer(centre - 2.0f, h.y, true);
	h.frames(30);
	const Four f = four(*h.ui);
	CHECK_MESSAGE(f.a[0][0] > f.a[0][1], "the mL column is the nearest: ", f.a[0][0], " ", f.a[0][1]);
}

TEST_CASE("bars by nearness: pressed again while the last pair goes, the target's words rise from the old level too, no step over 5 % (Stage 1757)") {
	Held h;
	const Cols c = cols_of(h);
	h.ui->pointer(c.mL, h.y, false);
	h.frames(20);
	h.ui->pointer(c.mL, h.y, true);
	h.frames(30);
	h.ui->pointer(c.mL, h.y, false); // (let go)
	h.frames(8);
	int was = words_alpha(*h.ui), worst = 0;
	h.ui->pointer(c.mL, h.y, true); // (pressed again)
	for (int k = 0; k < 40; ++k) {
		h.frames(1);
		const int now = words_alpha(*h.ui);
		if (was >= 0 && now >= 0) {
			worst = std::max(worst, std::abs(now - was));
		}
		was = now;
	}
	CHECK_MESSAGE(worst <= 13, "the words' alpha moved by ", worst, " of 255 in one frame");
}
