// (Stage 1569) Puzzle 48 (green) under the least pour (Stage 1561): each pour of "0.05 mL" from the thinned soda is
// one drop of its liquid off the beaker's lip (0.078 mL, 0.78 umol of the 0.01 M soda), and the cup's pH after each
// drop is the readout the TDD holds: where the cup is green (pH 6.8 to 7.4, Stage 1336's window).
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>
#include <vector>

namespace {

using nlohmann::json;

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return lab::ItemView{};
}
void must(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}

} // namespace

TEST_CASE("green: the cup's pH after each drop of the thinned soda, one drop a pour (Stage 1569)") {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/green.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	must(*l, { { "do", "place" }, { "item", "cup_1" }, { "at", { 28, 22 } } }); // (Stage 1868: the tap in place of the jug)
	must(*l, { { "do", "fill" }, { "tap", "tap" }, { "to_ml", 99 } });
	must(*l, { { "do", "wait" }, { "seconds", 10 } });
	must(*l, { { "do", "pour" }, { "from", "soda" }, { "to", "cup_1" }, { "ml", 1 } });
	must(*l, { { "do", "stir" }, { "vessel", "cup_1" }, { "on", true } });
	must(*l, { { "do", "stir" }, { "vessel", "cup" }, { "on", true } });
	std::string line;
	int inside = 0;
	double ph_at[17] = {};
	for (int k = 1; k <= 16; ++k) {
		must(*l, { { "do", "wait" }, { "seconds", 30 } });
		must(*l, { { "do", "pour" }, { "from", "cup_1" }, { "to", "cup" }, { "ml", 0.05 } });
		must(*l, { { "do", "wait" }, { "seconds", 30 } });
		const double ph = item(*l, "cup").ph.value_or(-1.0);
		ph_at[k] = ph;
		line += std::to_string(k) + ":" + std::to_string(ph).substr(0, 4) + " ";
		inside += ph >= 6.8 && ph <= 7.4 ? 1 : 0;
	}
	MESSAGE("pH after each drop: " << line << "(" << inside << " inside 6.8 to 7.4)");
	CHECK(inside == 4); // drops 9 to 12: a visible span of four drops, the window held by 3.5 to 4 drops a pour of a drop
	CHECK(ph_at[10] >= 6.8);
	CHECK(ph_at[10] <= 7.4); // the solution's tenth drop is mid-window (7.08), where the walkthrough hands it in
	CHECK(ph_at[8] < 6.8);
	CHECK(ph_at[13] > 7.4); // fourteen drops are past the green (7.59): the first build's 14 steps ended outside
}
