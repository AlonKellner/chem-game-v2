// The readings' own knobs (GAME_SPEC §13.19 "The readings' knobs"; Stage 405, docs/TDD_405_READINGS_KNOBS.md): I1a-f,
// each an instrument's, a vessel's or a spectrophotometer's, set for the bench, an area or one item. Off: an instrument
// without its offset (I1a), every digit (I1b), a thermometer at once (I1c), every mark and scale true (I1d), a
// spectrophotometer at its wavelength set (I1e), a hand's aim exact (I1f). On, every lab as it was.
#include "lab/instruments.hpp"
#include "lab/knobs.hpp"
#include "lab/lab.hpp"
#include "lab/notebook.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

namespace {

using nlohmann::json;
using lab::ItemView;

std::unique_ptr<lab::Lab> open(const std::string &bench) {
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}

ItemView item(const lab::LabView &v, const std::string &id) {
	const auto at = std::find_if(v.items.begin(), v.items.end(), [&](const ItemView &x) { return x.id == id; });
	REQUIRE(at != v.items.end());
	return *at;
}

const char *const READINGS[] = { "reading.error", "reading.resolution", "reading.lag", "reading.tolerance", "reading.wavelength", "reading.hand" };

// a balance; a beaker of water at 60 C cooling, its marks; an acid; a burette, a pipette, a cylinder; by instruments,
// its seed `seed`; `extra` the bench's own fields
std::string bench(uint64_t seed, const std::string &extra = "") {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "readings": "instruments", "seed": )" + std::to_string(seed) + "," +
		extra + R"(
		"items": [
			{"id": "scale", "kind": "balance", "model": "analytical", "at": [24, 12]},
			{"id": "hot", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [8, 7], "celsius": 60,
				"contents": {"water": {"g": 100}}},
			{"id": "acid", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [12, 9],
				"contents": {"water": {"g": 24.05}, "sulfuric_acid_aq": {"mol": 0.025}}},
			{"id": "jar", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [16, 9],
				"contents": {"copper_sulfate_pentahydrate": {"g": 10, "particles": 100000}}},
			{"id": "dry", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [20, 7]},
			{"id": "pipette", "kind": "vessel", "glassware": "pipette", "volume_ml": 25, "wall": "glass", "wall_g": 20, "at": [1, 0]},
			{"id": "cylinder", "kind": "vessel", "glassware": "measuring_cylinder", "volume_ml": 100, "wall": "glass", "wall_g": 120, "at": [4, 0],
				"contents": {"water": {"g": 47.3}}}
		]})";
}

// the knobs off, as a bench's: {"reading.error": false, ...}
std::string off(std::initializer_list<const char *> ids) {
	json k = json::object();
	for (const char *id : ids) {
		k[id] = false;
	}
	return R"("knobs": )" + k.dump() + ",";
}

// the dry beaker weighed: on the balance
void weigh(lab::Lab &l) {
	ok(l, { { "do", "weigh" }, { "balance", "scale" }, { "vessel", "dry" }, { "onto", true } });
}

} // namespace

TEST_CASE("knobs I1: six readings' knobs, kind observation, in a readings group of their own; not the model's; the textbook and perfect instruments hold them all (Stage 405)") {
	for (const char *id : READINGS) {
		const lab::knobs::Def *d = lab::knobs::find(id);
		REQUIRE_MESSAGE(d != nullptr, id);
		CHECK(d->kind == "observation");
		CHECK(lab::knobs::group_of(*d) == "readings");
		CHECK_FALSE(lab::knobs::is_model(*d)); // (an item's and an area's too)
		for (const char *preset : { "textbook", "perfect_instruments" }) {
			const lab::knobs::Preset *p = lab::knobs::find_preset(preset);
			REQUIRE(p != nullptr);
			CHECK_MESSAGE(std::find(p->off.begin(), p->off.end(), id) != p->off.end(), preset << " " << id);
		}
	}
	CHECK(lab::knobs::find_preset("perfect_instruments")->off.size() == std::size(READINGS));
}

