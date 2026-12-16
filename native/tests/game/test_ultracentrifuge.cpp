// An ultracentrifuge (GAME_SPEC §13 ultracentrifuge; Stage 508, T-SEP-10; docs/TDD_508_ULTRACENTRIFUGE.md): its rotor's
// numbers (an MLS-50 in an Optima MAX-XP), its tubes and their buckets, its chamber, its rating, and the gradients
// caesium chloride rests at in it, the maker's.
#include "lab/centrifuge.hpp"
#include "lab/glassware.hpp"
#include "lab/instruments.hpp"
#include "lab/lab.hpp"
#include "lab/refraction.hpp"
#include "lab/tables.hpp"

#include "chem/species.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {

using nlohmann::json;
namespace cf = lab::centrifuge;

constexpr double G = 9.80665, SALT_G = 168.358;

// 5 mL of an ultracentrifuge's tube: `water` g and `salt` mol of caesium chloride in it
std::string tube(const std::string &id, int col, double water, double salt, double celsius = 20.0) {
	const json x = { { "id", id }, { "kind", "vessel" }, { "glassware", "ultracentrifuge_tube" }, { "volume_ml", 5 }, { "wall", "glass" }, { "wall_g", 2.5 }, { "at", { col, 8 } }, { "celsius", celsius },
		{ "contents", { { "water", { { "g", water } } } } } };
	json y = x;
	if (salt > 0.0) {
		y["contents"]["caesium_ion"] = { { "mol", salt } };
		y["contents"]["chloride_ion"] = { { "mol", salt } };
	}
	return y.dump();
}
std::string bench(const std::string &items, double chamber = 20.0) {
	return R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "ultra", "kind": "ultracentrifuge", "celsius": )" + std::to_string(chamber) + R"(, "at": [1, 15]}, )" + items + "]}";
}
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
	const std::string before = l.digest();
	CHECK_MESSAGE(!l.command(c.dump(), why), c.dump());
	CHECK(l.digest() == before);
	return why;
}
void wait(lab::Lab &l, double seconds) {
	ok(l, json{ { "do", "wait" }, { "seconds", seconds } });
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
bool noticed(const lab::Lab &l, const std::string &says) {
	for (const lab::Notice &n : l.view().notices) {
		if (n.says.find(says) != std::string::npos) {
			return true;
		}
	}
	return false;
}
// two tubes alike opposite each other, the lid shut
void load(lab::Lab &l) {
	ok(l, { { "do", "load" }, { "ultracentrifuge", "ultra" }, { "item", "a" } });
	ok(l, { { "do", "load" }, { "ultracentrifuge", "ultra" }, { "item", "b" } });
	ok(l, { { "do", "lid" }, { "ultracentrifuge", "ultra" }, { "open", false } });
}
double grams(const std::vector<lab::SubstanceView> &contents) {
	double g = 0.0;
	for (const lab::SubstanceView &s : contents) {
		g += s.phase == 'l' || s.phase == 'a' ? s.g : 0.0;
	}
	return g;
}
// its solution's density whole, g/mL
double density(const lab::ItemView &v) {
	double g = 0.0, ml = 0.0;
	if (v.layers.empty()) { // (one liquid throughout)
		lab::LayerView x;
		x.contents = v.contents;
		x.liquid_ml = v.liquid_ml;
		x.solutes_mixing_ml = v.solutes_mixing_ml;
		return grams(x.contents) / x.solution_ml();
	}
	for (const lab::LayerView &x : v.layers) {
		g += grams(x.contents);
		ml += x.solution_ml();
	}
	return ml > 0.0 ? g / ml : 0.0;
}
struct Slice {
	double radius, rho; // mm, g/mL
};
// each layer's middle by its distance from the axis, and its density
std::vector<Slice> slices(const lab::ItemView &v) {
	const lab::glass::Vessel *g = lab::glass::find("ultracentrifuge_tube", 5.0);
	REQUIRE(g != nullptr);
	std::vector<Slice> out;
	double under = 0.0;
	for (size_t k = v.layers.size(); k-- > 0;) {
		const double ml = v.layers[k].solution_ml();
		if (ml > 0.0) {
			out.push_back({ cf::ultra().tip_m * 1e3 - 10.0 * g->level(under + 0.5 * ml), grams(v.layers[k].contents) / ml });
			under += ml;
		}
	}
	std::reverse(out.begin(), out.end());
	return out;
}
double at(const std::vector<Slice> &s, double radius) {
	for (size_t k = 0; k + 1 < s.size(); ++k) {
		if (radius >= s[k].radius && radius <= s[k + 1].radius) {
			return s[k].rho + (s[k + 1].rho - s[k].rho) * (radius - s[k].radius) / (s[k + 1].radius - s[k].radius);
		}
	}
	return radius < s.front().radius ? s.front().rho : s.back().rho;
}

} // namespace

