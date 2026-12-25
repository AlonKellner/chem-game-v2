// The room's water (GAME_SPEC §6, The room's water; Stage 256, docs/TDD_256_ROOM_HUMIDITY.md): a bench's room air
// holds water vapour at its relative humidity (45 % unless the bench says, 0: dry), of the table's own saturation at
// the room's temperature; a vessel open to the room starts with that air. Copper sulfate's blue crystals keep their
// water in an ordinary laboratory's air and lose it to the trihydrate in air drier than their own equilibrium
// (Cotti et al. 2024: 10 mbar at 25 C, some 30 % of saturation at 20 C).
#include "lab/bubbles.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <string>

namespace {

std::string bench(const std::string &room, const std::string &contents) {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000)" + room + R"(},
		"items": [
			{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [8, 7])" +
			contents + R"(}
		]})";
}

std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto made = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

const lab::ItemView &dish(const lab::LabView &view) {
	for (const lab::ItemView &v : view.items) {
		if (v.id == "dish") {
			return v;
		}
	}
	FAIL("no dish");
	return view.items.front();
}

double amount(const lab::LabView &view, const std::string &species, char phase, bool grams) {
	double out = 0.0;
	for (const lab::SubstanceView &s : dish(view).contents) {
		out += s.species == species && s.phase == phase && !s.wall ? (grams ? s.g : s.mol) : 0.0;
	}
	return out;
}

double gas_mol(const lab::LabView &view) {
	double out = 0.0;
	for (const lab::SubstanceView &s : dish(view).contents) {
		out += s.phase == 'g' ? s.mol : 0.0;
	}
	return out;
}

} // namespace

TEST_CASE("room: its air holds water vapour at the bench's relative humidity, 45 % unless it says, of the table's own saturation at its temperature; an empty vessel starts with that air (Stage 256)") {
	const double saturated = lab::bubbles::saturation_pressure_in(293.15, 101325.0) / 101325.0; // (one atmosphere, the room's unless a bench says)
	CHECK(saturated > 0.022);
	CHECK(saturated < 0.024); // (water at 20 C: 2.34 kPa)
	for (const auto &[room, share] : { std::pair<std::string, double>{ "", 0.45 }, { R"(, "humidity_pct": 60)", 0.60 }, { R"(, "humidity_pct": 0)", 0.0 } }) {
		INFO(room);
		auto l = open(bench(room, ""));
		const lab::LabView view = l->view();
		const double steam = amount(view, "steam", 'g', false), all = gas_mol(view);
		REQUIRE(all > 0.0);
		CHECK(std::fabs(steam / all - share * saturated) < 1e-6);
	}
	// a humidity past its range is refused
	std::string why;
	CHECK(lab::Lab::open(bench(R"(, "humidity_pct": 101)", ""), why) == nullptr);
	CHECK(lab::Lab::open(bench(R"(, "humidity_pct": -1)", ""), why) == nullptr);
}

TEST_CASE("room: blue crystals in an open dish keep their water a day in an ordinary laboratory's air, and lose it to the pale trihydrate in air drier than their own equilibrium (Stage 256)") {
	// (the measured equilibrium, Cotti et al. 2024 (docs/DATA_SOURCES.md): 10 mbar at 25 C; the table's own 7.0 hPa at
	// 20 C, 30 % of saturation: the model's, held by chem_tests' measured "copper sulfate's hydrates")
	const std::string crystals = R"(, "contents": {"copper_sulfate_pentahydrate": {"g": 2, "particles": 1000}})";
	const auto after_a_day = [&](const std::string &room) {
		auto l = open(bench(room, crystals));
		must(*l, R"({"do": "wait", "seconds": 86400})");
		const lab::LabView view = l->view();
		return std::pair<double, double>{ amount(view, "copper_sulfate_pentahydrate", 's', true), amount(view, "copper_sulfate_trihydrate", 's', true) };
	};
	const auto [kept, lost] = after_a_day(""); // 45 %
	MESSAGE("at 45 %: " << kept << " g of the pentahydrate, " << lost << " g of the trihydrate");
	CHECK(kept > 1.999);
	CHECK(lost < 1e-3);
	const auto [kept_40, lost_40] = after_a_day(R"(, "humidity_pct": 40)");
	MESSAGE("at 40 %: " << kept_40 << " g, " << lost_40 << " g");
	CHECK(kept_40 > 1.999);
	const auto [kept_20, lost_20] = after_a_day(R"(, "humidity_pct": 20)");
	MESSAGE("at 20 %: " << kept_20 << " g, " << lost_20 << " g");
	CHECK(lost_20 > 0.5);
	const auto [kept_dry, lost_dry] = after_a_day(R"(, "humidity_pct": 0)");
	MESSAGE("dry: " << kept_dry << " g, " << lost_dry << " g");
	CHECK(lost_dry > 1.0);
}

TEST_CASE("room: a vessel's pH and conductivity are read of a solution of a drop or more; a film of dew reads nothing, a drop does (Stage 256)") {
	// (the user's choice: a probe dips into a solution; a few quanta of ions in a film are no reading)
	const auto read = [&](double water_g) {
		auto l = open(bench("", R"(, "contents": {"water": {"g": )" + std::to_string(water_g) + R"(}, "sodium_chloride": {"g": )" + std::to_string(water_g * 0.01) + "}}"));
		const lab::ItemView v = dish(l->view());
		return std::pair<bool, bool>{ v.ph.has_value(), v.us_cm.has_value() };
	};
	const auto [film_ph, film_us] = read(0.01); // 0.01 mL: a film
	CHECK_FALSE(film_ph);
	CHECK_FALSE(film_us);
	const auto [drop_ph, drop_us] = read(0.1); // two drops
	CHECK(drop_ph);
	CHECK(drop_us);
}
