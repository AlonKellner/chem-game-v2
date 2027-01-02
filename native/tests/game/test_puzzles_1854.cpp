// (Stage 1854, docs/TDD_1854_TAPS_IN_PUZZLES.md) a tap and its sink in place of the jugs: "Too much salt" and "Rinse, and rinse again"
#include <doctest/doctest.h>

#include "lab/conditions.hpp"
#include "lab/lab.hpp"

#include <nlohmann/json.hpp>

#include <fstream>
#include <memory>
#include <sstream>
#include <string>

using nlohmann::json;

namespace {

std::unique_ptr<lab::Lab> bench(const std::string &id) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/puzzles/" + id + ".json");
	REQUIRE(static_cast<bool>(in));
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	auto l = lab::Lab::open(text.str(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void must(lab::Lab &l, const json &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command.dump(), why), command.dump() << ": " << why);
	REQUIRE_FALSE(l.failed());
}

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return lab::ItemView{};
}

void wait(lab::Lab &l, double s) { must(l, { { "do", "wait" }, { "seconds", s } }); }

} // namespace

TEST_CASE("probe1854 salt") {
	auto l = bench("too_much_salt");
	for (const auto &v : l->view().items) {
		MESSAGE(v.id << " " << v.col << "," << v.row << " " << v.w << "x" << v.h << " liquid " << v.liquid_ml << " solid " << v.solid_ml << " bed " << v.bed_ml());
	}
	for (int round = 1; round <= 8; ++round) {
		must(*l, { { "do", "place" }, { "item", "salt" }, { "at", { 18, 23 } } });
		must(*l, { { "do", "fill" }, { "tap", "tap" }, { "to_ml", 45 } });
		wait(*l, 10);
		must(*l, { { "do", "stir" }, { "vessel", "salt" }, { "on", true } });
		wait(*l, 300);
		must(*l, { { "do", "stir" }, { "vessel", "salt" }, { "on", false } });
		wait(*l, 30);
		const auto s = item(*l, "salt");
		MESSAGE("round " << round << ": " << s.liquid_ml << " mL, solid " << lab::grams(s, "sodium_chloride") << " g, sodium " << lab::grams(s, "sodium_ion"));
		must(*l, { { "do", "place" }, { "item", "salt" }, { "at", { 11, 23 } } });
		must(*l, { { "do", "pour" }, { "from", "salt" }, { "to", "tap" }, { "all", true } });
		wait(*l, 20);
		const auto t = item(*l, "tap");
		MESSAGE("   down the drain: sodium " << lab::grams_in(t, "drain", "sodium_ion") << " salt " << lab::grams_in(t, "drain", "sodium_chloride") << ", sink solid " << lab::grams_in(t, "sink", "sodium_chloride") << ", left " << lab::grams(item(*l, "salt"), "sodium_chloride") << " met " << l->view().goals[0].met);
	}
}

TEST_CASE("probe1854 running") {
	auto l = bench("too_much_salt");
	must(*l, { { "do", "place" }, { "item", "salt" }, { "at", { 18, 23 } } });
	must(*l, { { "do", "cap" }, { "item", "tap" }, { "to", 1 } });
	for (int k = 1; k <= 20; ++k) {
		wait(*l, 15);
		const auto t = item(*l, "tap");
		MESSAGE(15 * k << " s: drain " << lab::grams_in(t, "drain", "sodium_ion") << " solid left " << lab::grams(item(*l, "salt"), "sodium_chloride"));
	}
}

TEST_CASE("probe1854 dumped dry") {
	auto l = bench("too_much_salt");
	must(*l, { { "do", "pour" }, { "from", "salt" }, { "to", "tap" }, { "all", true } });
	wait(*l, 20);
	auto t = item(*l, "tap");
	MESSAGE("dumped: sink " << lab::grams_in(t, "sink", "sodium_chloride") << " drain " << lab::grams_in(t, "drain", "sodium_chloride") << " left " << lab::grams(item(*l, "salt"), "sodium_chloride"));
	must(*l, { { "do", "cap" }, { "item", "tap" }, { "to", 1 } });
	for (int k = 1; k <= 6; ++k) {
		wait(*l, 20);
		t = item(*l, "tap");
		MESSAGE(20 * k << " s: sink salt " << lab::grams_in(t, "sink", "sodium_chloride") << " drain salt " << lab::grams_in(t, "drain", "sodium_chloride") << " drain sodium " << lab::grams_in(t, "drain", "sodium_ion"));
	}
}

TEST_CASE("probe1854 sand") {
	for (const int rounds : { 1, 2, 3, 4, 5, 6 }) {
		auto l = bench("small_jug");
		for (const auto &v : l->view().items) {
			if (rounds == 1) {
				MESSAGE(v.id << " " << v.col << "," << v.row << " " << v.w << "x" << v.h << " liquid " << v.liquid_ml << " solid " << v.solid_ml);
			}
		}
		for (int k = 0; k < rounds; ++k) {
			must(*l, { { "do", "place" }, { "item", "dish" }, { "at", { 22, 23 } } });
			must(*l, { { "do", "fill" }, { "tap", "tap" }, { "to_ml", 21 } });
			wait(*l, 30);
			must(*l, { { "do", "place" }, { "item", "dish" }, { "at", { 16, 23 } } });
			must(*l, { { "do", "pour" }, { "from", "dish" }, { "to", "tap" }, { "all", true } });
			wait(*l, 10);
		}
		const auto t = item(*l, "tap");
		MESSAGE(rounds << " rinses: chloride " << lab::grams(item(*l, "dish"), "chloride_ion") << " sand " << lab::grams(item(*l, "dish"), "quartz") << " water used " << lab::grams_in(t, "drain", "water") << "+" << lab::grams_in(t, "sink", "water") << " met " << l->view().goals[0].met);
	}
	for (const double open : { 1.0, 0.1 }) {
		auto l = bench("small_jug");
		must(*l, { { "do", "place" }, { "item", "dish" }, { "at", { 22, 23 } } });
		must(*l, { { "do", "cap" }, { "item", "tap" }, { "to", open } });
		for (int k = 1; k <= 20; ++k) {
			wait(*l, open == 1.0 ? 0.5 : 2);
			const auto t = item(*l, "tap");
			MESSAGE("running at " << open << ", step " << k << ": chloride " << lab::grams(item(*l, "dish"), "chloride_ion") << " used " << lab::grams_in(t, "drain", "water") + lab::grams_in(t, "sink", "water") << " met " << l->view().goals[0].met);
		}
	}
}
