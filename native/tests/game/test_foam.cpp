// Foam (GAME_SPEC §11 Foam, Stage 881; T-MISHAP-4): a soap in a boiling liquid holds its steam's bubbles up as a foam,
// toward the steam's flow times the foam's lifetime (Bikerman's foaminess), collapsing at that rate; what passes the brim
// runs over it; warned of before it boils, as it nears its brim, and when it foams over.
#include "lab/bubbles.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <string>

namespace {

std::unique_ptr<lab::Lab> open(const std::string &bench) {
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}
lab::ItemView item(lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no " << id);
	return lab::ItemView{};
}
bool said(const lab::Lab &l, const std::string &item, const std::string &part, lab::Notice::Level level) {
	for (const lab::Notice &n : l.view().notices) {
		if (n.item == item && n.level == level && n.says.find(part) != std::string::npos) {
			return true;
		}
	}
	return false;
}
// a beaker of hot soapy water (sodium dodecyl sulfate, `soap_mol`) on a burner
std::string soapy(double water_g, double soap_mol) {
	const std::string mol = std::to_string(soap_mol);
	return R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "it", "at": [8, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 25, "celsius": 90,
		 "contents": {"water": {"g": )" + std::to_string(water_g) + R"(}, "sodium_ion": {"mol": )" + mol + R"(}, "dodecyl_sulfate_ion": {"mol": )" + mol + R"(}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})";
}

} // namespace

TEST_CASE("measured: a soap's foam's lifetime is Thakore et al.'s half-life of 1 wt% SDS at 100 C over ln 2; its gas share theirs (Stage 881)") {
	// Fig. 4A, 100 psi, read off the plot: 6.0 min
	CHECK(lab::bubbles::foam_lifetime_s() * std::log(2.0) == doctest::Approx(360.0));
	CHECK(lab::bubbles::foam_gas_share() == doctest::Approx(0.95));
}

TEST_CASE("foam: a beaker of 1 wt% soapy water boiled on a full flame is warned of, then foams over and runs down its outside; all conserved (Stage 881)") {
	auto l = open(soapy(150, 0.0052)); // 1.5 g of SDS, 35 mM: past its CMC at 100 C
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "it"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 1.0})");
	std::string why;
	double over_s = -1.0, most_foam = 0.0;
	for (int s = 1; s <= 600 && over_s < 0.0; ++s) {
		REQUIRE(l->advance(30, why));
		most_foam = std::max(most_foam, item(*l, "it").foam_ml);
		if (said(*l, "it", "foamed over", lab::Notice::Danger)) {
			over_s = 0.5 * s;
		}
	}
	for (int s = 0; s < 20; ++s) {
		REQUIRE(l->advance(30, why));
		most_foam = std::max(most_foam, item(*l, "it").foam_ml);
	}
	const lab::ItemView v = item(*l, "it");
	MESSAGE("foamed over at " << over_s << " s, its foam at most " << most_foam << " mL, held " << v.liquid_ml << " mL");
	CHECK(said(*l, "it", "foams over once it boils", lab::Notice::Warning));
	REQUIRE(over_s > 0.0);
	CHECK(most_foam > 50.0);
	CHECK(v.liquid_ml < 149.0);
	CHECK(!said(*l, "it", "boiled over", lab::Notice::Danger)); // (its water alone would not: 768's beaker)
	CHECK(l->view().conserved);
}

TEST_CASE("foam: water with no soap boiled the same way holds no foam (Stage 881)") {
	auto l = open(soapy(150, 0.0));
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "it"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 1.0})");
	std::string why;
	double most_foam = 0.0, most_swell = 0.0;
	for (int s = 1; s <= 240; ++s) {
		REQUIRE(l->advance(30, why));
		most_foam = std::max(most_foam, item(*l, "it").foam_ml);
		most_swell = std::max(most_swell, item(*l, "it").swell_ml);
	}
	CHECK(most_swell > 0.0); // (it boiled)
	CHECK(most_foam == 0.0);
	CHECK(!said(*l, "it", "foam", lab::Notice::Warning));
}

TEST_CASE("foam: a trace of soap boiled gently holds a cap under its brim; its flame off, the cap collapses at its lifetime (Stage 881)") {
	auto l = open(soapy(150, 0.00000075)); // 0.005 mM: a lifetime of some 0.13 s
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "it"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 0.3})");
	std::string why;
	double most_foam = 0.0;
	for (int s = 1; s <= 600; ++s) {
		REQUIRE(l->advance(30, why));
		most_foam = std::max(most_foam, item(*l, "it").foam_ml);
	}
	const double held = item(*l, "it").foam_ml;
	MESSAGE("its cap " << held << " mL, at most " << most_foam << " mL");
	REQUIRE(held > 0.5);
	CHECK(!said(*l, "it", "foamed over", lab::Notice::Danger));
	ok(*l, R"({"do": "unheat", "burner": "burner"})");
	REQUIRE(l->advance(60, why)); // (a second: its steam stops)
	const double off = item(*l, "it").foam_ml;
	REQUIRE(l->advance(30, why));
	const double later = item(*l, "it").foam_ml;
	MESSAGE("off: " << off << " mL, half a second on " << later << " mL");
	CHECK(later < off);
	CHECK(later > 0.0);
}

TEST_CASE("foam: a foaming beaker saved and loaded foams as the one not saved (Stage 881)") {
	auto l = open(soapy(150, 0.00000075));
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "it"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 0.3})");
	std::string why;
	for (int s = 1; s <= 400; ++s) {
		REQUIRE(l->advance(30, why));
	}
	REQUIRE(item(*l, "it").foam_ml > 0.0);
	auto back = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(back != nullptr, why);
	CHECK(item(*back, "it").foam_ml == doctest::Approx(item(*l, "it").foam_ml));
	REQUIRE(l->advance(120, why));
	REQUIRE(back->advance(120, why));
	CHECK(item(*back, "it").foam_ml == doctest::Approx(item(*l, "it").foam_ml).epsilon(1e-9));
}

