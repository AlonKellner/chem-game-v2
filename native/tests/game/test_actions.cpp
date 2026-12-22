// What a thing in hand can do with what it is held over (GAME_SPEC §13.3 "What the pair can do", Stage 738;
// docs/TDD_738_WHAT_THE_PAIR_CAN_DO.md): one rule, read by the screen's chips and drop and by every player.
#include "lab/actions.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

using nlohmann::json;

namespace {

json vessel(const std::string &id, const std::string &glassware, double ml, int col, int row, double water_g = 0.0) {
	json v = { { "id", id }, { "kind", "vessel" }, { "glassware", glassware }, { "volume_ml", ml }, { "wall", "glass" }, { "wall_g", 40 }, { "at", { col, row } } };
	if (water_g > 0.0) {
		v["contents"] = { { "water", { { "g", water_g } } } };
	}
	return v;
}

lab::LabView view_of(const json &items) {
	const json bench = { { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } }, { "items", items } };
	std::string why;
	const std::unique_ptr<lab::Lab> l = lab::Lab::open(bench.dump(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l->view();
}

const lab::ItemView &item(const lab::LabView &v, const std::string &id) {
	const auto it = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE_MESSAGE(it != v.items.end(), id);
	return *it;
}

std::vector<std::string> names(const lab::LabView &v, const std::string &a, const std::string &b) {
	std::vector<std::string> out;
	for (const lab::PairAction &x : lab::actions(item(v, a), item(v, b))) {
		out.push_back(x.name);
	}
	return out;
}

bool has(const std::vector<std::string> &v, const std::string &name) { return std::find(v.begin(), v.end(), name) != v.end(); }

} // namespace

TEST_CASE("what a pair can do: a beaker of water over a larger one pours first, gently too, held at a rate, and stands inside; never over a condenser (Stage 738)") {
	const lab::LabView v = view_of({ vessel("held", "beaker", 100, 10, 20, 40), vessel("big", "beaker", 1000, 28, 20, 100), vessel("cyl", "graduated_cylinder", 50, 40, 20) });
	const std::vector<lab::PairAction> a = lab::actions(item(v, "held"), item(v, "big"));
	REQUIRE(!a.empty());
	CHECK(a.front().name == "pour");
	CHECK(a.front().held);
	CHECK(a.front().chip);
	CHECK(a.front().warn.empty());
	const std::vector<std::string> n = names(v, "held", "big");
	CHECK(has(n, "gentle"));
	CHECK(has(n, "stand"));
	CHECK(has(n, "bridge")); // (both hold liquid, both on the bench)
	CHECK(has(n, "invert"));
	CHECK(!has(n, "mark"));
	// a smaller one: no standing inside it; poured into, it runs over, said and not refused
	const std::vector<lab::PairAction> over = lab::actions(item(v, "held"), item(v, "cyl"));
	CHECK(!has(names(v, "held", "cyl"), "stand"));
	REQUIRE(!over.empty());
	CHECK(over.front().name == "pour");
	CHECK(over.front().warn.empty()); // 40 mL into 50: room for it
}

TEST_CASE("what a pair can do: more than it holds is warned of, never refused (Stage 738)") {
	const lab::LabView v = view_of({ vessel("held", "beaker", 250, 10, 20, 200), vessel("small", "beaker", 100, 28, 20, 20) });
	const std::vector<lab::PairAction> a = lab::actions(item(v, "held"), item(v, "small"));
	REQUIRE(!a.empty());
	CHECK(a.front().name == "pour");
	CHECK(!a.front().warn.empty());
}

TEST_CASE("what a pair can do: to a volumetric flask's mark; nothing from an empty vessel to pour, yet it is inverted or stood (Stage 738)") {
	const lab::LabView v = view_of({ vessel("held", "beaker", 250, 10, 20, 120), vessel("flask", "volumetric_flask", 100, 28, 20), vessel("empty", "beaker", 50, 40, 20) });
	CHECK(has(names(v, "held", "flask"), "mark"));
	const std::vector<std::string> e = names(v, "empty", "held");
	CHECK(!has(e, "pour"));
	CHECK(has(e, "stand"));
	CHECK(has(e, "invert"));
}

TEST_CASE("what a pair can do: what a drop does where there is no chip, one action, the screen's (Stage 738)") {
	const lab::LabView v = view_of({ vessel("tube", "test_tube", 18, 10, 20, 5), { { "id", "burner" }, { "kind", "burner" }, { "at", { 28, 20 } } },
			{ { "id", "scale" }, { "kind", "balance" }, { "model", "analytical" }, { "at", { 40, 26 } } }, { { "id", "plug" }, { "kind", "stopper" }, { "at", { 4, 20 } } } });
	const std::vector<lab::PairAction> heat = lab::actions(item(v, "burner"), item(v, "tube"));
	REQUIRE(heat.size() == 1);
	CHECK(heat.front().name == "heat");
	CHECK(!heat.front().chip);
	CHECK(names(v, "tube", "scale") == std::vector<std::string>{ "onto" });
	CHECK(names(v, "scale", "tube") == std::vector<std::string>{ "onto" });
	CHECK(names(v, "plug", "tube") == std::vector<std::string>{ "attach" });
	CHECK(names(v, "plug", "scale").empty()); // put down beside it
}
