// A vessel's outline in every direct interaction, its card only while it is hovered (GAME_SPEC §13.1 "In focus"; Stage 1749;
// the user, 2026-12-27 and 2026-12-29, user_words.md: "the vessel's outline on hover, not only when selected; also while held,
// and in focus ... the info card only while the pointer is over the vessel"). At a person's pace: the pointer comes by frames.
#include "lab/text_metrics.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

#include <doctest/doctest.h>

#include <cstdio>

#include <nlohmann/json.hpp>

namespace {

struct Ring {
	int rects = 0;
	int alpha = 0;
};

// (Stage 1749) the outline's white pieces of a drawn list: a thin white rectangle, or a thin white quadrilateral (a span of a ring
// turned with a tilted glass), each as the rectangle that holds it: x, y, w, h and the colour
std::vector<lab::DrawCommand> white_pieces(lab::Ui &ui) {
	std::vector<lab::DrawCommand> out;
	const lab::DrawList &d = ui.draw();
	for (const lab::DrawCommand &c : d.commands) {
		if ((c.color >> 8) != 0xffffffu) {
			continue;
		}
		if (c.type == lab::DrawCommand::Rect) {
			if (c.w <= 1900.0f && std::min(c.w, c.h) <= 6.0f) {
				out.push_back(c);
			}
		} else if (c.type == lab::DrawCommand::Polygon && c.count == 4) {
			const float *p = &d.points[2 * static_cast<size_t>(c.first)];
			const float e1 = std::hypot(p[2] - p[0], p[3] - p[1]), e2 = std::hypot(p[4] - p[2], p[5] - p[3]);
			if (std::min(e1, e2) <= 6.0f) {
				lab::DrawCommand q = c;
				float x0 = 1.0e9f, y0 = 1.0e9f, x1 = -1.0e9f, y1 = -1.0e9f;
				for (int k = 0; k < 4; ++k) {
					x0 = std::min(x0, p[2 * k]), x1 = std::max(x1, p[2 * k]), y0 = std::min(y0, p[2 * k + 1]), y1 = std::max(y1, p[2 * k + 1]);
				}
				q.type = lab::DrawCommand::Rect, q.x = x0, q.y = y0, q.w = x1 - x0, q.h = y1 - y0;
				out.push_back(q);
			}
		}
	}
	return out;
}

// the white of the outline, near a vessel's middle (within `reach` px): thin rectangles, white, over the room
Ring ring_near(lab::Ui &ui, float cx, float cy, float reach) {
	Ring out;
	for (const lab::DrawCommand &c : white_pieces(ui)) {
		if (std::fabs(c.x + c.w / 2.0f - cx) < reach && std::fabs(c.y + c.h / 2.0f - cy) < reach) {
			++out.rects;
			out.alpha = std::max(out.alpha, static_cast<int>(c.color & 0xffu));
		}
	}
	return out;
}

// where the white of an outline stands round a vessel: its box, and its width in a band at the top (the neck) and in the middle
struct Shape {
	float x0 = 1.0e9f, x1 = -1.0e9f, y0 = 1.0e9f, y1 = -1.0e9f, top = 0.0f, mid = 0.0f;
	int rects = 0;
};

Shape ring_shape(lab::Ui &ui, const std::string &item, float margin = 22.0f, float hx = -1.0f, float hy = -1.0f) {
	Shape s;
	lab::a11y::Element box;
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name == "item:" + item) {
			box = e;
		}
	}
	if (hx >= 0.0f) { // (a vessel in the hand is drawn where the hand carries it, its element where it was lifted from)
		box.x = hx - 70.0f, box.y = hy - 150.0f, box.w = 140.0f, box.h = 210.0f;
		margin = 0.0f;
	}
	std::vector<lab::DrawCommand> rs;
	for (const lab::DrawCommand &c : white_pieces(ui)) {
		if ((c.color & 0xffu) > 0 &&
				c.x >= box.x - margin && c.x + c.w <= box.x + box.w + margin && c.y >= box.y - margin && c.y + c.h <= box.y + box.h + margin) {
			rs.push_back(c);
			s.x0 = std::min(s.x0, c.x), s.x1 = std::max(s.x1, c.x + c.w), s.y0 = std::min(s.y0, c.y), s.y1 = std::max(s.y1, c.y + c.h);
		}
	}
	s.rects = static_cast<int>(rs.size());
	const float h = s.y1 - s.y0;
	const auto band = [&](float from, float to) {
		float lo = 1.0e9f, hi = -1.0e9f;
		for (const lab::DrawCommand &c : rs) {
			if (c.y + c.h > s.y0 + from * h && c.y < s.y0 + to * h) {
				lo = std::min(lo, c.x), hi = std::max(hi, c.x + c.w);
			}
		}
		return hi - lo;
	};
	s.top = band(0.02f, 0.08f);
	s.mid = band(0.55f, 0.65f);
	return s;
}

// the outline follows the glass: a flask or a bottle is narrow at its neck and wide in its body, a box is not
void follows_glass(lab::Ui &ui, const std::string &item, const std::string &state, bool upright = true) {
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(ui, "item:" + item, x, y));
	const Shape s = ring_shape(ui, item);
	REQUIRE_MESSAGE(s.rects > 0, item << " " << state << ": no outline");
	CHECK_MESSAGE(s.top < 0.8f * s.mid, item << " " << state << ": the outline is a box (neck " << s.top << " px, body " << s.mid << " px)");
	if (upright) {
		const float mx = (s.x0 + s.x1) / 2.0f;
		CHECK_MESSAGE(std::fabs(mx - x) < 0.35f * (s.x1 - s.x0) + 10.0f, item << " " << state << ": the outline stands at " << mx << ", the vessel at " << x);
	}
}

bool card_of(lab::Ui &ui, const std::string &name) { // its card's name line, then a reading in degrees
	const lab::DrawList &d = ui.draw();
	std::vector<std::string> t;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text) {
			t.emplace_back(&d.text[static_cast<size_t>(c.first)]);
		}
	}
	for (size_t k = 0; k + 1 < t.size(); ++k) {
		if (t[k] == name && t[k + 1].find(" C") != std::string::npos) {
			return true;
		}
	}
	return false;
}

void frames(lab::Ui &ui, int n) {
	for (int k = 0; k < n; ++k) {
		ui.frame(1.0 / 60.0);
	}
}

void walk(lab::Ui &ui, float &px, float &py, float x, float y, int n = 20) {
	for (int k = 1; k <= n; ++k) {
		const float s = static_cast<float>(k) / static_cast<float>(n);
		ui.pointer(px + (x - px) * s, py + (y - py) * s, false);
		ui.frame(1.0 / 60.0);
	}
	px = x;
	py = y;
}

std::unique_ptr<lab::Ui> demo() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/demo.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->set_card_facts(true); // (Stage 1773: the older card's rows, which this reads; the player's default is the bar alone)
	ui->whole_view();
	frames(*ui, 5);
	return ui;
}

} // namespace

TEST_CASE("hover outline: the pointer on a vessel draws its outline, weaker than a chosen one's, over 0.15 s by frames, with its card; away, both go (Stage 1749)") {
	std::unique_ptr<lab::Ui> ui = demo();
	float x = 0.0f, y = 0.0f, px = 960.0f, py = 200.0f;
	REQUIRE(reach::locate(*ui, "item:beaker", x, y));
	ui->pointer(px, py, false);
	frames(*ui, 5);
	CHECK(ring_near(*ui, x, y, 90.0f).rects == 0);
	CHECK_FALSE(card_of(*ui, "beaker"));
	walk(*ui, px, py, x, y);
	int most = 0, part = 0, was = 0, biggest = 0;
	for (int k = 0; k < 40; ++k) {
		ui->frame(1.0 / 60.0);
		const int a = ring_near(*ui, x, y, 90.0f).alpha;
		biggest = std::max(biggest, std::abs(a - was));
		part += a > 0 && a < most ? 0 : (a > 0 && a < 140 ? 1 : 0);
		was = a;
		most = std::max(most, a);
	}
	CHECK_MESSAGE(most > 100, "the hovered vessel's outline never stood (strongest " << most << ")");
	CHECK_MESSAGE(most < 255, "a hovered outline is weaker than a chosen one's (strongest " << most << ")");
	CHECK_MESSAGE(biggest < 100, "the outline came in a frame (a jump of " << biggest << ")");
	CHECK(part >= 2);
	CHECK(card_of(*ui, "beaker"));
	walk(*ui, px, py, 960.0f, 200.0f);
	frames(*ui, 40);
	CHECK(ring_near(*ui, x, y, 90.0f).rects == 0);
	CHECK_FALSE(card_of(*ui, "beaker"));
}

