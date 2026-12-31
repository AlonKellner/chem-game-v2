// (Stage 1777, Playtest's two of two players on make_solids, 12-30 and 12-31: they poured a pair through a funnel, found no solid on
// the paper, and stopped: the solid stays in the flask) The hints and the explanation say that the solid left in the flask is tipped
// into the funnel after the liquid.
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <string>

TEST_CASE("puzzle texts: make_solids says to tip the solid left in the flask into the funnel after the liquid (Stage 1777)") {
	const nlohmann::json catalogue = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	int seen = 0;
	for (const nlohmann::json &e : catalogue.at("experiments")) {
		if (e.at("id").get<std::string>() != "make_solids") {
			continue;
		}
		++seen;
		const std::string last = e.at("hints").back().get<std::string>();
		CHECK_MESSAGE(last.find("solid left behind") != std::string::npos, "the last hint does not name the solid left behind: " << last);
		CHECK_MESSAGE(last.find("stays behind in the cup or flask you mixed in") != std::string::npos, "the last hint does not name the vessel the solid stays in: " << last);
		CHECK_MESSAGE(last.find("into the funnel after the liquid") != std::string::npos, "nor say to tip it into the funnel after the liquid: " << last);
		const std::string explain = e.at("explain").get<std::string>();
		CHECK_MESSAGE(explain.find("solid left behind in the cup or flask tipped onto the paper after the liquid") != std::string::npos, explain);
	}
	CHECK(seen == 1);
}