TEST_CASE("measured: the ultracentrifuge's rotor, the maker's MLS-50: 268000, 201000 and 133000 x g at 95.8, 71.7 and 47.5 mm at 50000 rpm, up in 8 1/4 min and down in 4 (Stage 508)") {
	const cf::Rotor &r = cf::ultra();
	CHECK(&cf::rotor_of("ultracentrifuge") == &r);
	CHECK(&cf::rotor_of("centrifuge") == &cf::rotor());
	CHECK(r.places == 4);
	CHECK(r.most_rpm == 50000.0);
	// TL-TB-023, p. 5: each force as the maker rounds it, to the thousand
	const double w2 = cf::omega2_of(50000.0);
	CHECK(std::abs(cf::rcf(w2, r) - r.rcf_at_tip) < 500.0);
	CHECK(std::abs(w2 * 0.0717 / G - 201000.0) < 600.0); // (its 1.12 r (rpm / 1000)^2 a little over omega^2 r / g)
	CHECK(std::abs(w2 * 0.0475 / G - 133000.0) < 500.0);
	// and what p. 13's table gives at its tip, 1.12 r (rpm / 1000)^2: 172000 at 40000
	CHECK(std::abs(cf::rcf(cf::omega2_of(40000.0), r) - 172000.0) < 1000.0);
	const cf::Run full{ 50000.0, 0.0, 1000.0, false };
	CHECK(cf::rpm_at(full, 495.0, r) == doctest::Approx(50000.0));
	CHECK(cf::rests_at(full, r) == doctest::Approx(1240.0));
	// its rating, p. 12 (6): rated speed x sqrt(1.2 / rho); 1.2 g/mL and lighter at its most
	CHECK(r.rated_rpm(1.0) == 50000.0);
	CHECK(r.rated_rpm(1.2) == 50000.0);
	CHECK(r.rated_rpm(1.7) == doctest::Approx(50000.0 * std::sqrt(1.2 / 1.7)).epsilon(1e-12));
	// its tube: 5 mL to 3 mm of its top
	const lab::glass::Vessel *g = lab::glass::find("ultracentrifuge_tube", 5.0);
	REQUIRE(g != nullptr);
	CHECK(g->level(5.0) == doctest::Approx(4.8).epsilon(0.02));
}

TEST_CASE("CF1: the ultracentrifuge's field is its own rotor's; fires on the bench centrifuge's (Stage 508)") {
	const cf::Rotor &r = cf::ultra();
	for (const double rpm : { 5000.0, 20000.0, 50000.0 }) {
		const double w2 = cf::omega2_of(rpm);
		const cf::Field f = cf::field(w2, 0.045, 0.0255, r);
		CHECK(cf::check_CF1(w2, f, 0.045, 0.0255, 1e-9, r) == "");
		CHECK(cf::check_CF1(w2, cf::field(w2, 0.045, 0.0255), 0.045, 0.0255, 1e-9, r).rfind("CF1", 0) == 0);
	}
}