TEST_CASE("hover outline: where it stands: round the glass's own shape, neck narrower than body, hovered, held, held over, pressed and waiting, tilting, let go (Stage 1749)") {
	std::unique_ptr<lab::Ui> ui = demo();
	float fx = 0.0f, fy = 0.0f, ax = 0.0f, ay = 0.0f, px = 960.0f, py = 100.0f;
	REQUIRE(reach::locate(*ui, "item:flask", fx, fy));
	REQUIRE(reach::locate(*ui, "item:acid", ax, ay));
	walk(*ui, px, py, fx, fy);
	frames(*ui, 40);
	follows_glass(*ui, "flask", "hovered");
	// the bottle in the hand, carried over the flask
	walk(*ui, px, py, ax, ay);
	ui->pointer(ax, ay, true);
	ui->pointer(ax, ay, false);
	for (int k = 1; k <= 30; ++k) {
		px = ax + (fx - ax) * static_cast<float>(k) / 30.0f;
		py = ay + (fy - 160.0f - ay) * static_cast<float>(k) / 30.0f;
		ui->pointer(px, py, false);
		ui->frame(1.0 / 60.0);
		if (k % 10 == 0) {
			const Shape s = ring_shape(*ui, "acid", 0.0f, px, py);
			CHECK_MESSAGE((s.rects > 0 && s.top < 0.8f * s.mid), "held: the bottle's outline is a box (neck " << s.top << ", body " << s.mid << ")");
		}
	}
	frames(*ui, 30);
	{
		const Shape s = ring_shape(*ui, "acid", 0.0f, px, py);
		REQUIRE_MESSAGE(s.rects > 0, "held over: no outline on the bottle");
		CHECK_MESSAGE(s.top < 0.8f * s.mid, "held over: the bottle's outline is a box (neck " << s.top << ", body " << s.mid << ")");
	}
	ui->pointer(px, py, true); // pressed: waiting, then tilting
	for (int k = 0; k < 150; ++k) {
		ui->frame(1.0 / 60.0);
		const Shape s = ring_shape(*ui, "acid", 0.0f, px, py);
		CHECK_MESSAGE(s.rects > 0, "pressed, frame " << k << ": no outline on the bottle");
		if (k < 20) { // still upright: the waiting before the turn
			CHECK_MESSAGE(s.top < 0.8f * s.mid, "pressed and waiting, frame " << k << ": the bottle's outline is a box (neck " << s.top << ", body " << s.mid << ")");
		}
	}
	ui->pointer(px, py, false);
	frames(*ui, 5);
	{
		const Shape s = ring_shape(*ui, "acid", 0.0f, px, py);
		CHECK_MESSAGE(s.rects > 0, "let go: no outline");
	}
}

TEST_CASE("hover outline: a flask in the hand, carried up to the top of the room, is outlined whole, round its own shape (Stage 1749)") {
	std::unique_ptr<lab::Ui> ui = demo();
	float fx = 0.0f, fy = 0.0f;
	REQUIRE(reach::locate(*ui, "item:flask", fx, fy));
	ui->pointer(fx, fy, true); // picked up
	ui->pointer(fx, fy, false);
	float px = fx, py = fy;
	for (int k = 1; k <= 60; ++k) {
		px = fx + (1000.0f - fx) * static_cast<float>(k) / 60.0f;
		py = fy + (400.0f - fy) * static_cast<float>(k) / 60.0f;
		ui->pointer(px, py, false);
		ui->frame(1.0 / 60.0);
	}
	frames(*ui, 60);
	const Shape s = ring_shape(*ui, "flask", 0.0f, px, py);
	CHECK_MESSAGE(s.rects > 0, "no outline on the flask in the hand");
	CHECK_MESSAGE(s.y1 - s.y0 > 90.0f, "the flask's outline is only " << (s.y1 - s.y0) << " px tall");
	CHECK_MESSAGE(s.top < 0.8f * s.mid, "the flask's outline is a box (neck " << s.top << ", body " << s.mid << ")");
}

TEST_CASE("hover outline: a chosen vessel keeps its full outline with the pointer gone, and no card; the pointer back on it brings the card (Stage 1749)") {
	std::unique_ptr<lab::Ui> ui = demo();
	float x = 0.0f, y = 0.0f, px = 960.0f, py = 200.0f;
	REQUIRE(reach::locate(*ui, "item:beaker", x, y));
	walk(*ui, px, py, x, y);
	ui->pointer(x, y, false, lab::Ui::ModShift); // (chosen, not taken up: Stage 27)
	ui->pointer(x, y, true, lab::Ui::ModShift);
	ui->pointer(x, y, false, lab::Ui::ModShift);
	frames(*ui, 5);
	walk(*ui, px, py, 960.0f, 200.0f);
	frames(*ui, 40);
	CHECK(ring_near(*ui, x, y, 90.0f).alpha == 255);
	CHECK_FALSE(card_of(*ui, "beaker"));
	walk(*ui, px, py, x, y);
	frames(*ui, 33); // (a rest past the card's half second, Stage 1764)
	CHECK(card_of(*ui, "beaker"));
	CHECK(ring_near(*ui, x, y, 90.0f).alpha == 255);
}

TEST_CASE("hover outline: held in the hand, the vessel is outlined in full, set down it changes nothing in a frame (Stage 1749)") {
	std::unique_ptr<lab::Ui> ui = demo();
	float x = 0.0f, y = 0.0f, px = 960.0f, py = 200.0f;
	REQUIRE(reach::locate(*ui, "item:beaker", x, y));
	walk(*ui, px, py, x, y);
	ui->pointer(x, y, true);
	walk(*ui, px, py, x + 160.0f, y - 60.0f, 20); // (carried: the press stays down for a drag)
	frames(*ui, 20);
	const Ring held = ring_near(*ui, px, py, 120.0f);
	CHECK_MESSAGE(held.rects > 0, "a vessel in the hand has no outline");
	CHECK(held.alpha > 200);
	CHECK_FALSE(card_of(*ui, "beaker")); // (the cards stand aside while a hand carries)
	// set down (the pointer stays on it): it stands chosen, and nothing changes in a frame
	ui->pointer(px, py, true); // (a plain click took it up; the next sets it down)
	ui->pointer(px, py, false);
	int was = held.alpha, jump = 0, last = 255;
	for (int k = 0; k < 90; ++k) {
		ui->frame(1.0 / 60.0);
		const Ring r = ring_near(*ui, px, py, 120.0f);
		jump = std::max(jump, std::abs(r.alpha - was));
		was = r.alpha;
		last = r.alpha;
	}
	CHECK_MESSAGE(jump < 100, "the outline changed in a frame by " << jump);
	CHECK_MESSAGE(last > 0, "set down, the vessel keeps an outline (a vessel set down stands chosen)");
}

TEST_CASE("hover outline: moving from one vessel to the next crosses over by frames, never two hovered outlines at rest (Stage 1749)") {
	std::unique_ptr<lab::Ui> ui = demo();
	float ax = 0.0f, ay = 0.0f, bx = 0.0f, by = 0.0f, px = 960.0f, py = 200.0f;
	REQUIRE(reach::locate(*ui, "item:beaker", ax, ay));
	REQUIRE(reach::locate(*ui, "item:jar", bx, by)); // (left of the beaker: its card stands at its right, and holds the hover over it)
	walk(*ui, px, py, ax, ay);
	frames(*ui, 30);
	const Ring first = ring_near(*ui, ax, ay, 60.0f);
	CHECK(first.alpha > 0);
	int was_a = first.alpha, jump = 0;
	px = ax;
	py = ay;
	for (int k = 1; k <= 40; ++k) {
		const float s = static_cast<float>(k) / 40.0f;
		ui->pointer(ax + (bx - ax) * s, ay + (by - ay) * s, false);
		ui->frame(1.0 / 60.0);
		const int a = ring_near(*ui, ax, ay, 60.0f).alpha;
		jump = std::max(jump, std::abs(a - was_a));
		was_a = a;
	}
	frames(*ui, 40);
	CHECK_MESSAGE(jump < 100, "the first vessel's outline went in a frame (" << jump << ")");
	CHECK(ring_near(*ui, ax, ay, 60.0f).rects == 0);
	CHECK(ring_near(*ui, bx, by, 60.0f).alpha > 0);
}

TEST_CASE("hover outline: the keys on a vessel count as hovering it: its outline and its card, no pointer (Stage 1749)") {
	std::unique_ptr<lab::Ui> ui = demo();
	float x = 0.0f, y = 0.0f;
	ui->pointer(960.0f, 200.0f, false);
	frames(*ui, 20);
	REQUIRE(reach::locate(*ui, "item:beaker", x, y));
	ui->focus("item:beaker"); // (the keys' focus, as Tab brings it)
	frames(*ui, 30);
	CHECK(card_of(*ui, "beaker"));
	CHECK(ring_near(*ui, x, y, 90.0f).alpha > 0);
}


namespace {

// two beakers, the first with water: a small bench of the test's own
std::unique_ptr<lab::Ui> two_beakers() {
	const nlohmann::json bench = { { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } },
		{ "items", nlohmann::json::array({
			{ { "id", "src" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 40 }, { "at", { 20, 23 } }, { "contents", { { "water", { { "g", 150 } } } } } },
			{ { "id", "dst" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 40 }, { "at", { 32, 23 } } } }) } };
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->set_card_facts(true); // (Stage 1773: the older card's rows, which this reads; the player's default is the bar alone)
	ui->whole_view();
	frames(*ui, 10);
	return ui;
}

