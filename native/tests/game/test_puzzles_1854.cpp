// (Stage 1854, docs/TDD_1854_TAPS_IN_PUZZLES.md) a tap and its sink in place of the jugs: "Too much salt" and "Rinse, and rinse again"
#include <doctest/doctest.h>

#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

using nlohmann::json;

namespace {

std::unique_ptr<lab::Lab> bench(const std::string &id) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/puzzles/" + id + ".json");
	REQUIRE(static_cast<bool>(in));
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	auto l = lab::Lab::open(text.str(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void must(lab::Lab &l, const json &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command.dump(), why), command.dump() << ": " << why);
	REQUIRE_FALSE(l.failed());
}

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return lab::ItemView{};
}

void wait(lab::Lab &l, double s) { must(l, { { "do", "wait" }, { "seconds", s } }); }

bool met(const lab::Lab &l, const std::string &goal) {
	for (const lab::Goal &g : l.view().goals) {
		if (g.id == goal) {
			return g.met;
		}
	}
	FAIL("no goal " << goal);
	return false;
}

bool all_met(const lab::Lab &l) {
	const auto goals = l.view().goals;
	return std::all_of(goals.begin(), goals.end(), [](const lab::Goal &g) { return g.met; });
}

bool spoilt(const lab::Lab &l) {
	const auto spoils = l.view().spoils;
	return std::any_of(spoils.begin(), spoils.end(), [](const lab::Goal &g) { return g.spoilt; });
}

// under the tap, filled to `ml` of liquid, and back beside the sink
void fill(lab::Lab &l, const char *id, int under, double ml) {
	must(l, { { "do", "place" }, { "item", id }, { "at", { under, 23 } } });
	must(l, { { "do", "fill" }, { "tap", "tap" }, { "to_ml", ml } });
	wait(l, 30);
}

void stirred(lab::Lab &l, const char *id, double s) {
	must(l, { { "do", "stir" }, { "vessel", id }, { "on", true } });
	wait(l, s);
	must(l, { { "do", "stir" }, { "vessel", id }, { "on", false } });
	wait(l, 30);
}

// off into the sink, from beside it
void pour_off(lab::Lab &l, const char *id, int beside) {
	must(l, { { "do", "place" }, { "item", id }, { "at", { beside, 23 } } });
	must(l, { { "do", "pour" }, { "from", id }, { "to", "tap" }, { "all", true } });
	wait(l, 20);
}

double solid(const lab::Lab &l) { return lab::grams(item(l, "salt"), "sodium_chloride"); }
double away(const lab::Lab &l) { return lab::grams_in(item(l, "tap"), "drain", "sodium_ion"); }
double used(const lab::Lab &l) { return lab::grams_in(item(l, "tap"), "drain", "water") + lab::grams_in(item(l, "tap"), "sink", "water"); }
double chloride(const lab::Lab &l) { return lab::grams(item(l, "dish"), "chloride_ion"); }

} // namespace

TEST_CASE("puzzles: 11, too much salt: a fill takes some 16 g however long it is stirred; poured into the sink and filled again, 45 g has gone in four or five; solid salt never counts (Stage 1854)") {
	auto l = bench("too_much_salt");
	const double bed = item(*l, "salt").bed_ml();
	MESSAGE("the bed stands at " << bed << " mL");
	CHECK(bed == doctest::Approx(45.0).epsilon(0.03)); // nine tenths of the 50 mL beaker (the user)
	fill(*l, "salt", 18, 45);
	stirred(*l, "salt", 300);
	const double after_5 = solid(*l);
	stirred(*l, "salt", 900);
	CHECK(solid(*l) == doctest::Approx(after_5).epsilon(0.01)); // full: the time is not what it lacks
	CHECK(49.0 - solid(*l) == doctest::Approx(16.0).epsilon(0.05));
	int fills = 1;
	for (pour_off(*l, "salt", 14); !all_met(*l) && fills < 10; ++fills) {
		MESSAGE(fills << " fills: " << away(*l) << " g of sodium gone, " << solid(*l) << " g of salt lying");
		fill(*l, "salt", 18, 45);
		stirred(*l, "salt", 300);
		pour_off(*l, "salt", 14);
	}
	MESSAGE("met after " << fills << " fills: " << away(*l) << " g of sodium, " << solid(*l) << " g of salt lying");
	CHECK(all_met(*l));
	CHECK(fills >= 4);
	CHECK(fills <= 5);
	CHECK(lab::grams_in(item(*l, "tap"), "drain", "sodium_chloride") < 0.5); // (what lay solid stayed in the beaker)
}

TEST_CASE("puzzles: 11, too much salt: with the sodium of a beakerful or two gone the goal is not met, and the last gram is not asked for (Stage 1854)") {
	auto l = bench("too_much_salt");
	for (int k = 0; k < 2; ++k) {
		fill(*l, "salt", 18, 45);
		stirred(*l, "salt", 300);
		pour_off(*l, "salt", 14);
	}
	CHECK_FALSE(all_met(*l));
	CHECK(away(*l) > 5.0);
	const double all = 49.0 * 22.98977 / 58.443;
	CHECK(all - 17.7 > 1.5); // (some 4 g of salt may stay in the beaker)
}

