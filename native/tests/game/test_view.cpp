// The view of the room (GAME_SPEC §13.1, Stage 42): a camera on the lit room, from 1x to 16x, the screen's own
// parts as they are. Zoomed, the room is laid out anew, larger (O18: the same room); the pointer's points over it
// are the view's, so a person's gestures are the same commands at any view.
#include "lab/colour.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include "lab/view.hpp"

#include "chem/optics.hpp"

#include "sparse.hpp"

#include <doctest/doctest.h>

#include "reach.hpp"

#include <algorithm>
#include <cmath>
#include <array>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// (Stage 290) the view's part of the screen: the bench and the wall above it (the cabinet and the outbox the screen's)
constexpr float ROOM_X = 0, ROOM_Y = 64, ROOM_W = 1920, ROOM_H = 1016; // (Stage 679: the view all of the screen under the top bar)

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	float x = 960, y = 20;
	bool down = false;
	int mods = 0; // (Stage 1163) the keys held, or the right button (Ui::Mod)
	double clock_ms = 0.0; // a 60th of a second a frame (the view rests VIEW_QUIET_MS after it last moved)
	// (Stage 290) `whole`: the view at 1x from the start, at rest (what these cases zoom from); else the bench's first view
	explicit Hand(bool whole = true, const std::string &bench = "data/benches/lab.json") {
		std::string why;
		ui = lab::Ui::open(read(bench), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->set_clock([this] { return clock_ms; });
		if (whole) {
			ui->whole_view();
			ui->frame(lab::Ui::VIEW_QUIET_MS / 1000.0 + 0.01);
		}
	}
	void must(const std::string &command) {
		std::string why;
		REQUIRE_MESSAGE(ui->lab().command(command, why), command << ": " << why);
	}
	void frame() {
		clock_ms += 1000.0 / 60.0;
		ui->pointer(x, y, down, mods);
		ui->frame(1.0 / 60.0);
		ui->optics();
		ui->draw();
		REQUIRE_MESSAGE(!ui->lab().failed(), ui->message());
	}
	void pause(double seconds) {
		for (int f = 0; f < static_cast<int>(seconds * 60.0); ++f) {
			frame();
		}
	}
	void point(const std::string &what, float &px, float &py) { REQUIRE_MESSAGE(reach::locate(*ui, what, px, py), "not on the screen: " << what); }
	void move_to(const std::string &what, int frames = 40) {
		std::vector<std::array<float, 2>> way; // (Stage 679: by a booknote, where it is in a shut panel)
		REQUIRE_MESSAGE(reach::way_to(*ui, what, x, y, down, way), "not on the screen: " << what);
		for (size_t k = 0; k < way.size(); ++k) {
			const float tx = way[k][0], ty = way[k][1];
			const int n = k + 1 == way.size() ? frames : 10;
			const float sx = x, sy = y;
			for (int f = 1; f <= n; ++f) {
				const float t = static_cast<float>(f) / static_cast<float>(n), e = t * t * (3.0f - 2.0f * t);
				x = sx + (tx - sx) * e;
				y = sy + (ty - sy) * e;
				frame();
			}
		}
	}
	void click() {
		down = true;
		frame();
		pause(0.1);
		down = false;
		frame();
	}
	// (Stage 290) an item carried at a person's pace: a click on `what` takes it up (Stage 27), the hand goes to `to`, a
	// click there puts it down
	void carry(const std::string &what, const std::string &to) {
		move_to(what);
		pause(0.3);
		click();
		move_to(to, 60);
		pause(0.3);
		click();
		pause(0.2);
	}
	lab::ItemView item(const std::string &id) {
		for (const lab::ItemView &v : ui->lab().view().items) {
			if (v.id == id) {
				return v;
			}
		}
		FAIL("no item " << id);
		return lab::ItemView{};
	}
	bool text_at(const std::string &label, float &tx, float &ty) {
		const lab::DrawList &list = ui->draw();
		for (const lab::DrawCommand &c : list.commands) {
			if (c.type == lab::DrawCommand::Text && std::string(&list.text[static_cast<size_t>(c.first)]) == label) {
				tx = c.x;
				ty = c.y;
				return true;
			}
		}
		return false;
	}
};

void set_up(Hand &h) {
	h.must(R"({"do":"place","item":"acid","at":[22, 20]})");
	h.must(R"({"do":"place","item":"flask","at":[27, 20]})");
	h.must(R"({"do":"place","item":"burner","at":[32, 24]})");
	h.must(R"({"do":"valve","burner":"burner","to":0.7})");
	h.must(R"({"do":"part","kind":"monitor","id":"mon","at":[17, 17]})");
	h.frame();
}

} // namespace

TEST_CASE("view: a zoom is about the cursor, from 1x to 16x, and back to all of the room (Stage 42)") {
	const lab::ViewRoom room{ ROOM_X, ROOM_Y, ROOM_W, ROOM_H };
	lab::View v = lab::view_whole(room);
	CHECK(v.scale == 1.0f);
	CHECK(v.x == ROOM_X);
	CHECK(v.y == ROOM_Y);
	// what is under the cursor stays under it
	const float cx = 700, cy = 400;
	const float lx = lab::layout_x(v, room, cx), ly = lab::layout_y(v, room, cy);
	for (int k = 0; k < 20; ++k) {
		v = lab::view_zoomed(v, room, cx, cy, 1.25f);
	}
	CHECK(v.scale == 16.0f); // (no further)
	CHECK(lab::screen_x(v, room, lx) == doctest::Approx(cx).epsilon(1e-4));
	CHECK(lab::screen_y(v, room, ly) == doctest::Approx(cy).epsilon(1e-4));
	// zoomed out past 1x it is the whole room: nothing beyond it is shown
	for (int k = 0; k < 40; ++k) {
		v = lab::view_zoomed(v, room, 100, 900, 0.8f);
	}
	CHECK(v == lab::view_whole(room));
	// moved by a hand, it stays within the room
	v = lab::view_zoomed(v, room, cx, cy, 4.0f);
	const lab::View panned = lab::view_panned(v, room, 100000.0f, 100000.0f);
	CHECK(panned.x == ROOM_X);
	CHECK(panned.y == ROOM_Y);
	// on the screen: the wheel's zoom, over a panel nothing; the view's button back to 1x (Stage 290: Home's key to
	// the first view, what is placed fitted)
	Hand h;
	set_up(h);
	CHECK(h.ui->view().scale == 1.0f);
	const auto over = [&](const char *note) { // (Stage 679) its panel open, the pointer over its booknote
		float nx = 0, ny = 0;
		REQUIRE(reach::locate(*h.ui, note, nx, ny));
		h.ui->pointer(nx, ny, false);
		h.ui->hand_rests(lab::BOOKNOTE_REST_S); // (Stage 1326: rested on, it opens)
	};
	over("booknote:details");
	h.ui->zoom(1500, 400, 2.0f); // over the readout: the screen's own
	CHECK(h.ui->view().scale == 1.0f);
	over("booknote:supplies");
	h.ui->zoom(250, 400, 2.0f); // (Stage 290) over the cabinet: it scrolls, the view stays
	over("booknote:storage");
	h.ui->zoom(600, 900, 2.0f); // and over the outbox
	CHECK(h.ui->view().scale == 1.0f);
	h.ui->pointer(960, 200, false);
	float ax = 0, ay = 0;
	h.point("item:acid", ax, ay);
	h.ui->zoom(ax, ay, 3.0f);
	CHECK(h.ui->view().scale == 3.0f);
	float bx = 0, by = 0;
	h.point("item:acid", bx, by);
	CHECK(bx == doctest::Approx(ax).epsilon(1e-3));
	CHECK(by == doctest::Approx(ay).epsilon(1e-3));
	h.ui->key(lab::Ui::KeyView);
	const lab::View first = h.ui->view();
	CHECK(first.scale > 1.0f); // (what is placed, fitted: the bench's middle part)
	CHECK(first.scale <= lab::FIT_MOST);
	float fx = 0, fy = 0;
	// (Stage 1669: the first view is the opening view, the fit but for the strip the next button keeps clear: "fit" is there or not by the bench; once moved it is)
	h.ui->zoom(ax, ay, 3.0f);
	h.frame();
	CHECK(h.ui->locate("view:fit", fx, fy));
	h.move_to("view:fit");
	h.click();
	h.pause(0.5); // (Stage 1669: the way to the fit is paid over a quarter second)
	// (Stage 1669, the user, play note 4, 2026-12-27: "fit should be closer") the fit is what is placed with a twentieth of margin, not
	// the first view's quarter: as close, or closer (the same where both are at FIT_MOST, no wider than the grid)
	CHECK(h.ui->view().scale >= first.scale);
	CHECK(h.ui->view().scale <= lab::FIT_MOST * 1.0001f); // (the pull's last step lands a rounding over)
	CHECK_FALSE(h.ui->locate("view:fit", fx, fy)); // (once fit, no \"fit\")
	float kx = 0, ky = 0; // (and where the fit stands is held: what is placed is in the room, whole, not out at its edge)
	REQUIRE(h.ui->locate("item:acid", kx, ky));
	CHECK(kx > 60.0f);
	CHECK(kx < 1860.0f);
	CHECK(ky > 64.0f);
	CHECK(ky < 1080.0f);
	{ // (what is placed stands as the fit centres it: the acid and the flask lie at the placed box's middle across (cells 22 and 27 of 17 to 32 and a little more), the free room's middle, to a tenth of the room)
		float ox = 0, oy = 0;
		REQUIRE(h.ui->locate("item:acid", ox, oy));
		float qx = 0, qy = 0;
		REQUIRE(h.ui->locate("item:flask", qx, qy));
		CHECK_MESSAGE(std::fabs((ox + qx) / 2.0f - 960.0f) < 190.0f, "the two things' middle at x " << (ox + qx) / 2.0f);
	}
	h.move_to("view:whole"); // the view's corner's button
	h.click();
	CHECK(h.ui->view().scale == 1.0f);
	float wx = 0, wy = 0;
	CHECK_FALSE(h.ui->locate("view:whole", wx, wy)); // (whole: no "whole")
	CHECK(reach::locate(*h.ui, "view:fit", wx, wy));
}

