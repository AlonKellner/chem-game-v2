// A lab's copy (Stage 188, GAME_SPEC §13, Save and load; the redesign's T-LAB-4): Lab::copy makes the same lab without
// a save's text: the same digest and save, and it goes on as the original does, digest for digest (as D2 holds of a
// loaded lab); a copy is a lab of its own. A supply's template is built once and shared, by every copy and by every
// load of a save that holds it.
#include "lab/lab.hpp"
#include "lab/tables.hpp"
#include "lab/signals.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

std::unique_ptr<lab::Lab> bench(const char *file) {
	std::string why;
	auto made = lab::Lab::open(read(file), why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

void steps(lab::Lab &l, int64_t n) {
	std::string why;
	REQUIRE_MESSAGE(l.advance(n, why), why);
}

// a copy is the lab: its digest and its save; then both (and a lab loaded from the save) take the same commands and
// steps, digest for digest
void same_from_here(lab::Lab &original, const std::vector<std::string> &commands) {
	std::unique_ptr<lab::Lab> copy = original.copy();
	REQUIRE(copy != nullptr);
	CHECK(copy->digest() == original.digest());
	CHECK(copy->save() == original.save());
	CHECK(copy->stamp() != original.stamp()); // a lab of its own (Stage 68)
	std::string why;
	std::unique_ptr<lab::Lab> loaded = lab::Lab::load(original.save(), why, original.tables());
	REQUIRE_MESSAGE(loaded != nullptr, why);
	for (const std::string &c : commands) {
		for (lab::Lab *l : { &original, copy.get(), loaded.get() }) {
			if (c.rfind("advance ", 0) == 0) {
				steps(*l, std::stoll(c.substr(8)));
			} else {
				must(*l, c);
			}
		}
		CHECK_MESSAGE(copy->digest() == original.digest(), c);
		CHECK_MESSAGE(loaded->digest() == original.digest(), c);
	}
	CHECK(copy->save() == original.save());
}

} // namespace

TEST_CASE("copy: the demo's bench mid-run copied is the same lab, and goes on as it does, digest for digest (Stage 188)") {
	auto l = bench("data/benches/demo.json");
	for (const char *c : { R"({"do": "heat", "burner": "burner", "vessel": "flask"})", R"({"do": "tip", "species": "malachite", "from": "jar", "to": "flask", "all": true})",
				 R"({"do": "attach", "item": "balloon", "to": "flask"})", R"({"do": "valve", "burner": "burner", "to": 1})" }) {
		must(*l, c);
	}
	steps(*l, 240);
	same_from_here(*l, { "advance 60", R"({"do": "valve", "burner": "burner", "to": 0.5})", "advance 120", R"({"do": "pour", "from": "acid", "to": "beaker", "ml": 20})", "advance 60" });
}

TEST_CASE("copy: magnesium fizzing in acid, its bubbles stirring its surface, copied and loaded goes on as it does: a save holds the stirring the next step reads (Stage 202)") {
	// Mg + 2 H+ -> Mg2+ + H2 by the surface law: the hydrogen a step makes rises through the acid and stirs it, which the
	// next step's transport to the metal reads (Stage 92). A save that dropped that stirring left a loaded lab's first
	// step slower than the copy's, and every later one other (D2)
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "tube", "kind": "vessel", "glassware": "test_tube", "volume_ml": 18, "wall": "glass", "wall_g": 25, "at": [8, 8],
			"contents": {"water": {"g": 5}, "hydrochloric_acid_aq": {"mol": 0.005}, "magnesium": {"g": 0.05, "particles": 60}}}]})",
		why);
	REQUIRE_MESSAGE(l != nullptr, why);
	steps(*l, 30);
	same_from_here(*l, { "advance 1", "advance 1", "advance 30" });
}

TEST_CASE("copy: a copy is a lab of its own: what is done to it leaves the original as it was, and the other way (Stage 188)") {
	auto l = bench("data/benches/demo.json");
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "flask"})");
	steps(*l, 30);
	const std::string digest = l->digest(), save = l->save();
	std::unique_ptr<lab::Lab> copy = l->copy();
	must(*copy, R"({"do": "valve", "burner": "burner", "to": 1})");
	steps(*copy, 30);
	CHECK(copy->digest() != digest);
	CHECK(l->digest() == digest);
	CHECK(l->save() == save);
	std::unique_ptr<lab::Lab> again = l->copy();
	steps(*l, 30);
	CHECK(again->digest() == digest);
	// a copy of a copy is the lab too
	std::unique_ptr<lab::Lab> twice = again->copy();
	CHECK(twice->digest() == digest);
	CHECK(twice->save() == save);
}

