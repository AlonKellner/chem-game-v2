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

#include <algorithm>
#include <cmath>
#include <filesystem>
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
	const auto carried = [&]() { // what the LAB holds of the carry, which is what a save would hold
		const std::string save = ui->lab().save();
		return save.find("\"carried_for\"") != std::string::npos;
	};
	ui->key(lab::Ui::KeyText, 's');
	// THE REFUSAL IS GONE: nothing is said about a stopper, which is what Stage 560 said here
	CHECK_MESSAGE(ui->message().find("stopper") == std::string::npos, ui->message());
	CHECK_MESSAGE(carried(), "the press told the lab nothing: the command was refused and the screen said not a word");
	for (int f = 0; f < 120; ++f) { // two seconds of a shake, at a person's own sixty frames a second
		ui->frame(1.0 / 60.0);
	}
	const double after = oil_ml();
	MESSAGE("shaken open by the key: " << before << " mL before, " << after << " mL after");
	CHECK_MESSAGE(after < before, "the key shook an open vessel and nothing left it: the refusal was dropped for nothing");
	// (Stage 1637) AND THE SHAKE ENDS, which is the half Watch's probe found missing: one press asks for a second of it,
	// the lab spends that second and the vessel stands level again. Held for thirty more, it holds no carry at all
	CHECK_MESSAGE(!carried(), "the shake never ended: the vessel is still tilted, and will be for as long as it is held");
	for (int f = 0; f < 1800; ++f) {
		ui->frame(1.0 / 60.0);
	}
	CHECK_MESSAGE(!carried(), "thirty seconds on, a single press is still shaking it");
	const double rested = oil_ml();
	// (within a thousandth of a mL: over those thirty seconds the dodecane loses about 1.5e-4 mL to the room's air, which
	// is evaporation and not a spill -- a spill here is fourteen millilitres, five orders of magnitude away)
	CHECK_MESSAGE(rested == doctest::Approx(after).epsilon(1e-4), "it goes on losing liquid after the shake is over");
	// AND IT HOLDS WHAT IS POURED IN, the harm Watch named: tilted, its 50 mL beaker holds only about 25.6, so a pour
	// would have gone straight over the lip. Level again, it takes the water and keeps it
	std::string why;
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "pour", "from": "blue", "to": "oil", "ml": 10})", why), why);
	for (int f = 0; f < 180; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const double poured = oil_ml();
	MESSAGE("10 mL poured in after the shake: the beaker holds " << poured << " mL, where it held " << rested);
	CHECK_MESSAGE(poured > rested + 5.0, "what was poured in went over the lip: the vessel was left tilted");
}

// (Stage 1637) D2: A BENCH SAVED IN THE MIDDLE OF A SHAKE GOES ON AS THE ONE THAT WAS NEVER SAVED. This is why the
// carry's remaining second is the LAB's and not the screen's: the screen's clock is no part of any save, so a carry
// ended only by the screen would, on a loaded bench, have had nothing left to end it -- the vessel tilted for good,
// where the bench it was copied from stood level a moment later. Watch's review asked for this one; it is its own case
// because it needs no screen at all, only the lab, and the lab is where the answer had to live.
TEST_CASE("a bench saved in the middle of a hand's shake loads with that much of it left, and ends it (Stage 1637)") {
	std::unique_ptr<lab::Ui> ui = open("data/benches/oil_and_water.json");
	float ox = 0.0f, oy = 0.0f;
	REQUIRE(ui->locate("item:oil", ox, oy));
	ui->pointer(ox, oy, false);
	ui->frame(1.0 / 60.0);
	ui->pointer(ox, oy, true);
	ui->frame(1.0 / 60.0);
	ui->pointer(ox, oy, false);
	ui->frame(1.0 / 60.0);
	ui->key(lab::Ui::KeyText, 's'); // one press: a second of shaking, which the lab now holds
	for (int f = 0; f < 18; ++f) { // three tenths of it spent
		ui->frame(1.0 / 60.0);
	}
	// the copy, taken mid-shake, with no screen over it at all
	std::string why;
	const std::string mid = ui->lab().save();
	REQUIRE(mid.find("\"carried_for\"") != std::string::npos);
	std::unique_ptr<lab::Lab> loaded = lab::Lab::load(mid, why); // (a save is loaded, not opened: open takes a bench)
	REQUIRE_MESSAGE(loaded != nullptr, why);
	const auto ml = [](const lab::Lab &l) {
		double v = 0.0;
		for (const lab::ItemView &x : l.view().items) {
			v += x.id == "oil" ? x.liquid_ml : 0.0;
		}
		return v;
	};
	// both run three seconds, the one under the screen's hand and the one under nobody's
	for (int f = 0; f < 180; ++f) {
		ui->frame(1.0 / 60.0);
	}
	REQUIRE_MESSAGE(loaded->advance(180, why), why);
	MESSAGE("mid-shake, saved: the bench holds " << ml(ui->lab()) << " mL, its copy " << ml(*loaded));
	CHECK_MESSAGE(ml(*loaded) == doctest::Approx(ml(ui->lab())).epsilon(0.02),
		"the loaded bench did not go on as the one that was never saved: a state the save lacks");
	// and the copy's own shake is over too, by its own clock, with no hand and no screen to end it
	CHECK_MESSAGE(loaded->save().find("\"carried_for\"") == std::string::npos,
		"the loaded bench is still being shaken by a hand that is not there, and nothing can ever end it");
}

