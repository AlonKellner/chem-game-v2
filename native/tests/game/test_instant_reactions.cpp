// Instant reactions in the lab (GAME_SPEC §7 "Instant and inert reactions", §13.19; Stage 386,
// docs/TDD_386_INSTANT_REACTIONS.md): K1 kinetics.instant, the bench's alone, makes every crystallization and
// dissolution a fast equilibrium; a reaction's own law (`law`: rated, instant, inert, or its table's again) over it,
// saved and digested; inert where a vessel holds what it would use or make is taken and warned of (the user: warn,
// never refuse). K6 kinetics.salt_effect, a vessel's: its rates in solution at their concentrations.
#include "lab/knobs.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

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

std::string refused(lab::Lab &l, const json &c) {
	std::string why;
	CHECK_FALSE_MESSAGE(l.command(c.dump(), why), c.dump());
	return l.refusal().value_or(lab::Reason{}).id;
}

void wait(lab::Lab &l, double seconds) {
	ok(l, json{ { "do", "wait" }, { "seconds", seconds } });
}

// grams of a species in an item, in a phase (0: any)
double grams(const lab::Lab &l, const std::string &id, const std::string &species, char phase = 0) {
	const lab::LabView v = l.view();
	const auto at = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(at != v.items.end());
	double g = 0.0;
	for (const lab::SubstanceView &s : at->contents) {
		g += s.species == species && (phase == 0 || s.phase == phase) ? s.g : 0.0;
	}
	return g;
}

std::string law(const lab::Lab &l, const std::string &reaction) {
	const lab::LabView v = l.view();
	const auto at = std::find_if(v.reaction_laws->begin(), v.reaction_laws->end(), [&](const lab::LabView::LawView &r) { return r.id == reaction; });
	REQUIRE(at != v.reaction_laws->end());
	return at->law;
}

int warnings(const lab::Lab &l) {
	const lab::LabView v = l.view();
	int told = 0; // (Stage 1105) how often: a warning told again folds into the one before (Stage 1029)
	for (const lab::Notice &n : v.notices) {
		told += n.level == lab::Notice::Warning ? lab::notice_times(n.says) : 0;
	}
	return told;
}

const char *const KCL = "potassium_chloride_crystallization";

// the room at 20 C; a beaker of 100 g of water and 10 g of potassium chloride's crystals (a third of what it
// dissolves), and an empty one; `extra` the bench's further keys
std::string bench(const std::string &extra = "") {
	return std::string(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, )") + extra + R"("items": [
	{"id": "salt", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [2, 6], "contents": {"water": {"g": 100}, "potassium_chloride": {"g": 10}}},
	{"id": "empty", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [18, 6]}]})";
}

} // namespace

TEST_CASE("instant reactions: K1 is the kinetics' and the whole bench's, K6 a vessel's; the instant equilibrium and textbook presets hold K1, the ideal solution and textbook K6 (Stage 386)") {
	const lab::knobs::Def *k1 = lab::knobs::find("kinetics.instant");
	const lab::knobs::Def *k6 = lab::knobs::find("kinetics.salt_effect");
	REQUIRE(k1 != nullptr);
	REQUIRE(k6 != nullptr);
	CHECK(k1->code == "K1");
	CHECK(k6->code == "K6");
	CHECK(lab::knobs::group_of(*k1) == "kinetics");
	CHECK(lab::knobs::group_of(*k6) == "kinetics");
	CHECK(lab::knobs::is_model(*k1)); // (the simulation's lists: the bench's alone)
	CHECK_FALSE(lab::knobs::is_model(*k6));
	const auto holds = [](const char *preset, const char *id) {
		const lab::knobs::Preset *p = lab::knobs::find_preset(preset);
		REQUIRE(p != nullptr);
		return std::find(p->off.begin(), p->off.end(), id) != p->off.end();
	};
	CHECK(holds("instant_equilibrium", "kinetics.instant"));
	CHECK(holds("textbook", "kinetics.instant"));
	CHECK(holds("textbook", "kinetics.salt_effect"));
	CHECK(holds("ideal_solution", "kinetics.salt_effect"));
	auto l = open(bench());
	CHECK(refused(*l, { { "do", "knob" }, { "id", "kinetics.instant" }, { "on", false }, { "item", "salt" } }) == "model_knob_bench");
	ok(*l, { { "do", "knob" }, { "id", "kinetics.salt_effect" }, { "on", false }, { "item", "salt" } });
}

