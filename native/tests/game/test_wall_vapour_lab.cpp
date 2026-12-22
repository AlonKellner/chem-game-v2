// (Stage 692, GAME_SPEC §11 "Deposits") A wall's vapour is taken inside the heat solve: a bench left for a day, an hour
// at a time, keeps every law. The dew bench's frosted beaker, its dry wall's temperature swinging wider each step of
// some ten minutes until the entropy fell (T2, its fourth hour), and the other benches whose walls take or give water.
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

std::string read(const std::string &path) {
	std::ifstream in(path, std::ios::binary);
	REQUIRE_MESSAGE(static_cast<bool>(in), path);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

} // namespace

TEST_CASE("wall vapour: a bench left for twenty hours, an hour at a time, keeps every law: the dew bench and nine others whose walls take or give their water (Stage 692)") {
	// (all 104 of data/benches ran so by hand, none broken; main broke on dew, freezing_ideal and freezing_point:
	// docs/TDD_692_WALL_VAPOUR_HEAT.md)
	for (const char *name : { "dew", "freezing_ideal", "freezing_point", "cold_finger", "cold_flask", "thermometer", "heating_curve", "alum", "ammine", "charles" }) {
		CAPTURE(name);
		std::string why;
		std::unique_ptr<lab::Lab> l = lab::Lab::open(read(std::string(CHEM_REPO_ROOT) + "/data/benches/" + name + ".json"), why);
		REQUIRE_MESSAGE(l != nullptr, why);
		for (int hour = 1; hour <= 20; ++hour) {
			CAPTURE(hour);
			REQUIRE_MESSAGE(l->command(R"({"do": "wait", "seconds": 3600})", why), why); // (every invariant on every step: checking is on)
		}
	}
}