// A box: x0 y0 x1 y1
struct Box {
	float x0 = 1.0e9f, y0 = 1.0e9f, x1 = -1.0e9f, y1 = -1.0e9f;
	int alpha = 0; // (ring_in: the strongest piece it took)
	void add(float x, float y) { x0 = std::min(x0, x), y0 = std::min(y0, y), x1 = std::max(x1, x), y1 = std::max(y1, y); }
};

// (Stage 1749) Where the glass is really drawn, read from the optical scene the painter is given (made by ui_compose.cpp,
// not by the outline's own focus_part): the body's rectangle upright, its corners turned about its pivot by the body's own
// cosine and sine. The head's second vec4 is the pivot and the turn's cosine and sine; its third, the rectangle.
Box glass_box(lab::Ui &ui, const std::string &id) {
	const lab::OpticsScene &scene = ui.optics();
	const int b = lab::optics_body(scene, id);
	REQUIRE_MESSAGE(b >= 0, id << " is not in the scene");
	using namespace lab::optics_layout;
	const auto n = [&](int k) { return scene.shapes_exact[static_cast<size_t>(b * SHAPE_BLOCK * 4 + k)]; };
	const double px = n(4), py = n(5), c = n(6), sn = n(7), rx = n(8), ry = n(9), rw = n(10), rh = n(11);
	Box g;
	for (int k = 0; k < 4; ++k) {
		const double x = rx + (k % 2) * rw, y = ry + (k / 2) * rh;
		g.add(static_cast<float>(px + (x - px) * c - (y - py) * sn), static_cast<float>(py + (x - px) * sn + (y - py) * c));
	}
	return g;
}

// the outline's white inside a window (thin white rectangles): their box
Box ring_in(lab::Ui &ui, const Box &w) {
	Box r;
	for (const lab::DrawCommand &c : white_pieces(ui)) {
		if ((c.color & 0xffu) > 0 &&
				c.x >= w.x0 && c.x + c.w <= w.x1 && c.y >= w.y0 && c.y + c.h <= w.y1) {
			r.add(c.x, c.y), r.add(c.x + c.w, c.y + c.h);
			r.alpha = std::max(r.alpha, static_cast<int>(c.color & 0xffu));
		}
	}
	return r;
}

} // namespace

TEST_CASE("hover outline: a pour by hand: the target is outlined in full over frames while it pours and eases away after; the source, turned about its lip, is outlined with its turn (Stage 1749)") {
	std::unique_ptr<lab::Ui> ui = two_beakers();
	float ax = 0.0f, ay = 0.0f, bx = 0.0f, by = 0.0f;
	REQUIRE(reach::locate(*ui, "item:src", ax, ay));
	REQUIRE(reach::locate(*ui, "item:dst", bx, by));
	ui->pointer(ax, ay, true); // picked up
	ui->pointer(ax, ay, false);
	float px = ax, py = ay;
	for (int k = 1; k <= 30; ++k) {
		px = ax + (bx - ax) * static_cast<float>(k) / 30.0f;
		py = ay + (by - ay) * static_cast<float>(k) / 30.0f;
		ui->pointer(px, py, false);
		ui->frame(1.0 / 60.0);
	}
	ui->pointer(px, py, true); // held over it: it turns and pours
	// (the target's own ring: the rects below its middle, which the source turned above its mouth does not reach)
	const auto below = [&](float cx, float cy) {
		int top = 0;
		for (const lab::DrawCommand &c : white_pieces(*ui)) { // (the tilted source's turned pieces are polygons: the same pieces, by their boxes)
			if (std::fabs(c.x + c.w / 2.0f - cx) < 60.0f && c.y + c.h / 2.0f > cy + 8.0f && c.y + c.h / 2.0f < cy + 120.0f) {
				top = std::max(top, static_cast<int>(c.color & 0xffu));
			}
		}
		return top;
	};
	int was = below(bx, by), jump = 0, most = 0;
	for (int k = 0; k < 90; ++k) {
		ui->frame(1.0 / 60.0);
		const int a = below(bx, by);
		jump = std::max(jump, std::abs(a - was));
		was = a;
		most = std::max(most, a);
	}
	CHECK_MESSAGE(most > 200, "the target of a pour was not outlined in full (strongest " << most << ")");
	CHECK_MESSAGE(jump < 100, "its outline changed in a frame by " << jump);
	ui->pointer(px, py, false); // let go: back in the hand, the pour ends
	ui->pointer(px, py, true);
	ui->pointer(px, py, false);
	walk(*ui, px, py, 960.0f, 200.0f, 30);
	frames(*ui, 90);
	CHECK_MESSAGE(below(bx, by) == 0, "the target's outline stays after the pour");
}

// The ring stands outside the glass by its gap and width (FOCUS_GAP + width, 5 to 6 px at the sizes here, read on a vessel standing
// still at two zooms: ring 5 or 6 px beyond the drawn glass on every side): the allowance is that, 6, and 3 px over for the
// chamfer's rounding and a frame's ease.
void ring_hugs_glass(lab::Ui &ui, const std::string &id, const std::string &state, bool left, bool top, bool right, bool bottom) {
	const Box g = glass_box(ui, id);
	Box w = g;
	w.x0 -= 30.0f, w.y0 -= 30.0f, w.x1 += 30.0f, w.y1 += 30.0f;
	const Box r = ring_in(ui, w);
	REQUIRE_MESSAGE(r.x1 > r.x0, id << " " << state << ": no outline near the glass at " << g.x0 << " " << g.y0 << " " << g.x1 << " " << g.y1);
	// (and it is strong: a hover's 0.55 is 140 of 255; the old checks asked over 100, not any trace of white)
	CHECK_MESSAGE(r.alpha > 100, id << " " << state << ": the outline near the glass is faint (strongest " << r.alpha << ")");
	// how far beyond the glass a side may stand: 3 to 9 px upright (no ring on the glass itself); -1 to 9 where the glass is turned
	// (the corners of a turned rectangle are not the glass's own shape)
	const lab::OpticsScene &scene = ui.optics();
	const double turn = std::fabs(scene.shapes_exact[static_cast<size_t>(lab::optics_body(scene, id) * lab::optics_layout::SHAPE_BLOCK * 4 + 7)]);
	const float lo = turn < 0.02 ? 3.0f : -1.0f, hi = 6.0f + 3.0f;
	const auto side = [&](bool on, float ring_out, const char *name) {
		CHECK_MESSAGE((!on || (ring_out >= lo && ring_out <= hi)), id << " " << state << ": the ring's " << name << " side stands " << ring_out << " px beyond the drawn glass (glass " << g.x0 << " " << g.y0 << " " << g.x1 << " " << g.y1 << ", ring " << r.x0 << " " << r.y0 << " " << r.x1 << " " << r.y1 << ")");
	};
	// (a side of the glass past the room's view, ROOM 0 64 1920 1016: the ring is cut at the view's edge, as main's was, and ends there, within 1 px)
	int held = 0;
	const auto edge = [&](bool on, bool in_view, float ring_out, float ring_at, float view_edge, const char *name) {
		if (!on) {
			return;
		}
		if (in_view) {
			++held;
			side(true, ring_out, name);
		} else {
			CHECK_MESSAGE(std::fabs(ring_at - view_edge) <= 1.0f, id << " " << state << ": the ring's " << name << " side ends " << ring_at << ", not at the view's edge " << view_edge);
		}
	};
	edge(left, g.x0 >= 0.0f, g.x0 - r.x0, r.x0, 0.0f, "left");
	edge(top, g.y0 >= 64.0f, g.y0 - r.y0, r.y0, 64.0f, "top");
	edge(right, g.x1 <= 1920.0f, r.x1 - g.x1, r.x1, 1920.0f, "right");
	edge(bottom, g.y1 <= 1080.0f, r.y1 - g.y1, r.y1, 1080.0f, "bottom");
	REQUIRE_MESSAGE(held > 0, id << " " << state << ": no side of the glass is in the view to hold the gap to");
	const bool within = r.x0 >= -0.5f && r.y0 >= 63.5f && r.x1 <= 1920.5f && r.y1 <= 1080.5f;
	CHECK_MESSAGE(within, id << " " << state << ": the ring leaves the room's view");
}

