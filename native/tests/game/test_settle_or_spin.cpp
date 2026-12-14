// Settle or spin (Stage 474, T-SEP-4; docs/TDD_474_COLUMN_READ_BY_HEIGHT.md §3): copper hydroxide brought out in two
// centrifuge tubes, one spun, one left standing; the liquid over each read by a density meter and a refractometer.
#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <string>

#include <nlohmann/json.hpp>

#include "lab/lab.hpp"

namespace {

using nlohmann::json;

std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void ok(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return {};
}
std::string tube(const std::string &id, int col, const std::string &contents) {
	return R"({"id": ")" + id + R"(", "kind": "vessel", "glassware": "centrifuge_tube", "volume_ml": 15, "wall": "glass", "wall_g": 15, "at": [)" + std::to_string(col) +
		R"(, 22], "contents": )" + contents + "}";
}
std::string beaker(const std::string &id, int col, const std::string &contents) {
	return R"({"id": ")" + id + R"(", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 30, "at": [)" + std::to_string(col) +
		R"(, 22], "contents": )" + contents + "}";
}
const std::string COPPER = R"({"water": {"g": 10}, "copper_sulfate_aq": {"mol": 0.002}})";
const std::string BASE = R"({"water": {"g": 4.5}, "sodium_hydroxide_aq": {"mol": 0.0045}})";

std::string bench() {
	return R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "readings": "instruments", "items": [)"
		   R"({"id": "spinner", "kind": "centrifuge", "at": [4, 20]}, {"id": "meter", "kind": "density_meter", "at": [40, 20]}, {"id": "refractometer", "kind": "refractometer", "at": [44, 20]}, )" +
		tube("standing", 14, COPPER) + ", " + tube("spun", 16, COPPER) + ", " + tube("balance", 18, R"({"water": {"g": 14.6}})") + ", " + beaker("base_a", 22, BASE) + ", " +
		beaker("base_b", 26, BASE) + ", " + beaker("tray", 32, "{}") + "]}";
}

} // namespace

TEST_CASE("settle or spin: copper hydroxide spun for a minute leaves clear liquid over it, the liquid over the one left standing still cloudy and denser by its solid; both clear liquids' index the same (Stage 474)") {
	auto l = open(bench());
	ok(*l, json{ { "do", "pour" }, { "from", "base_a" }, { "to", "standing" }, { "all", true } });
	ok(*l, json{ { "do", "pour" }, { "from", "base_b" }, { "to", "spun" }, { "all", true } });
	ok(*l, json{ { "do", "wait" }, { "seconds", 5.0 } });
	REQUIRE(item(*l, "standing").suspended > 0.5);
	ok(*l, json{ { "do", "load" }, { "centrifuge", "spinner" }, { "item", "spun" } });
	ok(*l, json{ { "do", "load" }, { "centrifuge", "spinner" }, { "item", "balance" }, { "place", 4 } });
	ok(*l, json{ { "do", "lid" }, { "centrifuge", "spinner" }, { "open", false } });
	ok(*l, json{ { "do", "spin" }, { "centrifuge", "spinner" }, { "rpm", 3000 }, { "seconds", 60 } });
	// how the one left standing clears, as the other spins: its suspended share by the minute
	for (int k = 1; k <= 2; ++k) {
		ok(*l, json{ { "do", "wait" }, { "seconds", 50.0 } });
		MESSAGE("at " << 5 + 50 * k << " s: standing " << item(*l, "standing").suspended << " suspended, spun " << item(*l, "spun").suspended);
	}
	REQUIRE(!item(*l, "spinner").spin.turning);
	ok(*l, json{ { "do", "lid" }, { "centrifuge", "spinner" }, { "open", true } });
	ok(*l, json{ { "do", "unload" }, { "centrifuge", "spinner" }, { "place", 1 } });
	ok(*l, json{ { "do", "unload" }, { "centrifuge", "spinner" }, { "place", 4 } });
	// the liquid over each, by the density meter and the refractometer
	auto read = [&](const std::string &from, double &g_cm3, double &nd) {
		auto c = l->copy();
		ok(*c, json{ { "do", "sample" }, { "density_meter", "meter" }, { "from", from } });
		ok(*c, json{ { "do", "sample" }, { "refractometer", "refractometer" }, { "from", from } });
		ok(*c, json{ { "do", "sample" }, { "refractometer", "refractometer" }, { "from", from } });
		const lab::ItemView m = item(*c, "meter"), r = item(*c, "refractometer");
		REQUIRE(m.sample.g_cm3);
		REQUIRE(r.sample.nd);
		g_cm3 = *m.sample.g_cm3;
		nd = *r.sample.nd;
	};
	double rho_standing = 0, nd_standing = 0, rho_spun = 0, nd_spun = 0;
	read("standing", rho_standing, nd_standing);
	read("spun", rho_spun, nd_spun);
	MESSAGE("over the standing one: " << rho_standing << " g/cm3, nD " << nd_standing << "; over the spun one: " << rho_spun << " g/cm3, nD " << nd_spun);
	CHECK(item(*l, "spun").suspended < 0.01);
	CHECK(rho_standing > rho_spun + 2.0e-3); // (twice the meter's accuracy)
	CHECK(std::fabs(nd_standing - nd_spun) <= 4.0e-4);
	// and later, left long enough, the standing one clears too
	for (int k = 0; k < 6; ++k) {
		ok(*l, json{ { "do", "wait" }, { "seconds", 600.0 } });
		MESSAGE("at " << 115 + 600 * (k + 1) << " s: standing " << item(*l, "standing").suspended << " suspended");
	}
}
