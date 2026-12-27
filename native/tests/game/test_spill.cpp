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

// (Stage 1637) A DRAG ACROSS THE BENCH SPILLS NOTHING, and this case is here to keep it so. The stage first read the
// hand's acceleration from the pointer's path and told the lab on every frame of a carry; a person-paced run of
// oil_and_water then could not get past its first step, which is a drag of an open beaker of oil onto a beaker of
// solution. The pointer gave 20 m/s^2 -- 2 g, the bound -- over and over on an ordinary drag, because a pointer leaves
// one place and arrives at another with nothing between, and 2 g empties a beaker. The reading was taken out again.
TEST_CASE("a drag across the bench spills nothing, the pointer being no measure of an arm (Stage 1637)") {
	std::unique_ptr<lab::Ui> ui = open("data/benches/oil_and_water.json");
	float ox = 0.0f, oy = 0.0f, bx = 0.0f, by = 0.0f;
	REQUIRE(ui->locate("item:oil", ox, oy));
	REQUIRE(ui->locate("item:blue", bx, by));
	const auto oil_g = [&]() {
		double ml = 0.0;
		for (const lab::ItemView &x : ui->lab().view().items) {
			ml += x.id == "oil" ? x.liquid_ml : 0.0;
		}
		return ml;
	};
	const double before = oil_g();
	MESSAGE("the oil beaker holds " << before << " mL before the drag");
	ui->pointer(ox, oy, false);
	ui->frame(1.0 / 60.0);
	ui->pointer(ox, oy, true);
	ui->frame(1.0 / 60.0);
	for (int f = 1; f <= 30; ++f) { // (the cursor crosses in half a second, as a person's own drag would)
		const float t = static_cast<float>(f) / 30.0f;
		ui->pointer(ox + (bx - ox) * t, oy + (by - oy) * t, true);
		ui->frame(1.0 / 60.0);
	}
	ui->pointer(bx, by, false);
	ui->frame(1.0 / 60.0);
	MESSAGE("the oil beaker holds " << oil_g() << " mL after the drag, having held " << before);
	CHECK(oil_g() == doctest::Approx(before).epsilon(0.001)); // (a carry across a bench loses nothing)
	// AND THE DRAG ITSELF STILL HAPPENS. This stage sends a command on every frame of a drag of an OPEN vessel, which
	// no earlier stage did -- open, nothing was sent at all. A command mid-drag that cancels the drag would break the
	// commonest gesture in the game, and the volume above would say nothing about it.
	std::string place;
	int col = -99, row = -99;
	for (const lab::ItemView &x : ui->lab().view().items) {
		place = x.id == "oil" ? x.place : place;
		col = x.id == "oil" ? x.col : col;
		row = x.id == "oil" ? x.row : row;
	}
	MESSAGE("the oil beaker is now " << place << ", at col " << col << " row " << row);
	CHECK_MESSAGE(!place.empty(), "the oil beaker is gone from the bench");
}