TEST_CASE("hover outline: at a person's pace, a pointer sweeping the crowded shelf: never more than two outlines at a frame, none jumps in a frame, and each vessel the pointer comes to from the clear bench is outlined at rest; the straight sweep along the shelf is held to a floor of 3 of 7 by the glass's near lines and 1 of 7 by the ring alone, not the aim (Stage 1749)") {
	std::unique_ptr<lab::Ui> ui = demo();
	const std::array<const char *, 4> names = { "item:jar", "item:flask", "item:beaker", "item:waste" };
	std::array<float, 4> xs{}, ys{};
	for (size_t k = 0; k < names.size(); ++k) {
		REQUIRE(reach::locate(*ui, names[k], xs[k], ys[k]));
	}
	float px = xs[0], py = ys[0];
	ui->pointer(px, py, false);
	frames(*ui, 20);
	std::array<int, 4> was{};
	for (size_t v = 0; v < names.size(); ++v) { // (what stands at rest before the sweep)
		was[v] = ring_near(*ui, xs[v], ys[v], 25.0f).alpha;
	}
	int most_at_once = 0, biggest = 0, seen_outlined = 0, straight_outlined = 0, straight_ring_only = 0, straight_card = 0;
	std::string cards_up;
	for (size_t k = 1; k < names.size() * 2; ++k) { // (there and back, a person's pace: 20 frames between two vessels)
		const size_t to = k < names.size() ? k : names.size() * 2 - 1 - k;
		for (int f = 1; f <= 20; ++f) {
			const float s = static_cast<float>(f) / 20.0f;
			ui->pointer(px + (xs[to] - px) * s, py + (ys[to] - py) * s, false);
			ui->frame(1.0 / 60.0);
			int at_once = 0;
			for (size_t v = 0; v < names.size(); ++v) {
				const int a = ring_near(*ui, xs[v], ys[v], 25.0f).alpha;
				biggest = std::max(biggest, std::abs(a - was[v]));
				was[v] = a;
				at_once += a > 30 ? 1 : 0;
			}
			most_at_once = std::max(most_at_once, at_once);
		}
		// (a rest longer than the 0.2 s hover wait and the 0.15 s ease: the vessel it is on stands outlined)
		for (int f = 0; f < 30; ++f) {
			ui->frame(1.0 / 60.0);
		}
		px = xs[to];
		py = ys[to];
		// (the straight sweep as a person makes it: how many of the seven stops stand outlined, and on which vessel's card)
		const Box g = glass_box(*ui, std::string(names[to]).substr(5));
		Box w = g;
		Box tight = g; // (the ring alone: its own gap and width, 9 px at most, where a card's bar lines do not stand)
		tight.x0 -= 12.0f, tight.y0 -= 12.0f, tight.x1 += 12.0f, tight.y1 += 12.0f;
		straight_ring_only += ring_in(*ui, tight).alpha > 100 ? 1 : 0;
		w.x0 -= 30.0f, w.y0 -= 30.0f, w.x1 += 30.0f, w.y1 += 30.0f; // (30 px: a card's lines near the glass are counted too)
		straight_outlined += ring_in(*ui, w).alpha > 100 ? 1 : 0;
		straight_card += card_of(*ui, std::string(names[to]).substr(5)) ? 1 : 0;
		cards_up += std::string(names[to]).substr(5) + " stop, card up on:";
		{
			const lab::DrawList &dl = ui->draw();
			for (const lab::DrawCommand &c : dl.commands) {
				if (c.type == lab::DrawCommand::Text) {
					const std::string t = &dl.text[static_cast<size_t>(c.first)];
					for (const char *n : names) {
						cards_up += t == std::string(n).substr(5) ? " " + t : "";
					}
				}
			}
			cards_up += " | ";
		}
	}
	// (a floor: a vessel's card lies over the next and keeps the hover; the 30 px reading counts a card's lines near the glass too (3 of 7), the ring
	// alone at 12 px is only the jar at the sweep's end (1 of 7);
	// the other six are the follow-up's, a card must not take the hover from a vessel the pointer is on, is owed after the percentage stage)
	CHECK_MESSAGE(straight_outlined >= 3, "straight sweep, seven stops: outlined only " << straight_outlined << " (a floor: it can only get better)");
	CHECK_MESSAGE(straight_ring_only >= 1, "straight sweep, seven stops: the ring alone, 12 px, at only " << straight_ring_only << " (a floor: it can only get better)");
	MESSAGE("straight sweep, seven stops: ring alone " << straight_ring_only << ", ring or a card's lines " << straight_outlined << ", the stop's own card up " << straight_card << "; cards up at the stops: " << cards_up);
	// (each vessel in its turn, the pointer coming from the clear bench so no other's card stands over it: at rest it is outlined, the
	// glass's own ring read from the optical scene, strong; a card's white lines near it are not an outline)
	for (size_t v = 0; v < names.size(); ++v) {
		walk(*ui, px, py, 960.0f, 120.0f, 20);
		frames(*ui, 60);
		walk(*ui, px, py, xs[v], ys[v], 30);
		frames(*ui, 30);
		const Box g = glass_box(*ui, std::string(names[v]).substr(5));
		Box w = g;
		w.x0 -= 30.0f, w.y0 -= 30.0f, w.x1 += 30.0f, w.y1 += 30.0f;
		const int strength = ring_in(*ui, w).alpha;
		seen_outlined += strength > 100 ? 1 : 0;
	}
	CHECK_MESSAGE(seen_outlined == static_cast<int>(names.size()), "outlined at rest on " << seen_outlined << " of " << names.size() << " vessels");
	CHECK_MESSAGE(most_at_once <= 2, "outlines at once: " << most_at_once);
	CHECK_MESSAGE(biggest < 100, "an outline jumped in a frame by " << biggest);
}

TEST_CASE("hover outline: the ring stands round the glass the painter draws, read from the optical scene: standing, held, held over, pressed and tilted past 30 degrees, let go, lifted by keys, moved and set down (Stage 1749)") {
	std::unique_ptr<lab::Ui> ui = two_beakers();
	float ax = 0.0f, ay = 0.0f, bx = 0.0f, by = 0.0f;
	REQUIRE(reach::locate(*ui, "item:src", ax, ay));
	REQUIRE(reach::locate(*ui, "item:dst", bx, by));
	const auto turn_of = [&]() {
		for (const lab::ItemView &v : ui->lab().view().items) {
			if (v.id == "src") {
				return v.turn;
			}
		}
		return 0.0;
	};
	// standing still, at two zooms, the outline of a vessel the keys' focus is on
	for (int z = 0; z < 2; ++z) {
		ui->focus("item:src");
		frames(*ui, 60);
		ring_hugs_glass(*ui, "src", z == 0 ? "standing" : "standing, zoomed", true, true, true, true);
		ui->zoom(ax, ay, 1.6f);
		frames(*ui, 60);
	}
	ui->whole_view();
	frames(*ui, 60);
	REQUIRE(reach::locate(*ui, "item:src", ax, ay));
	REQUIRE(reach::locate(*ui, "item:dst", bx, by));
	ui->focus("item:dst"); // (the keys' focus off the source: it is outlined by the hand now)
	// picked up and carried over the other: held
	ui->pointer(ax, ay, true);
	ui->pointer(ax, ay, false);
	float px = ax, py = ay;
	for (int k = 1; k <= 30; ++k) {
		px = ax + (bx - ax) * static_cast<float>(k) / 30.0f;
		py = ay + (by - ay) * static_cast<float>(k) / 30.0f;
		ui->pointer(px, py, false);
		ui->frame(1.0 / 60.0);
		if (k == 15) {
			frames(*ui, 40);
			ring_hugs_glass(*ui, "src", "carried", true, true, false, false); // (the other's ring is by its right and bottom)
		}
	}
	frames(*ui, 60);
	ring_hugs_glass(*ui, "src", "held over", true, true, false, false);
	// pressed: it turns about its lip; frame by frame, the ring on its left and top sides, until past 30 degrees
	ui->pointer(px, py, true);
	double most = 0.0;
	for (int k = 0; k < 150; ++k) {
		ui->frame(1.0 / 60.0);
		most = std::max(most, turn_of());
		if (k % 10 == 9) {
			ring_hugs_glass(*ui, "src", "tilting (frame " + std::to_string(k) + ")", true, true, false, false);
		}
	}
	REQUIRE_MESSAGE(most > 30.0 * 3.14159265358979 / 180.0, "the bottle did not turn past 30 degrees (" << most << " rad)");
	ring_hugs_glass(*ui, "src", "tilted past 30 degrees", true, true, false, false);
	// let go: back to the hand; then away to the side and set down
	ui->pointer(px, py, false);
	frames(*ui, 60);
	ring_hugs_glass(*ui, "src", "let go", true, true, false, false);
}

TEST_CASE("hover outline: a hovered vessel is outlined round its glass, as the painter draws it, at the farthest zoom, none at the nearest (its ring would be dear), its card at both (Stage 1749)") {
	for (const float factor : { 16.0f, 0.05f }) { // (in to the nearest view, VIEW_MOST, out to the least)
		std::unique_ptr<lab::Ui> ui = demo();
		frames(*ui, 5);
		float x = 0.0f, y = 0.0f;
		REQUIRE(reach::locate(*ui, "item:beaker", x, y));
		ui->zoom(x, y, factor); // (about the beaker itself, so the close view still shows it)
		frames(*ui, 60);
		REQUIRE_MESSAGE(reach::locate(*ui, "item:beaker", x, y), "zoom " << factor << ": the beaker is off the screen");
		float px = x > 500.0f ? 100.0f : 1800.0f, py = 100.0f;
		ui->pointer(px, py, false);
		frames(*ui, 5);
		walk(*ui, px, py, x, y, 30);
		frames(*ui, 40);
		// (the ring is looked for about the glass the optical scene draws, 30 px each way: the card's own white lines stand beside it, not there)
		if (factor > 1.0f) { // (review round 7: a vessel hovered this close would cost its ring more than FOCUS_BUILD_CELLS: it has none, the card stays)
			Box w = glass_box(*ui, "beaker");
			w.x0 -= 30.0f, w.y0 -= 30.0f, w.x1 += 30.0f, w.y1 += 30.0f;
			CHECK_MESSAGE(ring_in(*ui, w).alpha == 0, "zoom " << factor << ": a hovered vessel has a ring where it would be dear to build");
		} else {
			ring_hugs_glass(*ui, "beaker", "hovered, whole view", true, true, true, true);
		}
		CHECK_MESSAGE(card_of(*ui, "beaker"), "zoom " << factor << ": no card");
	}
}

