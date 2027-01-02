// A secret puzzle stays solvable (GAME_SPEC §13.10 secret, §13.7 Puzzles; Stage 1402, Playtest's finding on main
// a01ebe8a8: Stage 1362's secrecy hid puzzle 18's weights, which its walk-through reads). The walk-through is the oracle:
// a hand that decides by nothing but what the screen tells (a vessel's details, chosen by the right button) follows its
// steps and meets the goals; what each secret bench keeps is its own data's (limits.secret's rules).
#include "lab/a11y.hpp"
#include "lab/lab.hpp"
#include "lab/limits.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include <doctest/doctest.h>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cmath>
#include <memory>
#include <regex>
#include <string>

namespace {

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	explicit Hand(const std::string &puzzle) {
		std::string why;
		ui = lab::Ui::open(pupil::read("data/puzzles/" + puzzle + ".json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->frame(1.0 / 60.0);
		ui->whole_view();
		ui->frame(1.0 / 60.0);
	}
	// what the screen tells of an item: its details, the right button on it
	std::string details(const std::string &item) {
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(ui->locate("item:" + item, x, y), item);
		ui->pointer(x, y, false, lab::Ui::ModRight);
		ui->pointer(x, y, true, lab::Ui::ModRight);
		ui->pointer(x, y, false, lab::Ui::ModRight);
		ui->frame(1.0 / 60.0);
		std::string out;
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name == "readout:rows") {
				out = e.value;
			}
		}
		ui->key(lab::Ui::KeyEscape);
		ui->frame(1.0 / 60.0);
		return out;
	}
	void must(const nlohmann::json &c) {
		std::string why;
		REQUIRE_MESSAGE(ui->lab().command(c.dump(), why), c.dump() << ": " << why);
	}
	// the "Tip the solid" chip: the hand names no substance; the screen takes the first solid it holds, as its chip does
	void tip_solid(const std::string &from, const std::string &to) {
		const lab::LabView v = ui->lab().view();
		const auto it = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == from; });
		REQUIRE(it != v.items.end());
		const auto solid = std::find_if(it->contents.begin(), it->contents.end(), [](const lab::SubstanceView &s) { return s.phase == 's' && !s.wall; });
		REQUIRE(solid != it->contents.end());
		must({ { "do", "tip" }, { "from", from }, { "to", to }, { "species", solid->species }, { "all", true } });
		must({ { "do", "wait" }, { "seconds", 5 } });
		ui->frame(1.0 / 60.0);
	}
	bool solved() {
		const auto &g = ui->lab().view().goals;
		return !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
	}
};

// a number the details tell before `unit` ("27.00 g in it", "60.10 mL solids and liquids"); none: NaN
double told(const std::string &details, const std::string &after) {
	std::smatch m;
	if (std::regex_search(details, m, std::regex("(-?[0-9]+\\.?[0-9]*) " + after))) {
		return std::stod(m[1].str());
	}
	return std::nan("");
}

} // namespace

TEST_CASE("secret walk-throughs: 18, heavier for its size, by what the screen tells: each lump weighed, into the glass, the rise read, sorted by weight over room (Stage 1402)") {
	Hand h("heavier_for_size");
	for (const char *lump : { "lump_1", "lump_2", "lump_3", "lump_4", "lump_5" }) {
		CAPTURE(lump);
		const std::string of_lump = h.details(lump);
		const double g = told(of_lump, "g in it"); // the walk-through: every lump's weight is shown
		REQUIRE_MESSAGE(!std::isnan(g), "no weight told: " << of_lump);
		CHECK_MESSAGE(std::isnan(told(of_lump, "mL solids and liquids")), "its room told, which the glass is for: " << of_lump);
		const double before = told(h.details("cylinder"), "mL solids and liquids"); // the glass's water, read
		REQUIRE_MESSAGE(!std::isnan(before), "the glass tells no level");
		h.tip_solid(lump, "cylinder");
		const double rise = told(h.details("cylinder"), "mL solids and liquids") - before;
		REQUIRE(rise >= 1.0);
		const double per_ml = g / rise;
		const char *tray = per_ml < 5.0 ? "tray_al" : (per_ml < 9.6 ? "tray_fe" : "tray_pb"); // between the trays' labels
		MESSAGE(lump << ": " << g << " g, the water up " << rise << " mL, " << per_ml << " g in each mL, to " << tray);
		h.tip_solid("cylinder", tray);
	}
	CHECK(h.solved());
}

