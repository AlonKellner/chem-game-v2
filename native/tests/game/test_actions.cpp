// What a thing in hand can do with what it is held over (GAME_SPEC §13.3 "What the pair can do", Stage 738;
// docs/TDD_738_WHAT_THE_PAIR_CAN_DO.md): one rule, read by the screen's chips and drop and by every player.
#include "lab/actions.hpp"
#include "lab/lab.hpp"
#include "lab/verify.hpp"
#include "lab/ui.hpp"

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
	const lab::LabView v = view_of({ vessel("held", "beaker", 250, 10, 20, 40), vessel("big", "beaker", 1000, 28, 20, 100), vessel("cyl", "measuring_cylinder", 100, 40, 20) });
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
	CHECK(over.front().warn.empty()); // 40 mL into 100: room for it
}

TEST_CASE("what a pair can do: more than it holds is warned of, never refused (Stage 738)") {
	const lab::LabView v = view_of({ vessel("held", "beaker", 250, 10, 20, 200), vessel("small", "beaker", 50, 28, 20, 20) });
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
	const lab::LabView v = view_of({ vessel("tube", "test_tube", 18, 10, 20, 5), { { "id", "burner" }, { "kind", "burner" }, { "celsius", 1927 }, { "conductance", 0.25 }, { "at", { 28, 20 } } },
			{ { "id", "scale" }, { "kind", "balance" }, { "model", "analytical" }, { "at", { 40, 26 } } }, { { "id", "plug" }, { "kind", "stopper" }, { "wall", "latex" }, { "wall_g", 8 }, { "hold_n", 30 }, { "at", { 4, 20 } } } });
	const std::vector<lab::PairAction> heat = lab::actions(item(v, "burner"), item(v, "tube"));
	REQUIRE(heat.size() == 1);
	CHECK(heat.front().name == "heat");
	CHECK(!heat.front().chip);
	CHECK(names(v, "tube", "scale") == std::vector<std::string>{ "onto" });
	CHECK(names(v, "scale", "tube") == std::vector<std::string>{ "onto" });
	CHECK(names(v, "plug", "tube") == std::vector<std::string>{ "attach" });
	CHECK(names(v, "plug", "scale").empty()); // put down beside it
}

namespace {

std::unique_ptr<lab::Pupil> free_bench(const json &items) {
	const json bench = { { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } }, { "items", items } };
	const json never = { { { "text", "never" }, { "when", { { "item", items.at(0).at("id") }, { "submitted", true } } } } };
	const json step = { { "title", "A step" }, { "text", "The step's text." }, { "checks", never }, { "play", json::array() } };
	std::string why;
	std::unique_ptr<lab::Pupil> p = lab::Pupil::open(bench.dump(), json{ { "format", "chem-tutorial/1" }, { "steps", { step } } }.dump(), false, why);
	REQUIRE_MESSAGE(p != nullptr, why);
	p->ui->set_strict(false);
	return p;
}

// the beaker in hand, held over the other: its chips shown beside it, found by name
void hover(lab::Pupil &p) {
	float x = 0, y = 0;
	REQUIRE(p.ui->locate("item:held", x, y));
	p.ui->pointer(x, y, true, 0);
	p.ui->pointer(x, y, false, 0); // (a click picks it up, Stage 27)
	REQUIRE(p.ui->locate("item:big", x, y));
	float cx = 0, cy = 0;
	for (int k = 1; k <= 10; ++k) { // passing over: none yet (Stage 738: shown once the hand has rested on it)
		p.ui->pointer(x, y, false, 0);
		p.frame(1.0 / 60.0);
	}
	CHECK_FALSE(p.ui->locate("panel:pour", cx, cy));
	for (int k = 1; k <= 20; ++k) { // rested, a third of a second
		p.ui->pointer(x, y, false, 0);
		p.frame(1.0 / 60.0);
	}
	CHECK(p.ui->locate("panel:pour", cx, cy));
}

double held_ml(lab::Pupil &p) { return item(p.ui->lab().view(), "held").liquid_ml; }

} // namespace

TEST_CASE("the pair's chips: carried over a vessel they are shown beside it; a click on pour pours all of it; held, a hand's pour that stops when let go (Stage 738)") {
	const json items = { vessel("held", "beaker", 250, 10, 20, 40), vessel("big", "beaker", 1000, 28, 20, 100) };
	SUBCASE("a click: all of it at once") {
		const std::unique_ptr<lab::Pupil> p = free_bench(items);
		hover(*p);
		float x = 0, y = 0;
		REQUIRE(p->ui->locate("panel:pour", x, y)); // (the hovered pair's, by name)
		p->ui->pointer(x, y, true, 0);
		p->frame(1.0 / 60.0);
		p->ui->pointer(x, y, false, 0);
		for (int k = 0; k < 600 && held_ml(*p) > 0.5; ++k) {
			p->frame(1.0 / 60.0);
		}
		CHECK(held_ml(*p) < 0.5);
	}
	SUBCASE("held: by hand, until let go") {
		const std::unique_ptr<lab::Pupil> p = free_bench(items);
		hover(*p);
		float x = 0, y = 0;
		REQUIRE(p->ui->locate("panel:pour", x, y));
		p->ui->pointer(x, y, true, 0);
		for (int k = 0; k < 180; ++k) {
			p->ui->pointer(x, y, true, 0);
			p->frame(1.0 / 60.0);
		}
		const double during = held_ml(*p);
		CHECK(during < 39.5); // (it pours)
		p->ui->pointer(x, y, false, 0);
		for (int k = 0; k < 240; ++k) {
			p->frame(1.0 / 60.0);
		}
		const double after = held_ml(*p);
		CHECK(after > 0.5); // (let go: it stops, not all of it)
		for (int k = 0; k < 120; ++k) {
			p->frame(1.0 / 60.0);
		}
		CHECK(held_ml(*p) == doctest::Approx(after).epsilon(0.02));
	}
}
