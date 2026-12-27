// (Stage 1610, GAME_SPEC §13 "A vortex", §18 SM1) a vessel stirred from rest grows its vortex from nothing: no frame of
// a person's 60 Hz moves it by more than SPIN_STEP of the largest that fits, in crystal_violet's cuvette (4 mL) as in
// the layers bench's beaker (160 mL); and stirring always makes one (the user's rule: stir always, as the room to the
// brim allows).
//
// SPIN_STEP was set before any number was read: 0.02 of the largest vortex. The cuvette's liquid stands some 80 pixels
// tall at the bench's fitted view, so a fiftieth of it is under two pixels a frame, below what the smooth walk (SM1)
// tells as a change at once. Today's law takes the cuvette's vortex to 0.56 of it in the first frame (Stage 1610's
// trace): this test fails on it, and passes on the law of request 1733 (Chem's).
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

constexpr double SPIN_STEP = 0.02;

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
	return {};
}

// stirred from rest, `seconds` of 60 Hz frames: the largest step of its vortex in one frame, and the vortex at the end
void spin_up(lab::Ui &ui, const std::string &vessel, double seconds, double &step_most, double &last) {
	for (int f = 0; f < 120; ++f) { // two seconds to stand still before the bar turns
		ui.frame(1.0 / 60.0);
	}
	REQUIRE(item(ui.lab(), vessel).liquid_ml > 0.0);
	REQUIRE(item(ui.lab(), vessel).vortex == 0.0);
	must(ui, R"({"do": "stir", "vessel": ")" + vessel + R"(", "on": true})");
	double was = 0.0;
	step_most = 0.0;
	for (int f = 0; f < static_cast<int>(seconds * 60.0); ++f) {
		ui.frame(1.0 / 60.0);
		const double now = item(ui.lab(), vessel).vortex;
		step_most = std::max(step_most, std::fabs(now - was));
		was = now;
	}
	last = was;
}

} // namespace

TEST_CASE("stir: crystal_violet's cuvette stirred from rest grows its vortex from nothing, no 60 Hz frame moving it by more than a fiftieth of the largest (Stage 1610)") {
	auto ui = open("data/benches/crystal_violet.json");
	must(*ui, R"({"do": "pour", "from": "t1", "to": "c1", "ml": 1})");
	double step_most = 0.0, last = 0.0;
	spin_up(*ui, "c1", 10.0, step_most, last);
	CHECK(last > 0.0);
	CHECK(step_most <= SPIN_STEP);
}

TEST_CASE("stir: the layers bench's beaker stirred from rest grows its vortex from nothing, no 60 Hz frame moving it by more than a fiftieth of the largest (Stage 1610)") {
	auto ui = open("data/benches/layers.json");
	double step_most = 0.0, last = 0.0;
	spin_up(*ui, "beaker", 10.0, step_most, last);
	CHECK(last > 0.0);
	CHECK(step_most <= SPIN_STEP);
}
