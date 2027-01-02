// Puzzle 62c, "What a balloon weighs" (Stage 1895, docs/TDD_1895_WHAT_A_BALLOON_WEIGHS.md): what the scale says of a balloon on a flask,
// whichever gas is in it; the right gas solves it, the other is told, and chalk in before the balloon is on loses the gas.
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>
#include <vector>

namespace {

const std::string BENCH = "data/puzzles/what_a_balloon_weighs.json";

void must(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
std::unique_ptr<lab::Lab> open(const nlohmann::json &bench) {
	std::string why;
	auto l = lab::Lab::open(bench.dump(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
nlohmann::json bench() { return nlohmann::json::parse(pupil::read(BENCH)); }
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no " << id);
	return {};
}
std::vector<std::string> told(const lab::Lab &l) {
	std::vector<std::string> out;
	for (const lab::Goal &s : l.view().spoils) {
		if (s.met || s.reached) {
			out.push_back(s.id);
		}
	}
	return out;
}
// what the scale says of the flask with a balloon on it
double weighed(lab::Lab &l, const std::string &balloon) {
	must(l, { { "do", "attach" }, { "item", balloon }, { "to", "flask" } });
	must(l, { { "do", "wait" }, { "seconds", 5 } });
	const double g = item(l, "scale").display_g.value_or(0.0);
	must(l, { { "do", "detach" }, { "item", balloon } });
	return g;
}

} // namespace

TEST_CASE("what a balloon weighs: on the flask, on the scale, the full balloon is heavier than the empty one; of air it would weigh the same, of hydrogen less (Stage 1895)") {
	struct Gas {
		nlohmann::json holds;
		double reads;
	};
	for (const Gas &gas : { Gas{ { { "carbon_dioxide", { { "mol", 0.0208 } } } }, 82.28 }, Gas{ { { "nitrogen", { { "mol", 0.016432 } } }, { "oxygen", { { "mol", 0.004368 } } } }, 81.97 }, Gas{ { { "hydrogen", { { "mol", 0.0208 } } } }, 81.41 } }) {
		nlohmann::json b = bench();
		REQUIRE(b["items"][0]["id"] == "full");
		b["items"][0]["contents"] = gas.holds;
		auto l = open(b);
		must(*l, { { "do", "weigh" }, { "balance", "scale" }, { "vessel", "flask" } });
		CHECK(weighed(*l, "empty") == doctest::Approx(81.97).epsilon(1e-4)); // (within 0.008 g: the words tell it)
		CHECK(weighed(*l, "full") == doctest::Approx(gas.reads).epsilon(1e-4));
	}
}

TEST_CASE("what a balloon weighs: chalk and the acid fill the second balloon and solve it, with room between; iron's gas, warm, is told as the other one and solves nothing (Stage 1895)") {
	auto l = open(bench());
	must(*l, { { "do", "attach" }, { "item", "empty" }, { "to", "flask" } });
	must(*l, { { "do", "pour" }, { "from", "acid" }, { "to", "flask" }, { "all", true } });
	must(*l, { { "do", "tip" }, { "from", "chalk" }, { "to", "flask" }, { "species", "calcium_carbonate" }, { "all", true } });
	must(*l, { { "do", "wait" }, { "seconds", 60 } });
	CHECK(l->view().solved);
	CHECK(told(*l).empty());
	CHECK(lab::grams(item(*l, "empty"), "carbon_dioxide") > 1.2 * 0.25);

	auto other = open(bench());
	must(*other, { { "do", "attach" }, { "item", "empty" }, { "to", "flask" } });
	must(*other, { { "do", "pour" }, { "from", "acid" }, { "to", "flask" }, { "all", true } });
	must(*other, { { "do", "tip" }, { "from", "iron" }, { "to", "flask" }, { "species", "iron" }, { "all", true } });
	must(*other, { { "do", "heat" }, { "burner", "burner" }, { "vessel", "flask" } });
	must(*other, { { "do", "valve" }, { "burner", "burner" }, { "to", 1 } });
	must(*other, { { "do", "wait_until" }, { "item", "flask" }, { "above_c", 85 }, { "timeout", 600 } });
	must(*other, { { "do", "valve" }, { "burner", "burner" }, { "to", 0 } });
	must(*other, { { "do", "wait" }, { "seconds", 300 } });
	MESSAGE("hydrogen in the balloon: ", lab::grams(item(*other, "empty"), "hydrogen"), " g");
	CHECK_FALSE(other->view().solved);
	CHECK(told(*other) == std::vector<std::string>{ "other_gas" });
}

TEST_CASE("what a balloon weighs: chalk in the acid before the balloon is on loses the gas, and that is told, in the flask or in the cup (Stage 1895)") {
	auto l = open(bench());
	must(*l, { { "do", "pour" }, { "from", "acid" }, { "to", "flask" }, { "all", true } });
	must(*l, { { "do", "tip" }, { "from", "chalk" }, { "to", "flask" }, { "species", "calcium_carbonate" }, { "all", true } });
	must(*l, { { "do", "wait" }, { "seconds", 20 } });
	must(*l, { { "do", "attach" }, { "item", "empty" }, { "to", "flask" } });
	must(*l, { { "do", "wait" }, { "seconds", 120 } });
	CHECK_FALSE(l->view().solved);
	CHECK(told(*l) == std::vector<std::string>{ "gas_gone" });
	auto cup = open(bench());
	must(*cup, { { "do", "tip" }, { "from", "chalk" }, { "to", "acid" }, { "species", "calcium_carbonate" }, { "all", true } });
	must(*cup, { { "do", "wait" }, { "seconds", 120 } });
	CHECK(told(*cup) == std::vector<std::string>{ "gas_gone_acid" });
}

TEST_CASE("what a balloon weighs: the full balloon itself put on the flask and warmed moves no gas into the second one (Stage 1895)") {
	auto l = open(bench());
	must(*l, { { "do", "attach" }, { "item", "full" }, { "to", "flask" } });
	must(*l, { { "do", "heat" }, { "burner", "burner" }, { "vessel", "flask" } });
	must(*l, { { "do", "valve" }, { "burner", "burner" }, { "to", 0.3 } });
	must(*l, { { "do", "wait" }, { "seconds", 200 } });
	must(*l, { { "do", "valve" }, { "burner", "burner" }, { "to", 0 } });
	must(*l, { { "do", "detach" }, { "item", "full" } });
	must(*l, { { "do", "attach" }, { "item", "empty" }, { "to", "flask" } });
	must(*l, { { "do", "wait" }, { "seconds", 60 } });
	CHECK_FALSE(l->view().solved);
	CHECK(lab::grams(item(*l, "empty"), "carbon_dioxide") < 0.01);
}
