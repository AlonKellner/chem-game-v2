// Several grain sizes settling in a vessel (GAME_SPEC §6, Sizes settling; Stage 513, docs/TDD_513_SIZES_SETTLE.md).
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

namespace {

using nlohmann::json;

std::string vessel(const std::string &id, int col, const std::string &contents, const std::string &glass = R"("beaker", "volume_ml": 250)") {
	return R"({"id": ")" + id + R"(", "kind": "vessel", "glassware": )" + glass + R"(, "wall": "glass", "wall_g": 80, "at": [)" + std::to_string(col) + R"(, 7], "contents": )" + contents + "}";
}
std::unique_ptr<lab::Lab> open(const std::string &items) {
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [)" + items + "]}", why);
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
double width_um(double cm3, double grains) {
	return grains > 0.0 ? 1e4 * std::cbrt(cm3 / grains * 6.0 / 3.14159265358979323846) : 0.0;
}
// so many grains of malachite (4.0 g/cm^3) of a width in a gram
std::string malachite(double g, double um) {
	const double cm = um * 1e-4;
	return json{ { "malachite", { { "g", g }, { "particles", static_cast<int64_t>(g / 4.05 / (3.14159265358979323846 / 6.0 * cm * cm * cm)) } } } }.dump();
}
// 1 g of each width tipped into 200 mL of water and stirred up, the stirrer then stopped
std::unique_ptr<lab::Lab> stirred(const std::vector<double> &um, bool tall = false) {
	std::string items = vessel("both", 2, tall ? R"({"water": {"g": 90}})" : R"({"water": {"g": 200}})", tall ? R"("measuring_cylinder", "volume_ml": 100)" : R"("beaker", "volume_ml": 250)");
	for (size_t k = 0; k < um.size(); ++k) {
		items += "," + vessel("jar" + std::to_string(k), 7 + 5 * static_cast<int>(k), malachite(1.0, um[k]));
	}
	auto l = open(items);
	for (size_t k = 0; k < um.size(); ++k) {
		ok(*l, R"({"do": "tip", "species": "malachite", "from": "jar)" + std::to_string(k) + R"(", "to": "both", "all": true})");
	}
	ok(*l, R"({"do": "stir", "vessel": "both", "on": true})");
	wait(*l, 60);
	ok(*l, R"({"do": "stir", "vessel": "both", "on": false})");
	return l;
}

} // namespace

TEST_CASE("sizes settle: one solid in two sizes stirred up and left: the coarse down first, in minutes, the fine after it; its bed the coarse under the fine, each its own grains; saved halfway, the same (Stage 513)") {
	auto l = stirred({ 120.0, 30.0 });
	const lab::ItemView up = item(*l, "both");
	MESSAGE("stirred: held up " << up.suspended);
	REQUIRE(up.suspended > 0.95);
	double half_s = 0.0, last = up.suspended, coarse_gone = 0.0, all_gone = 0.0;
	std::string told;
	for (int k = 1; k <= 600 && !(all_gone > 0.0); ++k) {
		wait(*l, 1);
		const lab::ItemView v = item(*l, "both");
		double coarse = 0.0;
		for (const lab::ItemView::Held &h : v.held_sizes) {
			coarse += width_um(h.cm3, h.grains) > 60.0 ? h.cm3 : 0.0;
		}
		CHECK(v.suspended <= last + 1e-9);
		last = v.suspended;
		if (k % 10 == 0) {
			told += " " + std::to_string(k) + " s: " + std::to_string(v.suspended) + " (coarse " + std::to_string(coarse) + " cm3)";
		}
		half_s = !(half_s > 0.0) && v.suspended < 0.5 ? k : half_s;
		coarse_gone = !(coarse_gone > 0.0) && !(coarse > 1e-6) && v.suspended < 0.6 ? k : coarse_gone;
		all_gone = !(v.suspended > 0.0) ? k : 0.0;
		if (coarse_gone > 0.0 && coarse_gone == k) {
			std::string why;
			auto again = lab::Lab::load(l->save(), why);
			REQUIRE_MESSAGE(again != nullptr, why);
			CHECK(again->digest() == l->digest());
			wait(*again, 20);
			wait(*l, 20);
			k += 20;
			CHECK(again->digest() == l->digest());
			last = item(*l, "both").suspended;
		}
	}
	MESSAGE("down:" << told << "; coarse gone at " << coarse_gone << " s, all at " << all_gone << " s");
	CHECK(coarse_gone > 0.0);
	CHECK(all_gone > 4.0 * coarse_gone);
	const lab::ItemView v = item(*l, "both");
	REQUIRE(v.strata.size() >= 2);
	const auto wide = [&](const lab::ItemView::Stratum &s) { return width_um(s.solids[0].second, s.grains[0]); };
	for (const auto &s : v.strata) {
		MESSAGE("stratum " << s.cm3 << " cm3 of " << wide(s) << " um");
	}
	CHECK(wide(v.strata.front()) > 2.0 * wide(v.strata.back()));
	CHECK(std::fabs(wide(v.strata.back()) - 30.0) < 3.0);
}

TEST_CASE("sizes settle: by height: under way, the top of the cloud is the fine grains' alone, what shades there less than under the coarse's front; no size of it lost (Stage 513)") {
	auto l = stirred({ 60.0, 30.0 }, true);
	bool seen = false;
	std::string told;
	for (int k = 0; k < 160; ++k) {
		wait(*l, 0.5);
		const lab::ItemView v = item(*l, "both");
		if (v.held_by_height.empty() || v.held_sizes.size() < 2) {
			continue;
		}
		double held = 0.0;
		for (const lab::ItemView::Held &h : v.held_sizes) {
			held += h.cm3;
		}
		CHECK(held == doctest::Approx(v.suspended * v.solid_ml).epsilon(1e-6));
		double mean = 0.0;
		for (const float x : v.held_by_height) {
			mean += static_cast<double>(x) / lab::ItemView::HELD_SAMPLES;
		}
		CHECK(mean == doctest::Approx(1.0).epsilon(1e-3)); // (over theirs mixed through: their mean one)
		const float low = v.held_by_height[8], high = v.held_by_height[48];
		told += " " + std::to_string(0.5 * (k + 1)) + " s: " + std::to_string(low) + " / " + std::to_string(high);
		seen = seen || (high > 0.0f && low > 1.15f * high);
	}
	MESSAGE("an eighth up / three quarters up:" << told);
	CHECK(seen);
}

TEST_CASE("sizes settle: one solid of one size settles as it did, with no clock of its sizes (Stage 513)") {
	auto l = open(vessel("one", 2, R"({"water": {"g": 200}})") + "," + vessel("jar", 8, malachite(1.0, 60.0)));
	ok(*l, R"({"do": "tip", "species": "malachite", "from": "jar", "to": "one", "all": true})");
	ok(*l, R"({"do": "stir", "vessel": "one", "on": true})");
	wait(*l, 30);
	ok(*l, R"({"do": "stir", "vessel": "one", "on": false})");
	for (int k = 0; k < 20; ++k) {
		wait(*l, 1);
		CHECK(item(*l, "one").held_sizes.empty());
	}
	CHECK(l->save().find("\"falling\"") == std::string::npos);
}