// (Stage 1637) THE KEY ON A VESSEL THAT STANDS, which Stage 560's key has always allowed: chosen where it stands and
// shaken, no hand on it. Watch put the beaker down and pressed S, and nothing spilled and nothing was said -- main had
// at least refused it with "it is open: shaken, it would spill", and this stage took that refusal away. The cause was
// the same one line: the open branch never set `next` or `standing`, so the frame found nothing to shake. It spills
// where it stands now, which is no more a special case than the one in hand.
//
// It also measures WHAT THE COMMAND'S BOUND COSTS, for the record: a key shake at KEY_M_S reversing KEY_PER_S times a
// second accelerates the vessel by 2 pi f v = 40.2 m/s^2, and the command's own bound cuts that to 20.
TEST_CASE("at a person's pace: s on an open vessel that stands spills it where it stands (Stage 1637)") {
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
	ui->pointer(ox, oy, false); // chosen where it stands: pressed and released, never carried off
	ui->frame(1.0 / 60.0);
	ui->pointer(ox, oy, true);
	ui->frame(1.0 / 60.0);
	ui->pointer(ox, oy, false);
	ui->frame(1.0 / 60.0);
	ui->pointer(ox, oy, true); // and set down again, so no hand is on it
	ui->frame(1.0 / 60.0);
	ui->pointer(ox, oy, false);
	for (int f = 0; f < 60; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const double before = oil_ml();
	REQUIRE(before > 1.0);
	ui->key(lab::Ui::KeyText, 's');
	CHECK_MESSAGE(ui->message().find("stopper") == std::string::npos, ui->message());
	for (int f = 0; f < 120; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const double after = oil_ml();
	MESSAGE("shaken where it stands: " << before << " mL before, " << after << " mL after");
	CHECK_MESSAGE(after < before, "shaken where it stands, nothing left it and nothing was said: a refusal traded for silence");
	// what the bound costs, from the same shape the law reads
	const lab::glass::Vessel *g = lab::glass::find("beaker", 50.0);
	REQUIRE(g != nullptr);
	const double real_m_s2 = 2.0 * 3.14159265358979323846 * 4.0 * 1.6, bound_m_s2 = 20.0;
	const double level = lab::contents::held_at(*g, 0.0, 1);
	const double at_real = lab::contents::held_at(*g, std::atan(real_m_s2 / chem::STANDARD_GRAVITY), 1);
	const double at_bound = lab::contents::held_at(*g, std::atan(bound_m_s2 / chem::STANDARD_GRAVITY), 1);
	MESSAGE("a 50 mL beaker holds " << level << " mL level, " << at_bound << " mL at the bound's 20 m/s2 (63.9 deg), "
		<< at_real << " mL at a real key shake's " << real_m_s2 << " m/s2 (76.3 deg)");
	CHECK_MESSAGE(at_real < at_bound, "the bound is not a simplification toward less spilling, as the comment claims");
}

// ---- (Stage 1663) THE SOLIDS THE TILT LEAVES NO ROOM FOR
//
// Stage 1637's swell is read off the GLASSWARE alone: held_at(level) - held_at(turn), what a tilted vessel can hold.
// What it holds is another matter. `spill_out` moves liquid; with solids alone it returns 0 and says so -- "solids
// alone: nothing can run out (V2 reports it)" (sim.cpp) -- so a vessel whose SOLIDS outlast the tilted room has no way
// back under its brim, and V2 is the invariant that says a vessel is not over it. Watch read this in the code and left
// it to me; this case is the probe, written before any mend, and it names the benches it would reach: heating_curve's
// 100 g of crushed ice (about 109 mL in a 250 mL beaker, which the key's 20 m/s^2 leaves about 90 mL of).
TEST_CASE("an open beaker of ice, shaken by the key, is not left over its brim (Stage 1663)") {
	auto ui = open("data/benches/heating_curve.json");
	const auto room = [&](const char *id) {
		for (const lab::ItemView &v : ui->lab().view().items) {
			if (v.id == id) {
				return v;
			}
		}
		FAIL("no item " << id);
		return lab::ItemView{};
	};
	const lab::ItemView before = room("ice");
	const lab::glass::Vessel *g = lab::glass::find(before.glassware, before.nominal_ml);
	REQUIRE(g != nullptr);
	const double turn = turn_of_carry(20.0); // the key's own bound, MOST_M_S2
	const double level_ml = lab::contents::held_at(*g, 0.0, 1), tilted_ml = lab::contents::held_at(*g, turn, 1);
	MESSAGE("the 250 mL beaker holds " << level_ml << " mL level and " << tilted_ml << " mL at " << turn * 180.0 / PI
									   << " deg; it holds " << before.solid_ml << " mL of ice and " << before.liquid_ml << " mL of water");
	must(*ui, R"({"do": "shake", "vessel": "ice", "m_s2": 20.0, "for_s": 1.0})");
	for (int i = 0; i < 120; ++i) { // FRAMES, as the control below does and as the game does: a lab stepped straight
		ui->frame(1.0 / 60.0); // may step untraced, and an untraced step is not a checked one (lab_step.cpp)
	}
	const lab::ItemView after = room("ice");
	MESSAGE("after the shake: " << after.solid_ml << " mL of solid, " << after.liquid_ml << " mL of liquid, in a vessel the tilt leaves " << tilted_ml << " mL of");
	CHECK_MESSAGE(after.solid_ml + after.liquid_ml <= level_ml,
		"the vessel is over its own brim after a shake, which is what V2 forbids");
	// AND THE LAB ITSELF: a violation is reported through its own status, not an abort ("the lab checks, and reports
	// through its own status", lab.cpp), so a probe that reads volumes alone sees a stopped lab as a quiet one
	CHECK_MESSAGE(!ui->lab().failed(), "the lab stopped: " << ui->lab().failure());
}

// ALUM'S ICE BATH, the strongest of the shipped cases Watch named: 400 g of ice AND 60 g of water in a 1 L beaker, so
// spill_out has liquid to move (its `liquid > 0` gate is open) and the solids are far more than a tilted litre holds.
// If a shake can put a vessel over its brim with no way back, it is here that it shows.
// THE CONTROL for the water the count above cannot place: the same bench, the same lab time, NO SHAKE. Note what it
// does: the sum RISES by 8.2e-05 mol with nothing added to the bench, which by itself says something outside the sum
// is feeding it -- melting ice would. So this case is here to show the COUNT's own behaviour, not to convict a shake.
TEST_CASE("what a count through the view can and cannot see of an ice bath's water (Stage 1663)") {
	auto ui = open("data/benches/alum.json");
	ui->frame(1.0 / 60.0); // (a bench just opened has no `contents` yet)
	const auto water_mol = [](const lab::LabView &v) {
		double mol = 0.0;
		for (const lab::ItemView &it : v.items) {
			for (const lab::SubstanceView &sub : it.contents) {
				if (sub.species == "water") { mol += sub.mol; }
			}
			for (const lab::ItemView::Deposit &d : it.deposits) {
				if (d.species == "water") { mol += d.mol; }
			}
		}
		for (const lab::LabView::PuddleView &pd : v.puddles) {
			for (const lab::SubstanceView &sub : pd.made.contents) {
				if (sub.species == "water") { mol += sub.mol; }
			}
		}
		return mol;
	};
	const double was = water_mol(ui->lab().view());
	for (int i = 0; i < 120; ++i) {
		ui->frame(1.0 / 60.0);
	}
	const double now = water_mol(ui->lab().view());
	MESSAGE("with NO shake at all, the same count over the same 2 s: " << was << " -> " << now << " mol (" << now - was << ")");
	CHECK(ui->lab().view().conserved);
	// It RISES, and that is the point of keeping it: a sum of water that grows on a bench nothing was added to is a
	// sum with something outside it, so the figure the shaken case reports is a figure about this COUNT as much as
	// about the water. Held loosely on purpose -- what is pinned is the sign, not the size.
	CHECK_MESSAGE(now >= was, "the count fell on a bench left alone, which would make it a different question");
}

TEST_CASE("an ice bath of 400 g, shaken by the key, is not left over its brim (Stage 1663)") {
	auto ui = open("data/benches/alum.json");
	const auto bath = [&]() {
		for (const lab::ItemView &v : ui->lab().view().items) {
			if (v.id == "bath") {
				return v;
			}
		}
		FAIL("no bath");
		return lab::ItemView{};
	};
	const lab::ItemView before = bath();
	const lab::glass::Vessel *g = lab::glass::find(before.glassware, before.nominal_ml);
	REQUIRE(g != nullptr);
	const double turn = turn_of_carry(20.0);
	const double level_ml = lab::contents::held_at(*g, 0.0, 1), tilted_ml = lab::contents::held_at(*g, turn, 1);
	// WHERE EVERY WATER MOLECULE WENT (the inbox asked, and a spill that loses track of a tenth of a drop is a spill
	// nobody can hold to conservation). I first said the gap was water's volume moving with its temperature. That
	// cannot be right and the SIGN alone kills it: water is 0.99984 g/mL at 0 C and 0.99821 at 20 C, so warming what
	// lands on the bench makes the floor's figure 0.16 % LARGER, where the gap is 0.37 % smaller -- wrong way, and
	// twice the size. So it is counted here in AMOUNTS, which are what this kernel conserves (1e-12 mol integers),
	// over everywhere water can be: the bath's liquid AND its ice, every other vessel, every puddle, and the room's
	// air -- which reads exactly 0 before and after, so it is NOT where the gap went either. (This line said the air
	// "is where it turns out to go", a claim the same case withdraws thirty lines further down: found in review. What
	// became of the 0.07 g is still unknown, and the count below has two known holes.)
	const auto water_mol = [](const lab::LabView &v) {
		double mol = 0.0;
		for (const lab::ItemView &it : v.items) {
			// `contents` is the WHOLE column's, and `layers` is empty while a vessel is mixed (lab.hpp): reading the
			// layers alone counted nothing at all here, which read as water appearing from nowhere until I probed it
			for (const lab::SubstanceView &sub : it.contents) {
				if (sub.species == "water") { mol += sub.mol; }
			}
			// AND ITS WALL (Stage 425 "Deposits", Stage 591's knots): what lies on the glass is its own structure and
			// is in neither `contents` nor any puddle. Counting it moved the gap by 0.00008 mol of the 0.0039, so the
			// wall is NOT where the rest of it is; it is counted because leaving it out would be a hole by choice.
			for (const lab::ItemView::Deposit &d : it.deposits) {
				if (d.species == "water") { mol += d.mol; }
			}
		}
		for (const lab::LabView::PuddleView &pd : v.puddles) {
			for (const lab::SubstanceView &sub : pd.made.contents) {
				if (sub.species == "water") { mol += sub.mol; }
			}
		}
		return mol;
	};
	const auto air_water_mol = [](const lab::LabView &v) {
		const auto found = v.air_mol.find("water");
		return found == v.air_mol.end() ? 0.0 : found->second;
	};
	const double was_floor = on_floor(ui->lab()), was_in = in_vessels(ui->lab());
	// (one frame first: a bench just opened has its layers' volumes but not yet their `contents`, so a count taken
	// before any frame reads 0 mol of everything -- which I took for water appearing out of nothing until I looked)
	ui->frame(1.0 / 60.0);
	const double was_water = water_mol(ui->lab().view()), was_air = air_water_mol(ui->lab().view());
const double was_lab_s = ui->lab().view().ticks / lab::TICKS_PER_SECOND;
	const double was_mass_g = ui->lab().view().mass_g;
	MESSAGE("the 1 L beaker holds " << level_ml << " mL level and " << tilted_ml << " mL at " << turn * 180.0 / PI
									<< " deg; the bath holds " << before.solid_ml << " mL of ice and " << before.liquid_ml << " mL of water");
	must(*ui, R"({"do": "shake", "vessel": "bath", "m_s2": 20.0, "for_s": 1.0})");
	for (int i = 0; i < 120; ++i) {
		ui->frame(1.0 / 60.0);
	}
	const lab::ItemView after = bath();
	MESSAGE("after the shake: " << after.solid_ml << " mL of solid and " << after.liquid_ml << " mL of liquid; the floor took "
								<< on_floor(ui->lab()) - was_floor << " mL, and the vessels hold " << in_vessels(ui->lab()) - was_in << " mL less");
	CHECK_MESSAGE(after.solid_ml + after.liquid_ml <= level_ml,
		"the vessel is over its own brim after a shake, which is what V2 forbids");
	CHECK_MESSAGE(!ui->lab().failed(), "the lab stopped: " << ui->lab().failure());
	// AND THE MIXED CASE THE CAP MUST NOT SWALLOW (the inbox, question 1809): the cap leaves room for what cannot run
	// out, so the ICE stays and the WATER above it still goes. A cap at everything the vessel holds would keep both,
	// and the bath would ride a 64-degree tilt with its water sitting level in it.
	// (doctest's Approx is RELATIVE: the ice melts and freezes a little over the two seconds, 2.7e-6 of its volume
	// measured, so 1e-6 asks the bath to be colder than it is. 1e-4 is still 400 times under the 4 mL a spill would be)
	CHECK_MESSAGE(after.solid_ml == doctest::Approx(before.solid_ml).epsilon(1e-4), "the ice left the beaker, which no law here moves");
	CHECK_MESSAGE(after.liquid_ml < before.liquid_ml - 1e-6,
		"the bath's water stayed in a beaker tilted 64 degrees: the cap kept room for liquid that can run out");
	MESSAGE("the bath lost " << before.liquid_ml - after.liquid_ml << " mL of its " << before.liquid_ml << " mL of water, and kept its ice");
	const double now_water = water_mol(ui->lab().view()), now_air = air_water_mol(ui->lab().view());
	const double now_lab_s = ui->lab().view().ticks / lab::TICKS_PER_SECOND;
	MESSAGE("over " << now_lab_s - was_lab_s << " s of lab time (" << 120 << " frames of 1/60 s): water in the vessels "
					<< "and puddles went from " << was_water << " to " << now_water << " mol (" << now_water - was_water
					<< "), and the room's air from " << was_air << " to " << now_air << " mol (" << now_air - was_air << ")");
	MESSAGE("the two together: " << (now_water + now_air) - (was_water + was_air) << " mol of water unaccounted of "
								 << was_water + was_air << " held; the lab says conserved = " << ui->lab().view().conserved
								 << ", mass " << was_mass_g << " g -> " << ui->lab().view().mass_g << " g");
	// WHAT THIS COUNT DOES AND DOES NOT SHOW. 0.0039 mol of water (0.0696 g) is not where the VIEW can find it after
	// the shake, and the lab's own total mass is 31417.27966696917 g before and after, equal to sixteen digits, so
	// nothing has left the lab. Beyond that the count PROVES NOTHING, and two gaps in it say why (the inbox found
	// both, against my own reading of them):
	//   - the sum reads about 19.18 mol where the bath alone should hold some 25.5 (436 mL of ice is near 400 g, 22
	//     mol, and 60 mL of water 3.3 more), so the ICE is not in it, or not all of it -- and water that FREEZES
	//     would then read as water gone;
	//   - the room's air reads exactly 0 before AND after, on a bench with open water for two seconds. That is a
	//     reading that sees nothing, not a room holding no vapour.
	// So it is not asserted here as a loss, nor as anything else: the figure is reported, and the one check made is
	// the one the lab itself can answer for. Counting every species that holds water, in kernel amounts, cell by cell
	// and not through the view, is the run that would settle it, and it is written down for later rather than guessed.
	CHECK_MESSAGE(ui->lab().view().mass_g == doctest::Approx(was_mass_g).epsilon(0.0).scale(1e-9),
		"the lab's own total mass moved, which is the one reading here that would mean matter was lost");
	CHECK(ui->lab().view().conserved);
}

// THE CONTROL FOR BOTH PROBES ABOVE, and the one that bears on landed code. The two benches above said nothing: no
// spill, no stop. That is either V2 keeping quiet over a vessel 100 mL past its brim, or my command never reaching the
// law at all -- and the difference matters, because Stage 1637's own passing cases send `shake` with NO for_s, while
// the key always sends one. If a for_s kills the carry, those cases pass for a reason the game never meets.
//
// specific_heat's dish is the vessel Stage 1637 measured: brim-full, and it spills at 1 m/s^2. The same command with
// for_s must spill the same, or the clock ends the carry before the tilt is ever read.
TEST_CASE("the carry that spills does so with a for_s too, as the key always sends one (Stage 1663)") {
	// prepared exactly as the Stage 1637 case above prepares it: poured past the brim and LEFT TO SETTLE, so that what
	// the carry costs is the only thing still moving. My first try at this control skipped the fill and read the floor
	// after four lab steps, and measured 0 mL for both -- a dish that was never brim-full, spilling nothing, through a
	// coat that had not had time to run down. It proved nothing, and read as though it proved the law dead.
	const auto spilt = [](bool with_for_s) {
		auto ui = open("data/benches/specific_heat.json");
		ui->frame(1.0 / 60.0);
		must(*ui, R"({"do": "pour", "from": "cold", "to": "dish", "ml": 100})");
		double settled = -1.0;
		for (int i = 0; i < 3000 && settled < 0.0; ++i) {
			const double was = on_floor(ui->lab());
			ui->frame(1.0 / 60.0);
			settled = i > 60 && on_floor(ui->lab()) - was < 1e-7 ? on_floor(ui->lab()) : -1.0;
		}
		REQUIRE_MESSAGE(settled >= 0.0, "the pour never stopped running over the brim");
		const double was_in = in_vessels(ui->lab());
		must(*ui, with_for_s ? R"({"do": "shake", "vessel": "dish", "m_s2": 1.0, "for_s": 1.0})"
							 : R"({"do": "shake", "vessel": "dish", "m_s2": 1.0})");
		for (int i = 0; i < 120; ++i) {
			ui->frame(1.0 / 60.0);
		}
		REQUIRE_MESSAGE(!ui->lab().failed(), "the lab stopped: " << ui->lab().failure());
		return was_in - in_vessels(ui->lab()); // what the vessels hold less of: over the lip, coat or floor
	};
	const double without = spilt(false), with = spilt(true);
	MESSAGE("the dish loses " << without << " mL with no for_s, and " << with << " mL with for_s 1.0");
	CHECK_MESSAGE(without > 0.0, "the vessel Stage 1637 measured no longer spills at all, so this control proves nothing");
	CHECK_MESSAGE(with > 0.0, "a for_s ended the carry before the tilt was read: the key's own command spills nothing");
}

// (Stage 1663) WHICH GLASSWARE THE TILT KNOWS. Mending Stage 1637's two weak tests turned up something they had hidden:
// a 100 mL measuring cylinder holding 85 mL, shaken at the key's own 20 m/s^2 (63.9 deg), loses 7.3e-5 mL in two
// seconds -- evaporation, and nothing else. A tall narrow cylinder tilted past 60 degrees should pour itself out. So
// either its profile is not found at all, and the law passes it by, or held_at reads it as holding as much tilted as
// level. This case says which, in figures, rather than leaving it to be guessed at.
TEST_CASE("the tilt's own reach: which glassware has a profile for it (Stage 1663)") {
	const double turn = turn_of_carry(20.0);
	struct Asked {
		const char *kind;
		double ml;
	};
	for (const Asked &a : { Asked{ "beaker", 50.0 }, Asked{ "beaker", 250.0 }, Asked{ "measuring_cylinder", 100.0 },
			 Asked{ "conical_flask", 250.0 }, Asked{ "test_tube", 20.0 }, Asked{ "foam_cup", 250.0 } }) {
		const lab::glass::Vessel *g = lab::glass::find(a.kind, a.ml);
		if (g == nullptr) {
			MESSAGE(std::string(a.kind) << " " << a.ml << " mL: NO PROFILE -- the carry's tilt passes it by");
			continue;
		}
		const double level = lab::contents::held_at(*g, 0.0, 1), tilted = lab::contents::held_at(*g, turn, 1);
		MESSAGE(std::string(a.kind) << " " << a.ml << " mL: holds " << level << " mL level, " << tilted << " mL at 63.9 deg, so a full one sheds " << level - tilted << " mL");
	}
	// the cylinder is the one the mended tests meet: it must either shed liquid at 63.9 degrees or have no profile, and
	// the test that reads it must say which. Stage 1637 measured beakers alone.
	const lab::glass::Vessel *cyl = lab::glass::find("measuring_cylinder", 100.0);
	REQUIRE_MESSAGE(cyl != nullptr, "a 100 mL measuring cylinder has no profile at all");
	const double cyl_tilted = lab::contents::held_at(*cyl, turn, 1), level_of_cyl = lab::contents::held_at(*cyl, 0.0, 1);
	// THE ANSWER, and it is the second of the two: the cylinder has a profile, and the profile says it still holds
	// 105.67 of its 117.37 mL at 63.9 degrees -- a tenth shed, where a 250 mL beaker sheds three quarters. So an 85 mL
	// cylinder spills nothing, and Stage 1637's two tests that read it were reading a vessel that cannot spill.
	//
	// AND THE FIGURE IS RIGHT, which I had down as a fault until it was derived for me (question 1811, answered against
	// me twice over). The loss from a full tilted cylinder is the wedge its lip's plane cuts: integrating
	// (x + r) tan(turn) over the bore gives pi r^3 tan(turn). THE BORE is all I had wrong. I worked it back from the
	// 100 mL scale -- sqrt(100 / (pi * 22.8)) = 1.18 cm -- where the glass runs 250 mm with its scale ending 22 mm
	// under the brim, and the profile's own bore at the lip is 1.2224617013189023 cm. My first guess was 1.9 cm, wider
	// than the glass itself; since the loss goes as r^3 that was an eightfold error, 43.9 mL instead of 11.70.
	//
	// A BEAKER sheds three quarters where this sheds a tenth for the same r^3: a 250 mL beaker's bore is some three
	// times a cylinder's. The figure stays pinned, because a profile that moves should be seen to move -- pinned now
	// as correct, and with the integral beside it.
	CHECK_MESSAGE(cyl_tilted == doctest::Approx(105.66606557202375).epsilon(1e-9),
		"the cylinder's tilted hold has moved; the figure this stage wrote down was 105.66606557202375 mL");
	// AND THE DERIVATION HELD TO THE LOSS, not to what is left (the inbox, question 1811: 10.57 against 11.70 mL is a
	// tenth apart, and "within 2 % of the 106 mL held" would let the loss itself be a fifth wrong -- a check that
	// cannot see the thing it is about). The bore is the PROFILE's own at the lip, not one worked back from the scale:
	// my sqrt(100 / (pi * 22.8)) = 1.18 cm was the bore of a cylinder whose 100 mL ends at its 228 mm line, and this
	// glass runs 250 mm with its scale ending 22 mm below the brim.
	const double bore_cm = cyl->radius_inside(cyl->height - 1e-6); // (at the lip, where the tilt's plane turns)
	const double wedge = PI * bore_cm * bore_cm * bore_cm * chem::portable::tan(turn);
	const double lost = level_of_cyl - cyl_tilted;
	MESSAGE("the cylinder's bore at its lip is " << bore_cm << " cm, so the wedge is " << wedge << " mL against the profile's own loss of " << lost << " mL");
	// They agree to ROUNDOFF: 11.70482644675555 against 11.704826446755547 mL, the bore at the lip being
	// 1.2224617013189023 cm. The profile's loss IS pi r^3 tan(turn) -- not "about" it -- so the whole puzzle was the
	// radius I chose and nothing else. Held to 1e-9, which is what agreement to fifteen figures deserves; 2 % was a
	// bound I set while I still thought there was something to explain.
	CHECK_MESSAGE(wedge == doctest::Approx(lost).epsilon(1e-9),
		"the wedge integral and the profile's loss have parted: " << wedge << " mL against " << lost << " mL");
	MESSAGE("a 100 mL measuring cylinder holds " << cyl_tilted << " mL at 63.9 deg, so a cylinder holding 85 mL sheds nothing at all");
}

// ---------------------------------------------------------------------------------------------------------------
// (Stage 1663) EVERY BENCH SHAKEN, which is Watch's sweep kept as a test at the inbox's asking. My own cases named
// two benches by hand; the sweep found THIRTEEN that a shake stopped before this stage, so hand-picking missed
// eleven of them. Hence two cases: the thirteen by name, which is cheap enough for the gate, and every bench and
// puzzle in the directories, which is the one that sweeps a bench added later without anyone remembering to add it.
namespace {
// every vessel of a bench shaken at once, then 90 frames: the lab must not stop, and something must have been shaken
int benches_stopped_before_shake = 0; // (Stage 1698) a bench that stopped before any shake was swept by nothing
void shake_every_vessel(const std::string &path, int &opened, int &shaken, int &stopped, double m_s2 = 20.0) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + path);
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(text.str(), why);
	if (ui == nullptr) {
		MESSAGE("did not open: " << path << ": " << why);
		return;
	}
	++opened;
	ui->frame(1.0 / 60.0);
	if (ui->lab().failed()) { // (a bench already stopped before any shake is not this stage's to answer for)
		MESSAGE("stopped before any shake: " << path << ": " << ui->lab().failure());
		++benches_stopped_before_shake;
		return;
	}
	std::string who;
	for (const lab::ItemView &v : ui->lab().view().items) {
		if (v.kind != "vessel") {
			continue;
		}
		const std::string cmd = R"({"do": "shake", "vessel": ")" + v.id + R"(", "m_s2": )" + std::to_string(m_s2) + R"(, "for_s": 1.0})";
		if (ui->lab().command(cmd, why)) {
			++shaken;
			who += " " + v.id;
		}
	}
	for (int f = 0; f < 90 && !ui->lab().failed(); ++f) {
		ui->frame(1.0 / 60.0);
	}
	if (ui->lab().failed()) {
		++stopped;
		MESSAGE("STOPPED at " << m_s2 << " m/s2: " << path << " (shaken:" << who << "): " << ui->lab().failure());
	}
}
} // namespace