TEST_CASE("puzzles: 9, sand from a small dish at the tap: five rinses leave under 1 % of the salt with water to spare, six too, four do not; the tap left running spends its 100 mL first, wide open or a little (Stage 1854)") {
	const double salt = chloride(*bench("small_jug"));
	CHECK(salt == doctest::Approx(1.347).epsilon(0.01));
	for (const int rinses : { 1, 4, 5, 6, 7 }) {
		CAPTURE(rinses);
		auto l = bench("small_jug");
		CHECK_FALSE(all_met(*l));
		for (int k = 0; k < rinses; ++k) {
			fill(*l, "dish", 22, 21);
			pour_off(*l, "dish", 18);
		}
		MESSAGE(rinses << " rinses: " << 100.0 * chloride(*l) / salt << " % of the salt left, " << used(*l) << " g of water used");
		CHECK(lab::grams(item(*l, "dish"), "quartz") > 19.0);
		CHECK(met(*l, "sand") == (rinses >= 5));
		CHECK(met(*l, "little_water"));
		CHECK_FALSE(spoilt(*l));
	}
	for (const double open : { 1.0, 0.3, 0.1 }) {
		CAPTURE(open);
		auto l = bench("small_jug");
		must(*l, { { "do", "place" }, { "item", "dish" }, { "at", { 22, 23 } } });
		must(*l, { { "do", "cap" }, { "item", "tap" }, { "to", open } });
		bool won = false;
		for (int k = 0; k < 600 && !met(*l, "sand"); ++k) {
			wait(*l, 0.1);
			won = won || all_met(*l);
		}
		// (the tap shut at once as the sand is clean: what stands in the sink still goes down)
		must(*l, { { "do", "cap" }, { "item", "tap" }, { "to", 0 } });
		wait(*l, 60);
		MESSAGE("open " << open << ": the sand clean with " << used(*l) << " g of water gone");
		CHECK(met(*l, "sand"));
		CHECK_FALSE(met(*l, "little_water"));
		CHECK(spoilt(*l));
		CHECK_FALSE(won);
	}
}

TEST_CASE("puzzles: 9: the row of the water says how much has been used so far, and is as wide at 100 mL as at none; past it, lost: the card names it (Stage 1854)") {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/puzzles/small_jug.json");
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	auto ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto frames = [&](int n) {
		for (int k = 0; k < n; ++k) {
			ui->frame(1.0 / 60.0);
		}
	};
	const auto row = [&]() {
		const lab::DrawList &d = ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text) {
				const std::string s(d.text.c_str() + c.first);
				if (s.rfind("no more than 100 mL of water used: ", 0) == 0) {
					return std::atoi(s.c_str() + 35);
				}
			}
		}
		return -1;
	};
	const auto wide = [&]() {
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name == "goals:little_water") {
				return e.w;
			}
		}
		FAIL("no row");
		return 0.0f;
	};
	const auto say = [&](const json &c) { REQUIRE_MESSAGE(ui->lab().command(c.dump(), why), c.dump() << ": " << why); };
	frames(60);
	CHECK(row() == 0);
	const float w = wide();
	say({ { "do", "place" }, { "item", "dish" }, { "at", { 22, 23 } } });
	say({ { "do", "fill" }, { "tap", "tap" }, { "to_ml", 21 } });
	say({ { "do", "wait" }, { "seconds", 30 } });
	say({ { "do", "pour" }, { "from", "dish" }, { "to", "tap" }, { "all", true } });
	say({ { "do", "wait" }, { "seconds", 20 } });
	frames(30);
	const int one = row();
	MESSAGE("one rinse: " << one << " mL");
	CHECK(one > 5);
	CHECK(one < 20);
	CHECK(wide() == doctest::Approx(w));
	CHECK_FALSE(spoilt(ui->lab()));
	say({ { "do", "cap" }, { "item", "tap" }, { "to", 0.5 } });
	say({ { "do", "wait" }, { "seconds", 3 } });
	say({ { "do", "cap" }, { "item", "tap" }, { "to", 0 } });
	CHECK(used(ui->lab()) > 100.0);
	CHECK(spoilt(ui->lab())); // (its card stands over the screen until it is answered)
}

// a hand that tips and does not stop: what lies solid goes over the lip with the last of the liquid
namespace {
void tipped_out(lab::Lab &l, const char *id) {
	must(l, { { "do", "hold" }, { "item", id }, { "over", "tap" } });
	for (int k = 0; k < 60; ++k) {
		must(l, { { "do", "pour" }, { "from", id }, { "rate", 1.0 } });
		wait(l, 0.5);
	}
	must(l, { { "do", "unpour" }, { "item", id } });
}
} // namespace

TEST_CASE("puzzles: 11, too much salt: tipped out salt and all, it lies in the sink and is not lost: the tap run over it takes it down dissolved (Stage 1854)") {
	auto l = bench("too_much_salt");
	fill(*l, "salt", 18, 25);
	tipped_out(*l, "salt");
	CHECK(solid(*l) < 1.0);
	CHECK(lab::grams_in(item(*l, "tap"), "sink", "sodium_chloride") > 30.0);
	CHECK_FALSE(all_met(*l));
	must(*l, { { "do", "place" }, { "item", "salt" }, { "at", { 12, 23 } } });
	must(*l, { { "do", "cap" }, { "item", "tap" }, { "to", 1 } });
	wait(*l, 60);
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 9: the sand tipped into the sink with the water is lost, and the card says so; poured off it by rinses, no card comes (Stage 1854)") {
	auto l = bench("small_jug");
	CHECK_FALSE(spoilt(*l));
	fill(*l, "dish", 22, 21);
	tipped_out(*l, "dish");
	CHECK(lab::grams(item(*l, "dish"), "quartz") < 15.0);
	CHECK(spoilt(*l));
}