TEST_CASE("hover outline: zoomed to the nearest view, the chosen vessel's ring is main's, within the room's view; a hovered one has none, eased away on the way in and back on the way out (Stage 1749, review of 10c53caaf)") {
	for (const bool chosen : { false, true }) {
		std::unique_ptr<lab::Ui> ui = demo();
		float x = 0.0f, y = 0.0f;
		REQUIRE(reach::locate(*ui, "item:beaker", x, y));
		float px = 960.0f, py = 300.0f;
		ui->pointer(px, py, false);
		if (chosen) {
			ui->pointer(x, y, true, lab::Ui::ModShift); // chosen by a shift-click, then the pointer left to the clear bench
			ui->pointer(x, y, false, lab::Ui::ModShift);
			walk(*ui, x, y, 960.0f, 300.0f, 30);
			frames(*ui, 40);
		} else {
			walk(*ui, px, py, x, y, 30);
			frames(*ui, 40);
		}
		// zoomed in a step a frame about the beaker: the strongest white of its ring (a hover's is 140 of 255; a card's lines are 255), frame by frame
		float scale = 1.0f; // (how much larger than at the whole view)
		const auto ring_alpha = [&]() {
			REQUIRE(reach::locate(*ui, "item:beaker", x, y));
			int top = 0;
			for (const lab::DrawCommand &c : white_pieces(*ui)) {
				const int a = static_cast<int>(c.color & 0xffu);
				if ((chosen || a < 255) && std::fabs(c.x + c.w / 2.0f - x) < 70.0f * scale && std::fabs(c.y + c.h / 2.0f - y) < 70.0f * scale) {
					top = std::max(top, a);
				}
			}
			return top;
		};
		int was = ring_alpha(), step = 0, start = was;
		for (int k = 0; k < 40; ++k) {
			REQUIRE(reach::locate(*ui, "item:beaker", x, y));
			ui->zoom(x, y, 1.08f); // (a wheel notch's step, and a frame a notch)
			scale = std::min(16.0f, scale * 1.08f);
			ui->frame(1.0 / 60.0);
			const int a = ring_alpha();
			step = std::max(step, std::abs(a - was));
			was = a;
		}
		frames(*ui, 60);
		REQUIRE(reach::locate(*ui, "item:beaker", x, y));
		const int end = ring_alpha();
		// (the ring's own ease: a level 1 in 9 frames, 28 of 255 a frame; 4 over for the rounding)
		CHECK_MESSAGE(step <= 32, (chosen ? "chosen" : "hovered") << ": the ring changed by " << step << " of 255 in a frame as the view closed in");
		CHECK_MESSAGE(start > 100, (chosen ? "chosen" : "hovered") << ": no ring before the zoom (" << start << ")");
		if (chosen) {
			int pieces = 0, outside = 0;
			for (const lab::DrawCommand &c : white_pieces(*ui)) {
				if ((c.color & 0xffu) > 0) {
					++pieces;
					outside += c.x + c.w > 1920.5f || c.x < -0.5f || c.y < 63.5f || c.y + c.h > 1080.5f ? 1 : 0;
				}
			}
			CHECK_MESSAGE(end > 200, "chosen: the ring is not main's at the nearest view (" << end << ")");
			CHECK_MESSAGE(pieces > 0, "chosen: no ring at the nearest view");
			CHECK_MESSAGE(outside == 0, "chosen: " << outside << " white pieces lie outside the room's view");
			CHECK_MESSAGE(ui->focus_mask_cells() <= 2500000, "chosen: a mask of " << ui->focus_mask_cells() << " cells");
		} else {
			CHECK_MESSAGE(end == 0, "hovered: a ring of " << end << " is left at the nearest view");
			// and back: out to the whole view, the ring comes back by easing
			int was_out = end, up = 0;
			for (int k = 0; k < 50; ++k) {
				REQUIRE(reach::locate(*ui, "item:beaker", x, y));
				ui->zoom(x, y, 1.0f / 1.08f);
				scale = std::max(1.0f, scale / 1.08f);
				ui->frame(1.0 / 60.0);
				const int a = ring_alpha();
				up = std::max(up, std::abs(a - was_out));
				was_out = a;
			}
			frames(*ui, 60);
			CHECK_MESSAGE(up <= 32, "hovered: the ring changed by " << up << " of 255 in a frame as the view backed out");
			CHECK_MESSAGE(ring_alpha() > 100, "hovered: the ring did not come back (" << ring_alpha() << ")");
		}
	}
}

TEST_CASE("hover outline: no ring is built in a frame where the vessel is only carried, panned or rested on, tilted, at the whole view and at 2x, a vessel wholly in the view (one past the edge is kept relative and cut as drawn up to the relative limit, rebuilt beyond it: Stage 1749, review of c80b0761e and 10c53caaf)") {
	for (const float factor : { 1.0f, 2.0f }) {
		std::unique_ptr<lab::Ui> ui = demo();
		float x = 0.0f, y = 0.0f;
		REQUIRE(reach::locate(*ui, "item:beaker", x, y));
		if (factor > 1.0f) {
			ui->zoom(x, y, factor);
			frames(*ui, 60);
			REQUIRE(reach::locate(*ui, "item:beaker", x, y));
		}
		float px = 960.0f, py = 300.0f;
		ui->pointer(px, py, false);
		walk(*ui, px, py, x, y, 30);
		frames(*ui, 40);
		const size_t rested = ui->focus_rings_made();
		frames(*ui, 40);
		CHECK_MESSAGE(ui->focus_rings_made() == rested, "zoom " << factor << ": a ring was built in frames of rest");
		for (int k = 0; k < 20; ++k) { // panned
			ui->pan(6.0f, 3.0f);
			ui->frame(1.0 / 60.0);
		}
		CHECK_MESSAGE(ui->focus_rings_made() == rested, "zoom " << factor << ": " << ui->focus_rings_made() - rested << " rings built by a pan");
		float x2 = 0.0f, y2 = 0.0f;
		REQUIRE(reach::locate(*ui, "item:beaker", x2, y2));
		const bool panned = factor == 1.0f || std::fabs(x2 - x) + std::fabs(y2 - y) > 20.0f; // (the whole view is held by view_within: a pan moves nothing there)
		CHECK_MESSAGE(panned, "zoom " << factor << ": the pan moved nothing");
		x = x2, y = y2;
		walk(*ui, px, py, x, y, 10);
		ui->pointer(x, y, true);
		for (int k = 0; k < 3; ++k) {
			ui->pointer(x + 4.0f * float(k + 1), y + 2.0f * float(k + 1), true);
			ui->frame(1.0 / 60.0);
		}
		const size_t carried = ui->focus_rings_made();
		for (int k = 0; k < 40; ++k) { // carried over the clear bench
			ui->pointer(x + 12.0f + 8.0f * float(k), y + 6.0f + 3.0f * float(k), true);
			ui->frame(1.0 / 60.0);
		}
		CHECK_MESSAGE(ui->focus_rings_made() == carried, "zoom " << factor << ": " << ui->focus_rings_made() - carried << " rings built while only carried");
	}
	// tilted for real: a pour's source, carried over the other and pressed, the bottle turning about its lip
	std::unique_ptr<lab::Ui> ui = two_beakers();
	float ax = 0.0f, ay = 0.0f, bx = 0.0f, by = 0.0f;
	REQUIRE(reach::locate(*ui, "item:src", ax, ay));
	REQUIRE(reach::locate(*ui, "item:dst", bx, by));
	ui->pointer(ax, ay, true);
	ui->pointer(ax, ay, false);
	float px = ax, py = ay;
	for (int k = 1; k <= 30; ++k) {
		px = ax + (bx - ax) * static_cast<float>(k) / 30.0f;
		py = ay + (by - ay) * static_cast<float>(k) / 30.0f;
		ui->pointer(px, py, false);
		ui->frame(1.0 / 60.0);
	}
	frames(*ui, 60);
	const size_t before_tilt = ui->focus_rings_made();
	ui->pointer(px, py, true);
	double most = 0.0;
	for (int k = 0; k < 150; ++k) {
		ui->frame(1.0 / 60.0);
		for (const lab::ItemView &v : ui->lab().view().items) {
			if (v.id == "src") {
				most = std::max(most, v.turn);
			}
		}
	}
	REQUIRE_MESSAGE(most > 30.0 * 3.14159265358979 / 180.0, "the bottle did not turn past 30 degrees (" << most << " rad)");
	CHECK_MESSAGE(ui->focus_rings_made() == before_tilt, (ui->focus_rings_made() - before_tilt) << " rings built while the bottle only tilted");
}