// The thirteen: every bench and puzzle whose lab a shake STOPPED on main before this stage, which Watch measured by
// sweeping all 190. Twelve go by V2 (a rigid cell asked to hold more than it has room for) and battery by T1
// ("transfer 12 moves gas out of a cell that is not over-full").
//
// TWELVE BY V2, WHICH THIS STAGE MENDS, AND BATTERY BY T1, WHICH WATCH MENDED. Twelve stopped by V2 (a rigid cell asked
// to hold more than it has room for): those are this stage's. Battery stopped by T1 ("transfer 12 moves gas out of a
// cell that is not over-full"), which two earlier rounds of this stage wrongly credited the cap with curing -- what hid
// it was the room read from the top cell, a sliver in a layered pot, so nothing spilled at all. The T1 belonged to the
// spill of a LAYERED vessel, not to the solids' room, and Watch mended it as Stage 1680 (on main at 3c2285283). So all
// thirteen are here, battery among them, with oil_and_water beside them: a layered vessel that spills and stays quiet.
TEST_CASE("the thirteen benches whose shake stopped before this stage are quiet (Stage 1663)") {
	const std::vector<std::string> thirteen = {
		"data/benches/alum.json", "data/benches/ammine.json", "data/benches/battery.json", "data/benches/dew.json",
		"data/benches/freezing_ideal.json", "data/benches/freezing_point.json", "data/benches/heating_curve.json",
		"data/benches/oil_and_water.json",
		"data/puzzles/base_leaves.json", "data/puzzles/no_cold_bath.json", "data/puzzles/blue_out.json",
		"data/puzzles/first_crystal.json", "data/puzzles/clean_chalk.json", "data/puzzles/copper_from_blue.json"
	};
	int opened = 0, shaken = 0, stopped = 0;
	for (const std::string &path : thirteen) {
		shake_every_vessel(path, opened, shaken, stopped);
	}
	MESSAGE("of the thirteen and oil_and_water: " << opened << " opened, " << shaken << " vessels shaken, " << stopped << " labs stopped");
	CHECK(opened == static_cast<int>(thirteen.size())); // every one of them opened
	CHECK(shaken > 0); // and a sweep that shook nothing would pass every other check in here
	CHECK(stopped == 0);
}