TEST_CASE("instant reactions: with K1 off potassium chloride's crystals dissolve in the first second, rated they take their time; a reaction's own law \"rated\" holds it at its rate under K1, \"table\" gives it back (Stage 386)") {
	auto rated = open(bench());
	auto instant = open(bench(R"("knobs": {"kinetics.instant": false}, )"));
	auto held = open(bench(R"("knobs": {"kinetics.instant": false}, "laws": {"potassium_chloride_crystallization": "rated"}, )"));
	CHECK(law(*rated, KCL) == "rated");
	CHECK(law(*instant, KCL) == "instant");
	CHECK(law(*held, KCL) == "rated");
	CHECK(law(*instant, "water_vaporization") == "instant"); // (a fast equilibrium in its table)
	for (lab::Lab *l : { rated.get(), instant.get(), held.get() }) {
		wait(*l, 1.0);
		CHECK_FALSE(l->failed());
	}
	const double left = grams(*rated, "salt", "potassium_chloride", 's'), none = grams(*instant, "salt", "potassium_chloride", 's');
	MESSAGE("crystals left after a second: rated " << left << " g, instant " << none << " g");
	CHECK(left > 1.0);
	CHECK(none < 1e-6);
	CHECK(grams(*held, "salt", "potassium_chloride", 's') == doctest::Approx(left).epsilon(1e-9));
	ok(*held, { { "do", "law" }, { "reaction", KCL }, { "law", "table" } });
	CHECK(law(*held, KCL) == "instant");
	CHECK(held->view().laws.empty());
	wait(*held, 0.5);
	CHECK(grams(*held, "salt", "potassium_chloride", 's') < 1e-6);
}

TEST_CASE("instant reactions: a law for any reaction of the tables: instant on one K1 leaves, inert warned of where a vessel holds its side, none where none does; refused: no such reaction or law, and \"rated\" for a fast equilibrium (Stage 386)") {
	auto l = open(bench());
	CHECK(refused(*l, { { "do", "law" }, { "reaction", "no_such" }, { "law", "inert" } }) == "no_such_reaction");
	CHECK(refused(*l, { { "do", "law" }, { "reaction", KCL }, { "law", "slow" } }) == "command_format"); // (the strict format's words first)
	CHECK(refused(*l, { { "do", "law" }, { "reaction", "water_vaporization" }, { "law", "rated" } }) == "law_has_no_rate");
	ok(*l, { { "do", "law" }, { "reaction", KCL }, { "law", "instant" } });
	CHECK(law(*l, KCL) == "instant");
	const int before = warnings(*l);
	ok(*l, { { "do", "law" }, { "reaction", "persulfate_iodide" }, { "law", "inert" } }); // (none holds persulfate)
	CHECK(warnings(*l) == before);
	CHECK(law(*l, "persulfate_iodide") == "inert");
	ok(*l, { { "do", "law" }, { "reaction", KCL }, { "law", "inert" } }); // (the salt's crystals: one side held)
	CHECK(warnings(*l) == before + 1);
	wait(*l, 5.0);
	CHECK(grams(*l, "salt", "potassium_chloride", 's') == doctest::Approx(10.0).epsilon(1e-9)); // (never dissolving)
	CHECK_FALSE(l->failed());
}

