// A liquid's end pulls, in the lab (GAME_SPEC §6 Tubes, §13.7; Stage 100): capillary tubing on the bench, the
// experiment `capillary` (three tubes of 2, 1 and 0.5 mm standing in a beaker of water: the water stands higher the
// finer the bore, Jurin's height; the beaker taken away, each keeps what its pull holds).
#include "chem/conduit.hpp"
#include "lab/conditions.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <cmath>
#include <string>
#include <vector>

using lab::ItemView;
using lab::LabView;
using lab::TubingView;
using lab::TutorialView;
using pupil::Pupil;

namespace {

constexpr double GRAVITY = 9.80665;

const TubingView &tubing(const LabView &view, const std::string &id) {
	for (const TubingView &t : view.tubings) {
		if (t.id == id) {
			return t;
		}
	}
	FAIL("no tubing " << id);
	return view.tubings.front();
}

// Jurin's height of water at 20 C in a bore (mm), mm: 4 sigma / (rho g D), by the model's own surface tension
double jurin_mm(double bore_mm) {
	return 4.0 * chem::surface_tension(293.15) / (998.2 * GRAVITY * bore_mm * 1e-3) * 1e3;
}

void completed(Pupil &p) {
	REQUIRE(p.tutorial().state == TutorialView::Complete);
	CHECK(p.ui->lab().view().conserved);
	CHECK(p.drawn("Tutorial complete"));
}

} // namespace

TEST_CASE("capillary lab: glass tubing is laid with a bore down to half a millimetre, its wall a millimetre and its bends no tighter than its own outer diameter; a finer one is refused; the screen offers 12, 2, 1 and 0.5 mm in turn after the stock's (Stage 100)") {
	namespace glass = lab::glass;
	CHECK(glass::tubing_bore_least() == doctest::Approx(0.05));
	const glass::GlassTubing fine = glass::tubing_of(0.05);
	CHECK(fine.wall == doctest::Approx(0.1));
	CHECK(fine.bend >= fine.bore + 2.0 * fine.wall - 1e-12);
	CHECK(glass::tubing_of(0.2).bend == doctest::Approx(0.4)); // (as Stage 98 had a bore of 2 mm)
	CHECK(glass::tubing_of(1.2).bend == doctest::Approx(2.4));
	const std::vector<double> offered = glass::tubing_bores_offered();
	REQUIRE(offered.size() == 4);
	CHECK(offered[0] == doctest::Approx(glass::tubing_bore_wide()));
	CHECK(offered[3] == doctest::Approx(0.05));
	Pupil p("data/benches/capillary.json", "data/tutorials/capillary.json", false);
	std::string why;
	CHECK(p.ui->lab().command(R"({"do":"tubing","id":"extra","path":[[60.0, 10.2127], [70.0, 10.2127]],"bore_mm":0.5})", why));
	CHECK_FALSE(p.ui->lab().command(R"({"do":"tubing","id":"hair","path":[[60.0, 13.617], [70.0, 13.617]],"bore_mm":0.3})", why));
	CHECK(why.find("0.5") != std::string::npos);
	// the button, pressed again before a point is laid: each bore in turn
	p.click("tubing:new");
	std::vector<std::string> shown;
	for (int k = 0; k < 6; ++k) {
		p.ui->frame(1.0 / 60.0);
		for (const char *label : { "tubing 4 mm", "tubing 12 mm", "tubing 2 mm", "tubing 1 mm", "tubing 0.5 mm" }) {
			if (p.drawn(label)) {
				shown.push_back(label);
			}
		}
		p.click("tubing:new");
	}
	CHECK(shown == std::vector<std::string>{ "tubing 4 mm", "tubing 12 mm", "tubing 2 mm", "tubing 1 mm", "tubing 0.5 mm", "tubing 4 mm" });
}