TEST_CASE("ultracentrifuge: its tubes loaded are capped in their buckets and each feels its rotor's field; other glassware, speeds and kinds refused; unloaded, open again (Stage 508)") {
	auto l = open(bench(tube("a", 30, 4.5, 0.0) + ", " + tube("b", 32, 4.5, 0.0) +
		R"(, {"id": "wide", "kind": "vessel", "glassware": "centrifuge_tube", "volume_ml": 15, "wall": "glass", "wall_g": 15, "at": [34, 8], "contents": {"water": {"g": 10}}})"));
	CHECK(item(*l, "ultra").spin.chamber_c);
	CHECK(refused(*l, { { "do", "load" }, { "ultracentrifuge", "ultra" }, { "item", "wide" } }).find("5 mL ultracentrifuge tubes") != std::string::npos);
	refused(*l, { { "do", "load" }, { "centrifuge", "ultra" }, { "item", "a" } });
	load(*l);
	CHECK(item(*l, "a").held_at == 1);
	CHECK(item(*l, "b").held_at == 3); // (opposite, where it balances it)
	CHECK(item(*l, "a").screwed);
	CHECK(refused(*l, { { "do", "spin" }, { "ultracentrifuge", "ultra" }, { "rpm", 40500 } }).find("steps of 1000") != std::string::npos);
	ok(*l, { { "do", "spin" }, { "ultracentrifuge", "ultra" }, { "rpm", 50000 }, { "seconds", 3600 } });
	wait(*l, 600.0);
	const lab::ItemView m = item(*l, "ultra");
	CHECK(m.spin.rpm == 50000.0);
	CHECK(m.spin.rcf == doctest::Approx(268000.0).epsilon(0.002));
	CHECK_FALSE(m.spin.shaking);
	CHECK(m.places.size() == 4);
	const lab::ItemView v = item(*l, "a");
	const lab::glass::Vessel *g = lab::glass::find("ultracentrifuge_tube", 5.0);
	CHECK(cf::check_CF1(cf::omega2_of(50000.0), cf::Field{ v.field, v.field_gradient }, g->level(v.liquid_ml) * 1e-2, 0.5 * g->height * 1e-2, 1e-4, cf::ultra()) == "");
	// a save as it runs goes on as it was
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	wait(*l, 4000.0);
	wait(*again, 4000.0);
	CHECK(again->digest() == l->digest());
	CHECK_FALSE(item(*l, "ultra").spin.turning);
	ok(*l, { { "do", "lid" }, { "ultracentrifuge", "ultra" }, { "open", true } });
	ok(*l, { { "do", "unload" }, { "ultracentrifuge", "ultra" }, { "item", "a" } });
	CHECK(item(*l, "a").place == "bench");
	CHECK_FALSE(item(*l, "a").screwed);
	// nothing left it in its vacuum
	CHECK(grams(item(*l, "b").contents) == doctest::Approx(4.5).epsilon(1e-3));
}

TEST_CASE("ultracentrifuge: in its vacuum a tube comes to its chamber's temperature, no windage warming it, spun at its most for hours (Stage 508)") {
	auto l = open(bench(tube("a", 30, 4.5, 0.0) + ", " + tube("b", 32, 4.5, 0.0), 4.0));
	CHECK(*item(*l, "ultra").spin.chamber_c == doctest::Approx(4.0));
	load(*l);
	ok(*l, { { "do", "spin" }, { "ultracentrifuge", "ultra" }, { "rpm", 50000 } });
	const double held_g = grams(item(*l, "a").contents);
	double last = item(*l, "a").celsius;
	CHECK(last == doctest::Approx(20.0).epsilon(0.01));
	for (int k = 0; k < 12; ++k) {
		wait(*l, 900.0);
		const double now = item(*l, "a").celsius;
		CHECK(now <= last + 0.01);
		last = now;
	}
	MESSAGE("after three hours " << last << " C");
	CHECK(std::abs(last - 4.0) < 0.1);
	// (Stage 441) and none of the room's dew on its cold glass, under the room's dew point: its chamber holds no air
	// (its own air's steam, some ten micrograms, condenses in it)
	CHECK(std::abs(grams(item(*l, "a").contents) - held_g) < 1e-4);
}

