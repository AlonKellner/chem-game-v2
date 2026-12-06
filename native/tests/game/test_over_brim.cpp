// Over the brim in the lab (GAME_SPEC §11 Over the brim; Stage 264): a vessel filled past its brim holds what its
// tension holds over it; the rest runs down its outside as a rivulet, onto the bench (the tray), into the bath it
// stands in, or, held up, off its foot to the bench; every quantum held to account all the way.
#include "chem/world.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/surface.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

std::unique_ptr<lab::Ui> open(const char *bench) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + bench);
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	auto ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	return ui;
}

void must(lab::Ui &ui, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(ui.lab().command(command, why), command << ": " << why);
}

lab::ItemView item(const lab::Lab &lab, const std::string &id) {
	for (const lab::ItemView &v : lab.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return lab::ItemView{};
}

// what a 50 mL beaker holds to its brim, and what water holds over it, mL
double dish_capacity() {
	const lab::glass::Vessel *g = lab::glass::find("beaker", 50.0);
	REQUIRE(g != nullptr);
	return g->capacity();
}
double dish_hold() {
	const lab::glass::Vessel *g = lab::glass::find("beaker", 50.0);
	lab::surface::Liquid water;
	water.length = 100.0 * std::sqrt(0.0728 / (998.2 * 9.80665));
	return lab::surface::brim(water, g->outside.back().b.r).volume;
}

double water_everywhere(const lab::Lab &lab) {
	double ml = 0.0;
	for (const lab::ItemView &v : lab.view().items) {
		ml += v.liquid_ml;
	}
	return ml;
}

} // namespace

TEST_CASE("over the brim: a dish filled past its brim holds its tension's bulge over it, and the rest runs down its outside onto the bench (Stage 264)") {
	auto ui = open("data/benches/specific_heat.json");
	ui->frame(1.0 / 60.0);
	const double before = item(ui->lab(), "tray").liquid_ml;
	must(*ui, R"({"do": "pour", "from": "cold", "to": "dish", "ml": 100})");
	const double cap = dish_capacity(), hold = dish_hold();
	const double just = item(ui->lab(), "dish").condensed_ml;
	MESSAGE("a 50 mL beaker: " << cap << " mL to its brim, " << hold << " mL more over it; after the pour it holds " << just << " mL");
	CHECK(just > cap + 0.9 * hold);
	CHECK(just <= cap + hold * 1.001 + 0.01);
	for (int f = 0; f < 60 * 10; ++f) {
		ui->frame(1.0 / 60.0);
	}
	// (its fill counts its glass, which is in its cell: 30 g, 11 mL; its water alone is what was poured less the tray's)
	const double tray = item(ui->lab(), "tray").liquid_ml - before, dish = item(ui->lab(), "dish").liquid_ml;
	MESSAGE("ten seconds on: the dish " << dish << " mL of water, the tray " << tray << " mL more");
	CHECK(item(ui->lab(), "dish").condensed_ml == doctest::Approx(just).epsilon(1e-3));
	CHECK(tray + dish == doctest::Approx(100.0).epsilon(2e-3)); // (its water's volume at the tray's temperature and the dish's)
}

TEST_CASE("over the brim: a dish stood in a bath and filled past its brim runs into the bath, none to the bench (Stage 264)") {
	auto ui = open("data/benches/specific_heat.json");
	must(*ui, R"({"do": "stand", "item": "dish", "in": "bath"})");
	ui->frame(1.0 / 60.0);
	const double tray0 = item(ui->lab(), "tray").liquid_ml, bath0 = item(ui->lab(), "bath").liquid_ml;
	must(*ui, R"({"do": "pour", "from": "cold", "to": "dish", "ml": 90})");
	for (int f = 0; f < 60 * 10; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const double dish = item(ui->lab(), "dish").liquid_ml, bath = item(ui->lab(), "bath").liquid_ml - bath0, tray = item(ui->lab(), "tray").liquid_ml - tray0;
	MESSAGE("the dish " << dish << " mL, the bath " << bath << " mL more, the tray " << tray);
	CHECK(item(ui->lab(), "dish").condensed_ml > dish_capacity());
	CHECK(bath > 10.0);
	CHECK(tray == doctest::Approx(0.0));
	CHECK(dish + bath == doctest::Approx(90.0).epsilon(2e-3));
}

TEST_CASE("over the brim: a dish held up over a burner and filled past its brim lets it go from its foot, to the bench, all of it in time (Stage 264)") {
	auto ui = open("data/benches/specific_heat.json");
	must(*ui, R"({"do": "heat", "burner": "burner", "vessel": "dish"})");
	ui->frame(1.0 / 60.0);
	const double tray0 = item(ui->lab(), "tray").liquid_ml, all0 = water_everywhere(ui->lab());
	must(*ui, R"({"do": "pour", "from": "cold", "to": "dish", "ml": 80})");
	for (int f = 0; f < 60 * 10; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const double dish = item(ui->lab(), "dish").liquid_ml, tray = item(ui->lab(), "tray").liquid_ml - tray0;
	MESSAGE("held up: the dish " << dish << " mL, the tray " << tray << " mL more");
	CHECK(tray > 10.0);
	CHECK(dish + tray == doctest::Approx(80.0).epsilon(2e-3));
	CHECK(water_everywhere(ui->lab()) == doctest::Approx(all0).epsilon(2e-3));
}

TEST_CASE("over the brim: a lab saved with liquid on a wall loads and goes on as it would (Stage 264)") {
	auto ui = open("data/benches/specific_heat.json");
	must(*ui, R"({"do": "heat", "burner": "burner", "vessel": "dish"})");
	must(*ui, R"({"do": "pour", "from": "cold", "to": "dish", "ml": 80})");
	ui->frame(1.0 / 60.0);
	std::string why;
	const std::string saved = ui->lab().save();
	auto other = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(other != nullptr, why);
	CHECK(other->digest() == ui->lab().digest());
	for (int f = 0; f < 120; ++f) {
		REQUIRE(ui->lab().run(chem::STEP_TICKS, why));
		REQUIRE(other->run(chem::STEP_TICKS, why));
	}
	CHECK(other->digest() == ui->lab().digest());
}