TEST_CASE("view: zoomed, the room is the same room larger, laid out anew (O18), and the screen's own parts are as they were (Stage 42)") {
	Hand h;
	set_up(h);
	const lab::OpticsScene whole = h.ui->optics();
	float rx = 0, ry = 0, wx = 0, wy = 0;
	REQUIRE(h.text_at("storage", rx, ry)); // (Stage 779: a booknote's word; the bar's buttons are in the clock's menu)
	REQUIRE(h.text_at("supplies", wx, wy)); // (Stage 61: the cabinet panel is named Supplies)
	float ax = 0, ay = 0;
	h.point("item:acid", ax, ay);
	h.ui->zoom(ax, ay, 4.0f);
	h.pause(0.2); // at rest: the scene made at the view
	const lab::View v = h.ui->view();
	REQUIRE(v.scale == 4.0f);
	REQUIRE(h.ui->scene_view() == v);
	const lab::OpticsScene zoomed = h.ui->optics();
	// through the acid and its glass, its rim, beside it on the wall's ruling: the same light, four times larger
	float lx = 0, ly = 0;
	h.ui->whole_view();
	h.frame();
	h.point("item:acid", lx, ly);
	h.ui->zoom(ax, ay, 4.0f);
	h.pause(0.2);
	// (Stage 290: within what the view shows, its part of the screen; past it the bench is not seen)
	const float x0 = std::max(lx - 70, v.x + 1), x1 = std::min(lx + 70, v.x + ROOM_W / v.scale - 1);
	const float y0 = std::max(ly - 90, v.y + 1), y1 = std::min(ly + 90, v.y + ROOM_H / v.scale - 1);
	REQUIRE(x1 - x0 > 100);
	REQUIRE(y1 - y0 > 100);
	CHECK(lab::check_O18(whole, zoomed, v.scale, v.x, v.y, ROOM_X, ROOM_Y, x0, y0, x1, y1, 3.0) == "");
	if (std::getenv("LAB_O18_PRINT") != nullptr) {
		int shown = 0;
		for (double y = std::floor(ly - 90) + 0.47; y < ly + 90 && shown < 25; y += 3.0) {
			for (double x = std::floor(lx - 70) + 0.47; x < lx + 70 && shown < 25; x += 3.0) {
				const double zx = ROOM_X + (x - v.x) * 4.0, zy = ROOM_Y + (y - v.y) * 4.0;
				const double a = lab::optics_point(whole, x, y, 553.0), b = lab::optics_point(zoomed, zx, zy, 553.0);
				const lab::OpticsRay rz = lab::optics_ray(zoomed, zx, zy, 553.0);
				if (rz.bent > 0 && (!rz.lands || rz.x < 0.0 || rz.y < 0.0 || rz.x >= 1920.0 || rz.y >= 1080.0)) {
					continue;
				}
				if (std::fabs(a - b) > 2e-3) {
					const lab::OpticsRay ra = lab::optics_ray(whole, x, y, 553.0), rb = lab::optics_ray(zoomed, zx, zy, 553.0);
					MESSAGE("(" << x << ", " << y << "): " << a << " against " << b << "; lands " << ra.x << "," << ra.y << " bent " << ra.bent << " | at view " << (rb.x - ROOM_X) / 4.0 + v.x << "," << (rb.y - ROOM_Y) / 4.0 + v.y << " bent " << rb.bent);
					++shown;
				}
			}
		}
	}
	// it fires on a view whose wall stands as far behind as at 1x: what bends sees another wall
	lab::OpticsScene shallow = zoomed;
	shallow.table[2 * 4] /= 4.0f;
	CHECK(lab::check_O18(whole, shallow, v.scale, v.x, v.y, ROOM_X, ROOM_Y, x0, y0, x1, y1, 3.0) != "");
	// the top bar's button is where it was; (Stage 290) and the cabinet's name, the cabinet as it is at any view
	float zx = 0, zy = 0;
	REQUIRE(h.text_at("storage", zx, zy));
	CHECK(zx == rx);
	CHECK(zy == ry);
	REQUIRE(h.text_at("supplies", zx, zy)); // (Stage 61: Supplies, as above)
	CHECK(zx == wx);
	CHECK(zy == wy);
	CHECK(lab::check_O1(zoomed) == "");
}

