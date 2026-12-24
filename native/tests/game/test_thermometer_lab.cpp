// A thermometer of mercury in glass, in the lab (GAME_SPEC §13; Stage 100): an item whose bulb is a sealed vessel of
// mercury and whose stem is the core's tube; it reads where its own thread stands on a scale made at the ice point and
// the steam point.
#include "lab/conditions.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"

#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <cmath>
#include <memory>
#include <string>
#include <vector>

using lab::ItemView;
using lab::LabView;

namespace {

std::unique_ptr<lab::Lab> open(const std::string &bench) {
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}

ItemView item(lab::Lab &l, const std::string &id) {
	for (const ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no " << id);
	return ItemView{};
}

const char *THERMOMETER = R"({"id": "thermo", "at": [2, 2], "kind": "vessel", "volume_ml": 0.6, "wall": "glass", "glassware": "thermometer", "wall_g": 0.5})";

std::string bench(const std::string &items, double celsius = 25.0) {
	return R"({"format": "chem-bench/2", "grid": [28, 14], "room": {"celsius": )" + std::to_string(celsius) + R"(, "air_mol": 1000}, "items": [)" + items + "]}";
}

std::string beaker(const char *id, int col, double celsius, double grams = 150.0) {
	return std::string(R"({"id": ")") + id + R"(", "at": [)" + std::to_string(col) + R"(, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 100, "celsius": )" + std::to_string(celsius) +
		   R"(, "contents": {"water": {"g": )" + std::to_string(grams) + "}}}";
}

} // namespace

TEST_CASE("thermometer lab: a mercury thermometer on the bench at 25 C reads 24.9 on its own scale (an even scale between the ice point and the steam point: mercury's expansion bends); its thread stands 56 mm up its stem, 1.44 mm a degree over its ice mark at 20 mm; its bulb is sealed and brim-full of mercury; the lab conserves, every invariant on every step (Stage 100)") {
	auto l = open(bench(THERMOMETER));
	l->set_checking(true);
	ok(*l, R"({"do":"wait","seconds":5})");
	const ItemView v = item(*l, "thermo");
	REQUIRE(v.thermometer);
	MESSAGE("it reads " << v.reads_c << " C; its thread " << 10.0 * v.thread_cm << " mm up its stem; its bulb at " << v.celsius << " C, " << v.pressure_kpa << " kPa");
	CHECK(std::fabs(v.reads_c - 24.89) < 0.02);
	CHECK(std::fabs(v.celsius - 25.0) < 0.01);
	const lab::glass::Vessel *g = lab::glass::find("thermometer", 0.6);
	REQUIRE(g != nullptr);
	MESSAGE("its bulb holds " << g->capacity() << " mL");
	CHECK(10.0 * v.thread_cm == doctest::Approx(20.0 + 24.89 * 1.444).epsilon(0.01));
	CHECK(v.sealed);
	CHECK(v.pressure_kpa < 30.0); // its mercury under its thread's weight and its end's push alone: nothing over it
	const std::optional<double> reads = lab::measure(l->view(), lab::Quantity{ "thermo", "reading_c", "g" });
	REQUIRE(reads.has_value());
	CHECK(*reads == doctest::Approx(v.reads_c));
	const LabView view = l->view();
	CHECK(view.conserved);
	REQUIRE(view.tubings.size() == 1);
	CHECK(view.tubings[0].stem);
	CHECK(view.tubings[0].bore_mm == doctest::Approx(0.3));
	CHECK(view.tubings[0].wall_mm == doctest::Approx(2.85));
	CHECK(view.tubings[0].length_cm == doctest::Approx(20.0));
	CHECK_FALSE(l->failed());
}

TEST_CASE("thermometer lab: stood in a beaker of water at 5 C and then in one at 60 C it comes to read each water's own temperature, less what its thread out of the water is short by; out on the bench again it comes back to the room's; it lags (Stage 100)") {
	auto l = open(bench(std::string(THERMOMETER) + ", " + beaker("cold", 8, 5.0) + ", " + beaker("hot", 14, 60.0)));
	l->set_checking(true);
	ok(*l, R"({"do":"stand","item":"thermo","in":"cold"})");
	ok(*l, R"({"do":"wait","seconds":2})");
	const double early = item(*l, "thermo").reads_c;
	CHECK(early < 24.0); // on its way
	CHECK(early > item(*l, "cold").celsius + 1.0); // and not there yet
	ok(*l, R"({"do":"wait","seconds":300})"); // (still water about a bulb all but at its temperature moves little: minutes)
	{
		const ItemView t = item(*l, "thermo"), w = item(*l, "cold");
		MESSAGE("in the cold water (" << w.celsius << " C) it reads " << t.reads_c << " C; its bulb at " << t.celsius);
		CHECK(std::fabs(t.celsius - w.celsius) < 0.3); // (the water in layers: its bulb at the floor, the reading the vessel's mean)
		CHECK(std::fabs(t.reads_c - w.celsius) < 0.3);
	}
	ok(*l, R"({"do":"stand","item":"thermo","in":"hot"})");
	ok(*l, R"({"do":"wait","seconds":120})");
	{
		const ItemView t = item(*l, "thermo"), w = item(*l, "hot");
		MESSAGE("in the hot water (" << w.celsius << " C) it reads " << t.reads_c << " C; its bulb at " << t.celsius);
		CHECK(std::fabs(t.celsius - w.celsius) < 0.3); // (the water in layers: its bulb at the floor, the reading the vessel's mean)
		CHECK(t.reads_c < w.celsius + 0.05); // its scale's bend, and the stem out of the water cooler: it reads a little low
		CHECK(t.reads_c > w.celsius - 0.8);
	}
	ok(*l, R"({"do":"place","item":"thermo","at":[2,2]})");
	ok(*l, R"({"do":"wait","seconds":60})");
	CHECK(item(*l, "thermo").reads_c > 40.0); // in the room's air it is slow: minutes
	ok(*l, R"({"do":"wait","seconds":3600})");
	CHECK(std::fabs(item(*l, "thermo").reads_c - 24.89) < 0.2);
	CHECK(l->view().conserved);
	CHECK_FALSE(l->failed());
}

TEST_CASE("thermometer lab: stood in cold water and then in hot, its closure takes a few dozen halvings, not thousands: none of its steps halves its spans past its budget (Stage 132)") {
	// (the 0.1 J floor on hidden heat let this run's steps grow; one of 3.15 s, at 438 s, closed at no span length and
	// was halved to 1/480 s everywhere: 2,047 halvings and two minutes)
	// (the commands of the case above, which reach it)
	auto l = open(bench(std::string(THERMOMETER) + ", " + beaker("cold", 8, 5.0) + ", " + beaker("hot", 14, 60.0)));
	ok(*l, R"({"do":"stand","item":"thermo","in":"cold"})");
	ok(*l, R"({"do":"wait","seconds":2})");
	ok(*l, R"({"do":"wait","seconds":300})");
	ok(*l, R"({"do":"stand","item":"thermo","in":"hot"})");
	ok(*l, R"({"do":"wait","seconds":120})");
	ok(*l, R"({"do":"place","item":"thermo","at":[2,2]})");
	ok(*l, R"({"do":"wait","seconds":60})");
	MESSAGE("the closure's halvings in all " << l->closure_halvings());
	CHECK(l->closure_halvings() < 600);
	CHECK_FALSE(l->failed());
}

TEST_CASE("thermometer lab: saved in a bath and loaded, the same lab, and it goes on the same (Stage 100)") {
	auto l = open(bench(std::string(THERMOMETER) + ", " + beaker("hot", 14, 60.0)));
	ok(*l, R"({"do":"stand","item":"thermo","in":"hot"})");
	ok(*l, R"({"do":"wait","seconds":3})");
	const std::string saved = l->save();
	std::string why;
	auto again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	ok(*l, R"({"do":"wait","seconds":5})");
	ok(*again, R"({"do":"wait","seconds":5})");
	CHECK(again->digest() == l->digest());
	CHECK(item(*again, "thermo").reads_c == doctest::Approx(item(*l, "thermo").reads_c));
}

TEST_CASE("thermometer lab: its stem is sealed to its bulb (not taken off; no tubing's end lies in its bulb); it is not stirred, nor put on a mouth; one taken from Supplies comes with its stem and reads the room, the lab conserving (Stage 100)") {
	const char *supply = R"({"id": "spare", "kind": "vessel", "volume_ml": 0.6, "wall": "glass", "glassware": "thermometer", "wall_g": 0.5})";
	auto l = open(bench(std::string(THERMOMETER) + ", " + beaker("cold", 8, 5.0) + ", " + supply));
	l->set_checking(true);
	std::string why;
	CHECK_FALSE(l->command(R"({"do":"untube","tubing":"thermo~stem"})", why));
	CHECK(why.find("sealed") != std::string::npos);
	CHECK_FALSE(l->command(R"({"do":"stir","vessel":"thermo"})", why));
	CHECK_FALSE(l->command(R"({"do":"attach","item":"thermo","to":"cold"})", why));
	// a tubing laid down into where its bulb stands ends in the room's air, not in the bulb
	ok(*l, R"({"do":"tubing","id":"t","path":[[8.5, 6.0], [8.5, 30.0]]})");
	for (const lab::TubingView &t : l->view().tubings) {
		if (t.id == "t") {
			CHECK(t.a.item < 0);
			CHECK(t.b.item < 0);
		}
	}
	ok(*l, R"({"do":"untube","tubing":"t"})");
	// from Supplies
	ok(*l, R"({"do":"take","supply":"spare"})");
	ok(*l, R"({"do":"place","item":"spare","at":[20,2]})");
	ok(*l, R"({"do":"wait","seconds":5})");
	const ItemView v = item(*l, "spare");
	REQUIRE(v.thermometer);
	CHECK(std::fabs(v.reads_c - 24.89) < 0.05);
	const LabView view = l->view();
	size_t stems = 0;
	for (const lab::TubingView &t : view.tubings) {
		stems += t.stem ? 1 : 0;
	}
	CHECK(stems == 2);
	CHECK(view.conserved);
	// and the first, moved along the bench: its stem with it
	ok(*l, R"({"do":"place","item":"thermo","at":[4,2]})");
	ok(*l, R"({"do":"wait","seconds":1})");
	for (const lab::TubingView &t : l->view().tubings) {
		if (t.id == "thermo~stem") {
			CHECK(t.path.front()[0] == doctest::Approx(4.5 * lab::glass::square_cm()));
		}
	}
	CHECK(l->view().conserved);
	CHECK_FALSE(l->failed());
}

TEST_CASE("thermometer lab: stood in oil at 150 C its thread runs to its stem's top at 124 C and its bulb bursts, its glass holding 2 MPa: it is broken, its stem comes off with what it held, and the lab goes on, conserving (Stage 100)") {
	const std::string oil = R"({"id": "oil", "at": [8, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 100, "celsius": 150, "contents": {"dodecane": {"g": 110}}})";
	auto l = open(bench(std::string(THERMOMETER) + ", " + oil));
	ok(*l, R"({"do":"stand","item":"thermo","in":"oil"})");
	double most = 0.0;
	bool burst = false;
	for (int second = 0; second < 240 && !burst; ++second) {
		ok(*l, R"({"do":"wait","seconds":1})");
		const ItemView v = item(*l, "thermo");
		burst = v.burst;
		most = burst ? most : std::max(most, v.reads_c);
	}
	MESSAGE("the most it read: " << most << " C");
	CHECK(burst);
	CHECK(most > 110.0);
	CHECK(most < 126.0);
	ok(*l, R"({"do":"wait","seconds":5})");
	const LabView view = l->view();
	for (const lab::TubingView &t : view.tubings) {
		CHECK_FALSE(t.stem);
	}
	CHECK(view.conserved);
	CHECK_FALSE(l->failed());
}

namespace {

void completed(pupil::Pupil &p) {
	REQUIRE(p.tutorial().state == lab::TutorialView::Complete);
	CHECK(p.ui->lab().view().conserved);
	CHECK(p.drawn("Tutorial complete"));
}

} // namespace

TEST_CASE("experiment thermometer: followed with its own gestures, strict, it completes: read in the room, at its ice mark in the ice water, and at the hot water's temperature after its lag; its readout says what it reads; its report holds (Stage 100)") {
	pupil::Pupil p("data/benches/thermometer.json", "data/tutorials/thermometer.json");
	p.click("item:thermo");
	p.ui->frame(1.0 / 60.0);
	CHECK(p.drawn("mercury thermometer: it reads 19.9 C"));
	pupil::follow_through(p, 3600);
	completed(p);
	const LabView view = p.ui->lab().view();
	for (const ItemView &v : view.items) {
		if (v.id == "thermo") {
			CHECK(v.stands_in == "hot");
			MESSAGE("in the hot water it reads " << v.reads_c << " C");
			CHECK(v.reads_c > 50.0);
		}
	}
	p.click("report:0");
	p.type("0.0");
	p.click("report:1:0"); // climbs over some seconds
	p.click("report:2:0"); // its own mercury
	p.click("report:check");
	p.ui->frame(1.0 / 60.0);
	CHECK(!p.drawn("not quite"));
	CHECK(!p.drawn("yours is off by"));
	CHECK(!p.drawn("cannot be worked out")); // (Stage 199) every truth worked out
}

TEST_CASE("experiment thermometer: played as a person plays it, strict, it completes (Stage 100)") {
	pupil::Pupil p("data/benches/thermometer.json", "data/tutorials/thermometer.json");
	pupil::play_as_person(p, 3600);
	completed(p);
}

TEST_CASE("experiment thermometer: followed with its own gestures, free, it completes; saved in the ice water and loaded, the same lab (Stage 100)") {
	pupil::Pupil p("data/benches/thermometer.json", "data/tutorials/thermometer.json", false);
	pupil::follow_through(p, 3600);
	completed(p);
	const std::string saved = p.ui->lab().save();
	std::string why;
	auto again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == p.ui->lab().digest());
}

TEST_CASE("thermometer ui: picked up and carried by hand, at a person's pace, the whole thermometer goes with the pointer, its stem over its bulb, from the bench and out of a bath; put down, its stem is where it was drawn (Stage 100; the user, 2026-12-01: \"The whole thermometer should be picked up, liquid and glass and everything included\")") {
	using namespace lab::optics_layout;
	pupil::Pupil p("data/benches/thermometer.json", "data/tutorials/thermometer.json", false);
	p.frames(30);
	// the stem's sections as drawn: their middle across, and their lowest edge, pixels
	const auto stem = [&](float &x, float &bottom) {
		const lab::OpticsScene &s = p.ui->optics();
		REQUIRE_FALSE(s.sections.empty());
		float left = 1e9f, right = -1e9f;
		bottom = -1e9f;
		for (const lab::OpticsSection &sec : s.sections) {
			const float *r = &s.table[static_cast<size_t>(HEADER_VECS + sec.body * BODY_VECS + RECT) * 4];
			if (r[0] + r[2] <= 255.0f || r[0] >= 3000.0f) {
				continue; // (Stage 246) the cabinet's glass tubing, across its box left of the bench (Stage 679: in its panel's space)
			}
			left = std::min(left, r[0]);
			right = std::max(right, r[0] + r[2]);
			bottom = std::max(bottom, r[1] + r[3]);
		}
		x = 0.5f * (left + right);
	};
	for (const char *from : { "bench", "hot" }) {
		CAPTURE(from);
		if (std::string(from) == "hot") {
			std::string why;
			REQUIRE_MESSAGE(p.ui->lab().command(R"({"do":"stand","item":"thermo","in":"hot"})", why), why);
			p.frames(30);
		}
		float bx = 0, by = 0, sx = 0, sb = 0;
		p.at("item:thermo", bx, by);
		stem(sx, sb);
		CHECK(std::fabs(sx - bx) < 6.0f); // standing: the stem over its bulb
		// picked up (a click) by its bulb's middle, and carried 200 px aside (onto clear bench) and 60 up, a frame at a
		// time: the bulb is held where the pointer is
		const float to_x = bx + (std::string(from) == "hot" ? 200.0f : -200.0f), to_y = by - 60.0f;
		p.ui->pointer(bx, by, false);
		p.ui->pointer(bx, by, true);
		p.ui->pointer(bx, by, false);
		p.frames(10);
		p.move(bx, by, to_x, to_y, false);
		p.frames(10);
		float cx = 0, cb = 0;
		stem(cx, cb);
		MESSAGE("the bulb in hand at " << to_x << ", " << to_y << "; the stem's middle at " << cx << ", its foot at " << cb << " (it stood at " << sx << ")");
		CHECK(std::fabs(cx - to_x) < 6.0f); // its stem with it, not where it stood
		CHECK(cb < to_y); // over the bulb's middle
		CHECK(cb > to_y - 30.0f); // and on its top
		// put down on the bench where it is
		p.ui->pointer(to_x, to_y, true);
		p.ui->pointer(to_x, to_y, false);
		p.frames(30);
		float dx = 0, dy = 0, ex = 0, eb = 0;
		p.at("item:thermo", dx, dy);
		stem(ex, eb);
		CHECK(std::fabs(ex - dx) < 6.0f);
		CHECK(p.ui->lab().view().conserved);
	}
}

TEST_CASE("thermometer ui: standing in a beaker, clicked (pressed and let go where it is), its stem is drawn as it stands, at the press and after it (Stage 985: it was drawn in hand, unlifted, for the click's length, at once both ways; SM1)") {
	using namespace lab::optics_layout;
	pupil::Pupil p("data/benches/thermometer.json", "data/tutorials/thermometer.json", false);
	std::string why;
	REQUIRE_MESSAGE(p.ui->lab().command(R"({"do":"stand","item":"thermo","in":"cold"})", why), why);
	p.frames(60);
	// the stem's sections as drawn: each one's rectangle (on the bench, not the cabinet's)
	const auto stem = [&]() {
		std::vector<float> out;
		const lab::OpticsScene &s = p.ui->optics();
		for (const lab::OpticsSection &sec : s.sections) {
			const float *r = &s.table[static_cast<size_t>(HEADER_VECS + sec.body * BODY_VECS + RECT) * 4];
			if (r[0] + r[2] <= 255.0f || r[0] >= 3000.0f) {
				continue;
			}
			out.insert(out.end(), r, r + 4);
		}
		return out;
	};
	const std::vector<float> stands = stem();
	REQUIRE_FALSE(stands.empty());
	float bx = 0, by = 0;
	p.at("item:thermo", bx, by);
	p.ui->pointer(bx, by, false);
	p.frames(1);
	p.ui->pointer(bx, by, true); // pressed
	p.frames(1);
	CHECK(stem() == stands);
	p.frames(20); // (a person's click: a third of a second down)
	CHECK(stem() == stands);
	p.ui->pointer(bx, by, false); // let go
	p.frames(1);
	CHECK(stem() == stands);
}