TEST_CASE("instant reactions: a lab with laws and K1 set, saved mid-run and loaded, goes on as the lab it was; every law set its table's again saves and digests as a lab with none (Stage 386)") {
	auto l = open(bench(R"("knobs": {"kinetics.instant": false}, )"));
	ok(*l, { { "do", "law" }, { "reaction", "water_vaporization" }, { "law", "inert" } });
	ok(*l, { { "do", "law" }, { "reaction", "persulfate_iodide" }, { "law", "instant" } });
	wait(*l, 0.7);
	CHECK(l->save().find("\"laws\"") != std::string::npos);
	std::string why;
	auto loaded = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(loaded != nullptr, why);
	CHECK(loaded->digest() == l->digest());
	CHECK(law(*loaded, "water_vaporization") == "inert");
	for (lab::Lab *x : { l.get(), loaded.get() }) {
		wait(*x, 2.0);
	}
	CHECK(loaded->digest() == l->digest());
	auto plain = open(bench());
	auto back = open(bench());
	ok(*back, { { "do", "law" }, { "reaction", "water_vaporization" }, { "law", "inert" } });
	ok(*back, { { "do", "law" }, { "reaction", "water_vaporization" }, { "law", "table" } });
	CHECK(back->save().find("\"laws\"") == std::string::npos);
	CHECK(back->digest() == plain->digest());
}

TEST_CASE("instant reactions: a bench's laws refused where they name no reaction, no law, or \"rated\" for a fast equilibrium (Stage 386)") {
	for (const char *bad : { R"("laws": {"no_such": "inert"}, )", R"("laws": {"potassium_chloride_crystallization": "slow"}, )", R"("laws": {"water_vaporization": "rated"}, )" }) {
		std::string why;
		CHECK_MESSAGE(lab::Lab::open(bench(bad), why) == nullptr, bad);
	}
}

TEST_CASE("instant reactions: K6 off in one beaker of two, persulfate and iodide in half-molal salt: its iodide is used up slower, the other's as on a bench with none; the bench's K6 slows both (Stage 386)") {
	const std::string two = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 25, "air_mol": 1000}, "items": [
	{"id": "real", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [2, 6], "celsius": 25,
		"contents": {"water": {"g": 100}, "potassium_persulfate_aq": {"mol": 0.001}, "potassium_iodide_aq": {"mol": 0.002}, "sodium_nitrate_aq": {"mol": 0.05}}},
	{"id": "ideal", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [18, 6], "celsius": 25,
		"contents": {"water": {"g": 100}, "potassium_persulfate_aq": {"mol": 0.001}, "potassium_iodide_aq": {"mol": 0.002}, "sodium_nitrate_aq": {"mol": 0.05}}}]})";
	auto plain = open(two);
	auto one = open(two);
	auto both = open(two);
	ok(*one, { { "do", "knob" }, { "id", "kinetics.salt_effect" }, { "on", false }, { "item", "ideal" } });
	ok(*both, { { "do", "knob" }, { "id", "kinetics.salt_effect" }, { "on", false } });
	const double start = grams(*plain, "real", "iodide_ion");
	for (lab::Lab *l : { plain.get(), one.get(), both.get() }) {
		wait(*l, 30.0);
		CHECK_FALSE(l->failed());
	}
	const auto used = [&](const lab::Lab &l, const char *id) { return start - grams(l, id, "iodide_ion"); };
	MESSAGE("iodide used in 30 s: with the salt's effect " << used(*one, "real") << " g, without " << used(*one, "ideal") << " g");
	CHECK(used(*one, "ideal") > 0.0);
	CHECK(used(*one, "real") > 1.5 * used(*one, "ideal"));
	CHECK(used(*one, "real") == doctest::Approx(used(*plain, "real")).epsilon(1e-3)); // (its neighbour as on a bench with none)
	CHECK(used(*both, "real") == doctest::Approx(used(*one, "ideal")).epsilon(1e-3));
}