TEST_CASE("view: a pass at half the pixels each way is the same room smaller (O18 at 0.5), what is drawn the screen's own (Stage 255)") {
	Hand h;
	set_up(h);
	const lab::OpticsScene whole = h.ui->optics();
	const std::vector<lab::DrawCommand> drawn = h.ui->draw().commands;
	float lx = 0, ly = 0;
	h.point("item:acid", lx, ly);
	h.ui->set_pass_scale(0.5f);
	CHECK(h.ui->pass_scale() == 0.5f);
	const lab::OpticsScene half = h.ui->optics();
	// through the acid and its glass, its rim, beside it on the wall: the same light at half the size (the screen's
	// point x at the pass's x / 2)
	const std::string o18 = lab::check_O18(whole, half, 0.5, 0.0, 0.0, 0.0, 0.0, lx - 70, ly - 90, lx + 70, ly + 90, 3.0);
	CHECK(o18 == "");
	if (std::getenv("LAB_O18_PRINT") != nullptr) {
		int shown = 0;
		for (double y = std::floor(ly - 90) + 0.47; y < ly + 90 && shown < 40; y += 3.0) {
			for (double x = std::floor(lx - 70) + 0.47; x < lx + 70 && shown < 40; x += 3.0) {
				const double a = lab::optics_point(whole, x, y, 553.0), b = lab::optics_point(half, x / 2, y / 2, 553.0);
				if (std::fabs(a - b) > 2e-3 * std::max(1.0, a)) {
					const lab::OpticsRay ra = lab::optics_ray(whole, x, y, 553.0), rb = lab::optics_ray(half, x / 2, y / 2, 553.0);
					MESSAGE("(" << x << ", " << y << "): " << a << " against " << b << "; lands " << ra.x << "," << ra.y << " bent " << ra.bent << " | half " << rb.x * 2 << "," << rb.y * 2 << " bent " << rb.bent);
					++shown;
				}
			}
		}
	}
	// and it fires on a pass whose room is not at half: the wall as far behind as at the screen's own pixels, read
	// through the acid's jar, the lens that shows the wall's depth (Stage 460: with the acid's index its solution's, the
	// wider square's rays that moved fell to a hundredth; the jar's own are some 7 %)
	lab::OpticsScene shallow = half;
	shallow.table[2 * 4] *= 2.0f;
	CHECK(lab::check_O18(whole, shallow, 0.5, 0.0, 0.0, 0.0, 0.0, lx - 30, ly - 60, lx + 30, ly + 60, 3.0) != "");
	// what is drawn and pointed at is the screen's own
	const std::vector<lab::DrawCommand> drawn_half = h.ui->draw().commands;
	REQUIRE(drawn_half.size() == drawn.size());
	for (size_t i = 0; i < drawn.size(); ++i) {
		CHECK(drawn_half[i].x == drawn[i].x);
		CHECK(drawn_half[i].y == drawn[i].y);
	}
	float hx = 0, hy = 0;
	h.point("item:acid", hx, hy);
	CHECK(hx == lx);
	CHECK(hy == ly);
	CHECK(lab::check_O1(half) == "");
	// back at the screen's own pixels, the scene is the screen's again
	h.ui->set_pass_scale(1.0f);
	const lab::OpticsScene again = h.ui->optics();
	CHECK(again.table == whole.table);
}

TEST_CASE("view: zoomed, a person's gestures are the same commands: the flask carried to a square, the probe let go on the acid (Stage 42)") {
	// the same gestures, by the same names, at 1x and at a view: the lab the same after both
	std::vector<std::string> saves;
	for (const float zoom : { 1.0f, 3.0f }) {
		CAPTURE(zoom);
		Hand h;
		set_up(h);
		h.must(R"({"do":"place","item":"viewer","at":[33, 16]})");
		h.frame();
		float ax = 0, ay = 0;
		h.point("item:flask", ax, ay);
		h.ui->zoom(ax, ay, zoom);
		h.frame();
		// the flask, picked up and put down at a square to its right
		h.move_to("item:flask");
		h.pause(1.0);
		h.click();
		h.move_to("square:30,25");
		h.pause(1.0);
		h.click();
		CHECK(h.item("flask").col != 13); // it moved
		// the probe taken up from its holder at 1x, carried to the acid at the view, let go at its place
		h.ui->whole_view();
		h.frame();
		h.move_to("probe:viewer");
		h.pause(1.0);
		h.click();
		h.point("item:acid", ax, ay);
		h.ui->zoom(ax, ay, zoom);
		h.frame();
		h.move_to("item:acid@0.4,0.7");
		h.pause(1.0);
		h.click();
		const lab::ItemView v = h.item("viewer");
		CHECK(v.probe_on == "acid");
		CHECK(v.probe_u == doctest::Approx(0.4).epsilon(0.02));
		CHECK(v.probe_v == doctest::Approx(0.7).epsilon(0.02));
		const lab::ItemView f = h.item("flask");
		saves.push_back(std::to_string(f.col) + "," + std::to_string(f.row) + " " + v.probe_on);
	}
	CHECK(saves[0] == saves[1]);
}

TEST_CASE("view: what the probe reads does not change with the view (Stage 42)") {
	Hand h;
	set_up(h);
	h.must(R"({"do":"place","item":"viewer","at":[33, 16]})");
	h.must(R"({"do":"probe","viewer":"viewer","on":"acid","at":[0.5,0.8]})");
	h.pause(0.5);
	const lab::Spectrometer *p = h.ui->probe("viewer");
	REQUIRE(p != nullptr);
	const int restarts = p->restarts();
	const double x = p->x(), y = p->y();
	float ax = 0, ay = 0;
	h.point("item:acid", ax, ay);
	for (const float factor : { 1.5f, 2.0f, 2.0f, 0.5f }) {
		h.ui->zoom(ax + 40.0f, ay - 30.0f, factor);
		h.pause(0.1);
		CHECK(p->restarts() == restarts); // the same disc, the same scene: it goes on reading
		CHECK(p->x() == x);
		CHECK(p->y() == y);
	}
}

namespace {

// a view as the passes take it: a point l of the layout at l * scale + (x, y) on the screen
void affine_of(const lab::View &v, double out[3]) {
	out[0] = v.scale;
	out[1] = ROOM_X - v.x * v.scale;
	out[2] = ROOM_Y - v.y * v.scale;
}

double eye_rgb(const double a[3], const double b[3]) {
	const auto seen = [](const double c[3]) {
		return lab::shown(chem::optics::Xyz{ 0.4124564 * c[0] + 0.3575761 * c[1] + 0.1804375 * c[2], 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2],
				0.0193339 * c[0] + 0.1191920 * c[1] + 0.9503041 * c[2] });
	};
	return lab::eye_difference(seen(a), seen(b));
}

// frames until no pixel asks for more (at most `most`): how many, and the points they spent
int settle(lab::OpticsFrames &f, const lab::OpticsScene &scene, double &points, int most = 80) {
	points = 0.0;
	int n = 0;
	for (; n < most; ++n) {
		f.frame(scene);
		points += f.points();
		if (std::getenv("LAB_O20_PRINT") != nullptr) {
			MESSAGE("frame " << n << ": " << f.points() << " points, " << f.asked() << " asked, " << f.read() << " read");
		}
		if (n >= 4 && f.asked() <= 0.0) {
			return n + 1;
		}
	}
	return n;
}

} // namespace