// AND ALL OF THEM, over the directories rather than a list: the case above is the gate's, this one is the long tier's,
// and it is this one that answers for a bench written after today. Watch swept these by hand at nine strengths (1, 3,
// 5, 8, 10, 12, 15, 18 and 20 m/s2) and found them quiet; what is kept here is the strongest, which is the one that
// broke them before this stage.
TEST_CASE("every bench and puzzle, every vessel shaken at once, is quiet (Stage 1663)") {
	std::vector<std::string> benches;
	for (const char *dir : { "data/benches", "data/puzzles" }) {
		for (const auto &e : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/" + dir)) {
			if (e.path().extension() == ".json") {
				benches.push_back(std::string(dir) + "/" + e.path().filename().string());
			}
		}
	}
	std::sort(benches.begin(), benches.end()); // (the same order every run, so a failure is read the same way twice)
	REQUIRE(benches.size() > 100); // a sweep over an empty directory passes everything in it
	// NOTHING IS LEFT OUT. battery was, for one round: shaking its split pot stopped the lab by T1, which was no part of
	// the solids' room but a spill that took a layer whole, and Watch mended it as Stage 1680 (on main at 3c2285283).
	// With that in, every bench and puzzle in the repository is swept, and the count below is of the benches this loop
	// REALLY swept -- not of the list it was given, which could not fail -- so a skip added inside the loop fails here
	// too (Watch asked for exactly that, having seen the tautology the first version left).
	int opened = 0, shaken = 0, stopped = 0, swept = 0;
	benches_stopped_before_shake = 0;
	for (const std::string &path : benches) {
		shake_every_vessel(path, opened, shaken, stopped);
		++swept;
	}
	MESSAGE("of all " << benches.size() << " (none left out): " << swept << " swept, " << opened << " opened, " << shaken
			  << " vessels shaken, " << stopped << " labs stopped");
	CHECK_MESSAGE(benches_stopped_before_shake == 0, benches_stopped_before_shake << " benches stopped before any shake: swept by nothing");
	REQUIRE_MESSAGE(swept == static_cast<int>(benches.size()), "the loop swept " << swept << " of " << benches.size() << " benches");
	CHECK(opened == static_cast<int>(benches.size()));
	CHECK(shaken > 0);
	CHECK(stopped == 0);
}