TEST_CASE("capillary lab: three tubes standing in a beaker of water at 20 C: the water stands Jurin's height over the beaker's in each, 14.9, 29.7 and 59.4 mm in bores of 2, 1 and 0.5 mm; the readout says so of the one pointed at; the lab conserves (Stage 100)") {
	Pupil p("data/benches/capillary.json", "data/tutorials/capillary.json", false);
	p.frames(1200);
	const LabView view = p.ui->lab().view();
	REQUIRE(view.tubings.size() == 3);
	for (const auto &[id, bore] : { std::pair<const char *, double>{ "t2", 2.0 }, { "t1", 1.0 }, { "t05", 0.5 } }) {
		CAPTURE(id);
		const TubingView &t = tubing(view, id);
		CHECK(t.bore_mm == doctest::Approx(bore));
		REQUIRE(t.dips);
		CHECK(t.a.item >= 0); // its lower end in the beaker
		CHECK(t.b.item < 0); // its upper end open to the room
		CHECK(10.0 * t.rise_cm == doctest::Approx(jurin_mm(bore)).epsilon(0.01));
		const std::optional<double> rise = lab::measure(view, lab::Quantity{ id, "rise_mm", "g" }), column = lab::measure(view, lab::Quantity{ id, "column_mm", "g" });
		REQUIRE(rise.has_value());
		REQUIRE(column.has_value());
		CHECK(*rise == doctest::Approx(10.0 * t.rise_cm));
		CHECK(*column > *rise + 20.0); // (and what stands in it under the beaker's surface)
		MESSAGE(std::string(id) << ": " << *rise << " mm over the beaker's water; Jurin's " << jurin_mm(bore) << "; " << *column << " mm of water in it");
	}
	CHECK(jurin_mm(1.0) == doctest::Approx(29.72).epsilon(2e-3));
	CHECK(view.conserved);
	// pointed at, a tube says how its liquid stands
	p.click("tubing:t1");
	p.ui->frame(1.0 / 60.0);
	CHECK(p.drawn("t1: glass tubing, bore 1 mm"));
	CHECK(p.drawn("over the liquid around it"));
}

TEST_CASE("experiment capillary: followed with its own gestures, strict, it completes: the beaker taken away, each tube keeps Jurin's height of water; its report holds (Stage 100)") {
	Pupil p("data/benches/capillary.json", "data/tutorials/capillary.json");
	pupil::follow_through(p, 600);
	completed(p);
	p.frames(600);
	const LabView view = p.ui->lab().view();
	for (const auto &[id, bore] : { std::pair<const char *, double>{ "t2", 2.0 }, { "t1", 1.0 }, { "t05", 0.5 } }) {
		CAPTURE(id);
		const TubingView &t = tubing(view, id);
		CHECK_FALSE(t.dips); // out of the water
		CHECK(10.0 * t.column_cm == doctest::Approx(jurin_mm(bore)).epsilon(0.02));
		REQUIRE(!t.slugs.empty());
		CHECK(t.slugs.front().liquid); // at its mouth still: no air has come in under it
	}
	// the report: the three heights, and the two choices
	p.click("report:0");
	p.type("14.9");
	p.click("report:1");
	p.type("29.7");
	p.click("report:2");
	p.type("59.4");
	p.click("report:3:0"); // twice as high
	p.click("report:4:0"); // keeps the height it had
	p.click("report:check");
	p.ui->frame(1.0 / 60.0);
	CHECK(!p.drawn("not quite"));
	CHECK(!p.drawn("yours is off by"));
	CHECK(!p.drawn("cannot be worked out")); // (Stage 199) every truth worked out
}

TEST_CASE("experiment capillary: played as a person plays it, strict, it completes (Stage 100)") {
	Pupil p("data/benches/capillary.json", "data/tutorials/capillary.json");
	pupil::play_as_person(p, 600);
	completed(p);
}

TEST_CASE("experiment capillary: followed with its own gestures, free, it completes; saved with water in its tubes and loaded, the same lab, and it goes on the same (Stage 100)") {
	Pupil p("data/benches/capillary.json", "data/tutorials/capillary.json", false);
	p.frames(300);
	const std::string saved = p.ui->lab().save();
	std::string why;
	auto again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == p.ui->lab().digest());
	REQUIRE_MESSAGE(again->command(R"({"do": "wait", "seconds": 2})", why), why);
	REQUIRE_MESSAGE(p.ui->lab().command(R"({"do": "wait", "seconds": 2})", why), why);
	CHECK(again->digest() == p.ui->lab().digest());
	pupil::follow_through(p, 600);
	completed(p);
}