TEST_CASE("knobs I1: perfect instruments read the truth to every digit, whatever the bench's seed; with them on, two seeds read otherwise (Stage 405)") {
	const auto reads = [](uint64_t seed, bool perfect) {
		auto l = open(bench(seed));
		if (perfect) {
			ok(*l, { { "do", "preset" }, { "id", "perfect_instruments" }, { "on", false } });
		}
		weigh(*l);
		ok(*l, { { "do", "wait" }, { "seconds", 20 } });
		CHECK_FALSE(l->failed());
		return l->view();
	};
	const lab::LabView a = reads(11, true), b = reads(12, true), real = reads(11, false), other = reads(12, false);
	for (const char *id : { "hot", "acid", "cylinder" }) {
		const ItemView x = item(a, id), y = item(b, id);
		CAPTURE(id);
		CHECK(x.read_exact);
		CHECK(x.read_true);
		CHECK(x.glass_true);
		REQUIRE(x.read_c);
		CHECK(*x.read_c == doctest::Approx(x.celsius).epsilon(1e-12));
		CHECK(x.read_lag_k == 0.0);
		REQUIRE(x.read_kpa);
		CHECK(*x.read_kpa == doctest::Approx(x.pressure_kpa).epsilon(1e-12));
		REQUIRE(x.read_ml);
		CHECK(*x.read_ml == doctest::Approx(x.graduation_ml > 0.0 ? x.condensed_ml : x.liquid_ml).epsilon(1e-12)); // (a scale reads what is condensed, marks the liquid)
		CHECK(*x.read_c == *y.read_c); // (the same truth: no seed's draw in it)
		CHECK(*x.read_ml == *y.read_ml);
	}
	const ItemView acid = item(a, "acid");
	REQUIRE(acid.read_ph);
	CHECK(*acid.read_ph == doctest::Approx(*acid.ph).epsilon(1e-12));
	REQUIRE(acid.read_us_cm);
	CHECK(*acid.read_us_cm == doctest::Approx(*acid.us_cm).epsilon(1e-12));
	const ItemView scale = item(a, "scale");
	REQUIRE(scale.display_g);
	CHECK(*scale.display_g == doctest::Approx(scale.gross_g - scale.tare_g).epsilon(1e-12));
	// the instruments as they are: the hot beaker's thermometer behind its truth, its two seeds' readings apart
	CHECK(item(real, "hot").read_lag_k != 0.0);
	CHECK(*item(real, "hot").read_c != *item(other, "hot").read_c);
	CHECK(*item(real, "scale").display_g != doctest::Approx(item(real, "scale").gross_g - item(real, "scale").tare_g).epsilon(1e-12));
}

TEST_CASE("knobs I1a-c: each alone: no offset, to its last digit still; every digit, its offset still; at once, its offset and its digits still (Stage 405)") {
	const uint64_t seed = 5;
	const lab::instruments::Meter t = lab::instruments::thermometer();
	const double share = lab::instruments::share(seed, "acid:thermometer");
	const auto view = [&](const std::string &knobs) {
		auto l = open(bench(seed, knobs));
		ok(*l, { { "do", "wait" }, { "seconds", 20 } });
		return l->view();
	};
	{ // (I1a) the acid at the room's temperature: its truth, rounded to a tenth
		const ItemView x = item(view(off({ "reading.error" })), "acid");
		CHECK(x.read_true);
		CHECK_FALSE(x.read_exact);
		CHECK(*x.read_c == doctest::Approx(lab::instruments::rounded(x.celsius + x.read_lag_k, t.resolution)).epsilon(1e-12));
	}
	{ // (I1b) its offset, not rounded
		const ItemView x = item(view(off({ "reading.resolution" })), "acid");
		CHECK(x.read_exact);
		CHECK_FALSE(x.read_true);
		CHECK(*x.read_c == doctest::Approx(x.celsius + x.read_lag_k + t.accuracy * share).epsilon(1e-12));
		CHECK(std::fabs(*x.read_c / t.resolution - std::round(*x.read_c / t.resolution)) > 1e-6);
	}
	{ // (I1c) the hot beaker's thermometer at its water's temperature as it cools
		const ItemView lagged = item(view(""), "hot"), at_once = item(view(off({ "reading.lag" })), "hot");
		CHECK(lagged.read_lag_k > 0.005); // (its water cooling, its thread behind it)
		CHECK(at_once.read_lag_k == 0.0);
		const double share_hot = lab::instruments::share(seed, "hot:thermometer");
		CHECK(*at_once.read_c == doctest::Approx(lab::instruments::rounded(at_once.celsius + t.accuracy * share_hot, t.resolution)).epsilon(1e-12));
	}
}