TEST_CASE("copy: the free lab (all of it supplies) with copies taken out, poured and stepped, copied and loaded goes on as it does (Stage 188)") {
	auto l = bench("data/benches/lab.json");
	for (const char *c : { R"({"do": "take", "supply": "beaker", "at": [24, 19]})", R"({"do": "take", "supply": "hydrochloric", "at": [10, 19]})",
				 R"({"do": "pour", "from": "hydrochloric", "to": "beaker", "ml": 20})" }) {
		must(*l, c);
	}
	steps(*l, 120);
	// another supply taken out after the copy: its template, shared, gives each the same item
	same_from_here(*l, { "advance 30", R"({"do": "take", "supply": "soda", "at": [32, 19]})", R"({"do": "tip", "species": "sodium_carbonate", "from": "soda", "to": "beaker", "g": 0.5})", "advance 120" });
}

TEST_CASE("copy: a command refused after taking out a supply leaves the lab as it was, and it goes on as one that never took it (Stage 188)") {
	auto l = bench("data/benches/lab.json"), twin = bench("data/benches/lab.json");
	for (lab::Lab *x : { l.get(), twin.get() }) {
		must(*x, R"({"do": "take", "supply": "beaker", "at": [24, 19]})");
		steps(*x, 10);
	}
	const std::string digest = l->digest();
	std::string why;
	// vinegar is a supply with no copy out: the command takes one out, then is refused (no such vessel)
	CHECK_FALSE(l->command(R"({"do": "pour", "from": "vinegar", "to": "no_such_vessel", "ml": 5})", why));
	CHECK(l->digest() == digest);
	CHECK(l->save() == twin->save());
	for (lab::Lab *x : { l.get(), twin.get() }) {
		must(*x, R"({"do": "take", "supply": "vinegar", "at": [30, 19]})");
		steps(*x, 30);
	}
	CHECK(l->digest() == twin->digest());
}

TEST_CASE("copy: mid-way through a controller's trial, a copy carries the trial's copies and goes on to the same tuning (Stage 188)") {
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},
	"items": [{"id": "flask", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "conical_flask", "wall_g": 100,
			"contents": {"water": {"g": 100}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})",
			why);
	REQUIRE_MESSAGE(l != nullptr, why);
	for (const char *c : { R"({"do": "place", "item": "flask", "at": [10, 6]})", R"({"do": "heat", "burner": "burner", "vessel": "flask"})",
				 R"({"do": "part", "kind": "controller", "at": [1, 1]})", R"({"do": "sense", "part": "controller1", "item": "flask"})",
				 R"({"do": "rig", "from": "controller1", "item": "burner", "control": "valve"})", R"({"do": "set", "part": "controller1", "what": "celsius", "target": 60})" }) {
		must(*l, c);
	}
	steps(*l, 5);
	const auto trying = [](const lab::Lab &x) {
		const lab::LabView v = x.view();
		return std::any_of(v.items.begin(), v.items.end(), [](const lab::ItemView &i) { return i.id == "controller1" && i.part.trying; });
	};
	REQUIRE(trying(*l));
	std::unique_ptr<lab::Lab> copy = l->copy();
	CHECK(copy->digest() == l->digest());
	CHECK(copy->save() == l->save());
	CHECK(trying(*copy));
	int n = 0;
	for (; trying(*l) && n < 2000; ++n) {
		steps(*l, 1);
		steps(*copy, 1);
		REQUIRE(copy->digest() == l->digest());
	}
	CHECK_FALSE(trying(*l));
	CHECK_FALSE(trying(*copy));
	const lab::LabView v = copy->view();
	const auto c = std::find_if(v.items.begin(), v.items.end(), [](const lab::ItemView &i) { return i.id == "controller1"; });
	REQUIRE(c != v.items.end());
	CHECK(c->part.tuned);
	steps(*l, 60);
	steps(*copy, 60);
	CHECK(copy->digest() == l->digest());
	CHECK(copy->save() == l->save());
}

TEST_CASE("copy: supplies' templates are built once and shared: by a copy, by a load of a save that holds them, by the same bench opened again (Stage 188)") {
	const uint64_t before = lab::supply_templates_built();
	auto l = bench("data/benches/lab.json");
	const uint64_t opened = lab::supply_templates_built();
	CHECK(opened - before <= l->view().supplies.size()); // (none, where a lab of this bench was already alive)
	must(*l, R"({"do": "take", "supply": "beaker", "at": [24, 19]})");
	steps(*l, 10);
	std::unique_ptr<lab::Lab> copy = l->copy();
	CHECK(lab::supply_templates_built() == opened);
	std::string why;
	std::unique_ptr<lab::Lab> loaded = lab::Lab::load(l->save(), why, l->tables());
	REQUIRE_MESSAGE(loaded != nullptr, why);
	CHECK(lab::supply_templates_built() == opened);
	auto second = bench("data/benches/lab.json");
	CHECK(lab::supply_templates_built() == opened);
	// what the shared templates give is each lab's own: a copy taken out of each is the same item
	for (lab::Lab *x : { l.get(), copy.get(), loaded.get() }) {
		must(*x, R"({"do": "take", "supply": "flask", "at": [30, 19]})");
		steps(*x, 10);
	}
	CHECK(copy->digest() == l->digest());
	CHECK(loaded->digest() == l->digest());
	CHECK(lab::supply_templates_built() == opened);
}