TEST_CASE("view: O20, a zoom resamples, then settles once: a tenth closer, most pixels keep their history, those nothing bends read little more than their estimate, and the picture is a fresh start's (Stage 42)") {
	Hand h; // (Stage 280: the view rests by the screen's clock, its frames' seconds: a frame of a length moves it)
	set_up(h);
	h.must(R"({"do":"part","kind":"timer","id":"clock","at":[19, 17]})");
	h.must(R"({"do":"part","kind":"alarm","id":"bell","at":[18, 18]})");
	h.must(R"({"do":"wire","from":"clock","to":"bell"})");
	h.frame();
	float ax = 0, ay = 0;
	h.point("item:clock", ax, ay);
	h.ui->zoom(ax, ay, 3.2f); // (Stage 134: 1.6 at the old scale; the bench at half of it, its parts seen as they were)
	CHECK(h.ui->view_moving());
	h.ui->frame(0.2); // at rest
	CHECK(!h.ui->view_moving());
	const lab::OpticsScene a = h.ui->optics();
	const lab::View va = h.ui->scene_view();
	REQUIRE(va == h.ui->view());
	// (every pixel of the signal parts at the view, their faces, lamps and ports, a wire, the monitor, and the wall's
	// ruling about them, the anchor; of the view after it, a sample, each pixel of which has its anchor's about it)
	h.point("item:clock", ax, ay);
	const int ax0 = static_cast<int>(ax) - 230, ay0 = static_cast<int>(ay) - 150;
	lab::OpticsFrames anchor(ax0, ay0, 460, 300, 16.0, 1);
	const int step = sparse(), x0 = ax0 + 40, y0 = ay0 + 30, w = 380 / step, hh = 240 / step;
	double spent = 0.0;
	settle(anchor, a, spent, 40);
	// a tenth closer: while it moves, the scene stands
	h.ui->zoom(ax, ay, 1.1f);
	const uint64_t standing = h.ui->optics().revision;
	CHECK(h.ui->view_moving());
	CHECK(h.ui->scene_view() == va);
	h.ui->frame(0.05);
	CHECK(h.ui->optics().revision == standing);
	h.ui->frame(0.2);
	const lab::OpticsScene b = h.ui->optics();
	const lab::View vb = h.ui->scene_view();
	REQUIRE(vb == h.ui->view());
	double from[3], to[3];
	affine_of(va, from);
	affine_of(vb, to);
	// the picture it comes to: a fresh start's, settled
	lab::OpticsFrames fresh(x0, y0, w, hh, 16.0, step), carried(x0, y0, w, hh, 16.0, step), keyed(x0, y0, w, hh, 16.0, step), early(x0, y0, w, hh, 16.0, step);
	settle(fresh, b, spent, 40);
	std::vector<std::array<int, 2>> shown;
	std::vector<std::array<double, 3>> settled;
	std::vector<bool> bent;
	for (int r = 0; r < hh; ++r) {
		for (int c = 0; c < w; ++c) {
			const int x = x0 + c * step, y = y0 + r * step;
			if (lab::optics_cover(b, x, y) >= 0.02) {
				std::array<double, 3> q{};
				fresh.colour(b, x, y, q.data());
				shown.push_back({ x, y });
				settled.push_back(q);
				bent.push_back(lab::optics_ray(b, x + 0.5, y + 0.5, 550.0).bent > 0 || lab::optics_ray(b, x + 0.5, y + 0.5, 550.0).x != x + 0.5);
			}
		}
	}
	const auto off = [&](const lab::OpticsFrames &f) {
		int n = 0;
		for (size_t i = 0; i < shown.size(); ++i) {
			double p[3];
			f.colour(b, shown[i][0], shown[i][1], p);
			n += eye_rgb(p, settled[i].data()) > lab::EYE_VISIBLE ? 1 : 0;
		}
		return n;
	};
	// carried from the anchor: its first frame keeps most pixels' histories; the pixels nothing bends read little
	// more than their estimate where a fresh start's read their first batches
	carried.resample(anchor, b, to, from);
	keyed.resample(anchor, b, to, from, true);
	int kept = 0, bodies = 0, flat = 0;
	double flat_carried = 0.0, flat_fresh = 0.0;
	for (int k = 0; k < 3; ++k) {
		carried.frame(b);
		early.frame(b);
		for (size_t i = 0; i < shown.size(); ++i) {
			if (k == 0 && lab::optics_cover(b, shown[i][0], shown[i][1]) >= 0.999) {
				++bodies;
				kept += carried.restarted(shown[i][0], shown[i][1]) ? 0 : 1;
			}
			if (!bent[i]) {
				flat += k == 0 ? 1 : 0;
				flat_carried += carried.spent(shown[i][0], shown[i][1]);
				flat_fresh += early.spent(shown[i][0], shown[i][1]);
			}
		}
	}
	const int off_carried = off(carried), off_early = off(early);
	// and settled it is the fresh start's picture; given the whole key (its estimate not read again), it is not
	double rest = 0.0;
	settle(carried, b, rest, 40);
	settle(keyed, b, rest, 40);
	const int apart = off(carried), apart_keyed = off(keyed), compared = static_cast<int>(shown.size());
	MESSAGE("a tenth closer: " << kept << " of " << bodies << " pixels of bodies kept their history; the " << flat << " nothing bends read " << flat_carried << " points in three frames (a fresh start: " << flat_fresh
							   << "); visibly off the settled picture after three frames " << off_carried << " (fresh: " << off_early << ") of " << compared << "; settled, " << apart << " apart (the whole key: " << apart_keyed << ")");
	REQUIRE(bodies > 4000 / (step * step));
	CHECK(kept >= 0.9 * bodies);
	// (Stage 134: the wall's ruling is a layout pixel wide in every square, so twice as thick against the half-scale
	// squares, and seen at 3.2x it has twice the edges a zoom reads again: 0.284 of a fresh start here, 0.233 before)
	CHECK(flat_carried <= 0.30 * flat_fresh);
	CHECK(off_carried <= std::max(off_early, compared / 200));
	CHECK(apart <= compared / 200);
	CHECK(apart_keyed > compared / 200); // (O20's self-test)
}

// ---- Stage 290 (GAME_SPEC §13 The view of the room): the cabinet and the outbox as they are at any view; an
// experiment's first view, what is placed fitted

TEST_CASE("view: the first view fits a box with a quarter of its size more on every side, no closer than 4x; nothing placed, the middle at 2x (Stage 290)") {
	const lab::ViewRoom room{ ROOM_X, ROOM_Y, ROOM_W, ROOM_H };
	// nothing placed: the room's middle at 2x
	const lab::View empty = lab::view_centred(room);
	CHECK(empty.scale == lab::EMPTY_SCALE);
	CHECK(lab::screen_x(empty, room, ROOM_X + ROOM_W / 2) == doctest::Approx(ROOM_X + ROOM_W / 2));
	CHECK(lab::screen_y(empty, room, ROOM_Y + ROOM_H / 2) == doctest::Approx(ROOM_Y + ROOM_H / 2));
	// a box in the middle: its middle in the view's middle; its sides a quarter of it in, in the way it fills
	const lab::ViewRoom box{ 600, 300, 460, 200 }; // (Stage 679: as wide as fits the room under 4x)
	const lab::View fit = lab::view_fit(room, box);
	CHECK(fit.scale == doctest::Approx(ROOM_W / (460.0f * 1.5f)));
	CHECK(lab::screen_x(fit, room, box.x + box.w / 2) == doctest::Approx(ROOM_X + ROOM_W / 2));
	CHECK(lab::screen_y(fit, room, box.y + box.h / 2) == doctest::Approx(ROOM_Y + ROOM_H / 2));
	CHECK(lab::screen_x(fit, room, box.x) == doctest::Approx(ROOM_X + ROOM_W / 6.0f));
	// a small box: no closer than 4x
	CHECK(lab::view_fit(room, lab::ViewRoom{ 700, 400, 20, 20 }).scale == lab::FIT_MOST);
	// a box wider than the room: the whole room
	CHECK(lab::view_fit(room, lab::ViewRoom{ ROOM_X, ROOM_Y, ROOM_W, ROOM_H }) == lab::view_whole(room));
	// at the room's edge: within it, as near its middle as it allows
	const lab::View edge = lab::view_fit(room, lab::ViewRoom{ ROOM_X + 4, ROOM_Y + 4, 100, 60 });
	CHECK(edge.x == ROOM_X);
	CHECK(edge.y == ROOM_Y);
	CHECK(edge.scale == lab::FIT_MOST);
}