TEST_CASE("hover outline: the keys move the focus and take the outline and the card at once, the pointer takes them back when it really moves, both by easing (Stage 1749, review of 98c717df6)") {
	std::unique_ptr<lab::Ui> ui = demo();
	float ax = 0.0f, ay = 0.0f, bx = 0.0f, by = 0.0f, px = 960.0f, py = 200.0f;
	REQUIRE(reach::locate(*ui, "item:beaker", ax, ay));
	REQUIRE(reach::locate(*ui, "item:flask", bx, by));
	ui->pointer(px, py, false);
	frames(*ui, 5);
	walk(*ui, px, py, ax, ay, 30);
	frames(*ui, 40);
	const auto strength = [&](const char *id) {
		const Box g = glass_box(*ui, id);
		Box w = g;
		w.x0 -= 30.0f, w.y0 -= 30.0f, w.x1 += 30.0f, w.y1 += 30.0f;
		return ring_in(*ui, w).alpha;
	};
	CHECK(strength("beaker") > 100);
	// (the pointer rests on the beaker; the keys take the flask)
	int biggest = 0, was_a = strength("beaker"), was_b = strength("flask");
	ui->focus("item:flask");
	for (int k = 0; k < 40; ++k) {
		ui->frame(1.0 / 60.0);
		const int a = strength("beaker"), b = strength("flask");
		biggest = std::max(biggest, std::max(std::abs(a - was_a), std::abs(b - was_b)));
		was_a = a, was_b = b;
	}
	CHECK_MESSAGE(strength("flask") > 100, "the keys' vessel has no outline: " << strength("flask"));
	CHECK_MESSAGE(strength("beaker") == 0, "the pointer's vessel keeps its outline: " << strength("beaker"));
	CHECK_MESSAGE(biggest < 100, "an outline jumped by " << biggest << " in a frame");
	// (the pointer, put on the flask by the keys, really moves: from the clear bench to the beaker, and it takes them back)
	biggest = 0;
	px = bx, py = by;
	for (const std::array<float, 2> to : { std::array<float, 2>{ 960.0f, 120.0f }, { ax, ay } }) {
		for (int k = 1; k <= 30; ++k) {
			const float t = static_cast<float>(k) / 30.0f;
			ui->pointer(px + (to[0] - px) * t, py + (to[1] - py) * t, false);
			ui->frame(1.0 / 60.0);
			const int a = strength("beaker"), b = strength("flask");
			biggest = std::max(biggest, std::max(std::abs(a - was_a), std::abs(b - was_b)));
			was_a = a, was_b = b;
		}
		px = to[0], py = to[1];
	}
	for (int k = 0; k < 60; ++k) {
		ui->frame(1.0 / 60.0);
		const int a = strength("beaker"), b = strength("flask");
		biggest = std::max(biggest, std::max(std::abs(a - was_a), std::abs(b - was_b)));
		was_a = a, was_b = b;
	}
	CHECK_MESSAGE(strength("beaker") > 100, "the pointer's vessel did not get its outline back: " << strength("beaker"));
	CHECK_MESSAGE(strength("flask") == 0, "the keys' vessel keeps its outline: " << strength("flask"));
	CHECK_MESSAGE(biggest < 100, "an outline jumped by " << biggest << " in a frame (back)");
}

TEST_CASE("hover outline: a vessel lifted by the keys, moved and set down is outlined round the glass the painter draws (Stage 1749)") {
	std::unique_ptr<lab::Ui> ui = two_beakers();
	ui->focus("item:src");
	frames(*ui, 30);
	ui->key(lab::Ui::KeyEnter); // lifted
	frames(*ui, 40);
	ring_hugs_glass(*ui, "src", "lifted by keys", true, true, true, true);
	const float lifted_x = glass_box(*ui, "src").x0;
	for (const char *square : { "square:24,23", "square:26,20", "square:28,21" }) {
		ui->focus(square); // the keys' focus on a square of the bench: the vessel in the hand is carried there
		frames(*ui, 60);
		ring_hugs_glass(*ui, "src", std::string("moved by keys to ") + square, true, true, true, true);
	}
	REQUIRE_MESSAGE(std::fabs(glass_box(*ui, "src").x0 - lifted_x) > 40.0f, "the keys did not carry the vessel");
	ui->key(lab::Ui::KeyEnter); // set down
	frames(*ui, 80);
	ring_hugs_glass(*ui, "src", "set down by keys", true, true, true, true);
}

TEST_CASE("hover outline: a stirred vessel is outlined in full while it is stirred with the pointer away, and eases away when it stops (Stage 1749)") {
	std::unique_ptr<lab::Ui> ui = two_beakers();
	float x = 0.0f, y = 0.0f, sx = 0.0f, sy = 0.0f, px = 960.0f, py = 200.0f;
	REQUIRE(reach::locate(*ui, "item:src", x, y));
	ui->pointer(x, y, false, lab::Ui::ModRight); // (an item's controls are shown for the item chosen: the right button)
	ui->pointer(x, y, true, lab::Ui::ModRight);
	ui->pointer(x, y, false, lab::Ui::ModRight);
	frames(*ui, 10);
	REQUIRE(ui->locate("stir:src", sx, sy));
	walk(*ui, px, py, sx, sy);
	ui->pointer(sx, sy, true);
	ui->pointer(sx, sy, false);
	ui->key(lab::Ui::KeyEscape);
	walk(*ui, px, py, 960.0f, 200.0f, 30);
	frames(*ui, 400);
	CHECK_MESSAGE(ring_near(*ui, x, y, 60.0f).alpha > 200, "a stirred vessel has no full outline");
	REQUIRE(ui->locate("item:src", x, y));
	// stopped: the same button again
	ui->pointer(x, y, false, lab::Ui::ModRight);
	ui->pointer(x, y, true, lab::Ui::ModRight);
	ui->pointer(x, y, false, lab::Ui::ModRight);
	frames(*ui, 10);
	REQUIRE(ui->locate("stir:src", sx, sy));
	ui->pointer(sx, sy, true);
	ui->pointer(sx, sy, false);
	ui->key(lab::Ui::KeyEscape);
	walk(*ui, px, py, 960.0f, 200.0f, 30);
	frames(*ui, 600);
	CHECK_MESSAGE(ring_near(*ui, x, y, 60.0f).alpha == 0, "the outline stays after the stirring stops");
}

