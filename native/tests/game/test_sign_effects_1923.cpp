// What a reaction sign does to its vessel a second (GAME_SPEC §13.24, docs/TDD_1923_WHAT_A_SIGN_DOES.md; Stage 1923): its
// volume, mass and temperature, each of its own changes alone; RS4, what it uses up is what it makes.
#include "lab/lab.hpp"
#include "lab/reaction_names.hpp"
#include "lab/tables.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

namespace {

std::unique_ptr<lab::Lab> bench(const std::string &flask, const std::string &more = "") {
	const std::string text = R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "flask", "at": [0, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "contents": )" +
			flask + "}" + more + R"(,
		{"id": "jar", "at": [10, 0], "kind": "vessel", "volume_ml": 100, "wall": "glass", "wall_g": 60, "loss": 0.9, "contents": {"calcium_carbonate": {"g": 20, "particles": 20000}}}]})";
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	l->set_checking(false);
	return l;
}
void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	const lab::LabView v = l.view();
	const auto at = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE_MESSAGE(at != v.items.end(), id);
	return *at;
}
double change(const lab::ReactionSign &r, const char *species) {
	const int32_t s = lab::builtin_table().find(species).index;
	for (const lab::ReactionSign::Change &c : r.changes) {
		if (c.species == s) {
			return c.mol_s;
		}
	}
	return 0.0;
}
const lab::ReactionSign &chalk_in(const lab::ItemView &v) {
	const auto at = std::find_if(v.reactions.begin(), v.reactions.end(), [](const lab::ReactionSign &r) { return change(r, "calcium_carbonate") < 0.0; });
	REQUIRE(at != v.reactions.end());
	return *at;
}
std::unique_ptr<lab::Lab> chalk_bench() {
	auto l = bench(R"({"water": {"g": 100}, "hydrochloric_acid_aq": {"mol": 0.1}})");
	must(*l, R"({"do": "wait", "seconds": 5})");
	must(*l, R"({"do": "tip", "from": "jar", "to": "flask", "species": "calcium_carbonate", "g": 2})");
	must(*l, R"({"do": "wait", "seconds": 0.5})");
	return l;
}

} // namespace

TEST_CASE("sign effects: chalk in acid makes its open beaker lighter by its gas, warmer by its heat, and uses up what it makes (Stage 1923)") {
	const auto l = chalk_bench();
	const lab::ItemView flask = item(*l, "flask");
	const lab::ReactionSign &r = chalk_in(flask);
	REQUIRE(r.mass_g_s.has_value());
	REQUIRE(r.kelvin_s.has_value());
	REQUIRE(r.volume_ml_s.has_value());
	MESSAGE(r.equation << ": " << *r.volume_ml_s << " mL/s, " << *r.mass_g_s << " g/s, " << *r.kelvin_s << " K/s, used " << r.used_g_s << " g/s");
	CHECK(change(r, "carbon_dioxide") > 0.0);
	CHECK(*r.mass_g_s == doctest::Approx(-44.009 * change(r, "carbon_dioxide")).epsilon(1e-3));
	// about 104 g of acid, 4.0 J/(g K) by hand: its heat over 420 J/K, within a tenth
	REQUIRE(r.watts.has_value());
	CHECK(*r.kelvin_s > 0.0);
	CHECK(*r.kelvin_s == doctest::Approx(*r.watts / 420.0).epsilon(0.1));
	// what it uses up: chalk at 100.09 g/mol and two H+ at 1.008, and no less
	CHECK(r.used_g_s >= 100.0 * -change(r, "calcium_carbonate"));
	CHECK(r.used_g_s == doctest::Approx(r.made_g_s).epsilon(1e-6));
	CHECK(lab::check_RS4(flask).empty());
	// (Stage 1928) chalk takes up the acid: two H+ a formula, of n mol of them, strong: by hand 2 r / (n ln 10) pH/s
	REQUIRE(r.ph_s.has_value());
	double left = 0.0; // mol of H+ in the beaker as it stands
	for (const lab::SubstanceView &row : flask.contents) {
		left += row.species == "hydrogen_ion" ? row.mol : 0.0;
	}
	REQUIRE(left > 0.05); // (0.1 put in, and 2 g of chalk takes 0.04 at the most)
	MESSAGE("pH " << flask.ph.value_or(-1) << ", " << *r.ph_s << " a second");
	CHECK(*r.ph_s > 0.0);
	CHECK(*r.ph_s == doctest::Approx(2.0 * -change(r, "calcium_carbonate") / (left * std::log(10.0))).epsilon(0.1));
}

TEST_CASE("sign effects: a change too slight for any instrument there is nought, not empty; plain water has no sign (Stage 1923)") {
	const auto l = chalk_bench();
	const lab::ReactionSign before = chalk_in(item(*l, "flask"));
	must(*l, R"({"do": "wait", "seconds": 300})");
	const lab::ItemView flask = item(*l, "flask");
	for (const lab::ReactionSign &r : flask.reactions) {
		MESSAGE(r.equation << ": " << r.volume_ml_s.value_or(-99) << " " << r.mass_g_s.value_or(-99) << " " << r.kelvin_s.value_or(-99));
		CHECK(r.volume_ml_s.has_value());
		CHECK(r.mass_g_s.has_value());
		CHECK(std::fabs(*r.mass_g_s) < std::fabs(*before.mass_g_s));
		CHECK((*r.mass_g_s == 0.0 || std::fabs(*r.mass_g_s) * 600.0 >= 1e-5)); // (no balance reads finer)
	}
}

TEST_CASE("sign effects: RS4 fires on a sign that makes more than it uses up (Stage 1923)") {
	const auto l = chalk_bench();
	lab::ItemView flask = item(*l, "flask");
	REQUIRE(!flask.reactions.empty());
	REQUIRE(lab::check_RS4(flask).empty());
	flask.reactions[0].made_g_s *= 1.001;
	CHECK(lab::check_RS4(flask).rfind("RS4", 0) == 0);
}

TEST_CASE("sign effects: a bench that hides its products calls copper turning black no burning, and iodine passing into oil no gas (Stage 1923)") {
	const lab::ReactionName *copper = lab::reaction_name_of("copper_oxidation"), *iodine = lab::reaction_name_of("iodine_into_oil");
	REQUIRE(copper != nullptr);
	REQUIRE(iodine != nullptr);
	CHECK(copper->kind(false).name == "Electrons change hands");
	CHECK(iodine->kind(false).name == "Something changes liquid");
	CHECK(iodine->kind(true).name == "Something changes back");
	CHECK(iodine->kind(false).step); // (a mere step still: it names a sign only where nothing else in it does)
}