TEST_CASE("view: an experiment opens with what is placed in view, fitted; reset and Home come back to it; an empty bench at 2x (Stage 290)") {
	for (const char *bench : { "data/benches/titration.json", "data/benches/boiling.json" }) {
		CAPTURE(bench);
		Hand h(false, bench);
		h.frame();
		const lab::View first = h.ui->view();
		CHECK(first.scale > 1.0f);
		CHECK(first.scale <= lab::FIT_MOST);
		// every placed item on the view's part of the screen, a quarter of what is placed in from its sides (or at 4x)
		float l = 1e9f, t = 1e9f, r = -1e9f, b = -1e9f;
		int placed = 0;
		for (const lab::ItemView &v : h.ui->lab().view().items) {
			if (v.place != "bench" || v.kind == "tray") {
				continue;
			}
			float x = 0, y = 0;
			CAPTURE(v.id);
			REQUIRE(reach::locate(*h.ui, "item:" + v.id, x, y));
			CHECK(x > ROOM_X);
			CHECK(x < ROOM_X + ROOM_W);
			CHECK(y > ROOM_Y);
			CHECK(y < ROOM_Y + ROOM_H);
			l = std::min(l, x);
			r = std::max(r, x);
			t = std::min(t, y);
			b = std::max(b, y);
			++placed;
		}
		REQUIRE(placed > 0);
		CHECK((l - ROOM_X > 0.1f * ROOM_W || first.scale == lab::FIT_MOST));
		CHECK((ROOM_X + ROOM_W - r > 0.1f * ROOM_W || first.scale == lab::FIT_MOST));
		// zoomed elsewhere, reset (the lab begins again) and Home come back to it
		h.ui->zoom(ROOM_X + 100, ROOM_Y + 100, 2.0f);
		h.ui->key(lab::Ui::KeyView);
		CHECK(h.ui->view() == first);
		h.ui->whole_view();
		h.pause(0.2);
		h.move_to("reset");
		h.click();
		CHECK(h.ui->view() == first);
	}
	Hand empty(false);
	// (Stage 679) the bench's middle (its squares from 400, 440: 56 x 30 of 20 px), the room's no longer
	CHECK(empty.ui->view() == lab::view_centred_on(lab::ViewRoom{ ROOM_X, ROOM_Y, ROOM_W, ROOM_H }, 400.0f + 560.0f, 440.0f + 300.0f, lab::EMPTY_SCALE));
}

TEST_CASE("view: zoomed, the cabinet, its trash and the outbox are where they are at 1x, their names and what is drawn over them; the wheel over them scrolls them (Stage 290)") {
	// (Stage 679) each panel pinned open in turn (Supplies and Storage open on the same side, one at a time)
	struct Opened {
		const char *note;
		std::vector<const char *> fixed;
		float l, t, r, b; // (where it opens on the screen)
	};
	const Opened panels[] = { { "booknote:supplies", { "cabinet", "cabinet:scroll", "trash", "search:supplies", "item:beaker" }, 124, 64, 364, 1080 },
		{ "booknote:storage", { "outbox", "search:storage", "slot:1" }, 124, 760, 1244, 1060 } };
	for (const Opened &o : panels) {
		CAPTURE(o.note);
		Hand h;
		set_up(h);
		float ax = 0, ay = 0;
		h.point("item:acid", ax, ay); // (the bench's, before a panel covers it)
		const auto pin = [&] {
			float nx = 0, ny = 0;
			h.point(o.note, nx, ny);
			h.ui->pointer(nx, ny, false);
			h.ui->pointer(nx, ny, true);
			h.ui->pointer(nx, ny, false);
			h.ui->pointer(960, 200, false);
		};
		pin();
		std::vector<std::array<float, 2>> at;
		const std::string opened(o.note);
		CAPTURE(opened);
		for (const char *n : o.fixed) {
			float x = 0, y = 0;
			const std::string name(n);
			CAPTURE(name);
			REQUIRE(reach::locate(*h.ui, name, x, y));
			at.push_back({ x, y });
		}
		// what is drawn over the panel (its texts) at 1x
		const auto panel_texts = [&] {
			std::vector<std::string> out;
			const lab::DrawList &list = h.ui->draw();
			for (const lab::DrawCommand &c : list.commands) {
				if (c.type == lab::DrawCommand::Text && c.x >= o.l && c.x < o.r && c.y >= o.t && c.y < o.b) {
					out.push_back(std::string(&list.text[static_cast<size_t>(c.first)]) + "@" + std::to_string(static_cast<int>(c.x)) + "," + std::to_string(static_cast<int>(c.y)));
				}
			}
			std::sort(out.begin(), out.end());
			return out;
		};
		const std::vector<std::string> texts = panel_texts();
		CHECK(texts.size() > 2);
		pin(); // (let go: the wheel over the bench zooms the view)
		h.ui->zoom(ax, ay, 4.0f);
		h.ui->pan(-500.0f, -300.0f); // (the bench's left and lower parts where the panels are, were they the view's)
		h.pause(0.2);
		REQUIRE(h.ui->view().scale == 4.0f);
		pin();
		for (size_t k = 0; k < o.fixed.size(); ++k) {
			float x = 0, y = 0;
			const std::string name(o.fixed[k]);
			CAPTURE(name);
			REQUIRE(reach::locate(*h.ui, o.fixed[k], x, y));
			CHECK(x == at[k][0]);
			CHECK(y == at[k][1]);
		}
		CHECK(panel_texts() == texts); // (nothing of the bench drawn over it)
		// every command of the bench's drawn within the view's part of the screen: none over the top bar
		const lab::DrawList &list = h.ui->draw();
		int over = 0;
		for (const lab::DrawCommand &c : list.commands) {
			if (c.type == lab::DrawCommand::Line) {
				const float mx = (c.x + c.w) / 2, my = (c.y + c.h) / 2;
				over += my < ROOM_Y && mx > ROOM_X && mx < ROOM_X + ROOM_W ? 1 : 0;
			}
		}
		CHECK(over == 0);
		// the wheel over the panel scrolls it; the view stays
		const lab::View v = h.ui->view();
		h.ui->zoom(at[0][0], at[0][1], 0.8f);
		CHECK(h.ui->view() == v);
	}
}

TEST_CASE("view: zoomed, a pixel past the view's part of the screen shows no body of the bench: over the panels what is there at 1x (its self-test: no view's rectangle) (Stage 290)") {
	// (Stage 679) the panels open over the view: Storage pinned open, its pixels the same zoomed as at 1x; its self-test:
	// with no rectangle of the open panels the bench's bodies under it are seen
	Hand h;
	set_up(h);
	h.carry("item:flask", "outbox"); // (a vessel in the outbox: a panel's body, as it is at any view)
	REQUIRE(h.item("flask").place == "outbox");
	h.x = 960, h.y = 200;
	h.pause(0.2);
	float ax = 0, ay = 0;
	h.point("item:acid", ax, ay); // (the bench's, before Storage covers it)
	const auto pin = [&] {
		float nx = 0, ny = 0;
		h.point("booknote:storage", nx, ny);
		h.ui->pointer(nx, ny, false);
		h.ui->pointer(nx, ny, true);
		h.ui->pointer(nx, ny, false);
		h.ui->pointer(h.x, h.y, false);
	};
	pin();
	h.pause(0.2);
	const lab::OpticsScene whole = h.ui->optics();
	pin(); // (let go: the wheel over the bench zooms the view)
	h.ui->zoom(ax, ay, 4.0f);
	h.ui->pan(-500.0f, -300.0f); // (the bench's left and lower parts, under where Storage opens)
	h.pause(0.2);
	pin();
	h.pause(0.2);
	const lab::OpticsScene zoomed = h.ui->optics();
	const auto apart = [&](const lab::OpticsScene &z) {
		int n = 0;
		for (int y = 762; y < 1058; y += 7) {
			for (int x = 66; x < 1178; x += 7) { // (within Storage as it opens; Stage 779: from the screen's floating margin)
				const double a = lab::optics_cover(whole, x, y), b = lab::optics_cover(z, x, y);
				if (std::fabs(a - b) > 1e-6) {
					++n;
					if (std::getenv("LAB_290_PRINT") != nullptr) {
						MESSAGE("(" << x << ", " << y << "): " << a << " at 1x, " << b << " zoomed");
					}
				}
			}
		}
		return n;
	};
	CHECK(apart(zoomed) == 0);
	float fx = 0, fy = 0;
	REQUIRE(reach::locate(*h.ui, "item:flask", fx, fy));
	CHECK(lab::optics_cover(zoomed, static_cast<int>(fx), static_cast<int>(fy)) > 0.5); // (the flask itself, there)
	// the self-test: with no rectangle of the open panels the bench's bodies under Storage are seen
	lab::OpticsScene open = zoomed;
	for (int k = 6; k < 8; ++k) {
		open.table[static_cast<size_t>(k * 4 + 2)] = 0.0f;
	}
	CHECK(apart(open) > 0);
}