TEST_CASE("secret walk-throughs: a bench's secret rules are read, written back and the stricter kept; a rule naming something unknown is refused (Stage 1402)") {
	lab::Limits l;
	std::string why;
	REQUIRE(lab::limits_from(nlohmann::json::parse(R"({"secret": [{"hides": ["contents"]}, {"items": ["a"], "hides": ["volume"]}]})"), l, why));
	CHECK(l.hides("a", "contents"));
	CHECK(l.hides("a", "volume"));
	CHECK(l.hides("b", "contents"));
	CHECK_FALSE(l.hides("b", "volume"));
	CHECK_FALSE(l.hides("a", "mass"));
	lab::Limits again;
	REQUIRE(lab::limits_from(lab::limits_json(l), again, why));
	CHECK(again == l);
	lab::Limits plain;
	REQUIRE(lab::limits_from(nlohmann::json::parse(R"({"secret": true})"), plain, why));
	CHECK_FALSE(plain.hides("b", "mass")); // (true: contents, volume, ph, pressure, conductivity; Stage 1424, q1472)
	CHECK(plain.hides("b", "volume"));
	const lab::Limits both = lab::strictest(l, plain);
	CHECK(both.hides("b", "volume"));
	CHECK_FALSE(both.hides("b", "mass"));
	CHECK(both.hides("a", "volume"));
	CHECK_FALSE(lab::limits_from(nlohmann::json::parse(R"({"secret": {"hides": ["colour"]}})"), l, why));
	CHECK(why.find("colour") != std::string::npos);
}

TEST_CASE("secret walk-throughs: at a person's pace: puzzle 18's lump, the hand gliding to it and right-clicking, tells its weight and not its room (Stage 1402)") {
	Hand h("heavier_for_size");
	float x = 0.0f, y = 0.0f;
	REQUIRE(h.ui->locate("item:lump_3", x, y));
	for (int f = 1; f <= 30; ++f) {
		const float s = static_cast<float>(f) / 30.0f;
		h.ui->pointer(960.0f + (x - 960.0f) * s, 700.0f + (y - 700.0f) * s, false);
		h.ui->frame(1.0 / 60.0);
	}
	h.ui->pointer(x, y, true, lab::Ui::ModRight);
	h.ui->frame(1.0 / 60.0);
	h.ui->pointer(x, y, false, lab::Ui::ModRight);
	std::string rows;
	for (int f = 0; f < 20; ++f) {
		h.ui->frame(1.0 / 60.0);
		for (const lab::a11y::Element &e : h.ui->elements()) {
			rows = e.name == "readout:rows" ? e.value : rows;
		}
		CHECK_MESSAGE(rows.find("aluminium") == std::string::npos, rows);
		CHECK_MESSAGE(rows.find("mL solids and liquids") == std::string::npos, rows);
	}
	CHECK_MESSAGE(told(rows, "g in it") > 2.6, rows); // (2.7 g of aluminium, its weight told; Stage 1540 made the lumps whole millilitres)
}

TEST_CASE("secret walk-throughs: no secret puzzle's vessel tells both its weight and its room, so its density is a road, not a reading; its weight is told (Stage 1424)") {
	// (q1472: weight to 0.01 g beside room to 0.01 mL is density to 0.001 g/mL: salt water, acid, caustic soda and water told
	// apart by reading two numbers, puzzle 18's lesson for nothing)
	for (const char *puzzle : { "hold_salt", "full_or_not", "heavier_for_size", "acid_or_water", "acid_water_base", "four_clear_cups", "two_dyes", "other_half", "one_dye_a_little_base", "rust_tells", "sharp_or_deep", "sharp_and_deep", "who_goes_first" }) {
		CAPTURE(puzzle);
		Hand h(puzzle);
		bool weighed = false;
		for (const lab::ItemView &v : h.ui->lab().view().items) {
			if (v.kind != "vessel" || v.contents.empty()) {
				continue;
			}
			CAPTURE(v.id);
			const std::string d = h.details(v.id);
			const bool weight = !std::isnan(told(d, "g in it")), room = !std::isnan(told(d, "mL solids and liquids")) || d.find("+ mL") != std::string::npos; // (its room, or its record)
			CHECK_MESSAGE(!(weight && room), d);
			weighed = weighed || weight;
		}
		CHECK(weighed);
	}
}

// (Stage 1740, the review minor of 1729) The density jar of 17a, 17b and 18 tells its details to a right-click at its centre: nothing else stands there
// (a goal's label above a tray covered it when 18's jar stood at row 21, the square 17a and 17b's stands at; so 18's stays at row 22).
TEST_CASE("the density jar of 17a, 17b and 18 opens its details to a right-click at its centre (Stage 1740)") {
	for (const char *puzzle : { "same_room", "same_weight", "heavier_for_size" }) {
		CAPTURE(puzzle);
		Hand h(puzzle);
		const std::string d = h.details("cylinder");
		CHECK_MESSAGE(!std::isnan(told(d, "mL solids and liquids")), "the jar's details were not opened: [" << d << "]");
	}
}