TEST_CASE("ultracentrifuge: contents denser than its rating are warned of, not refused; so is an imbalance, its drive cut out past its trip (Stage 508)") {
	auto l = open(bench(tube("a", 30, 3.0, 0.016) + ", " + tube("b", 32, 3.0, 0.016) + ", " + tube("c", 34, 3.0, 0.0)));
	load(*l);
	ok(*l, { { "do", "spin" }, { "ultracentrifuge", "ultra" }, { "rpm", 50000 } });
	CHECK(noticed(*l, "faster than its rotor is rated for"));
	ok(*l, { { "do", "stop" }, { "ultracentrifuge", "ultra" } });
	wait(*l, 300.0);
	ok(*l, { { "do", "lid" }, { "ultracentrifuge", "ultra" }, { "open", true } });
	ok(*l, { { "do", "unload" }, { "ultracentrifuge", "ultra" }, { "item", "b" } });
	ok(*l, { { "do", "load" }, { "ultracentrifuge", "ultra" }, { "item", "c" } });
	ok(*l, { { "do", "lid" }, { "ultracentrifuge", "ultra" }, { "open", false } });
	ok(*l, { { "do", "spin" }, { "ultracentrifuge", "ultra" }, { "rpm", 20000 } });
	CHECK(noticed(*l, "its drive cut out"));
	CHECK_FALSE(noticed(*l, "error -3-")); // (that is the other maker's)
	wait(*l, 60.0);
	CHECK(item(*l, "ultra").spin.tripped);
	wait(*l, 2000.0);
	CHECK_FALSE(item(*l, "ultra").spin.turning);
}

TEST_CASE("measured: a tube of caesium chloride spun to rest in the ultracentrifuge lies in the maker's gradient (Stage 508)") {
	// TL-TB-023, Figure 2, read off its grid to 0.003 g/mL: a full tube of the densest homogeneous solution Figure 1 allows
	// at 40000 rpm and 20 C, 1.573 g/mL, at equilibrium, against the distance from the axis
	const std::vector<std::pair<double, double>> maker = { { 54.0, 1.402 }, { 59.0, 1.442 }, { 64.0, 1.487 }, { 69.0, 1.537 }, { 74.0, 1.591 }, { 79.0, 1.649 }, { 84.0, 1.711 }, { 89.0, 1.777 } };
	// its salt's share w, by its density
	double water = 0.0, salt = 0.0, lo = 0.2, hi = 0.64;
	for (int k = 0; k < 20; ++k) {
		const double w = 0.5 * (lo + hi);
		water = 5.0 * (1.0 - w); // (5 g of it: under its tube's brim whatever its share)
		salt = 5.0 * w / SALT_G;
		auto l = open(bench(tube("a", 30, water, salt)));
		(density(item(*l, "a")) < 1.573 ? lo : hi) = w;
	}
	water *= 4.9 * 1.573 / 5.0; // 4.9 mL: to 4 mm of its top
	salt *= 4.9 * 1.573 / 5.0;
	auto l = open(bench(tube("a", 30, water, salt) + ", " + tube("b", 32, water, salt)));
	MESSAGE("homogeneous: " << salt * SALT_G / (4.9 * 1.573) << " of its mass, " << item(*l, "a").liquid_ml << " mL");
	load(*l);
	ok(*l, { { "do", "spin" }, { "ultracentrifuge", "ultra" }, { "rpm", 40000 } });
	for (int day = 1; day <= 10; ++day) {
		wait(*l, 86400.0);
		const std::vector<Slice> s = slices(item(*l, "a"));
		MESSAGE("day " << day << ": " << s.size() << " layers, " << s.front().rho << " at " << s.front().radius << " mm, " << at(s, 74.0) << " at 74, " << s.back().rho << " at " << s.back().radius);
	}
	const lab::ItemView v = item(*l, "a");
	const std::vector<Slice> s = slices(v);
	// its field is from its solution's surface, its salt's room counted: not its water's alone, 9 mm lower
	double ml = 0.0;
	for (const lab::LayerView &x : v.layers) {
		ml += x.solution_ml();
	}
	const lab::glass::Vessel *g = lab::glass::find("ultracentrifuge_tube", 5.0);
	const cf::Field f = cf::field(cf::omega2_of(40000.0), g->level(ml) * 1e-2, 0.5 * g->height * 1e-2, cf::ultra());
	CHECK(ml > v.liquid_ml + 0.8);
	CHECK(v.field == doctest::Approx(f.surface).epsilon(1e-4));
	for (const auto &[radius, rho] : maker) {
		MESSAGE(radius << " mm: " << at(s, radius) << " against " << rho);
		CHECK(std::abs(at(s, radius) - rho) < 0.01);
	}
}