// (Stage 1663) AT A PERSON'S PACE: the player presses s on a vessel whose solids hold its tilt back, and READS WHY on
// the screen. Watch played the cap and found this missing: the lab noted it, the notice went to the notices panel,
// the panel is shut, and so pressing s on the ice looked like a key that does nothing at all. A notice the player
// cannot see is not a telling. This case reads the DRAWN TEXT, which is the only thing that settles it.
//
// BOTH WAYS ROUND THE THREAD, and that is not a flourish: my first mend sat in Ui::frame after the threaded path's
// own `return`, so it never ran in the real game -- the Godot host puts the lab on its own thread -- while this very
// test, which runs unthreaded by default, passed. Watch found that by reading the code, no test could have. So the
// case runs with the thread on and off, and the mend now sits where both ways pass.
TEST_CASE("at a person's pace: the screen says why a shake left the solids where they were (Stage 1663)") {
	for (const bool threaded : { false, true }) {
		CAPTURE(threaded);
		std::unique_ptr<lab::Ui> ui = open("data/benches/heating_curve.json");
		ui->set_threaded(threaded);
		// WHAT A PERSON CAN ACTUALLY READ, which is not the same as what is in the draw list. A command drawn off the
		// bottom of the screen is still IN the list, and my first line was painted at y 1088 on a screen 1080 high --
		// the test passed and the player saw nothing. Watch found that from the numbers. So this asks three things of
		// every piece of text: that it says the words, that the whole of it stands inside the screen, and that it is
		// drawn at half strength or more. Fainter or off the edge does not count as said.
		const auto screen_says = [&](const std::string &words) {
			const lab::DrawList &d = ui->draw();
			std::string all;
			for (const lab::DrawCommand &c : d.commands) {
				if (c.type != lab::DrawCommand::Text) {
					continue;
				}
				// (Text: x, y is the baseline's start and h its SIZE -- `width` is the style, 1 plain, 2 bold. Half the
				// size a letter is a fair width for this font, and the check only needs the line's far end on screen.)
				const float wide = 0.5f * c.h * static_cast<float>(c.count);
				const bool on_screen = c.x >= 0.0f && c.x + wide <= 1920.0f && c.y >= 64.0f && c.y <= 1080.0f;
				const bool read_able = (c.color & 0xffu) >= 0x80u;
				if (!on_screen || !read_able) {
					continue;
				}
				all.append(d.text.data() + c.first, static_cast<size_t>(c.count));
				all += ' '; // (the line is WRAPPED at about 52 characters, so the words are drawn in pieces)
			}
			return all.find(words) != std::string::npos;
		};
		float ix = 0.0f, iy = 0.0f;
		REQUIRE(ui->locate("item:ice", ix, iy));
		ui->frame(1.0 / 60.0);
		CHECK_FALSE_MESSAGE(screen_says("stay packed"), "the screen said it before anything was shaken");
		// taken in hand as a person takes it, then shaken by the key
		ui->pointer(ix, iy, false);
		ui->frame(1.0 / 60.0);
		ui->pointer(ix, iy, true);
		ui->frame(1.0 / 60.0);
		ui->pointer(ix, iy, false);
		ui->frame(1.0 / 60.0);
		ui->key(lab::Ui::KeyText, 's');
		// a second's worth of frames: the lab learns a carry at its next STEP, and on a quiet bench that is up to a
		// second; with the thread on, the steps and their view come back at the next thing asked of the screen
		bool told = false;
		for (int f = 0; f < 180 && !told; ++f) {
			ui->frame(1.0 / 60.0);
			told = !ui->lab().view().held_back.empty();
		}
		MESSAGE("thread " << std::string(threaded ? "on" : "off") << ": the lab holds back [" << ui->lab().view().held_back << "]");
		CHECK_MESSAGE(told, "the shake was taken and the lab held nothing back, so it had nothing to say");
		// the words name the GLASSWARE, not the bench's own id for it ("ice"), which would read as solids in ice, and
		// they are spaced for reading: a glassware id is "measuring_cylinder"
		CHECK(ui->lab().view().held_back == "the solids stay packed in the beaker");

		// AND THE PLAYER SEES IT, with every panel shut, which took Watch two findings to get right. `message` is
		// painted in one place only, paint_readout (ui_readout.cpp), and that is the Details panel: shut unless it is
		// hovered, pinned, opened or the debug view is on, and a shut panel's commands leave the draw list. So the
		// words were set and nothing was painted. Watch read that and then played it: message() held the line at the
		// first frame after every press while the drawn text never held "packed", 240 frames, thread on and off.
		// Every refusal's reason on main is invisible the same way; Screen is building one notice line for all of
		// them and asked me not to wait, so this stage draws its own under the bench (paint_held_back).
		bool said = false;
		for (int f = 0; f < 60 && !said; ++f) {
			ui->frame(1.0 / 60.0); // (half a second of easing in: SM1, nothing on the bench appears at once)
			said = screen_says("stay packed");
		}
		CHECK_MESSAGE(said, "the lab held it back and said so, and the screen still painted nothing a person could read");
		CHECK_MESSAGE(screen_says("packed in the beaker"), "the drawn words do not name the vessel as the player sees it");
		// IT STAYS UP LONG ENOUGH TO READ, two seconds after the press, which is where this check started. When the
		// line followed the cap I moved it to "half a second after it appears" so that it would pass: that is a check
		// loosened to fit the code, Watch said so, and the line now holds three seconds from its last telling instead.
		for (int f = 0; f < 120; ++f) {
			ui->frame(1.0 / 60.0);
		}
		CHECK_MESSAGE(screen_says("stay packed"), "the words went inside two seconds, before a person could read them");
		// AND A SECOND SHAKE SAYS IT AGAIN -- "once a shake", not once a bench. Watch read the fault off the code:
		// the words were remembered and never forgotten, so the next shake asked for words equal to the remembered
		// ones and put up nothing at all. The memory is let go now the moment the lab holds nothing back.
		//
		// AND IT IS READ FROM THE DRAWN TEXT, now there is a line to read: let the first telling go entirely, shake
		// again, and the words must come back. (An earlier comment of mine said an ordinary click does not clear
		// `message`, reading ui_input.cpp:360, the brush's Escape. Watch PLAYED it: a click does clear the line and
		// the next shake sets it again. Mine was a reading, theirs was a run.)
		for (int f = 0; f < 240 && !ui->lab().view().held_back.empty(); ++f) {
			ui->frame(1.0 / 60.0); // the cap passes as the shake ends
		}
		REQUIRE_MESSAGE(ui->lab().view().held_back.empty(), "the cap never passed, so a second shake proves nothing");
		// and the first telling must be off the screen before the second is asked for, or the check below passes on
		// words that were already there: the line holds three seconds from its last telling and then eases out
		bool gone = false;
		for (int f = 0; f < 300 && !gone; ++f) {
			ui->frame(1.0 / 60.0);
			gone = !screen_says("stay packed");
		}
		REQUIRE_MESSAGE(gone, "the line never left the screen, so a second telling cannot be told from the first");
		ui->pointer(ix, iy, false);
		ui->frame(1.0 / 60.0);
		ui->pointer(ix, iy, true);
		ui->frame(1.0 / 60.0);
		ui->pointer(ix, iy, false);
		ui->frame(1.0 / 60.0);
		ui->key(lab::Ui::KeyText, 's');
		bool again = false;
		for (int f = 0; f < 180 && !again; ++f) {
			ui->frame(1.0 / 60.0);
			again = !ui->lab().view().held_back.empty();
		}
		CHECK_MESSAGE(again, "a second shake held nothing back, so the lab had nothing to say a second time");
		CHECK(ui->lab().view().held_back == "the solids stay packed in the beaker");
		bool drawn_again = false;
		for (int f = 0; f < 60 && !drawn_again; ++f) {
			ui->frame(1.0 / 60.0);
			drawn_again = screen_says("stay packed");
		}
		CHECK_MESSAGE(drawn_again, "the second shake drew nothing: the telling is once a bench, not once a shake");
	}
}