TEST_CASE("view: zoomed, a ray bent past the view's part of the screen comes to the room's wall as at 1x, not the screen's own (O18 at the view's edge; its self-test: the screen's wall behind glass) (Stage 294)") {
	// (the user: in any zoom the refraction bends the rays to the same background, as bright; the background does not
	// change for being off the view's part of the screen) the acid at the view's right edge: what its liquid bends right
	// lands past the view, where the screen at 1x has its own parts
	for (const float z : { 2.0f, 4.0f }) {
		CAPTURE(z);
		Hand h;
		set_up(h);
		h.pause(0.2);
		const lab::OpticsScene whole = h.ui->optics();
		const int b1 = lab::optics_body(whole, "acid");
		REQUIRE(b1 >= 0);
		const float *r1 = &whole.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + b1 * lab::optics_layout::BODY_VECS) * 4];
		float ax = 0, ay = 0;
		h.point("item:acid", ax, ay);
		h.ui->zoom(ax, ay, z);
		h.pause(0.2);
		// (the view's left edge on a whole pixel of the layout, so the glassware is laid out as at 1x)
		h.point("item:acid", ax, ay);
		const lab::View at = h.ui->view();
		h.ui->pan((at.x - std::round(at.x - (ROOM_X + ROOM_W - 0.5f * z * r1[2] - 6.0f - ax) / z)) * z, 0.0f);
		h.pause(0.2);
		const lab::View v = h.ui->view();
		REQUIRE(v.scale == z);
		REQUIRE(h.ui->scene_view() == v);
		const lab::OpticsScene zoomed = h.ui->optics();
		REQUIRE(zoomed.screen_wall_base > 0); // (zoomed: the screen's own wall, a ray's from past the view)
		// through its liquid (its glass foot is laid out anew at the view: no part of this)
		const float x0 = std::max(r1[0] - 10.0f, v.x + 1.0f), x1 = std::min(r1[0] + r1[2] + 10.0f, v.x + ROOM_W / v.scale - 1.0f);
		const float y0 = std::max(r1[1] + 0.3f * r1[3], v.y + 1.0f), y1 = std::min(r1[1] + 0.85f * r1[3], v.y + ROOM_H / v.scale - 1.0f);
		REQUIRE(x1 - x0 > 20.0f);
		REQUIRE(y1 - y0 > 20.0f);
		// the rays it holds: of the acid's, those landing past the view, on the screen
		int past = 0;
		for (double y = std::floor(y0) + 0.47; y < y1; y += 2.0) {
			for (double x = std::floor(x0) + 0.47; x < x1; x += 2.0) {
				const lab::OpticsRay r = lab::optics_ray(zoomed, ROOM_X + (x - v.x) * z, ROOM_Y + (y - v.y) * z, 553.0);
				// (Stage 679: the view reaches the screen's right edge; past it, off the screen)
				past += r.bent > 0 && r.lands && r.x >= ROOM_X + ROOM_W && r.y >= 0.0 && r.y < 1080.0 ? 1 : 0;
			}
		}
		CHECK(past > 20);
		CHECK(lab::check_O18(whole, zoomed, v.scale, v.x, v.y, ROOM_X, ROOM_Y, x0, y0, x1, y1, 1.0) == "");
		// the self-test: rays from within the view behind glass that read the screen's own wall (as Stage 290 had it)
		lab::OpticsScene screen = zoomed;
		screen.table[static_cast<size_t>(5 * 4 + 3)] = screen.table[static_cast<size_t>(10 * 4 + 3)];
		CHECK(lab::check_O18(whole, screen, v.scale, v.x, v.y, ROOM_X, ROOM_Y, x0, y0, x1, y1, 1.0) != "");
	}
}

// (Stage 333) a wall's table (lab/optics_scene.hpp), its vec4s from `at` on: the radiance at a place, the cell it is in
// on its row's profile (as the per-pixel source's wall_at reads it)
double wall_read(const std::vector<float> &t, size_t at, double x, double y) {
	using namespace lab::optics_layout;
	const auto v = [&](int i) { return static_cast<double>(t[(at + static_cast<size_t>(i)) * 4]); };
	const int m = static_cast<int>(v(0));
	const int profile = static_cast<int>(v(WALL_ROW_BASE + std::clamp(static_cast<int>(std::floor(y)), -1, WALL_ROWS)));
	int j = 0;
	while (j < m && v(WALL_BREAK_BASE + j) <= x) {
		++j;
	}
	return v(WALL_BREAK_BASE + m + profile * (m + 1) + j);
}

TEST_CASE("view: zoomed, the room a view in motion draws where none has shown a body is the room at 1x with the bench's plate at the radiance the pass shows it (its self-test: the room's table alone, no plate) (Stage 621)") {
	using namespace lab::optics_layout;
	Hand h;
	set_up(h);
	h.pause(0.2);
	const lab::OpticsScene whole = h.ui->optics();
	CHECK(whole.wall_tiles.empty()); // (at 1x: none, the room's table is the room at 1x)
	for (const float z : { 2.0f, 4.0f }) {
		CAPTURE(z);
		float ax = 0, ay = 0;
		h.point("item:acid", ax, ay);
		h.ui->zoom(ax, ay, z / h.ui->view().scale);
		h.pause(0.2);
		REQUIRE(h.ui->view().scale == z);
		const lab::OpticsScene zoomed = h.ui->optics();
		REQUIRE(zoomed.wall_tiles.size() > 4);
		const size_t first = static_cast<size_t>(zoomed.wall_tiles[0]);
		REQUIRE(first == 1);
		int samples = 0, same = 0, plate = 0, plate_seen = 0, plate_bare = 0;
		for (double y = 0.5; y < WALL_ROWS; y += 7.0) {
			for (double x = 0.5; x < WALL_COLUMNS; x += 41.0) {
				const double room = wall_read(whole.wall, 0, x, y), got = wall_read(zoomed.wall_tiles, first, x, y);
				++samples;
				if (std::abs(got - room) < 1.0e-6) {
					++same;
					continue;
				}
				// a place the plate takes: the pass shows the plate there, at the radiance drawn (to a fiftieth)
				++plate;
				double rgb[3];
				lab::optics_truth(whole, static_cast<int>(x), static_cast<int>(y), rgb);
				const double seen = 0.2126 * rgb[0] + 0.7152 * rgb[1] + 0.0722 * rgb[2];
				plate_seen += std::abs(got - seen) <= 0.02 * seen ? 1 : 0;
				plate_bare += std::abs(room - seen) <= 0.02 * seen ? 1 : 0;
			}
		}
		INFO("samples " << samples << ", the room at 1x " << same << ", the plate " << plate << " (as seen " << plate_seen << ", the room's table as seen " << plate_bare << ")");
		CHECK(plate > samples / 100); // (the bench's plate is drawn)
		CHECK(same + plate == samples);
		CHECK(plate_seen >= plate * 9 / 10);
		CHECK(plate_bare < plate / 10); // (the self-test: the room's table alone shows the wall where the plate is)
	}
}

