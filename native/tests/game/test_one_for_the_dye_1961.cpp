// (Stage 1961, docs/TDD_1961_ONE_FOR_THE_DYE.md) puzzle 48a: the number a dye finds in one half of an acid, run from a burette into the other
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

using nlohmann::json;

namespace {

void must(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
std::unique_ptr<lab::Lab> bench(unsigned seed) {
	json b = json::parse(pupil::read("data/puzzles/one_for_the_dye.json"));
	b["seed"] = seed;
	std::string why;
	auto l = lab::Lab::open(b.dump(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
bool met(const lab::Lab &l) {
	const lab::LabView v = l.view();
	REQUIRE(v.goals.size() == 1);
	return v.goals[0].met;
}
double mmol(const lab::Lab &l, const std::string &id, const std::string &species, double g_mol) {
	const lab::LabView v = l.view();
	const lab::ItemView *i = lab::item_of(v, id);
	REQUIRE_MESSAGE(i != nullptr, id);
	return lab::grams(*i, species) / g_mol * 1e3;
}
double soda(const lab::Lab &l, const std::string &id) { return mmol(l, id, "sodium_ion", 22.98977); }
double acid(const lab::Lab &l, const std::string &id) { return mmol(l, id, "chloride_ion", 35.453); }
void wait(lab::Lab &l, double s) {
	must(l, { { "do", "wait" }, { "seconds", s } });
}
void cap(lab::Lab &l, double to) {
	must(l, { { "do", "cap" }, { "item", "burette" }, { "to", to } });
}
// run from the burette into `to` until `done`: fast, then a little at a time near the end; the seconds it ran
template <typename Left>
double run_in(lab::Lab &l, const std::string &to, const Left &left_mmol) {
	must(l, { { "do", "attach" }, { "item", "burette" }, { "to", to } });
	double s = 0.0;
	for (int k = 0; k < 4000 && left_mmol() > 0.0; ++k) {
		const bool near = left_mmol() < 0.1;
		cap(l, near ? 0.05 : 0.3);
		wait(l, near ? 0.2 : 0.5);
		s += near ? 0.2 : 0.5;
	}
	cap(l, 0.0);
	wait(l, 5);
	must(l, { { "do", "detach" }, { "item", "burette" } });
	return s;
}
// half of the cup into the flask with the dye, the burette filled, soda in until the acid of the flask is spent: what it took, mmol
double number_found(lab::Lab &l) {
	must(l, { { "do", "fill" }, { "item", "pipette" }, { "from", "acid" } });
	must(l, { { "do", "attach" }, { "item", "pipette" }, { "to", "flask" } });
	wait(l, 40);
	must(l, { { "do", "detach" }, { "item", "pipette" } });
	must(l, { { "do", "pour" }, { "from", "dye" }, { "to", "flask" }, { "ml", 1 } });
	must(l, { { "do", "pour" }, { "from", "base" }, { "to", "burette" }, { "ml", 45 } });
	// (stopped as a player stops it: as the dye is more blue than yellow)
	const auto blue = [&] { return mmol(l, "flask", "bromothymol_blue_dianion", 622.0) > mmol(l, "flask", "bromothymol_blue_ion", 623.0); };
	run_in(l, "flask", [&] { return blue() ? 0.0 : std::max(acid(l, "flask") - soda(l, "flask"), 1.0e-3); });
	CHECK(blue());
	CHECK(std::abs(acid(l, "flask") - soda(l, "flask")) < 0.02); // (0.1 mL: the dye tells the end)
	return soda(l, "flask");
}

} // namespace

TEST_CASE("one for the dye: two draws are solved by the same way, and the first one's number fails in the second (Stage 1961)") {
	double first = 0.0;
	for (const unsigned seed : { 1u, 2u }) {
		auto l = bench(seed);
		const double number = number_found(*l);
		MESSAGE("draw " << seed << ": " << number / 0.2 << " mL");
		run_in(*l, "acid", [&] { return number - soda(*l, "acid"); });
		CHECK(met(*l));
		if (seed == 1u) {
			first = number;
		} else {
			CHECK(first - number > 0.2); // (more than a millilitre apart)
			auto other = bench(seed);
			number_found(*other);
			run_in(*other, "acid", [&] { return first - soda(*other, "acid"); });
			CHECK_FALSE(met(*other));
		}
	}
}

TEST_CASE("one for the dye: with the dye in the cup its acid is used up and the goal is not met (Stage 1961)") {
	auto l = bench(0);
	must(*l, { { "do", "pour" }, { "from", "dye" }, { "to", "acid" }, { "ml", 1 } });
	must(*l, { { "do", "pour" }, { "from", "base" }, { "to", "burette" }, { "ml", 45 } });
	run_in(*l, "acid", [&] { return acid(*l, "acid") - soda(*l, "acid"); });
	CHECK(soda(*l, "acid") == doctest::Approx(acid(*l, "acid")).epsilon(0.01));
	CHECK_FALSE(met(*l));
}

TEST_CASE("one for the dye: the cup as it stands, or with too much soda, is not it (Stage 1961)") {
	auto l = bench(0);
	CHECK_FALSE(met(*l));
	must(*l, { { "do", "pour" }, { "from", "base" }, { "to", "acid" }, { "all", true } });
	wait(*l, 5);
	CHECK_FALSE(met(*l));
}

TEST_CASE("one for the dye: the burette's volume is told, and what would stand in for the dye is not (Stage 1961)") {
	auto l = bench(1);
	const lab::LabView v = l->view();
	REQUIRE(v.secret);
	for (const char *id : { "acid", "flask", "burette", "base" }) {
		CAPTURE(id);
		CHECK_FALSE(v.limits.hides(id, "volume"));
		for (const char *what : { "contents", "ph", "conductivity", "mass", "pressure" }) {
			CAPTURE(what);
			CHECK(v.limits.hides(id, what));
		}
	}
}