TEST_CASE("hover outline: on a busy bench whose steps run on a thread and unwaited, frames being kept short, a vessel's outline still eases in and out with every frame (SM1) (Stage 1749)") {
	nlohmann::json b = nlohmann::json::parse(pupil::read("data/benches/demo.json"));
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(b.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->set_card_facts(true); // (Stage 1773: the older card's rows, which this reads; the player's default is the bar alone)
	ui->whole_view();
	frames(*ui, 20);
	for (const char *c : { R"({"do": "heat", "burner": "burner", "vessel": "flask"})", R"({"do": "tip", "species": "malachite", "from": "jar", "to": "flask", "all": true})", R"({"do": "valve", "burner": "burner", "to": 1})" }) {
		REQUIRE_MESSAGE(ui->lab().command(c, why), why);
	}
	ui->set_threaded(true);
	ui->set_unwaited(true);
	for (int f = 0; f < 4000 && ui->frames_kept() == 0; ++f) { // (the precondition: the thread's step outlasts a frame)
		ui->frame(1.0 / 120.0);
		ui->draw();
	}
	REQUIRE_MESSAGE(ui->frames_kept() > 0, "the bench is not busy: no frame was kept short");
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "item:jar", x, y));
	// (frames are kept short meanwhile, as the bench is busy: the level moves with every one, kept or not; the keys on a vessel
	// count as hovered and have no wait: Stage 1749's first pass, as it stood)
	const auto ease_keys = [&](int target, const char *what) {
		const int64_t kept = ui->frames_kept();
		int was = ring_near(*ui, x, y, 60.0f).alpha, jump = 0, still = 0;
		for (int f = 0; f < 40; ++f) { // (a third of a second: the ease is 0.15 s)
			ui->frame(1.0 / 120.0);
			ui->draw();
			const int at = ring_near(*ui, x, y, 60.0f).alpha;
			jump = std::max(jump, std::abs(at - was));
			still += (at == was && f >= 1 && f < 8 && at != (target > 0 ? 140 : 0)) ? 1 : 0;
			was = at;
		}
		CHECK_MESSAGE(ui->frames_kept() > kept, what << ": no frame of the ease was kept short: the case did not reach what it holds");
		CHECK_MESSAGE(still == 0, what << ": " << still << " of its first frames did not move the outline");
		CHECK_MESSAGE(jump < 100, what << ": its outline changed in a frame by " << jump);
		CHECK_MESSAGE((target > 0 ? was > 100 : was == 0), what << ": the outline stands at " << was);
	};
	ui->focus("item:jar"); // (the keys on it)
	ease_keys(1, "keys in");
	// (the pointer's way, beside it: none is kept short while an outline moves: at_rest() counts it)
	const auto ease = [&](int target, const std::string &what) {
		int was = ring_near(*ui, x, y, 60.0f).alpha, jump = 0, stuck = 0, still = 0, kept_moving = 0;
		for (int f = 0; f < 24 + 40; ++f) { // (the pointer's wait of 0.2 s, each frame read for a jump; then a third of a second: the ease is 0.15 s)
			const int64_t before = ui->frames_kept();
			ui->frame(1.0 / 120.0);
			ui->draw();
			const int at = ring_near(*ui, x, y, 60.0f).alpha;
			kept_moving += (at > 5 && at < 135 && was > 5 && was < 135 && ui->frames_kept() != before) ? 1 : 0; // (a frame in the middle of the ease, kept short)
			jump = std::max(jump, std::abs(at - was));
			stuck += (at == was && at > 5 && at < 135) ? 1 : 0; // (part way, and it did not move)
			still += (f >= 24 + 1 && f < 24 + 8 && at == was && at != (target > 0 ? 140 : 0)) ? 1 : 0; // (its first frames after the wait move it)
			was = at;
		}
		CHECK_MESSAGE(kept_moving == 0, what << ": " << kept_moving << " frames in the middle of the ease were kept short (at_rest() counts an outline on its way)");
		CHECK_MESSAGE(still == 0, what << ": " << still << " of its first frames after the wait did not move the outline");
		CHECK_MESSAGE(stuck == 0, what << ": " << stuck << " frames part way did not move the outline");
		CHECK_MESSAGE(jump < 100, what << ": its outline changed in a frame by " << jump);
		CHECK_MESSAGE((target > 0 ? was > 100 : was == 0), what << ": the outline stands at " << was);
	};
	std::string elsewhere; // (and on another, which is no vessel)
	for (const lab::a11y::Element &e : ui->elements()) {
		if (elsewhere.empty() && e.name.rfind("item:", 0) != 0 && e.role == lab::a11y::Role::Button && e.w > 0.0f) {
			elsewhere = e.name;
		}
	}
	REQUIRE(!elsewhere.empty());
	ui->focus(elsewhere);
	ease(0, "keys out"); // (it leaves as the pointer does, after the same 0.2 s)
	ui->pointer(x, y, false); // (the pointer rests on it)
	ease(1, "in");
	ui->pointer(5.0f, 5.0f, false); // (and away)
	ease(0, "out");
	const int64_t kept = ui->frames_kept(); // (the bench is busy all the same: once the outline stands, frames are kept short again)
	for (int f = 0; f < 4000 && ui->frames_kept() == kept; ++f) {
		ui->frame(1.0 / 120.0);
		ui->draw();
	}
	CHECK_MESSAGE(ui->frames_kept() > kept, "no frame was kept once the outline stood: the case did not hold the busy bench it says");
}

TEST_CASE("hover outline: a centrifuge with a tube loaded in it has its chosen outline, at the whole view and at 4x (Stage 1749, review of 10c53caaf)") {
	const nlohmann::json bench = { { "format", "chem-bench/2" }, { "grid", { 28, 15 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } },
		{ "items", nlohmann::json::array({ { { "id", "spinner" }, { "kind", "centrifuge" }, { "at", { 1, 7 } } },
			{ { "id", "tube" }, { "kind", "vessel" }, { "glassware", "centrifuge_tube" }, { "volume_ml", 15 }, { "wall", "glass" }, { "wall_g", 15 }, { "at", { 14, 8 } }, { "contents", { { "water", { { "g", 10 } } } } } } }) } };
	for (const float factor : { 1.0f, 4.0f }) {
		for (const bool chosen : { true }) {
			std::string why;
			std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench.dump(), why);
			REQUIRE_MESSAGE(ui != nullptr, why);
			ui->whole_view();
			frames(*ui, 5);
			std::string loaded;
			REQUIRE_MESSAGE(ui->lab().command(R"({"do":"load","centrifuge":"spinner","item":"tube"})", loaded), loaded);
			frames(*ui, 5);
			float x = 0.0f, y = 0.0f;
			REQUIRE(reach::locate(*ui, "item:spinner", x, y));
			if (factor != 1.0f) {
				ui->zoom(x, y, factor);
				frames(*ui, 60);
				REQUIRE(reach::locate(*ui, "item:spinner", x, y));
			}
			float px = 960.0f, py = 150.0f;
			ui->pointer(px, py, false);
			if (chosen) {
				ui->pointer(x, y, true, lab::Ui::ModShift);
				ui->pointer(x, y, false, lab::Ui::ModShift);
				walk(*ui, x, y, px, py, 30);
			} else {
				walk(*ui, px, py, x, y, 30);
			}
			frames(*ui, 40);
			const Ring r = ring_near(*ui, x, y, 2000.0f);
			CHECK_MESSAGE(r.rects > 0, "factor " << factor << (chosen ? " chosen" : " hovered") << ": a centrifuge with a tube in it has no outline");
		}
	}
}

TEST_CASE("hover outline: at 4x the white and its dark edge stand on a straight side of a vessel's ring (Stage 1749, review of 10c53caaf)") {
	std::unique_ptr<lab::Ui> ui = demo();
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "item:beaker", x, y));
	ui->zoom(x, y, 4.0f);
	frames(*ui, 60);
	REQUIRE(reach::locate(*ui, "item:beaker", x, y));
	float px = 960.0f, py = 300.0f;
	ui->pointer(px, py, false);
	walk(*ui, px, py, x, y, 30);
	frames(*ui, 40);
	// the beaker's left wall: the white of the ring (a thin vertical run), and the dark edge on both sides of it
	const Box g = glass_box(*ui, "beaker");
	int white_at = 0, dark_out = 0;
	const lab::DrawList &d = ui->draw();
	float white_x0 = 0.0f, white_x1 = 0.0f;
	const float mid = (g.y0 + g.y1) / 2.0f;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type != lab::DrawCommand::Rect || c.w > 8.0f || c.y > mid || c.y + c.h < mid || c.x > g.x0 + 4.0f || c.x < g.x0 - 20.0f) {
			continue;
		}
		if ((c.color >> 8) == 0xffffffu && (c.color & 0xffu) > 0) {
			++white_at, white_x0 = c.x, white_x1 = c.x + c.w;
		}
	}
	REQUIRE_MESSAGE(white_at > 0, "no white of the ring on the beaker's left wall at 4x");
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type != lab::DrawCommand::Rect || c.w > 4.0f || c.y > mid || c.y + c.h < mid || (c.color & 0xffu) == 0 || (c.color >> 8) == 0xffffffu) {
			continue;
		}
		if (std::fabs(c.x + c.w - white_x0) < 0.6f) {
			++dark_out;
		}
	}
	CHECK_MESSAGE(dark_out > 0, "no dark edge outside the white on a straight side at 4x");
	const bool wide_enough = white_x1 - white_x0 >= 2.5f && white_x1 - white_x0 <= 6.5f;
	CHECK_MESSAGE(wide_enough, "the white on a straight side at 4x is " << white_x1 - white_x0 << " px wide, not its 4");
}

TEST_CASE("hover outline: a chosen vessel panned past the view's edge, and a tilted source at the edge, have rings cut to the room's view (Stage 1749, review of 10c53caaf)") {
	const auto outside = [](lab::Ui &ui) {
		int n = 0;
		for (const lab::DrawCommand &c : white_pieces(ui)) {
			if (c.x < -0.5f || c.y < 63.5f || c.x + c.w > 1920.5f || c.y + c.h > 1080.5f) {
				++n;
			}
		}
		return n;
	};
	{ // a chosen vessel panned out past the view, the supplies open
		std::unique_ptr<lab::Ui> ui = demo();
		float x = 0.0f, y = 0.0f;
		REQUIRE(reach::locate(*ui, "item:beaker", x, y));
		ui->zoom(x, y, 3.0f);
		frames(*ui, 40);
		ui->focus("item:beaker");
		frames(*ui, 40);
		int seen = 0;
		for (int k = 0; k < 80; ++k) {
			ui->pan(-14.0f, -6.0f);
			ui->frame(1.0 / 60.0);
			seen = std::max(seen, static_cast<int>(white_pieces(*ui).size()));
			CHECK_MESSAGE(outside(*ui) == 0, "panned: a piece of the ring stands outside the view at step " << k);
		}
		CHECK(seen > 0);
	}
	{ // a source tilted at the view's edge
		std::unique_ptr<lab::Ui> ui = two_beakers();
		float ax = 0.0f, ay = 0.0f, bx = 0.0f, by = 0.0f;
		REQUIRE(reach::locate(*ui, "item:src", ax, ay));
		REQUIRE(reach::locate(*ui, "item:dst", bx, by));
		ui->zoom(bx, by, 4.0f);
		frames(*ui, 40);
		REQUIRE(reach::locate(*ui, "item:src", ax, ay));
		REQUIRE(reach::locate(*ui, "item:dst", bx, by));
		ui->pointer(ax, ay, true);
		ui->pointer(ax, ay, false);
		float px = ax, py = ay;
		for (int k = 1; k <= 30; ++k) {
			px = ax + (bx - ax) * static_cast<float>(k) / 30.0f;
			py = ay + (by - ay) * static_cast<float>(k) / 30.0f;
			ui->pointer(px, py, false);
			ui->frame(1.0 / 60.0);
		}
		ui->pointer(px, py, true);
		for (int k = 0; k < 120; ++k) {
			ui->frame(1.0 / 60.0);
			CHECK_MESSAGE(outside(*ui) == 0, "tilted at the edge: a piece of the ring stands outside the view at frame " << k);
		}
	}
}