TEST_CASE("view: zoomed, a person carries across the view's edge as at 1x: a supply out of the cabinet onto the bench, to the trash, to the outbox and back (Stage 290)") {
	std::vector<std::string> outcomes;
	for (const float zoom : { 1.0f, 3.0f }) {
		CAPTURE(zoom);
		Hand h;
		set_up(h);
		float ax = 0, ay = 0;
		h.point("item:acid", ax, ay);
		h.ui->zoom(ax, ay, zoom);
		h.pause(0.2);
		h.carry("item:beaker", "square:18,24"); // (a copy out of the cabinet, by its box at 1x, to a square at the view)
		bool out = false;
		for (const lab::ItemView &v : h.ui->lab().view().items) {
			out = out || (v.id == "beaker" && v.place == "bench");
		}
		INFO(h.ui->message());
		REQUIRE(out);
		h.carry("item:beaker", "outbox");
		CHECK(h.item("beaker").place == "outbox");
		h.carry("item:beaker", "square:18,24"); // (out of the outbox, onto the bench)
		CHECK(h.item("beaker").place == "bench");
		h.carry("item:flask", "trash");
		CHECK(h.ui->lab().view().trash.size() == 1);
		const lab::ItemView b = h.item("beaker");
		outcomes.push_back(b.place + " " + std::to_string(b.col) + "," + std::to_string(b.row) + " trash " + std::to_string(h.ui->lab().view().trash.size()));
	}
	CHECK(outcomes[0] == outcomes[1]);
}

TEST_CASE("view: zoomed, a bar is where the view puts its ends: a tripod's legs under its gauze, the room the same room larger over them (O18) (Stage 320)") {
	// the user's look (Stage 320): a beaker on its gauze over a burner, zoomed, showed its tripod's legs at the bench's
	// 1x places; a bar's rectangle is none, so the view took it for one past what it shows
	Hand h;
	h.must(R"({"do":"place","item":"beaker","at":[26, 18]})");
	h.must(R"({"do":"place","item":"burner","at":[26, 26]})");
	h.must(R"({"do":"heat","burner":"burner","vessel":"beaker"})");
	h.pause(0.4); // (its tripod unfolded: Stage 547)
	const lab::OpticsScene whole = h.ui->optics();
	float bx = 0, by = 0;
	h.point("item:burner", bx, by);
	h.ui->zoom(bx, by, 3.0f);
	h.pause(0.2);
	const lab::View v = h.ui->view();
	REQUIRE(v.scale == 3.0f);
	const lab::OpticsScene zoomed = h.ui->optics();
	// over the burner, its tripod's legs and the gauze, within what the view shows
	const float x0 = std::max(bx - 60, v.x + 1), x1 = std::min(bx + 60, v.x + ROOM_W / v.scale - 1);
	const float y0 = std::max(by - 80, v.y + 1), y1 = std::min(by + 20, v.y + ROOM_H / v.scale - 1);
	REQUIRE(x1 - x0 > 60);
	REQUIRE(y1 - y0 > 40);
	CHECK(lab::check_O18(whole, zoomed, v.scale, v.x, v.y, ROOM_X, ROOM_Y, x0, y0, x1, y1, 1.0) == "");
}

TEST_CASE("flame: a beaker on its gauze over a lit burner is its flame's floor: the flame's box ends at the beaker's bottom and spreads wider than it stands free (Stage 320)") {
	// where a flame's name reaches along a row and up its axis, by the screen's names (its box, flame_open)
	const auto reach = [](Hand &h, float x, float y, float dx, float dy) {
		float at = 0.0f;
		while (at < 400.0f && h.ui->name_at(x + dx * (at + 1.0f), y + dy * (at + 1.0f)) == "flame:burner") {
			at += 1.0f;
		}
		return at;
	};
	const auto widest = [&](Hand &h, float x, float y0, float y1) {
		float most = 0.0f;
		for (float y = y0; y <= y1; y += 1.0f) {
			if (h.ui->name_at(x, y) == "flame:burner") {
				most = std::max(most, reach(h, x, y, 1.0f, 0.0f));
			}
		}
		return most;
	};
	Hand free;
	free.must(R"({"do":"place","item":"burner","at":[26, 26]})");
	free.must(R"({"do":"valve","burner":"burner","to":1.0})");
	free.frame();
	float fx = 0, fy = 0;
	free.point("flame:burner", fx, fy);
	const float free_top = fy - reach(free, fx, fy, 0.0f, -1.0f);
	const float free_wide = widest(free, fx, free_top, fy + 10.0f);
	Hand h;
	h.must(R"({"do":"place","item":"beaker","at":[26, 18]})");
	h.must(R"({"do":"place","item":"burner","at":[26, 26]})");
	h.must(R"({"do":"heat","burner":"burner","vessel":"beaker"})");
	h.must(R"({"do":"valve","burner":"burner","to":1.0})");
	h.frame();
	float x = 0, y = 0;
	h.point("flame:burner", x, y);
	CHECK(x == doctest::Approx(fx));
	const float top = y - reach(h, x, y, 0.0f, -1.0f);
	// (locate's point is 0.6 of its box down from its top: its box's height the reach up from it over 0.4; the burner
	// stands higher under its tripod, so their heights are compared, not their tops)
	const float free_high = (fy - free_top) / 0.4f, high = (y - top) / 0.4f, wide = widest(h, x, top, y + 10.0f);
	MESSAGE("free: " << free_high << " px high, " << free_wide << " px from its axis; under the beaker: " << high << " px high, " << wide << " px from its axis");
	CHECK(high < 0.9f * free_high); // (the beaker stands within its free flame)
	CHECK(h.ui->name_at(x, top - 1.5f) == "item:beaker"); // (what is over it is the beaker)
	CHECK(wide > free_wide); // (it goes out along the floor)
}

TEST_CASE("flame: a flask heated over a lit spirit burner, its wick up and its burning settled, meets its flame: the flame's box ends at the flask's bottom, no taller than it stands free (Stage 616)") {
	const auto reach = [](Hand &h, float x, float y, float dx, float dy) {
		float at = 0.0f;
		while (at < 400.0f && h.ui->name_at(x + dx * (at + 1.0f), y + dy * (at + 1.0f)) == "flame:lamp") {
			at += 1.0f;
		}
		return at;
	};
	const auto widest = [&](Hand &h, float x, float y0, float y1) {
		float most = 0.0f;
		for (float y = y0; y <= y1; y += 1.0f) {
			if (h.ui->name_at(x, y) == "flame:lamp") {
				most = std::max(most, reach(h, x, y, 1.0f, 0.0f));
			}
		}
		return most;
	};
	const auto burning = [](Hand &h) {
		double b = 0.0;
		for (const lab::ItemView &v : h.ui->lab().view().items) {
			b = v.id == "lamp" ? v.burning : b;
		}
		return b;
	};
	// (its flame as big as what it burns: two minutes, its wick and the flask warmed, its burning settled)
	Hand free(true, "data/benches/combustion.json");
	free.must(R"({"do":"place","item":"lamp","at":[26, 26]})");
	free.must(R"({"do":"light","burner":"lamp"})");
	free.must(R"({"do":"valve","burner":"lamp","to":1.0})");
	free.must(R"({"do":"wait","seconds":120})");
	for (int k = 0; k < 10; ++k) {
		free.frame();
	}
	float fx = 0, fy = 0;
	free.point("flame:lamp", fx, fy);
	const float free_top = fy - reach(free, fx, fy, 0.0f, -1.0f);
	const float free_wide = widest(free, fx, free_top, fy + 10.0f);
	Hand h(true, "data/benches/combustion.json");
	h.must(R"({"do":"place","item":"lamp","at":[26, 26]})");
	h.must(R"({"do":"heat","burner":"lamp","vessel":"flask"})");
	h.must(R"({"do":"light","burner":"lamp"})");
	h.must(R"({"do":"valve","burner":"lamp","to":1.0})");
	h.must(R"({"do":"wait","seconds":120})");
	for (int k = 0; k < 10; ++k) {
		h.frame(); // (a wait's one long step, then the frames' short ones: its burning settles within a few)
	}
	float x = 0, y = 0;
	h.point("flame:lamp", x, y);
	const float top = y - reach(h, x, y, 0.0f, -1.0f);
	const float free_high = (fy - free_top) / 0.4f, high = (y - top) / 0.4f, wide = widest(h, x, top, y + 10.0f);
	MESSAGE("free, burning " << burning(free) << ": " << free_high << " px high, " << free_wide << " px from its axis; under the flask, burning " << burning(h) << ": " << high << " px high, " << wide << " px from its axis; over it " << h.ui->name_at(x, top - 1.5f));
	// (Stage 1014) solved steady, a settled ethanol flame stands 35 px, short of a flask on its tripod (the bench's gap,
	// 51 mm): only its puffs reached it before. Its box ends where it ends, under the flask or at it, never through it
	CHECK(h.ui->name_at(x, top - 1.5f) != "flame:lamp");
	CHECK(high <= free_high + 1.0f);
	// (settled, an ethanol lamp's flame only just reaches a flask on its tripod: its box's top the flask's bottom, no
	// floor engaged, so no wider; one burning harder spreads along it, as test_flame_floor's spirit floors show)
	CHECK(wide >= free_wide - 1.0f);
}

