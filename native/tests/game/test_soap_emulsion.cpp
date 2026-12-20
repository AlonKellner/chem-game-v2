// Soap in an emulsion (GAME_SPEC §6 Drops, Soap; Stage 605, docs/TDD_605_SOAP.md): a little sodium dodecyl sulfate in the
// water makes a shaken tube's drops finer and keeps them from merging: the cream stands at 1 g; spun, it is pressed past
// what its films stand and clears; salted, its films' charge is screened and it clears as a tube with no soap does.
#include "chem/world.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <memory>
#include <string>

namespace {

using nlohmann::json;

// a capped 15 mL centrifuge tube of 8 g of water and 3 g of cyclohexane, and what else is given
std::string tube(const std::string &id, int col, const std::string &more) {
	return R"({"id": ")" + id + R"(", "kind": "vessel", "glassware": "centrifuge_tube", "volume_ml": 15, "wall": "glass", "wall_g": 15, "at": [)" + std::to_string(col) +
		R"(, 8], "contents": {"water": {"g": 8}, "cyclohexane": {"g": 3})" + more + "}}";
}
// 13 mM of the soap in the water (0.03 g), dissolved
const std::string SOAP = R"(, "sodium_ion": {"mol": 0.000104}, "dodecyl_sulfate_ion": {"mol": 0.000104})";
std::string bench() {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "readings": "instruments", "items": [{"id": "spinner", "kind": "centrifuge", "at": [1, 7]}, )" +
		tube("plain", 14, "") + ", " + tube("soapy", 16, SOAP) + ", " + tube("salted", 18, SOAP + R"(, "sodium_chloride_aq": {"mol": 0.00344})") + ", " + tube("spun", 20, SOAP) + ", " + tube("less", 24, SOAP + R"(, "sodium_chloride_aq": {"mol": 0.0024})") +
		R"(, {"id": "balance", "kind": "vessel", "glassware": "centrifuge_tube", "volume_ml": 15, "wall": "glass", "wall_g": 15, "at": [22, 8], "contents": {"water": {"g": 11}}}]})";
}
void ok(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
void run(lab::Lab &l, double seconds) {
	std::string why;
	REQUIRE_MESSAGE(l.run(std::llround(seconds * chem::TICKS_PER_SECOND), why), why);
}
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return {};
}

} // namespace

