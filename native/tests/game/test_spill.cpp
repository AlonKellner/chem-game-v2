// A carried vessel spills what rides up its wall (GAME_SPEC §13, Stage 1637, R-SAFE-4): a hand that moves a vessel
// accelerates its liquid, and the surface settles at tan(turn) = a / g to the vessel. What then stands over the lip
// leaves. This is the consequence `shake` used to refuse an open vessel for ("shaken, it would spill; a stopper in
// its mouth first", Stage 560): one measurement of the hand's motion, and two consequences -- shut, it stirs; open,
// it spills. Nothing new carries the liquid away: a tilt means the vessel HOLDS LESS, which is what the kernel's
// `swell` already means, so the kernel's own overflow() runs it down the coat and the coat reaches the floor.
#include "chem/math.hpp"
#include "chem/quantity.hpp"
#include "lab/contents.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

constexpr double PI = 3.14159265358979323846;

std::unique_ptr<lab::Ui> open(const char *bench) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + bench);
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	return ui;
}

void must(lab::Ui &ui, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(ui.lab().command(command, why), command << ": " << why);
}

// (Stage 265) everything that has left a vessel: the tray's and each puddle's
double on_floor(const lab::Lab &lab) {
	const lab::LabView view = lab.view();
	double ml = 0.0;
	for (const lab::ItemView &v : view.items) {
		ml += v.kind == "tray" ? v.liquid_ml : 0.0;
	}
	for (const lab::LabView::PuddleView &p : view.puddles) {
		ml += p.made.liquid_ml;
	}
	return ml;
}

double in_vessels(const lab::Lab &lab) {
	double ml = 0.0;
	for (const lab::ItemView &v : lab.view().items) {
		ml += v.kind == "tray" ? 0.0 : v.liquid_ml;
	}
	return ml;
}

// the turn a carry at `a` m/s^2 settles the surface at: tan(turn) = a / g
double turn_of_carry(double m_s2) {
	return chem::portable::atan(m_s2 / chem::STANDARD_GRAVITY);
}

} // namespace

// ---- the law itself, before any lab

TEST_CASE("a carry's tilt: the surface settles at tan(turn) = a / g, and the vessel holds less the further it turns (Stage 1637)") {
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250.0);
	REQUIRE(g != nullptr);
	const double level = lab::contents::held_at(*g, 0.0, 1);
	// a hand's carry, gentle to brisk: a person walking a beaker across a bench is about 1 m/s^2
	const double gentle = lab::contents::held_at(*g, turn_of_carry(0.3), 1);
	const double brisk = lab::contents::held_at(*g, turn_of_carry(1.0), 1);
	const double hurried = lab::contents::held_at(*g, turn_of_carry(3.0), 1);
	MESSAGE("a 250 mL beaker holds, level " << level << " cm3, at 0.3 m/s2 " << gentle << ", at 1 " << brisk << ", at 3 " << hurried);
	CHECK(gentle < level);
	CHECK(brisk < gentle);
	CHECK(hurried < brisk);
	// THE LOSS IS THE WALL'S OWN GEOMETRY, and a cylinder has a closed form to hold held_at to. Turned by `turn`, a
	// brim-full vessel keeps what lies under the plane through its LOW rim point. Across the disc that plane falls
	// from nothing at the low rim to 2 r tan(turn) at the high one, so its mean depth under the brim is r tan(turn),
	// at the centre, and the volume lost is pi r^2 (r tan turn) = pi r^3 tan(turn). A beaker is not a true cylinder
	// (it has a lip and a spout), hence a tenth's room and no more.
	const double r = g->radius_inside(g->height - 1e-6);
	const double closed = PI * r * r * r * std::tan(turn_of_carry(1.0));
	MESSAGE("the beaker's inner radius " << r << " cm, the closed form's loss " << closed << " cm3 against held_at's " << (level - brisk));
	CHECK(level - brisk == doctest::Approx(closed).epsilon(0.1));
}

TEST_CASE("a carry's tilt: standing still, nothing is lost, and a turn of nothing holds everything (Stage 1637)") {
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250.0);
	REQUIRE(g != nullptr);
	CHECK(turn_of_carry(0.0) == doctest::Approx(0.0));
	CHECK(lab::contents::held_at(*g, 0.0, 1) == doctest::Approx(lab::contents::held_at(*g, turn_of_carry(0.0), 1)));
}

// ---- in the lab