TEST_CASE("water tap: at a person's pace, chosen and its handle dragged open in Details, its stream falls into the dish slid under it, frame by frame, and dragged shut it stops (Stage 1164)") {
	Hand hand(true, "data/benches/lab.json");
	std::string why;
	auto tapped = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "tap", "kind": "water_tap", "at": [14, 9]},
		{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 1000, "wall": "glass", "wall_g": 350, "at": [30, 17]}]})", why);
	REQUIRE_MESSAGE(tapped != nullptr, why);
	hand.ui = std::move(tapped);
	hand.ui->set_clock([&hand] { return hand.clock_ms; });
	hand.ui->whole_view();
	hand.pause(0.5);
	hand.move_to("item:tap", 50);
	hand.pause(0.3);
	hand.down = true;
	hand.mods = lab::Ui::ModRight;
	hand.frame();
	hand.pause(0.1);
	hand.down = false;
	hand.frame();
	hand.mods = 0;
	hand.pause(0.4);
	CHECK(hand.item("tap").runs_into.empty()); // (the dish is not under it yet)
	hand.must(R"({"do": "place", "item": "dish", "at": [18, 14]})");
	CHECK(hand.item("tap").runs_into == "dish");
	hand.move_to("valve:tap@0.4", 50); // its handle's slider in Details
	hand.down = true;
	hand.frame();
	hand.pause(0.6);
	const double open = hand.item("tap").cap;
	hand.down = false;
	hand.frame();
	CHECK(open == doctest::Approx(0.4).epsilon(0.05));
	float bx = 0.0f, by = 0.0f;
	CHECK(hand.ui->locate("record:tap:tap", bx, by)); // the notebook takes how far open it is, not its main's mL
	CHECK_FALSE(hand.ui->locate("record:tap:liquid_ml", bx, by));
	double was = hand.item("dish").liquid_ml;
	int back = 0;
	for (int f = 0; f < 90; ++f) { // it only rises, in every frame
		hand.frame();
		const double ml = hand.item("dish").liquid_ml;
		back += ml < was - 0.01 ? 1 : 0;
		was = ml;
	}
	CHECK(back == 0);
	CHECK(was > 20.0);
	hand.must(R"({"do": "cap", "item": "tap", "to": 0})");
	hand.pause(1.0);
	const double shut = hand.item("dish").liquid_ml;
	hand.pause(0.5);
	CHECK(hand.item("dish").liquid_ml == doctest::Approx(shut).epsilon(1e-3));
}

TEST_CASE("names: at a person's pace, a jar pointed at and chosen has its substance's everyday and scientific names and its formula read in Details, frame by frame, and they stay while the pointer goes there (Stage 1163)") {
	Hand hand;
	hand.must(R"({"do": "place", "item": "jar", "at": [22, 21]})");
	hand.must(R"({"do": "place", "item": "acid", "at": [34, 21]})");
	hand.pause(0.5);
	hand.move_to("booknote:details");
	hand.pause(0.3);
	hand.click(); // (pinned open)
	const auto drawn = [&](const std::string &words) {
		const lab::DrawList &list = hand.ui->draw();
		return std::any_of(list.commands.begin(), list.commands.end(), [&](const lab::DrawCommand &c) {
			return c.type == lab::DrawCommand::Text && std::string(&list.text[static_cast<size_t>(c.first)]).find(words) != std::string::npos;
		});
	};
	CHECK_FALSE(drawn("copper(II) carbonate hydroxide"));
	const auto chosen = [&](const std::string &item) { // a right-click's choice: its Details, told
		hand.move_to(item, 50);
		hand.pause(0.3);
		hand.down = true;
		hand.mods = lab::Ui::ModRight;
		hand.frame();
		hand.pause(0.1);
		hand.down = false;
		hand.frame();
		hand.mods = 0;
		hand.pause(0.5);
	};
	chosen("item:jar");
	CHECK(drawn("malachite (")); // its everyday name, then the scientific one
	CHECK(drawn("copper(II) carbonate hydroxide"));
	CHECK(drawn("Cu2CO3(OH)2"));
	// the pointer over to the panel, slowly: the names are there in every frame on the way
	int without = 0;
	const float sx = hand.x, sy = hand.y;
	float tx = 0, ty = 0;
	hand.point("booknote:details", tx, ty);
	for (int f = 1; f <= 60; ++f) {
		const float t = static_cast<float>(f) / 60.0f;
		hand.x = sx + (tx - sx) * t;
		hand.y = sy + (ty - sy) * t;
		hand.frame();
		without += drawn("malachite (") ? 0 : 1;
	}
	CHECK(without == 0);
	// another chosen: its names in the jar's place
	chosen("item:acid");
	CHECK(drawn("sulfuric acid"));
	CHECK_FALSE(drawn("malachite ("));
}

// (Stage 1669, the Judge's mend) a pan at the farthest zoom out holds the grid's range widened to where the view stands.
TEST_CASE("view: a pan at the farthest zoom out stays on the grid, and from off it only comes nearer, by the hand's own step (Stage 1669)") {
	const lab::ViewRoom room{ ROOM_X, ROOM_Y, ROOM_W, ROOM_H };
	const lab::ViewRoom limit{ 400, 440, 1120, 640 };
	const float least = lab::view_least(room, limit);
	// (the height is the tighter side: the room is wider than the grid, so x has nothing to pan to)
	lab::View on;
	on.scale = least;
	on.x = limit.x + 1e-4f; // (a glide's rounding away from the grid's edge)
	on.y = limit.y + 3e-4f;
	for (const float d : { 400.0f, -400.0f }) {
		lab::View v = lab::view_within(on, room, limit);
		for (int k = 0; k < 6; ++k) {
			v = lab::view_panned_limited(v, room, d, d, limit);
		}
		CAPTURE(d);
		const float centre_x = limit.x + (limit.w - ROOM_W / v.scale) / 2.0f; // (the room is wider than the grid: centred, nothing to pan to)
		CHECK(v.x == doctest::Approx(centre_x).epsilon(1e-4));
		CHECK(v.y >= limit.y - 0.01f);
		CHECK(v.y + ROOM_H / v.scale <= limit.y + limit.h + 0.01f);
	}
	// off the grid (left of it): outward moves nothing, inward by the hand's own step
	lab::View off = on;
	off.x = limit.x - 200.0f;
	off.y = limit.y;
	const lab::View out = lab::view_panned_limited(off, room, 60.0f, 0.0f, limit); // (the hand drags the room right: the view's x falls)
	CHECK(out.x == doctest::Approx(off.x));
	const lab::View in = lab::view_panned_limited(off, room, -60.0f, 0.0f, limit);
	CHECK(in.x == doctest::Approx(off.x + 60.0f / off.scale));
}
