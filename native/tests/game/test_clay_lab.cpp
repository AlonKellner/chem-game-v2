// Clay in the lab (Stage 1166, GAME_SPEC §11 A precipitate's flocs): kaolinite's grains, held apart by their surface
// charge, stay up in clean water and clump in a salt's, at the concentrations measured for a kaolin.
#include "lab/flocs.hpp"
#include "lab/lab.hpp"
#include "lab/palette.hpp"
#include "lab/tables.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <memory>
#include <string>

namespace {

using nlohmann::json;

// (its own grains, as a cabinet's jar has: a solid with none given is one lump)
json clay_g(double g) { return { { "g", g }, { "sizes", json::array({ { { "um", 1.5 }, { "share", 1 } } }) } }; }
std::unique_ptr<lab::Lab> open(json contents, double water_g = 40.0) {
	contents["water"] = { { "g", water_g } };
	const json cup{ { "id", "cup" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 50 }, { "wall", "glass" }, { "wall_g", 40 }, { "at", { 8, 7 } }, { "contents", contents } };
	const json bench{ { "format", "chem-bench/2" }, { "grid", { 28, 15 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } }, { "items", { cup } } };
	std::string why;
	auto l = lab::Lab::open(bench.dump(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void ok(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
void wait(lab::Lab &l, double seconds) { ok(l, { { "do", "wait" }, { "seconds", seconds } }); }
void stirred(lab::Lab &l) {
	ok(l, { { "do", "stir" }, { "vessel", "cup" }, { "on", true } });
	wait(l, 60);
	ok(l, { { "do", "stir" }, { "vessel", "cup" }, { "on", false } });
}
// what stays up of 4 g/kg of kaolinite, ten minutes after its stirring, `salt` at `mmol_l` with it
double up_after(const char *salt, double mmol_l) {
	json contents{ { "kaolinite", clay_g(0.16) } };
	if (mmol_l > 0.0) {
		contents[salt] = { { "mol", mmol_l * 40e-6 } };
	}
	auto l = open(contents);
	stirred(*l);
	wait(*l, 600);
	const double up = l->view().items.at(0).suspended;
	MESSAGE(std::string(salt) << " " << mmol_l << " mM: " << up << " up, its flocs " << l->view().items.at(0).floc_um << " um");
	return up;
}

} // namespace

TEST_CASE("measured: kaolin clumps from 0.6 mM of sodium chloride and some 0.04 mM of calcium chloride, as Rommelfanger and others measured it (Stage 1166)") {
	// Rommelfanger, Vowinckel, Wang, Dohrmann, Meiburg and Luzzatto-Fegiz (2022), arXiv 2203.15545: 4 to 40 g/kg of kaolin,
	// read ten minutes after its mixing: 0.6 mM of sodium chloride; calcium chloride 0.034 (4 g/kg) to 0.052 mM (40 g/kg)
	const lab::flocs::Constants::Charged *clay = lab::flocs::charged("kaolinite");
	REQUIRE(clay != nullptr);
	CHECK(lab::flocs::screening(*clay, 1, 0.6) == doctest::Approx(1.0));
	CHECK(lab::flocs::screening(*clay, 2, 0.034) < 1.0);
	CHECK(lab::flocs::screening(*clay, 2, 0.052) > 1.0);
	CHECK(up_after("sodium_chloride_aq", 0.0) > 0.8);
	CHECK(up_after("sodium_chloride_aq", 0.06) > 0.8);
	CHECK(up_after("sodium_chloride_aq", 1.2) < 0.2);
	CHECK(up_after("calcium_chloride_aq", 0.005) > 0.8);
	CHECK(up_after("calcium_chloride_aq", 0.1) < 0.2);
	CHECK(up_after("sodium_chloride_aq", 0.1) > 0.8); // (the same concentration of one charge)
}

TEST_CASE("flocs: clay stays up in clean water for hours and clumps where its counter-ions pass their measured concentration (Stage 1166)") {
	namespace F = lab::flocs;
	const F::Constants::Charged *clay = F::charged("kaolinite");
	REQUIRE(clay != nullptr);
	CHECK(F::charged("calcium_carbonate") == nullptr); // (every other solid sticks as its size says)
	CHECK(F::attachment(*clay, 0.0) == 0.0);
	CHECK(F::attachment(*clay, 1.0) == 1.0);
	CHECK(F::attachment(*clay, 50.0) == 1.0);
	CHECK(F::attachment(*clay, 0.5) == doctest::Approx(std::pow(0.5, clay->slope)));
	CHECK(F::screening(*clay, -1, 5.0) == 0.0); // (its surface is negative: the positive ions screen it)
	CHECK(F::screening(*clay, 3, 0.01) > F::screening(*clay, 2, 0.01));

	// a cabinet's jar of it holds its own fine grains, another solid's its jar's
	const json jar = lab::jar_amount(lab::builtin_table(), "kaolinite");
	const double each = jar.at("g").get<double>() / 2.63 / jar.at("particles").get<double>(); // cm^3
	CHECK(std::cbrt(each * 6.0 / 3.14159265358979) * 1e4 == doctest::Approx(1.5).epsilon(1e-3)); // um
	CHECK(lab::jar_amount(lab::builtin_table(), "quartz").at("particles") == 2500000);

	auto l = open({ { "kaolinite", clay_g(0.16) } });
	stirred(*l);
	double was = l->view().items.at(0).suspended;
	for (int k = 0; k < 6; ++k) {
		wait(*l, 600);
		const double up = l->view().items.at(0).suspended;
		CHECK(up <= was + 1e-9);
		CHECK(was - up < 0.1); // (by a grain's fall, a few mm an hour)
		was = up;
	}
	MESSAGE("an hour in clean water: " << was);
	CHECK(was > 0.6);
	// a pinch of salt clumps it
	auto salted = open({ { "kaolinite", clay_g(0.16) }, { "aluminium_sulfate_aq", { { "mol", 1.6e-6 } } } });
	stirred(*salted);
	wait(*salted, 1200);
	MESSAGE("twenty minutes with 0.04 mM of aluminium sulfate: " << salted->view().items.at(0).suspended);
	CHECK(salted->view().items.at(0).suspended < 0.2);
}