TEST_CASE("knobs I1d: a pipette's mark at its nominal volume and a cylinder's scale true, each its own; the bench's other glass as it was (Stage 405)") {
	const uint64_t seed = 9;
	auto real = open(bench(seed));
	auto ideal = open(bench(seed));
	ok(*ideal, { { "do", "knob" }, { "id", "reading.tolerance" }, { "on", false }, { "item", "pipette" } });
	ok(*ideal, { { "do", "knob" }, { "id", "reading.tolerance" }, { "on", false }, { "item", "cylinder" } });
	const lab::LabView r = real->view(), i = ideal->view();
	REQUIRE(item(r, "pipette").mark_ml);
	CHECK(*item(r, "pipette").mark_ml != 25.0);
	CHECK(*item(i, "pipette").mark_ml == 25.0);
	CHECK(item(i, "pipette").print_scale == 1.0);
	const ItemView cyl = item(i, "cylinder");
	REQUIRE(cyl.read_ml);
	CHECK(*cyl.read_ml == doctest::Approx(lab::instruments::rounded(cyl.condensed_ml, cyl.graduation_ml / 10.0)).epsilon(1e-12));
	CHECK(*item(r, "cylinder").read_ml != *cyl.read_ml);
	CHECK(*item(r, "hot").read_ml == *item(i, "hot").read_ml); // (the beaker's marks: its own knob on)
	// filled to its mark, the pipette holds its nominal volume
	for (lab::Lab *l : { real.get(), ideal.get() }) {
		ok(*l, { { "do", "fill" }, { "item", "pipette" }, { "from", "hot" } });
	}
	CHECK(std::fabs(item(ideal->view(), "pipette").condensed_ml - 25.0) < 1e-3); // (as close as an eye sets a meniscus)
	CHECK(std::fabs(item(real->view(), "pipette").condensed_ml - *item(r, "pipette").mark_ml) < 1e-3);
}

TEST_CASE("knobs I1f: a hand's aim exact from a jar of its own knob; the next hand's miss drawn as it was (Stage 405)") {
	const uint64_t seed = 3;
	auto real = open(bench(seed));
	auto ideal = open(bench(seed));
	ok(*ideal, { { "do", "knob" }, { "id", "reading.hand" }, { "on", false }, { "item", "jar" } });
	const auto tipped = [](const lab::Lab &l) {
		double g = 0.0;
		for (const lab::SubstanceView &s : item(l.view(), "dry").contents) {
			g += s.species == "copper_sulfate_pentahydrate" ? s.g : 0.0;
		}
		return g;
	};
	for (lab::Lab *l : { real.get(), ideal.get() }) {
		ok(*l, json::parse(R"({"do": "tip", "from": "jar", "to": "dry", "species": "copper_sulfate_pentahydrate", "g": 2, "about": true})"));
	}
	CHECK(std::fabs(tipped(*real) - 2.0) > 1e-3);
	CHECK(tipped(*ideal) == doctest::Approx(2.0).epsilon(1e-9));
	// the hot beaker's hand as it was: the count of hands kept (what it holds after, its own water's)
	for (lab::Lab *l : { real.get(), ideal.get() }) {
		ok(*l, json::parse(R"({"do": "pour", "from": "hot", "to": "dry", "ml": 20, "about": true})"));
	}
	CHECK(item(real->view(), "hot").liquid_ml == doctest::Approx(item(ideal->view(), "hot").liquid_ml).epsilon(1e-9));
	CHECK(std::fabs(item(real->view(), "hot").liquid_ml - item(open(bench(seed))->view(), "hot").liquid_ml + 20.0) > 1e-3); // (it missed)
}

TEST_CASE("knobs I1: a notebook's stated uncertainty without the parts its knobs take away; saved and loaded, the same lab (Stage 405)") {
	auto l = open(bench(4, off({ "reading.error", "reading.resolution" })));
	ok(*l, { { "do", "knob" }, { "id", "reading.resolution" }, { "on", true }, { "item", "acid" } });
	const lab::LabView v = l->view();
	const std::optional<lab::Stated> hot = lab::stated(v, lab::Quantity{ "hot", "celsius", "" }, *item(v, "hot").read_c);
	const std::optional<lab::Stated> acid = lab::stated(v, lab::Quantity{ "acid", "celsius", "" }, *item(v, "acid").read_c);
	REQUIRE(hot);
	REQUIRE(acid);
	CHECK(hot->uncertainty() == 0.0);
	CHECK(acid->error == 0.0);
	CHECK(acid->resolution == lab::instruments::thermometer().resolution);
	std::string why;
	auto loaded = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(loaded != nullptr, why);
	CHECK(loaded->digest() == l->digest());
	CHECK(*item(loaded->view(), "hot").read_c == *item(v, "hot").read_c);
}

