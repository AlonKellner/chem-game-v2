// (Stage 1465) Puzzle 19, the bead that hangs (docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 4; Chem's run on the engine): a
// nylon bead hangs at the boundary of full salt water under water laid gently over it, for ten minutes; mixed, it goes to the
// top or the floor; the water first and the salt water onto it mix, and it sinks.
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <string>

namespace {

std::unique_ptr<lab::Lab> bench() {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/bead_hangs.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void must(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	const lab::LabView v = l.view();
	const auto it = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(it != v.items.end());
	return *it;
}
// where the bead rests, mL from the glass's floor (none: not a solid there)
std::optional<double> bead_ml(const lab::Lab &l) {
	for (const lab::SubstanceView &s : item(l, "glass").contents) {
		if (s.species == "nylon_66" && s.phase == 's' && s.rests_ml >= 0.0) {
			return s.rests_ml;
		}
	}
	return std::nullopt;
}
bool met(const lab::Lab &l) {
	const auto &g = l.view().goals;
	return !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
}
nlohmann::json pour(const char *from, double ml, bool gentle = false) {
	return { { "do", "pour" }, { "from", from }, { "to", "glass" }, { "ml", ml }, { "gentle", gentle } };
}
nlohmann::json wait_s(double s) {
	return { { "do", "wait" }, { "seconds", s } };
}
void stirred(lab::Lab &l) {
	must(l, { { "do", "stir" }, { "vessel", "glass" }, { "on", true } });
	must(l, wait_s(60));
	must(l, { { "do", "stir" }, { "vessel", "glass" }, { "on", false } });
}
// the bead's mark now, and the goal after ten minutes and a little more
std::string watched(lab::Lab &l, bool &held) {
	std::string said;
	for (int k = 0; k < 7; ++k) {
		const std::optional<double> at = bead_ml(l);
		said += (at ? std::to_string(*at).substr(0, 5) : std::string("none")) + " ";
		must(l, wait_s(100));
	}
	held = met(l);
	return said + "mL (" + std::to_string(item(l, "glass").condensed_ml).substr(0, 5) + " mL in the glass)";
}

} // namespace

TEST_CASE("puzzles: 19, the bead that hangs: the salt water, then the water laid gently over it, hold it at their boundary ten minutes (Stage 1465)") {
	auto l = bench();
	must(*l, pour("salt_water", 20));
	must(*l, wait_s(10));
	must(*l, pour("jug", 20, true));
	bool held = false;
	const std::string said = watched(*l, held);
	MESSAGE("layered: " << said);
	CHECK(held);
	REQUIRE(bead_ml(*l).has_value());
	const double boundary = item(*l, "glass").condensed_ml - 20.0; // (under the 20 mL of water laid on top)
	MESSAGE("the boundary, under the water's 20 mL, at " << boundary << " mL");
	CHECK(std::fabs(*bead_ml(*l) - boundary) < 1.0); // (it rests where the two meet)
}

TEST_CASE("puzzles: 19, the bead that hangs: stirred together, or the salt water poured onto the water, it does not hang (Stage 1465)") {
	{
		auto l = bench();
		must(*l, pour("salt_water", 20));
		must(*l, pour("jug", 20));
		stirred(*l);
		bool held = true;
		MESSAGE("stirred, half and half: " << watched(*l, held));
		CHECK_FALSE(held);
	}
	{
		auto l = bench();
		must(*l, pour("jug", 20));
		must(*l, wait_s(10));
		must(*l, pour("salt_water", 20, true));
		bool held = true;
		MESSAGE("water first, the salt water onto it: " << watched(*l, held));
		CHECK_FALSE(held);
	}
}

TEST_CASE("puzzles: 19, the bead that hangs: a mix matched to the bead, 28 mL of salt water and 12 of water stirred, as it is (Stage 1465)") {
	// (Puzzle's question: real beads hang anywhere in a matched mix; what the engine does is told, not tuned)
	auto l = bench();
	const double salt = item(*l, "salt_water").liquid_ml; // (all of it, and water to make it 1.14 g/mL: 0.71 of the way from 1.00 to 1.20)
	MESSAGE("the cup holds " << salt << " mL");
	must(*l, { { "do", "pour" }, { "from", "salt_water" }, { "to", "glass" }, { "all", true } });
	must(*l, pour("jug", salt * 0.29 / 0.71));
	stirred(*l);
	bool held = false;
	MESSAGE("matched, stirred: " << watched(*l, held) << std::string(held ? ": it hangs" : ": it does not hang"));
}
