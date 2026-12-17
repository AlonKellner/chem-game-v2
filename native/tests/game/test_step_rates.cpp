// A rate read from the last step's flows is over that step's own length (GAME_SPEC §3, The step's length; Stage 260):
// the lab sets its speed's length back after each step its guide takes, and a rate over that length grew with the
// step. Stage 233 found it in a boil's bubbles; this holds the two that act on the simulation: a vessel's mouth's
// buoyant exchange (here) and a spirit burner's light (test_spirit.cpp).
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <fstream>
#include <sstream>
#include <string>

namespace {

std::string text_of(const std::string &path) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + path);
	REQUIRE_MESSAGE(in.good(), path);
	std::stringstream s;
	s << in.rdbuf();
	return s.str();
}

// what the flask's mouth exchanged with the room over the last step by buoyancy, g/s into it (Stage 441: with the air
// alone; its walls' faces exchange its steam too, at a rate its gas's relaxation onto them moves a tenth of a second)
double exchanged(const lab::Lab &l) {
	double g = 0.0;
	for (const lab::FlowDebug &f : l.debug("flask").flows) {
		g += f.process == "exchange" && f.with == "air" ? f.grams_per_s : 0.0;
	}
	return g;
}

} // namespace

TEST_CASE("step rates: a cooling flask's mouth exchanges by buoyancy at its inflow's own rate, after a long step as after a short (Stage 260)") {
	// the demo's flask, its malachite decomposed and its balloon off, its burner just turned off: its gas contracts and
	// draws the room's air in, which takes from the buoyant exchange (Cooper's flooding, walls::exchange_left). A step's
	// inflow was read over the length set after it: a second's, over 1/60 s, seemed sixty times as strong and flooded the
	// exchange of the step after it
	std::string why;
	auto l = lab::Lab::open(text_of("data/benches/demo.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	const nlohmann::json session = nlohmann::json::parse(text_of("data/sessions/demo.json"));
	for (size_t k = 0; k < 8; ++k) { // (up to its burner turned off)
		nlohmann::json command = session.at("script").at(k);
		command.erase("note");
		REQUIRE_MESSAGE(l->command(command.dump(), why), command.dump() << ": " << why);
	}
	l->set_step_ticks(60 * lab::STEP_TICKS); // a second's step, then two of 1/60 s
	REQUIRE_MESSAGE(l->advance(1, why), why);
	l->set_step_ticks(lab::STEP_TICKS);
	REQUIRE_MESSAGE(l->advance(1, why), why);
	const double after_long = exchanged(*l); // (its mouth set from the second's inflow)
	REQUIRE_MESSAGE(l->advance(1, why), why);
	const double after_short = exchanged(*l); // (from the 1/60 s step's)
	MESSAGE("the flask's exchange: " << after_long << " g/s after the second's step, " << after_short << " g/s after the 1/60 s one");
	REQUIRE(after_short < 0.0); // (the exchange takes out more of its gas, rich in carbon dioxide, than it brings in of the air)
	CHECK(std::fabs(after_long / after_short - 1.0) < 0.01);
}