TEST_CASE("soap in an emulsion: shaken with a little soap the drops are finer; standing, its cream never clears; salted it clears, and spun (Stage 605)") {
	std::string why;
	auto l = lab::Lab::open(bench(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
		const std::string tubes[] = { "plain", "soapy", "salted", "spun", "less" };
	for (const std::string &id : tubes) {
		ok(*l, { { "do", "cap" }, { "item", id }, { "to", 0 } });
		ok(*l, { { "do", "shake" }, { "vessel", id } });
	}
	run(*l, 6.0);
	for (const std::string &id : tubes) {
		ok(*l, { { "do", "shake" }, { "vessel", id }, { "on", false } });
		REQUIRE(item(*l, id).drops);
		MESSAGE(id << ": drops " << item(*l, id).drops->drop_mm * 1e3 << " um, front " << item(*l, id).drops->front_mm_s << " mm/s");
	}
	CHECK(item(*l, "soapy").drops->drop_mm < 0.5 * item(*l, "plain").drops->drop_mm); // its tension lowered: finer
	CHECK(item(*l, "salted").drops->drop_mm < item(*l, "soapy").drops->drop_mm); // salt crowds more of it to the boundary
	ok(*l, { { "do", "load" }, { "centrifuge", "spinner" }, { "item", "spun" } });
	ok(*l, { { "do", "load" }, { "centrifuge", "spinner" }, { "item", "balance" } });
	ok(*l, { { "do", "lid" }, { "centrifuge", "spinner" }, { "open", false } });
	ok(*l, { { "do", "spin" }, { "centrifuge", "spinner" }, { "rpm", 3000 } });
	double clear[5] = { -1.0, -1.0, -1.0, -1.0, -1.0 }, spun_ml = 0.0;
	for (double s = 0.0; s < 900.0; s += 5.0) {
		run(*l, 5.0);
		for (int k = 0; k < 5; ++k) {
			clear[k] = clear[k] < 0.0 && !item(*l, tubes[k]).drops ? s + 5.0 : clear[k];
		}
		spun_ml = s + 5.0 == 120.0 ? item(*l, "spun").boundary_ml : spun_ml;
	}
	for (int k = 0; k < 5; ++k) {
		MESSAGE(tubes[k] << ": clear after " << clear[k] << " s; its boundary at " << item(*l, tubes[k]).boundary_ml << " mL");
	}
	const double whole = item(*l, "plain").boundary_ml; // all its water under the oil
	// with no soap, or salted, it clears in a few minutes; with soap alone its cream stands a quarter of an hour on
	CHECK(clear[0] > 0.0);
	CHECK(clear[0] < 120.0);
	CHECK(clear[2] > 0.0);
	CHECK(clear[2] < 600.0);
	CHECK(clear[4] > 0.0);
	CHECK(clear[4] < 600.0);
	REQUIRE(item(*l, "soapy").drops);
	CHECK(item(*l, "soapy").boundary_ml < whole - 2.0);
	// spun two minutes at 3000 rpm, its cream is pressed to a film: its water all but whole under it
	MESSAGE("spun: " << spun_ml << " mL clear after two minutes, of " << whole);
	CHECK(spun_ml > whole - 0.2);
}

TEST_CASE("soap in an emulsion, its knob off (M11): the soap lowers no tension and keeps no drops apart, and its tube clears as one with none (Stage 605)") {
	std::string why;
	auto l = lab::Lab::open(bench(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	ok(*l, { { "do", "knob" }, { "id", "mixing.soap" }, { "on", false } });
	for (const char *id : { "plain", "soapy" }) {
		ok(*l, { { "do", "cap" }, { "item", id }, { "to", 0 } });
		ok(*l, { { "do", "shake" }, { "vessel", id } });
	}
	run(*l, 6.0);
	for (const char *id : { "plain", "soapy" }) {
		ok(*l, { { "do", "shake" }, { "vessel", id }, { "on", false } });
	}
	REQUIRE(item(*l, "soapy").drops);
	CHECK(item(*l, "soapy").drops->drop_mm == doctest::Approx(item(*l, "plain").drops->drop_mm).epsilon(0.01));
	run(*l, 120.0);
	CHECK_FALSE(item(*l, "plain").drops);
	CHECK_FALSE(item(*l, "soapy").drops);
}

TEST_CASE("soap in an emulsion: a tube put in the centrifuge while it is still being shaken is shaken no more, and once its rotor stops its water stays clear (Stage 605)") {
	std::string why;
	auto l = lab::Lab::open(bench(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	ok(*l, { { "do", "cap" }, { "item", "spun" }, { "to", 0 } });
	ok(*l, { { "do", "shake" }, { "vessel", "spun" } });
	run(*l, 6.0);
	// (a hand carries it to the rotor still shaking: its shake is not stopped first)
	ok(*l, { { "do", "load" }, { "centrifuge", "spinner" }, { "item", "spun" } });
	ok(*l, { { "do", "load" }, { "centrifuge", "spinner" }, { "item", "balance" } });
	run(*l, 0.5);
	CHECK(item(*l, "spun").shaken_w_kg == 0.0); // no hand shakes it in the bucket: its shake over
	ok(*l, { { "do", "lid" }, { "centrifuge", "spinner" }, { "open", false } });
	ok(*l, { { "do", "spin" }, { "centrifuge", "spinner" }, { "rpm", 3000 }, { "seconds", 120 } });
	run(*l, 200.0);
	CHECK_FALSE(item(*l, "spinner").spin.turning);
	CHECK(item(*l, "spun").boundary_ml > 7.9);
}