TEST_CASE("knobs I1a, I1b, I1e: the plating bench's multimeter and supply true to every digit (Stage 405)") {
	auto l = open(pupil::read("data/benches/electroplating.json"));
	ok(*l, { { "do", "preset" }, { "id", "perfect_instruments" }, { "on", false } });
	ok(*l, { { "do", "stand" }, { "item", "anode" }, { "in", "beaker" } });
	ok(*l, { { "do", "stand" }, { "item", "cathode" }, { "in", "beaker" } });
	ok(*l, { { "do", "lead" }, { "a", "psu.pos" }, { "b", "anode" } });
	ok(*l, { { "do", "lead" }, { "a", "cathode" }, { "b", "meter.a" } });
	ok(*l, { { "do", "lead" }, { "a", "meter.com" }, { "b", "psu.neg" } });
	ok(*l, { { "do", "supply" }, { "item", "psu" }, { "volts", 1.0 }, { "amps", 3.0 } });
	ok(*l, { { "do", "wait" }, { "seconds", 2.0 } });
	const ItemView m = item(l->view(), "meter");
	REQUIRE(m.amps);
	const lab::instruments::Multimeter mm = lab::instruments::multimeter();
	CHECK(std::fabs(*m.amps / mm.amps_step(*m.amps) - std::round(*m.amps / mm.amps_step(*m.amps))) > 1e-6); // (every digit)
	CHECK_FALSE(l->failed());
}

TEST_CASE("knobs I1e: a spectrophotometer at its wavelength set reads the same whatever the seed; with its error, two seeds apart (Stage 405)") {
	const auto absorbance = [](uint64_t seed, bool perfect) {
		auto l = open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "seed": )" + std::to_string(seed) + R"(,
			"items": [
				{"id": "spec", "kind": "spectrophotometer", "nm": 750, "at": [2, 10]},
				{"id": "water", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [10, 7], "contents": {"water": {"g": 100}}},
				{"id": "blue", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [14, 7],
					"contents": {"water": {"g": 100}, "copper_sulfate_aq": {"mol": 0.005}}},
				{"id": "c0", "kind": "vessel", "glassware": "cuvette", "volume_ml": 5, "wall": "glass", "wall_g": 4, "at": [20, 8]},
				{"id": "c1", "kind": "vessel", "glassware": "cuvette", "volume_ml": 5, "wall": "glass", "wall_g": 4, "at": [23, 8]}
			]})");
		if (perfect) {
			ok(*l, { { "do", "knob" }, { "id", "reading.wavelength" }, { "on", false }, { "item", "spec" } });
			ok(*l, { { "do", "knob" }, { "id", "reading.resolution" }, { "on", false }, { "item", "spec" } });
		}
		ok(*l, json::parse(R"({"do": "pour", "from": "water", "to": "c0", "ml": 3.5})"));
		ok(*l, json::parse(R"({"do": "pour", "from": "blue", "to": "c1", "ml": 3.5})"));
		ok(*l, json::parse(R"({"do": "insert", "spectrophotometer": "spec", "cuvette": "c0", "onto": true})"));
		ok(*l, json::parse(R"({"do": "blank", "spectrophotometer": "spec"})"));
		ok(*l, json::parse(R"({"do": "remove", "spectrophotometer": "spec"})"));
		ok(*l, json::parse(R"({"do": "insert", "spectrophotometer": "spec", "cuvette": "c1", "onto": true})"));
		const ItemView s = item(l->view(), "spec");
		REQUIRE(s.absorbance);
		return *s.absorbance;
	};
	const double a = absorbance(9, true), b = absorbance(10, true);
	CHECK(a == doctest::Approx(b).epsilon(1e-12));
	CHECK(std::fabs(a / 0.001 - std::round(a / 0.001)) > 1e-6); // (every digit)
	CHECK(absorbance(9, false) != absorbance(10, false));
}

TEST_CASE("knobs I1 on the screen: a vessel chosen reads its thermometer and its pH to more places where its every digit is; its marks true (Stage 405)") {
	for (const bool exact : { false, true }) {
		std::string why;
		auto ui = lab::Ui::open(bench(6, exact ? off({ "reading.resolution", "reading.tolerance" }) : ""), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->frame(1.0 / 60.0);
		ui->whole_view();
		float x = 0.0f, y = 0.0f;
		REQUIRE(reach::locate(*ui, "item:acid", x, y));
		for (const bool down : { false, true, false }) { // (chosen by the right button, Stage 27)
			ui->pointer(x, y, down, lab::Ui::ModRight);
		}
		for (int k = 0; k < 3; ++k) {
			ui->frame(1.0 / 60.0);
		}
		const lab::ItemView acid = item(ui->lab().view(), "acid");
		const std::string text = ui->draw().text;
		char want[64];
		std::snprintf(want, sizeof want, exact ? "thermometer %.3f C" : "thermometer %.1f C", *acid.read_c);
		CHECK_MESSAGE(text.find(want) != std::string::npos, want);
		std::snprintf(want, sizeof want, exact ? "pH meter %.4f" : "pH meter %.2f", *acid.read_ph);
		CHECK_MESSAGE(text.find(want) != std::string::npos, want);
		CHECK((text.find("by its marks") != std::string::npos));
	}
}