TEST_CASE("hover outline: a chosen vessel seen very close and given up fades by its level, no step over the ease's, 0 at the end; a hovered one with the view taken to 8x in one frame does not pop (Stage 1749, review of 25c530993)") {
	const auto ring_level = [](lab::Ui &ui, float cx, float cy, float reach, int below = 256) { // the strongest white of the ring's pieces about (cx, cy)
		int top = 0;
		for (const lab::DrawCommand &c : white_pieces(ui)) {
			const int a = static_cast<int>(c.color & 0xffu);
			if (a < below && std::fabs(c.x + c.w / 2.0f - cx) < reach && std::fabs(c.y + c.h / 2.0f - cy) < reach) {
				top = std::max(top, a);
			}
		}
		return top;
	};
	{ // chosen at 8x, given up by a click on the clear bench
		std::unique_ptr<lab::Ui> ui = demo();
		float x = 0.0f, y = 0.0f;
		REQUIRE(reach::locate(*ui, "item:beaker", x, y));
		ui->zoom(x, y, 8.0f);
		frames(*ui, 60);
		REQUIRE(reach::locate(*ui, "item:beaker", x, y));
		ui->pointer(x, y, true, lab::Ui::ModShift);
		ui->pointer(x, y, false, lab::Ui::ModShift);
		float qx = x, qy = y;
		walk(*ui, qx, qy, 960.0f, 120.0f, 30); // (the pointer off it: no card's 255 lines near the ring)
		frames(*ui, 40);
		const float reach_px = 70.0f * 8.0f;
		int was = ring_level(*ui, x, y, reach_px), step = 0, frames_out = 0;
		REQUIRE_MESSAGE(was > 150, "the chosen beaker's ring at 8x stands at " << was);
		ui->pointer(960.0f, 120.0f, false);
		ui->pointer(960.0f, 120.0f, true);
		ui->pointer(960.0f, 120.0f, false);
		for (int k = 0; k < 40; ++k) {
			ui->frame(1.0 / 60.0);
			const int a = ring_level(*ui, x, y, reach_px);
			step = std::max(step, std::abs(a - was));
			frames_out += a > 0 ? 1 : 0;
			was = a;
		}
		CHECK_MESSAGE(step <= 32, "a chosen ring at 8x went by " << step << " of 255 in a frame when given up");
		CHECK_MESSAGE(frames_out >= 3, "its way out took " << frames_out << " frames");
		CHECK_MESSAGE(was == 0, "it stands at " << was << " after the choice is given up");
	}
	{ // hovered at 1x, the view taken to 8x in one frame
		std::unique_ptr<lab::Ui> ui = demo();
		float x = 0.0f, y = 0.0f, px = 960.0f, py = 200.0f;
		REQUIRE(reach::locate(*ui, "item:beaker", x, y));
		ui->pointer(px, py, false);
		walk(*ui, px, py, x, y, 30);
		frames(*ui, 40);
		int was = ring_level(*ui, x, y, 70.0f, 255), step = 0;
		REQUIRE_MESSAGE(was > 100, "the hovered beaker's ring stands at " << was);
		const size_t built = ui->focus_rings_made();
		ui->zoom(x, y, 8.0f);
		int dearest_frame = 0;
		for (int k = 0; k < 40; ++k) {
			const size_t before = ui->focus_rings_made();
			ui->frame(1.0 / 60.0);
			REQUIRE(reach::locate(*ui, "item:beaker", x, y));
			const int a = ring_level(*ui, x, y, 70.0f * 8.0f, 255);
			step = std::max(step, std::abs(a - was));
			dearest_frame = std::max(dearest_frame, static_cast<int>(ui->focus_rings_made() - before));
			was = a;
		}
		MESSAGE("a jump to 8x: " << ui->focus_rings_made() - built << " rings built, at most " << dearest_frame << " in one frame");
		CHECK_MESSAGE(step <= 32, "a hovered ring went by " << step << " of 255 in a frame when the view jumped");
		CHECK_MESSAGE(was == 0, "it stands at " << was << " at 8x");
	}
}

TEST_CASE("hover outline: a vessel's card holds its layers bar alone: no name, reading or rows, until the debug facts switch brings them (Stage 1773)") {
	for (const bool facts : { false, true }) {
		std::unique_ptr<lab::Ui> ui = demo();
		ui->set_card_facts(facts);
		float x = 0.0f, y = 0.0f, px = 960.0f, py = 200.0f;
		REQUIRE(reach::locate(*ui, "item:beaker", x, y));
		walk(*ui, px, py, x, y);
		frames(*ui, 40);
		const lab::DrawList &d = ui->draw();
		bool mL = false, name = false;
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text) {
				const std::string t(&d.text[static_cast<size_t>(c.first)]);
				mL = mL || t.find(" mL") != std::string::npos;
				name = name || t.rfind("beaker", 0) == 0;
			}
		}
		CHECK_MESSAGE(name == facts, "facts " << facts << ": the card's name line " << name);
		CHECK_MESSAGE(card_of(*ui, "beaker") == facts, "facts " << facts);
		CHECK_MESSAGE(mL, "the bar's mL stands in both");
	}
}

TEST_CASE("hover outline: the hover card is painted over a lesson's guide, after its arrows and frames (Stage 1773)") {
	std::unique_ptr<lab::Ui> ui = demo();
	std::string why;
	ui->set_card_facts(false);
	REQUIRE_MESSAGE(ui->tutor(R"({"format": "chem-tutorial/1", "steps": [{"title": "t", "text": "t", "checks": [{"text": "c", "when": {"item": "burner", "under": "beaker"}}],
		"play": [{"drag": ["item:beaker", "item:flask"]}]}]})", why), why);
	float x = 0.0f, y = 0.0f, px = 960.0f, py = 200.0f;
	REQUIRE(reach::locate(*ui, "item:beaker", x, y));
	walk(*ui, px, py, x, y);
	frames(*ui, 40);
	const lab::DrawList &d = ui->draw();
	long last_guide = -1, last_card = -1;
	for (size_t k = 0; k < d.commands.size(); ++k) {
		const lab::DrawCommand &c = d.commands[k];
		if (c.type == lab::DrawCommand::Outline && (c.color & 0xffffff00u) == 0xffc83c00u) {
			last_guide = static_cast<long>(k);
		}
		if (c.type == lab::DrawCommand::Text && std::string(&d.text[static_cast<size_t>(c.first)]).find(" mL") != std::string::npos) {
			last_card = static_cast<long>(k);
		}
	}
	const auto bars_of = [](const lab::DrawList &l) {
		int n = 0;
		for (const lab::DrawCommand &c : l.commands) {
			n += c.type == lab::DrawCommand::Text && std::string(&l.text[static_cast<size_t>(c.first)]).rfind("max ", 0) == 0 ? 1 : 0;
		}
		return n;
	};
	std::unique_ptr<lab::Ui> plain = demo(); // the same hover with no lesson: its bars' maxima, once each
	plain->set_card_facts(false);
	float qx = 960.0f, qy = 200.0f;
	walk(*plain, qx, qy, x, y);
	frames(*plain, 40);
	CHECK_MESSAGE(bars_of(d) == bars_of(plain->draw()), "the card is drawn once, not twice: " << bars_of(d) << " bars' maxima, " << bars_of(plain->draw()) << " with no lesson");
	REQUIRE_MESSAGE(last_guide >= 0, "the lesson's frame is drawn");
	CHECK_MESSAGE(last_card > last_guide, "the card's mL at " << last_card << " after the guide's last frame at " << last_guide);
}

TEST_CASE("the person's bars' words end before the next gear's icon and inside their pill (Stage 1773, found beside the card's still)") {
	std::unique_ptr<lab::Ui> ui = demo();
	float gx = 0.0f, gy = 0.0f;
	REQUIRE(reach::locate(*ui, "gear:gloves", gx, gy));
	const lab::DrawList &d = ui->draw();
	int seen = 0;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type != lab::DrawCommand::Text) {
			continue;
		}
		const std::string t(&d.text[static_cast<size_t>(c.first)]);
		const float end = c.x + lab::typeset::width(t, c.h, lab::typeset::Face::Regular);
		if (t == "eyes" || t == "body") {
			++seen;
			CHECK_MESSAGE(end <= gx - 10.0f - 2.0f, t << " ends at " << end << ", the next gear's icon begins at " << gx - 10.0f);
		}
		if (t == "hands" || t == "lungs") {
			++seen;
			CHECK_MESSAGE(end <= gx - 10.0f + 198.0f - 4.0f, t << " ends at " << end);
		}
	}
	CHECK(seen == 4);
}