TEST_CASE("ultracentrifuge: in a uniform caesium chloride solution beads of three plastics lie on the floor or float; spun three days each comes to the height where the liquid is as dense as it (Stage 508)") {
	// 25 beads of 2 mm of each (105 uL): nylon 6,6 (1.135), PMMA (1.19) and PET (1.39) in 4.6 mL at 1.28 g/mL
	const double share = 0.2935, g = 4.5 * 1.28;
	json contents = { { "water", { { "g", g * (1.0 - share) } } }, { "caesium_ion", { { "mol", g * share / SALT_G } } }, { "chloride_ion", { { "mol", g * share / SALT_G } } },
		{ "nylon_66", { { "g", 0.119 }, { "particles", 25 } } }, { "pmma", { { "g", 0.125 }, { "particles", 25 } } }, { "pet", { { "g", 0.146 }, { "particles", 25 } } } };
	const auto with = [&](const char *id, int col) {
		return json{ { "id", id }, { "kind", "vessel" }, { "glassware", "ultracentrifuge_tube" }, { "volume_ml", 5 }, { "wall", "glass" }, { "wall_g", 2.5 }, { "at", { col, 8 } }, { "celsius", 20 }, { "contents", contents } }.dump();
	};
	auto l = open(bench(with("a", 30) + ", " + with("b", 32)));
	const auto show = [&](const char *when) {
		const lab::ItemView v = item(*l, "a");
		std::string said;
		for (const lab::SubstanceView &s : v.contents) {
			said += s.phase == 's' && !s.wall ? " " + s.species + " " + std::to_string(s.rests_ml) : "";
		}
		const std::vector<Slice> k = v.layers.empty() ? std::vector<Slice>{} : slices(v);
		MESSAGE(std::string(when) << ": " << v.condensed_ml << " mL;" << said << "; " << k.size() << " layers" << (k.empty() ? "" : ", " + std::to_string(k.front().rho) + " to " + std::to_string(k.back().rho)) << "; step " << l->view().step);
	};
	wait(*l, 10.0);
	show("still");
	load(*l);
	ok(*l, { { "do", "spin" }, { "ultracentrifuge", "ultra" }, { "rpm", 40000 }, { "seconds", 259200 } });
	for (int k = 0; k < 6; ++k) {
		wait(*l, 43200.0);
		show("12 h on");
	}
	wait(*l, 600.0);
	show("at rest");
	ok(*l, { { "do", "lid" }, { "ultracentrifuge", "ultra" }, { "open", true } });
	ok(*l, { { "do", "unload" }, { "ultracentrifuge", "ultra" }, { "item", "a" } });
	const auto rests = [&](const char *species) {
		for (const lab::SubstanceView &c : item(*l, "a").contents) {
			if (c.species == species && !c.wall) {
				return c.rests_ml;
			}
		}
		return -1.0;
	};
	const double pet = rests("pet"), pmma = rests("pmma");
	CHECK(rests("nylon_66") == doctest::Approx(item(*l, "a").condensed_ml)); // (the top's 1.17 bears it still)
	CHECK(pmma > 3.0);
	CHECK(pmma < item(*l, "a").condensed_ml - 0.5);
	CHECK(pet > 0.3);
	CHECK(pet < 1.2);
	// out of the rotor the gradient stays, and each band in it
	wait(*l, 600.0);
	show("10 min on the bench");
	wait(*l, 3600.0);
	show("an hour more");
	CHECK(std::abs(rests("pet") - pet) < 0.05);
	CHECK(std::abs(rests("pmma") - pmma) < 0.1);
}