TEST_CASE("a brim-full open beaker, carried, loses over its lip what the tilt no longer holds (Stage 1637)") {
	auto ui = open("data/benches/specific_heat.json");
	ui->frame(1.0 / 60.0);
	const lab::glass::Vessel *g = lab::glass::find("beaker", 50.0);
	REQUIRE(g != nullptr);
	// Filled past its brim and then LEFT TO SETTLE: what runs over goes (Stage 264), and what stays is a vessel standing
	// exactly at its brim, with the bulge its tension holds. Settling first is what makes the carry's own loss
	// measurable -- while the pour is still running over, the floor fills for two reasons at once.
	must(*ui, R"({"do": "pour", "from": "cold", "to": "dish", "ml": 100})");
	double settled = -1.0;
	for (int i = 0; i < 3000 && settled < 0.0; ++i) {
		const double was = on_floor(ui->lab());
		ui->frame(1.0 / 60.0);
		settled = i > 60 && on_floor(ui->lab()) - was < 1e-7 ? on_floor(ui->lab()) : -1.0;
	}
	REQUIRE_MESSAGE(settled >= 0.0, "the pour never stopped running over the brim");
	const double floor_before = on_floor(ui->lab()), held_before = in_vessels(ui->lab());
	must(*ui, R"({"do": "shake", "vessel": "dish", "m_s2": 1.0})");
	for (int i = 0; i < 120; ++i) {
		ui->frame(1.0 / 60.0);
	}
	const double floor_carried = on_floor(ui->lab()), held_after = in_vessels(ui->lab());
	MESSAGE("carried: the floor " << floor_before << " -> " << floor_carried << " mL, the vessels " << held_before << " -> " << held_after);
	CHECK(floor_carried > floor_before);
	CHECK(held_after < held_before);

	// WHAT IT LOST IS WHAT THE LAW SAYS IT NO LONGER HOLDS, which is this stage's whole claim. A carry is not a leak:
	// the vessel holds less by held_at(0) - held_at(turn) and spills that once, not steadily.
	//
	// Global conservation is NOT checked here and cannot be: this bench holds warm water, which goes on evaporating
	// into the air for as long as the test runs, so what leaves the vessels is always a little more than what reaches
	// the floor. That the brim's own path loses nothing is Stage 264's test, and it is not re-proved here.
	const lab::glass::Vessel *d = lab::glass::find("beaker", 50.0);
	REQUIRE(d != nullptr);
	const double law = lab::contents::held_at(*d, 0.0, 1) - lab::contents::held_at(*d, turn_of_carry(1.0), 1);
	MESSAGE("the law says it holds " << law << " cm3 less; it lost " << (held_before - held_after) << " mL");
	CHECK((held_before - held_after) == doctest::Approx(law).epsilon(0.2));

	// and the loss is the CARRY's: set down, it loses far less a second than it did in the hand
	const double in_hand = (held_before - held_after) / 2.0;
	must(*ui, R"({"do": "shake", "vessel": "dish", "on": false})");
	const double rested_from = in_vessels(ui->lab());
	for (int i = 0; i < 120; ++i) {
		ui->frame(1.0 / 60.0);
	}
	const double at_rest = (rested_from - in_vessels(ui->lab())) / 2.0;
	MESSAGE("it lost " << in_hand << " mL a second carried, and " << at_rest << " set down");
	CHECK(at_rest < 0.1 * in_hand);
}

TEST_CASE("the same beaker, half full, loses nothing at the same carry: the freeboard takes the tilt (Stage 1637)") {
	auto ui = open("data/benches/specific_heat.json");
	ui->frame(1.0 / 60.0);
	must(*ui, R"({"do": "pour", "from": "cold", "to": "dish", "ml": 20})");
	const double floor_before = on_floor(ui->lab());
	must(*ui, R"({"do": "shake", "vessel": "dish", "m_s2": 1.0})");
	for (int i = 0; i < 120; ++i) {
		ui->frame(1.0 / 60.0);
	}
	CHECK(on_floor(ui->lab()) == doctest::Approx(floor_before).epsilon(1e-6));
}

TEST_CASE("an open vessel carried is no longer refused: the lab models what the refusal promised (Stage 1637)") {
	auto ui = open("data/benches/specific_heat.json");
	ui->frame(1.0 / 60.0);
	std::string why;
	// Stage 560 refused this with "shaken, it would spill; a stopper in its mouth first". It spills now.
	const bool took = ui->lab().command(R"({"do": "shake", "vessel": "dish", "m_s2": 1.0})", why);
	MESSAGE("the lab says: " << why);
	CHECK(took);
	CHECK(why.find("stopper") == std::string::npos);
}
