// A precipitate's flocs in the lab (GAME_SPEC §11, A precipitate's flocs; Stage 316): born through its liquid, clumped,
// settled over minutes.
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>

namespace {

using nlohmann::json;

std::string bench(const std::string &items) {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [)" + items + "]}";
}
std::string beaker(const std::string &id, int col, const std::string &contents) {
	return R"({"id": ")" + id + R"(", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [)" + std::to_string(col) + R"(, 7], "contents": )" + contents + "}";
}
std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}
void wait(lab::Lab &l, double seconds) {
	ok(l, json{ { "do", "wait" }, { "seconds", seconds } }.dump());
}
lab::ItemView item(lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return {};
}

} // namespace

TEST_CASE("flocs: copper hydroxide made unstirred is a cloud through its liquid that flocs and settles over minutes; the bench's own solids lie (Stage 316)") {
	// the precipitate bench's: 0.01 mol of copper sulfate in 50 g of water, 0.025 mol of sodium hydroxide poured in
	auto l = open(bench(beaker("copper", 4, R"({"water": {"g": 50}, "copper_sulfate_aq": {"mol": 0.01}})") + "," +
			beaker("base", 10, R"({"water": {"g": 25}, "sodium_hydroxide_aq": {"mol": 0.025}})") + "," +
			beaker("sand", 16, R"({"water": {"g": 100}, "copper_oxide": {"g": 1, "particles": 700000}})")));
	CHECK(item(*l, "sand").suspended == 0.0); // (what a bench sets out lies)
	ok(*l, R"({"do": "pour", "from": "base", "to": "copper", "ml": 25})");
	wait(*l, 2);
	const double born = item(*l, "copper").suspended;
	MESSAGE("held up as it is made: " << born << ", its grains " << item(*l, "copper").grain_um << " um");
	CHECK(born > 0.9);
	double half = -1.0, cleared = -1.0;
	for (int k = 1; k <= 60; ++k) {
		wait(*l, 30);
		const lab::ItemView v = item(*l, "copper");
		if (k <= 10 || k % 10 == 0) {
			const double minutes = k * 0.5;
			MESSAGE((minutes) << " min: held up " << v.suspended << ", flocs " << v.floc_um << " um falling " << v.floc_mm_s << " mm/s; grains " << v.grain_um << " um, solid " << v.solid_ml << " mL");
		}
		if (half < 0.0 && v.suspended < 0.5 * born) {
			half = k * 0.5;
		}
		if (cleared < 0.0 && v.suspended == 0.0) {
			cleared = k * 0.5;
		}
	}
	MESSAGE("half settled at " << half << " min, all at " << cleared << " min");
	CHECK(half > 1.0); // (a cloud for minutes: Guerra and others' flocs, a centimetre a few seconds' fall at their most)
	CHECK(cleared > 0.0);
	CHECK(cleared < 30.0); // (not the grains' day)
}

TEST_CASE("flocs: a little base makes a thinner cloud whose flocs grow slower, then sweep each other down; drawn as they grow (Stage 316)") {
	// the same copper sulfate, 5 mL of the base: some 0.24 g of copper hydroxide through 55 mL
	auto l = open(bench(beaker("copper", 4, R"({"water": {"g": 50}, "copper_sulfate_aq": {"mol": 0.01}})") + "," +
			beaker("base", 10, R"({"water": {"g": 25}, "sodium_hydroxide_aq": {"mol": 0.025}})")));
	ok(*l, R"({"do": "pour", "from": "base", "to": "copper", "ml": 5})");
	wait(*l, 2);
	const double born = item(*l, "copper").suspended;
	double seen = -1.0, cleared = -1.0;
	for (int k = 1; k <= 120; ++k) {
		wait(*l, 30);
		const lab::ItemView v = item(*l, "copper");
		const bool drawn = v.flocs_per_ml > 0.0 && v.floc_um > 2.0 * v.grain_um && v.fine_share > 0.5 && v.floc_mm_s > 0.0;
		if (k <= 10 || k % 10 == 0) {
			MESSAGE((k * 0.5) << " min: held up " << v.suspended << " (front " << v.front << "), flocs " << v.floc_um << " um falling " << v.floc_mm_s << " mm/s, " << v.flocs_per_ml << " a mL; drawn " << drawn);
		}
		if (seen < 0.0 && drawn && v.floc_um > 100.0) {
			seen = k * 0.5;
		}
		if (cleared < 0.0 && v.suspended == 0.0) {
			cleared = k * 0.5;
		}
	}
	MESSAGE("born held up " << born << "; flocs of 0.1 mm drawn from " << seen << " min, cleared at " << cleared << " min");
	CHECK(born > 0.9);
	CHECK(seen > 0.0); // (its flocs past a tenth of a millimetre while they are drawn)
	CHECK(cleared > 5.0); // (fewer grains meet less often: slower than the 25 mL's 3 min)
	CHECK(cleared < 20.0);
}