TEST_CASE("micropipette: 0.2 mL to its ring, drawn where its tip stands: three drops of a thin slice of a tube on the refractometer (Stage 508)") {
	const lab::glass::Vessel *g = lab::glass::find("pipette", 0.2);
	REQUIRE(g != nullptr);
	CHECK(g->level(0.2) == doctest::Approx(9.0).epsilon(0.01)); // (its ring 90 mm up)
	CHECK(g->height == doctest::Approx(12.5));
	auto l = open(bench(tube("a", 30, 4.5, 0.0) + R"(, {"id": "micro", "kind": "vessel", "glassware": "pipette", "volume_ml": 0.2, "wall": "glass", "wall_g": 0.8, "at": [34, 4]}, {"id": "refractometer", "kind": "refractometer", "at": [44, 22]})"));
	ok(*l, { { "do", "fill" }, { "item", "micro" }, { "from", "a" }, { "at_mm", 20 } });
	CHECK(item(*l, "micro").condensed_ml == doctest::Approx(0.2).epsilon(0.01));
	ok(*l, { { "do", "sample" }, { "refractometer", "refractometer" }, { "from", "micro" } });
	const lab::ItemView r = item(*l, "refractometer");
	REQUIRE(r.sample.nd);
	CHECK(*r.sample.nd == doctest::Approx(1.3330).epsilon(0.0003));
}

TEST_CASE("measured: caesium chloride's density by its index is Ifft's line, 10.8601 n - 13.4974 at 25 C (Stage 508)") {
	// J. B. Ifft's thesis (Caltech, 1962), Table VII: the straight line through four solutions of 1.25 to 1.90 g/mL, weighed
	// in a micropipette and read on a Zeiss refractometer; within 0.002 g/mL
	const chem::SpeciesTable &t = *lab::builtin_tables().species;
	const auto solution = [&](double molality) {
		chem::CellState c;
		c.amount.assign(static_cast<size_t>(t.species_count()), 0);
		c.particles.assign(static_cast<size_t>(t.species_count()), 0);
		c.amount[static_cast<size_t>(t.find("water").index)] = static_cast<int64_t>(1000.0 / 18.015 / chem::MOL_PER_QUANTUM * 1e-3);
		for (const char *ion : { "caesium_ion", "chloride_ion" }) {
			c.amount[static_cast<size_t>(t.find(ion).index)] = static_cast<int64_t>(molality * 1e-3 / chem::MOL_PER_QUANTUM);
		}
		return c;
	};
	const double air = lab::instruments::air_index(lab::instruments::refractometer(), 298.15, 101325.0);
	for (const double m : { 2.2, 3.0, 4.0, 5.0, 6.0, 8.0, 10.0 }) {
		const chem::CellState c = solution(m);
		double rho = 0.0, cool = 0.0;
		REQUIRE(chem::liquid_density(t, c, 298.15, rho));
		REQUIRE(chem::liquid_density(t, c, 293.15, cool));
		const double n = lab::refraction::index_d(t, c, 298.15) / air, n20 = lab::refraction::index_d(t, c, 293.15) / air;
		MESSAGE(m << " mol/kg: " << rho * 1e-3 << " g/mL, n " << n << ": the line's " << 10.8601 * n - 13.4974 << "; at 20 C " << cool * 1e-3 << ", n " << n20 << ", the line's " << 10.8601 * n20 - 13.4974);
		CHECK(std::abs(10.8601 * n - 13.4974 - rho * 1e-3) < 0.006);
	}
}