// THE BENCH THE WORDS BELONG TO (Stage 1663). Watch played the line with every panel shut and found it outliving its
// bench: shake, wait, press reset, and the old words stood on the FRESH bench at half strength or more for 172 frames,
// 2.9 s. `held_back_for_s`, `held_back_alpha` and `held_back_shown` were all kept across the new lab. It is the very
// fault Stage 1644 had an hour earlier, in this very file, from remembering words so they could outlive their line --
// and I did not think to look for it here. ease_held_back clears it with the bench (begin()); (the goal strip's
// `goal_chips_of` is no use: ease_goal_strip has already moved it on by the time this runs).
TEST_CASE("at a person's pace: a bench opened again says nothing the last one held back (Stage 1663)") {
	std::unique_ptr<lab::Ui> ui = open("data/benches/heating_curve.json");

	const auto says = [&](const std::string &words) {
		const lab::DrawList &d = ui->draw();
		std::string all;
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type != lab::DrawCommand::Text) {
				continue;
			}
			const float wide = 0.5f * c.h * static_cast<float>(c.count);
			if (c.x < 0.0f || c.x + wide > 1920.0f || c.y < 64.0f || c.y > 1080.0f || (c.color & 0xffu) < 0x80u) {
				continue; // (off the screen or too faint is not said: the fault this case's own file was written for)
			}
			all.append(d.text.data() + c.first, static_cast<size_t>(c.count));
			all += ' ';
		}
		return all.find(words) != std::string::npos;
	};

	float ix = 0.0f, iy = 0.0f;
	REQUIRE(ui->locate("item:ice", ix, iy));
	ui->pointer(ix, iy, true);
	ui->frame(1.0 / 60.0);
	ui->pointer(ix, iy, false);
	ui->key(lab::Ui::KeyText, 's');
	bool told = false;
	for (int f = 0; f < 120 && !told; ++f) {
		ui->frame(1.0 / 60.0);
		told = says("stay packed");
	}
	REQUIRE_MESSAGE(told, "nothing was held back, so a reset proves nothing");

	// AND START AGAIN, the way a player does: reset from the clock's menu (Watch's own route). The menu is opened by
	// HOVERING its pill, which is why "reset" could not be found at all before -- the button is not on the screen
	// until the card is out (Stage 779; test_a11y_gaps.cpp does the same).
	float cx = 0.0f, cy = 0.0f;
	REQUIRE(ui->locate("booknote:clock", cx, cy));
	ui->pointer(cx, cy, false);
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
	}
	float rx = 0.0f, ry = 0.0f;
	REQUIRE(ui->locate("reset", rx, ry));
	ui->pointer(rx, ry, true);
	ui->frame(1.0 / 60.0);
	ui->pointer(rx, ry, false);
	ui->frame(1.0 / 60.0);
	CHECK_MESSAGE(!says("stay packed"), "the fresh bench opened with the last one's words still on it");
	bool came_back = false;
	for (int f = 0; f < 240 && !came_back; ++f) {
		ui->frame(1.0 / 60.0);
		came_back = says("stay packed");
	}
	CHECK_MESSAGE(!came_back, "the old words came back on the fresh bench, which held nothing back");
	CHECK(ui->lab().view().held_back.empty());
}

