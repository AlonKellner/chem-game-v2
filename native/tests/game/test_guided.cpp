// The step's length chosen by what is happening (Stage 117, GAME_SPEC §3): Lab::run's guided steps, cut at events,
// grown at rest, taken back to 1/60 s by a command, saved and loaded.
#include "chem/sim.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

std::unique_ptr<lab::Lab> bench(const char *file = "data/benches/demo.json") {
	std::string why;
	auto made = lab::Lab::open(read(file), why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

int64_t ticks(double seconds) {
	return static_cast<int64_t>(seconds * lab::TICKS_PER_SECOND + 0.5);
}

void run(lab::Lab &l, double seconds) {
	std::string why;
	REQUIRE_MESSAGE(l.run(ticks(seconds), why), why);
}

} // namespace

TEST_CASE("guided: a bench at rest runs an hour in a few hundred steps, its clock to the tick (Stage 117)") {
	auto l = bench();
	const int64_t before = l->step();
	run(*l, 3600.0);
	CHECK(l->ticks() == ticks(3600.0));
	const int64_t steps = l->step() - before;
	MESSAGE("an hour at rest: " << steps << " steps (at 1/60 s, 216000); the guide " << static_cast<double>(l->guide()) / lab::TICKS_PER_SECOND << " s");
	CHECK(steps < 2000);
	CHECK(l->guide() > lab::STEP_TICKS * 60);
}

TEST_CASE("guided: a timer's zero ends a step, so it is noticed at its own tick however long the guide's steps (Stage 117)") {
	auto l = bench();
	run(*l, 600.0); // the guide long
	REQUIRE(l->guide() > ticks(10.0));
	must(*l, R"({"do": "part", "kind": "timer", "at": [0, 0]})");
	must(*l, R"({"do": "set", "part": "timer1", "seconds": 2.5})");
	const int64_t set_at = l->ticks();
	run(*l, 60.0);
	bool seen = false;
	for (const lab::Notice &n : l->view().notices) {
		if (n.says == "timer1 reached zero") {
			seen = true;
			CHECK(n.ticks - set_at == ticks(2.5));
		}
	}
	CHECK(seen);
}

TEST_CASE("guided: a command that changes the lab takes the guide back to 1/60 s; one that changes nothing leaves it (Stage 117)") {
	auto l = bench();
	run(*l, 600.0);
	const int64_t grown = l->guide();
	REQUIRE(grown > lab::STEP_TICKS);
	std::string why;
	CHECK_FALSE(l->command(R"({"do": "heat", "burner": "nowhere", "vessel": "flask"})", why)); // refused: nothing changed
	CHECK(l->guide() == grown);
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "flask"})");
	CHECK(l->guide() == lab::STEP_TICKS);
	must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	const int64_t before = l->step();
	run(*l, 60.0);
	MESSAGE("a minute over the burner: " << l->step() - before << " steps");
	CHECK(l->step() - before > 60); // a flask warming: steps of about a second at most
}

TEST_CASE("guided: saved with its guide long and loaded, a lab runs on as the one never saved (D2) (Stage 117)") {
	auto l = bench();
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "flask"})");
	must(*l, R"({"do": "valve", "burner": "burner", "to": 0.4})");
	run(*l, 90.0);
	REQUIRE(l->guide() != lab::STEP_TICKS);
	std::string why;
	auto copy = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(copy != nullptr, why);
	CHECK(copy->guide() == l->guide());
	CHECK(copy->digest() == l->digest());
	run(*l, 120.0);
	run(*copy, 120.0);
	CHECK(copy->step() == l->step());
	CHECK(copy->digest() == l->digest());
}

TEST_CASE("guided: a flask under a burette takes its titrant in a share of the steps, and reads as it does held to a fiftieth a step (Stage 161)") {
	// vinegar under 0.1 mol/L base: the flask's sodium grows from none. Nothing reads it: what runs in comes at the
	// rate the burette's level sets, and the flask's equilibria are its balance as each step ends.
	const std::string text = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "burette", "kind": "vessel", "glassware": "burette", "volume_ml": 50, "wall": "glass", "wall_g": 60, "at": [1, 0],
			"contents": {"water": {"g": 40}, "sodium_hydroxide_aq": {"mol": 0.004}}},
		{"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [8, 8],
			"contents": {"water": {"g": 50}, "acetic_acid_aq": {"mol": 0.002}}}]})";
	struct Read {
		int64_t steps = 0;
		double ph = 0.0, us_cm = 0.0, ml = 0.0, celsius = 0.0;
	};
	const auto play = [&](double apart) {
		std::string why;
		auto l = lab::Lab::open(text, why);
		REQUIRE_MESSAGE(l != nullptr, why);
		l->set_guide_limits(chem::GUIDE_KELVIN, chem::GUIDE_HIDDEN_KELVIN, chem::GUIDE_SHARE, chem::GUIDE_HIDDEN_SHARE, -1.0, apart);
		must(*l, R"({"do": "attach", "item": "burette", "to": "flask"})");
		must(*l, R"({"do": "wait", "seconds": 30})"); // (at rest, the flask's own air and water settled)
		must(*l, R"({"do": "cap", "item": "burette", "to": 0.3})");
		const int64_t before = l->step();
		lab::Lab::RunOptions o;
		o.longest = lab::STEP_TICKS * 100; // (a clock at 100x: a frame's span of 1.67 s)
		REQUIRE_MESSAGE(l->run(ticks(40.0), why, o), why); // (to the tick: the last step as long as what is left)
		Read out;
		out.steps = l->step() - before;
		for (const lab::ItemView &v : l->view().items) {
			if (v.id == "flask") {
				REQUIRE(v.ph);
				REQUIRE(v.us_cm);
				out.ph = *v.ph;
				out.us_cm = *v.us_cm;
				out.ml = v.liquid_ml;
				out.celsius = v.celsius;
			}
		}
		CHECK_FALSE(l->failed());
		return out;
	};
	const Read held = play(chem::GUIDE_SHARE), now = play(-1.0);
	MESSAGE("forty seconds of a slow stream: " << now.steps << " steps (" << held.steps << " held to a fiftieth); the flask's pH " << now.ph << " (" << held.ph << "), " << now.us_cm << " uS/cm ("
											   << held.us_cm << "), " << now.ml << " mL (" << held.ml << "), " << now.celsius << " C (" << held.celsius << ")");
	CHECK(now.steps * 2 < held.steps);
	// each within its instrument's resolution: the pH meter's 0.01, the conductivity meter's 0.5 %, a tenth of a mL, 0.1 K
	CHECK(std::fabs(now.ph - held.ph) < 0.01);
	CHECK(std::fabs(now.us_cm / held.us_cm - 1.0) < 0.005);
	CHECK(std::fabs(now.ml - held.ml) < 0.1);
	CHECK(std::fabs(now.celsius - held.celsius) < 0.1);
}
