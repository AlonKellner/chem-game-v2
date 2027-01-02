// (Stage 1939, GAME_SPEC §6 Drains; docs/TDD_1939_A_RATE_REFUSED.md) an outlet stood on a vessel is shut until it has its
// rate: a command's transfers between the two put that rate off a step, and it does not stand at "all there is" meanwhile.
#include "chem/error.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <string>
#include <vector>

namespace {

double liquid_ml(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v.liquid_ml;
		}
	}
	FAIL("no item " << id);
	return 0.0;
}

} // namespace

TEST_CASE("drain shut: a funnel of water stood on a flask, salt tipped elsewhere before any time passes: a step lets a step's filtering through, not all of it (Stage 1939)") {
	std::vector<std::string> reported;
	chem::set_error_sink([&](const char *message) { reported.emplace_back(message); });
	for (const bool between : { false, true }) {
		CAPTURE(between);
		std::string why;
		auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [
			{"id": "funnel", "kind": "vessel", "glassware": "filter_funnel", "volume_ml": 100, "wall": "glass", "wall_g": 40, "at": [30, 15], "contents": {"water": {"g": 40}}},
			{"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [36, 22]},
			{"id": "salt", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [4, 23], "contents": {"sodium_chloride": {"g": 3, "particles": 300000}}},
			{"id": "water", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [14, 22], "contents": {"water": {"g": 50}}}]})",
				why);
		REQUIRE_MESSAGE(l != nullptr, why);
		const double before = liquid_ml(*l, "funnel");
		REQUIRE(before > 35.0);
		REQUIRE_MESSAGE(l->command(R"({"do": "attach", "item": "funnel", "to": "flask"})", why), why);
		if (between) {
			REQUIRE_MESSAGE(l->command(R"({"do": "tip", "species": "sodium_chloride", "from": "salt", "to": "water", "all": true})", why), why);
		}
		REQUIRE_MESSAGE(l->command(R"({"do": "wait", "seconds": 0.1})", why), why);
		const double ran = before - liquid_ml(*l, "funnel");
		MESSAGE((between ? "a tip between: " : "nothing between: ") << ran << " mL ran in a tenth of a second");
		CHECK(ran < 2.0);
	}
	chem::set_error_sink(nullptr);
	CHECK_MESSAGE(reported.empty(), (reported.empty() ? std::string() : reported.front()));
}