// AT THE FASTEST CLOCK (Stage 1663, found in review). SOLID_ROOM_SHARE was set from the solids' drift in a step on two
// benches, and every other shake case here runs at 1x, where a step is at most 1/60 s. The longest step grows with the
// clock's speed, so a drift that fits in a thousandth at 1x need not fit at 600x -- and a vessel of solids alone has no
// brim to absorb what does not fit, which is how V2 stopped these benches before the cap. So: the two benches the share
// was measured on, shaken at the fastest speed the clock offers, and the lab must not stop.
TEST_CASE("a shake at the fastest clock leaves the solids' room enough (Stage 1663)") {
	for (const char *bench_c : { "data/benches/heating_curve.json", "data/benches/alum.json" }) {
		const std::string bench = bench_c; // (a `const char *` is CAPTUREd as its pointer: see the probe below)
		CAPTURE(bench);
		std::unique_ptr<lab::Ui> ui = open(bench_c);
		float sx = 0.0f, sy = 0.0f;
		REQUIRE(reach::locate(*ui, "speed:600", sx, sy)); // (Stage 779: the speed lives in the clock's menu)
		ui->pointer(sx, sy, true);
		ui->frame(1.0 / 60.0);
		ui->pointer(sx, sy, false);
		ui->frame(1.0 / 60.0);
		REQUIRE(ui->speed() == doctest::Approx(600.0));

		int shaken = 0;
		for (const lab::ItemView &it : ui->lab().view().items) {
			if (it.kind != "vessel") {
				continue;
			}
			float ix = 0.0f, iy = 0.0f;
			if (!ui->locate(std::string("item:") + it.id, ix, iy)) {
				continue;
			}
			ui->pointer(ix, iy, true);
			ui->frame(1.0 / 60.0);
			ui->pointer(ix, iy, false);
			ui->key(lab::Ui::KeyText, 's');
			// count a shake only where the lab really took one: a press that did nothing would otherwise pass (found
			// in review). The sign is the lab's OWN RECORD of the hand's motion, `view().controls` -- "shake" for a
			// stoppered vessel and "carry" for an open one. Two readings were tried first and both are blind here:
			// `tilt`, which a measured run showed reads 0 throughout a shake (a shake is not a tilt of the vessel on
			// the bench), and `shaken_w_kg`, which `cmd_shake` sets only for a SHUT vessel (lab_commands.cpp: `x.shaken
			// = on && shut(x) ? ... : 0.0`) -- every vessel on these two benches is open, so it read 0 for all of them
			// at 1x as well as at 600x. The record is set by the same command for either kind.
			const std::string id = it.id;
			double most_work = 0.0;
			for (const lab::ControlSetting &c : ui->lab().view().controls) {
				if (c.item == id && (c.control == "carry" || c.control == "shake")) {
					most_work = std::max(most_work, c.value);
				}
			}
			for (int f = 0; f < 60; ++f) {
				ui->frame(1.0 / 60.0);
			}
			if (most_work > 0.0) {
				++shaken;
			}
			ui->pointer(ix, iy, true); // (set it down again before the next one)
			ui->frame(1.0 / 60.0);
			ui->pointer(ix, iy, false);
			ui->frame(1.0 / 60.0);
		}
		MESSAGE("at " << ui->speed() << "x: " << shaken << " vessels shaken, failed=" << ui->lab().failed());
		CHECK(shaken > 0);
		CHECK_MESSAGE(!ui->lab().failed(), "the lab stopped at the fastest clock: " << ui->lab().failure());
	}
}

// BATTERY'S T1, which this stage must not be credited with curing (Stage 1663, found in review). Before the cap a shake
// of battery's bench stopped the lab by T1 ("transfer 12 moves gas out of a cell that is not over-full"), not by V2 like
// the other twelve, and I wrote that the cure "is not understood" -- in a comment that said the TDD explains it, while
// the TDD never mentioned battery at all. The reviewer drew the inference I had not: battery's pots hold no solid, so a
// cap reckoned from solids could only have stopped the spill altogether. This case reads the thing itself rather than
// the outcome: what battery holds that is solid, and whether its swell is capped at all now that the line asks for
// solids. A bench with no solid must never be capped by the solids' rule, and if T1 then returns it is a fault of its
// own with its own cause, not a line in this stage (Watch owns that row).
TEST_CASE("the battery bench holds no solid, so the cap for solids never touches it (Stage 1663)") {
	std::unique_ptr<lab::Ui> ui = open("data/benches/battery.json");
	double solid_ml = 0.0;
	int vessels = 0, shaken = 0;
	bool line_ever = false;
	for (const lab::ItemView &it : ui->lab().view().items) {
		if (it.kind != "vessel") {
			continue;
		}
		++vessels;
		solid_ml += it.solid_ml;
		float ix = 0.0f, iy = 0.0f;
		if (!ui->locate(std::string("item:") + it.id, ix, iy)) {
			continue;
		}
		ui->pointer(ix, iy, true);
		ui->frame(1.0 / 60.0);
		ui->pointer(ix, iy, false);
		ui->key(lab::Ui::KeyText, 's');
		// every frame of the shake, not once after it: `Lab::view` clears the line once the cap passes, so a single
		// reading 120 frames later cannot fail (found in review)
		for (int f = 0; f < 120; ++f) {
			ui->frame(1.0 / 60.0);
			if (!ui->lab().view().held_back.empty()) {
				line_ever = true;
			}
		}
		++shaken;
		ui->pointer(ix, iy, true);
		ui->frame(1.0 / 60.0);
		ui->pointer(ix, iy, false);
		ui->frame(1.0 / 60.0);
	}
	MESSAGE("battery: " << vessels << " vessels, " << shaken << " shaken, solid " << solid_ml << " mL, line ever "
			  << line_ever << " [" << ui->lab().view().held_back << "], failed=" << ui->lab().failed()
			  << " (" << ui->lab().failure() << ")");
	CHECK(shaken > 0);
	CHECK_MESSAGE(solid_ml == doctest::Approx(0.0).epsilon(1e-9), "battery holds solids after all: the account below is wrong");
	CHECK_MESSAGE(!line_ever, "the solids' line was told of a bench with no solids in it");
	// AND THE LAB GOES ON. It stopped by T1 for a round -- the spill of a LAYERED vessel, not this stage's -- and Watch
	// mended it as Stage 1680, so the stop belongs to no one now and this case says so plainly. The three things the
	// stage is answerable for: battery holds no solid, the solids' line is never told of it, and shaking it is quiet.
	CHECK_MESSAGE(!ui->lab().failed(), "shaking battery stopped the lab: " << ui->lab().failure());
}