// (Stage 1637) AND THE SAME DRAG MADE IN ONE FRAME: the flick of a cursor, which no arm can follow. Nothing is spilt by
// it either, and the lab's clock runs on through a carry, which the person-paced failure had made worth checking.
TEST_CASE("a cursor that jumps spills nothing, and the clock runs on through a carry (Stage 1637)") {
	std::unique_ptr<lab::Ui> ui = open("data/benches/oil_and_water.json");
	float ox = 0.0f, oy = 0.0f, bx = 0.0f, by = 0.0f;
	REQUIRE(ui->locate("item:oil", ox, oy));
	REQUIRE(ui->locate("item:blue", bx, by));
	const auto oil_ml = [&]() {
		double ml = 0.0;
		for (const lab::ItemView &x : ui->lab().view().items) {
			ml += x.id == "oil" ? x.liquid_ml : 0.0;
		}
		return ml;
	};
	const double before = oil_ml();
	ui->pointer(ox, oy, false);
	ui->frame(1.0 / 60.0);
	ui->pointer(ox, oy, true);
	ui->frame(1.0 / 60.0);
	ui->pointer(bx, by, true); // (the whole way, in one frame)
	ui->frame(1.0 / 60.0);
	ui->pointer(bx, by, false);
	ui->frame(1.0 / 60.0);
	for (int f = 0; f < 10; ++f) {
		ui->frame(1.0 / 60.0);
	}
	MESSAGE("jumped the whole way in one frame: " << before << " mL before, " << oil_ml() << " mL after");
	// AND WHETHER THE LAB'S CLOCK MOVED WHILE THE HAND DID. The person-paced run fails with "the clock stands", and a
	// command every frame of a carry is the one new thing this stage does every frame. If the clock cannot advance
	// while a vessel is carried, nothing in the game that waits on the clock can finish during a carry.
	const int64_t step_then = ui->lab().step();
	ui->pointer(ox, oy, false);
	for (int f = 0; f < 20; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const int64_t step_still = ui->lab().step();
	ui->pointer(ox, oy, true);
	ui->frame(1.0 / 60.0);
	const int64_t step_carry_from = ui->lab().step();
	for (int f = 1; f <= 20; ++f) {
		ui->pointer(ox + static_cast<float>(f) * 3.0f, oy, true);
		ui->frame(1.0 / 60.0);
	}
	const int64_t step_carry_to = ui->lab().step();
	MESSAGE("the clock: " << step_then << " -> " << step_still << " standing still (20 frames), then " << step_carry_from << " -> "
						  << step_carry_to << " while carried (20 frames)");
	CHECK_MESSAGE(step_carry_to > step_carry_from, "the lab's clock stands while a vessel is carried");
	CHECK(oil_ml() == doctest::Approx(before).epsilon(0.001)); // (a cursor's jump is no hand's acceleration)
}

// (Stage 1637) DOES A COMMAND EVERY FRAME STOP THE CLOCK? I claimed it did, from a person-paced run that
// printed step 0 with nothing paused. Watch pointed out that a lesson's clock stands by design while a
// step waits for its gesture (Ui::clock_held()), which gives those same two numbers, so the claim was not
// established. This case asks the question where no lesson can answer for it: a bench with no tutorial,
// an accepted command on every frame, and the clock watched.
TEST_CASE("a command on every frame and the clock: the hazard asked for, on a bench with no lesson (Stage 1637)") {
	std::unique_ptr<lab::Ui> ui = open("data/benches/oil_and_water.json");
	for (int f = 0; f < 10; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const int64_t quiet_from = ui->lab().step();
	for (int f = 0; f < 60; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const int64_t quiet_to = ui->lab().step();
	MESSAGE("with nothing asked of it, 60 frames took the step " << quiet_from << " -> " << quiet_to
																<< " (clock_held " << ui->clock_held() << ")");
	REQUIRE_MESSAGE(quiet_to > quiet_from, "this bench's clock does not run at all: the case cannot ask its question");
	std::string why;
	const int64_t asked_from = ui->lab().step();
	int taken = 0;
	for (int f = 0; f < 60; ++f) {
		// an accepted command, every frame: a shake told to a vessel that is not held is taken and changes nothing
		taken += ui->lab().command(R"({"do":"shake","vessel":"oil","on":false})", why) ? 1 : 0;
		ui->frame(1.0 / 60.0);
	}
	const int64_t asked_to = ui->lab().step();
	MESSAGE(taken << " commands taken over 60 frames took the step " << asked_from << " -> " << asked_to
				  << " (clock_held " << ui->clock_held() << ")");
	CHECK_MESSAGE(taken == 60, "the commands were not all taken: the case did not ask what it meant to");
	CHECK_MESSAGE(asked_to > asked_from, "A COMMAND EVERY FRAME STOPS THE LAB'S CLOCK (the hazard: tell the error ledger)");
}

// (Stage 1637) AT A PERSON'S PACE: the key pressed on an open vessel, and the liquid gone from it. This is the stage's
// whole visible claim -- Stage 560 answered that press with "it is open: shaken, it would spill; a stopper in its mouth
// first", and nothing modelled the spill, so the lab promised what it could not do. It does it now. Played frame by
// frame at sixty a second, with the vessel read off the screen rather than from the lab's own books.
TEST_CASE("at a person's pace: s pressed on an open vessel spills it, where it was once refused (Stage 1637)") {
	std::unique_ptr<lab::Ui> ui = open("data/benches/oil_and_water.json");
	float ox = 0.0f, oy = 0.0f;
	REQUIRE(ui->locate("item:oil", ox, oy));
	const auto oil_ml = [&]() {
		double ml = 0.0;
		for (const lab::ItemView &x : ui->lab().view().items) {
			ml += x.id == "oil" ? x.liquid_ml : 0.0;
		}
		return ml;
	};
	// taken in hand, as a person takes it: the pointer to it, pressed, released
	ui->pointer(ox, oy, false);
	ui->frame(1.0 / 60.0);
	ui->pointer(ox, oy, true);
	ui->frame(1.0 / 60.0);
	ui->pointer(ox, oy, false);
	ui->frame(1.0 / 60.0);
	const double before = oil_ml();
	REQUIRE(before > 1.0);
	ui->key(lab::Ui::KeyText, 's');
	// THE REFUSAL IS GONE: nothing is said about a stopper, which is what Stage 560 said here
	CHECK_MESSAGE(ui->message().find("stopper") == std::string::npos, ui->message());
	for (int f = 0; f < 120; ++f) { // two seconds of a shake, at a person's own sixty frames a second
		ui->frame(1.0 / 60.0);
	}
	const double after = oil_ml();
	MESSAGE("shaken open by the key: " << before << " mL before, " << after << " mL after");
	CHECK_MESSAGE(after < before, "the key shook an open vessel and nothing left it: the refusal was dropped for nothing");
}