// WHAT A SHAKE TAKES OUT OF A SPLIT OR LAYERED VESSEL (Stage 1663, found in review, third round). Two rounds of this
// stage reckoned the swell's room from the top cell alone and then from every cell's `volume`, and neither is the
// vessel's room: an unpressed layer's volume is nought (world.cpp:3586-3594, a layer is pressed only in a sealed
// vessel), so the second reading made the room SMALLER than the first while still taking the layers' solids off it.
// The room a column has is `column_volume`, which its top cell carries for the whole of it. This probe reads the
// numbers rather than the outcome: what each vessel holds, what its swell is capped at, and how much liquid a shake
// takes out of it. It asserts only what was written before the numbers were seen:
//
//   a vessel whose column holds no solid is never capped by the solids' rule (its swell is what it asked for), and
//   a 64 degree tilt of a part-full vessel takes liquid OUT of it (the tilted glass holds less than it did).
//
// If the lab stops here, its failure is printed: a stop is a fault of its own, not a pass.
TEST_CASE("a shake of a split or layered vessel spills what the tilt leaves no room for (Stage 1663)") {
	// oil_and_water and battery, whose own T1 Watch mended as Stage 1680: a layered vessel and a split one, both read
	// by the numbers (what each holds, what its swell is capped at, and how much a shake takes out).
	for (const char *bench_c : { "data/benches/oil_and_water.json", "data/benches/battery.json" }) {
		// `std::string`, not the `const char *`: doctest streams a pointer, and with two benches in this loop the rows
		// could not be told apart (the same trap Stage 1644's fourth review caught in an INFO of two string literals)
		const std::string bench = bench_c;
		CAPTURE(bench);
		std::unique_ptr<lab::Ui> ui = open(bench_c);
		int judged = 0; // how many vessels the spill was actually asserted of: nought means the case proved nothing
		double most_lost = 0.0; // the most any one vessel lost, mL: the spill itself, and the case's own teeth
		for (const lab::ItemView &it : ui->lab().view().items) {
			if (it.kind != "vessel" || it.liquid_ml <= 1.0) {
				continue;
			}
			float ix = 0.0f, iy = 0.0f;
			if (!ui->locate(std::string("item:") + it.id, ix, iy)) {
				continue;
			}
			const std::string id = it.id;
			const double was_ml = it.liquid_ml, solid_ml = it.solid_ml, volume_ml = it.volume_ml;
			const double split = it.split;
			const size_t layers = it.layers.size();
			ui->pointer(ix, iy, true);
			ui->frame(1.0 / 60.0);
			ui->pointer(ix, iy, false);
			ui->key(lab::Ui::KeyText, 's');
			// read the line and the swell on EVERY frame of the shake: `held_back` is cleared once the cap passes, so
			// one reading after the shake cannot fail (found in review)
			bool line_ever = false;
			double least_swell = 1e9, most_work = 0.0;
			// (found in review, Watch) the shake is counted by the lab's OWN RECORD, as the 600x case counts it:
			// `shaken_w_kg` is set only for a shut vessel, and every vessel here is open, so counting by it left
			// `most_work` at 0 for all of them and the spill below was never asserted at all.
			for (const lab::ControlSetting &c : ui->lab().view().controls) {
				if (c.item == id && (c.control == "carry" || c.control == "shake")) {
					most_work = std::max(most_work, c.value);
				}
			}
			for (int f = 0; f < 120; ++f) {
				ui->frame(1.0 / 60.0);
				if (!ui->lab().view().held_back.empty()) {
					line_ever = true;
				}
				for (const lab::ItemView &y : ui->lab().view().items) {
					if (y.id == id) {
						least_swell = std::min(least_swell, y.swell_ml);
					}
				}
			}
			double now_ml = was_ml;
			for (const lab::ItemView &y : ui->lab().view().items) {
				if (y.id == id) {
					now_ml = y.liquid_ml;
				}
			}
			MESSAGE(bench << " " << id << ": volume " << volume_ml << " mL, solid " << solid_ml << " mL, split "
				      << split << ", layers " << layers << ", liquid " << was_ml << " -> " << now_ml << " mL, shaken by "
				      << most_work << " W/kg, least swell " << least_swell << " mL, line ever [" << ui->lab().view().held_back
				      << "] " << line_ever << ", failed=" << ui->lab().failed());
			CHECK_MESSAGE(!ui->lab().failed(), "the lab stopped on " << bench << " at " << id << ": " << ui->lab().failure());
			if (solid_ml <= 0.0) {
				CHECK_MESSAGE(!line_ever, "the solids' line was told of a vessel whose column holds no solid");
			}
			if (most_work > 0.0) {
				++judged;
				// a vessel never GAINS liquid from being shaken, whatever the tilt leaves it room for. The margin is
				// 0.01 mL because a step's own arithmetic moves a standing vessel by some 3e-5 mL either way (read off
				// both this run and the counterfactual): a tighter line would be testing the drift, not the spill.
				CHECK_MESSAGE(now_ml <= was_ml + 0.01, "a shake put liquid into a vessel: " << was_ml << " -> " << now_ml);
				most_lost = std::max(most_lost, was_ml - now_ml);
			}
			ui->pointer(ix, iy, true);
			ui->frame(1.0 / 60.0);
			ui->pointer(ix, iy, false);
			ui->frame(1.0 / 60.0);
		}
		// (found in review, Watch) and the spill really was judged of something: with the count blind every `if` above
		// was skipped and the case passed having asserted nothing of a spill at all
		REQUIRE_MESSAGE(judged > 0, "no vessel on " << bench << " was judged: the shake was not counted");
		// AND SOMETHING REALLY SPILLED. A fall of 3e-5 mL is the step's own arithmetic, not a spill: the water in a
		// 330 mL beaker is nowhere near what the tilt leaves it, and what rides over the lip is the oil (40.03 mL of a 74.55 mL beaker) and, on
		// the battery, both pots (98.57 mL of 200.59). With `carry_swell` forced to 0 this is the line that fails, and nothing else does.
		CHECK_MESSAGE(most_lost > 0.5, "the shake took nothing out of any vessel on " << bench << ": most lost " << most_lost << " mL");
	}
}

// (Stage 1680) A SPILL THAT TAKES WHOLE LAYERS: what the air over them had moved in the same step is judged by the room it
// had then, not by the room the spill left. Found by a sweep of every bench: S on battery's pot stopped the lab (T1).
namespace {
const char *const LAYERED = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 25, "air_mol": 1000}, "items": [
	{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [12, 8],
		"layers": [{"water": {"g": 180}}, {"cyclohexane": {"g": 12}}]}]})";

// `waits`: the frames let go by before it is shaken (at the first its air has not yet settled: battery's pot stopped at the second)
void spilled_quietly(const std::string &text, const std::string &vessel, double m_s2, bool must_lose, int waits) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(text, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const std::string called = vessel + " at " + std::to_string(m_s2) + " m/s^2 after " + std::to_string(waits) + " frames";
	for (int f = 0; f < waits; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const auto held = [&] {
		for (const lab::ItemView &v : ui->lab().view().items) {
			if (v.id == vessel) {
				return v.liquid_ml;
			}
		}
		return -1.0;
	};
	const double was = held();
	REQUIRE(was > 0.0);
	for (int time = 0; time < 2; ++time) { // (shaken again on what the first left)
		must(*ui, R"({"do": "shake", "vessel": ")" + vessel + R"(", "m_s2": )" + std::to_string(m_s2) + R"(, "for_s": 1.0})");
		for (int f = 0; f < 90; ++f) {
			ui->frame(1.0 / 60.0);
			REQUIRE_MESSAGE(!ui->lab().failed(), called << ", frame " << f << ": " << ui->lab().failure());
		}
	}
	const double left = held();
	MESSAGE(called << ": " << was << " mL, " << left << " left");
	CHECK(left <= was + 0.01);
	CHECK(left > 0.0);
	if (must_lose) {
		CHECK(left < was - 1.0);
	}
}
std::string file(const char *bench) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + bench);
	std::ostringstream text;
	text << in.rdbuf();
	return text.str();
}
} // namespace

TEST_CASE("a vessel split by a divider is shaken and spills, and the lab goes on: battery's pots, the divider's beaker, two sides with nothing between (Stage 1680)") {
	for (const int waits : { 0, 1, 2, 30 }) {
		for (const double a : { 10.0, 20.0 }) {
			spilled_quietly(file("data/benches/battery.json"), "pot1", a, a == 20.0, waits);
			spilled_quietly(file("data/benches/divider.json"), "beaker", a, true, waits);
			spilled_quietly(file("data/benches/sides.json"), "split", a, a == 20.0, waits);
		}
	}
}

TEST_CASE("a spill that takes a vessel's upper layer whole, and water from under it, and the lab goes on (Stage 1680)") {
	for (const int waits : { 0, 1, 2, 30 }) {
		for (const double a : { 10.0, 20.0 }) {
			spilled_quietly(LAYERED, "cup", a, a == 20.0, waits);
			spilled_quietly(file("data/benches/sides.json"), "layered", a, a == 20.0, waits);
		}
	}
}
