// A sediment as strata in the lab (GAME_SPEC §11 A sediment as strata; Stage 473): what lies, kept as the deposits it
// arrived in, from the floor up: a tip's point, a cloud's rain, growth where it lies.
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cstdio>
#include <memory>
#include <string>
#include <vector>

namespace {

// (Stage 764) the screen let settle with the lab standing: what a command changed at once is drawn as it comes over a third
// of a second of the screen's clock (SM1); these read what the lab made, as drawn once it has come
void settled(lab::Ui &ui) {
	for (const bool resume : { false, true }) {
		float x = 0.0f, y = 0.0f;
		REQUIRE(reach::locate(ui, "pause", x, y)); // (Stage 779: in the clock's menu, opened as a hand reaches it)
		ui.pointer(x, y, true);
		ui.pointer(x, y, false);
		for (int k = 0; !resume && k < 30; ++k) {
			ui.frame(1.0 / 60.0);
		}
	}
	ui.frame(0.0);
}

using nlohmann::json;

std::string bench(const std::string &items) {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [)" + items + "]}";
}
std::string beaker(const std::string &id, int col, const std::string &contents) {
	return R"({"id": ")" + id + R"(", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [)" + std::to_string(col) + R"(, 7], "contents": )" + contents + "}";
}
std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}
void wait(lab::Lab &l, double seconds) {
	ok(l, json{ { "do", "wait" }, { "seconds", seconds } }.dump());
}
lab::ItemView item(lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return {};
}
// what lies in it: its solids but what it holds up
double lies(const lab::ItemView &v) {
	return v.solid_ml * (1.0 - v.suspended);
}
double total(const lab::ItemView &v) {
	double cm3 = 0.0;
	for (const lab::ItemView::Stratum &s : v.strata) {
		cm3 += s.cm3;
	}
	return cm3;
}
std::string told(const lab::ItemView &v) {
	std::string out;
	for (const lab::ItemView::Stratum &s : v.strata) {
		out += (s.rain ? " rain " : " point ") + std::to_string(s.cm3) + " cm3 at " + std::to_string(s.apex) + " slope " + std::to_string(s.slope) + ";";
	}
	return out;
}

// copper oxide's: 79.545 g/mol over its molar volume (6.31 g/cm^3)
constexpr double OXIDE_CM3_G = 1.0 / 6.31;

} // namespace

TEST_CASE("strata: a heap set out, or tipped into a dry vessel, is one stratum at a point at its repose; tipped into water, a coarse solid falls as a clump onto a point (Stage 473)") {
	auto l = open(bench(beaker("jar", 4, R"({"copper_oxide": {"g": 4, "particles": 2000}})") + "," + beaker("dry", 10, "{}") + "," + beaker("wet", 16, R"({"water": {"g": 100}})")));
	wait(*l, 1);
	const lab::ItemView jar = item(*l, "jar");
	MESSAGE("set out:" << told(jar));
	REQUIRE(jar.strata.size() == 1);
	CHECK(!jar.strata[0].rain);
	CHECK(jar.strata[0].apex == 0.0);
	CHECK(jar.strata[0].slope > 0.0);
	CHECK(total(jar) == doctest::Approx(jar.solid_ml).epsilon(1e-6));

	ok(*l, R"({"do": "tip", "species": "copper_oxide", "from": "jar", "to": "dry", "g": 1})");
	ok(*l, R"({"do": "tip", "species": "copper_oxide", "from": "jar", "to": "wet", "g": 1})");
	wait(*l, 120);
	const lab::ItemView dry = item(*l, "dry"), wet = item(*l, "wet");
	MESSAGE("dry:" << told(dry) << " wet:" << told(wet) << " (held up " << wet.suspended << ")");
	REQUIRE(dry.strata.size() == 1);
	CHECK(!dry.strata[0].rain);
	CHECK(dry.strata[0].cm3 == doctest::Approx(OXIDE_CM3_G).epsilon(0.02));
	CHECK(wet.suspended == 0.0);
	REQUIRE(wet.strata.size() == 1);
	CHECK(!wet.strata[0].rain);
	CHECK(wet.strata[0].cm3 == doctest::Approx(OXIDE_CM3_G).epsilon(0.02));
	CHECK(total(item(*l, "jar")) == doctest::Approx(2.0 * OXIDE_CM3_G).epsilon(0.02)); // (two grams taken from the top)
	CHECK(total(dry) == doctest::Approx(lies(dry)).epsilon(1e-4));
	CHECK(total(wet) == doctest::Approx(lies(wet)).epsilon(1e-4));
}

TEST_CASE("strata: a precipitate made over a heap rains over it as a level layer; stirred up, all of it rains again (Stage 473)") {
	auto l = open(bench(beaker("copper", 4, R"({"water": {"g": 50}, "copper_sulfate_aq": {"mol": 0.01}, "copper_oxide": {"g": 1, "particles": 700000}})") + "," +
			beaker("base", 10, R"({"water": {"g": 25}, "sodium_hydroxide_aq": {"mol": 0.025}})")));
	wait(*l, 1);
	REQUIRE(item(*l, "copper").strata.size() == 1);
	ok(*l, R"({"do": "pour", "from": "base", "to": "copper", "ml": 25})");
	for (int k = 0; k < 8; ++k) {
		wait(*l, 300);
	}
	const lab::ItemView made = item(*l, "copper");
	MESSAGE("made and settled:" << told(made) << " (held up " << made.suspended << ")");
	REQUIRE(made.strata.size() >= 2);
	CHECK(!made.strata[0].rain); // (the heap the bench set out, under it)
	CHECK(made.strata[0].cm3 == doctest::Approx(OXIDE_CM3_G).epsilon(0.02));
	CHECK(made.strata.back().rain);
	CHECK(made.strata.back().slope == 0.0); // (flocs: a sludge, level)

	ok(*l, R"({"do": "stir", "vessel": "copper", "on": true})");
	wait(*l, 60);
	ok(*l, R"({"do": "stir", "vessel": "copper", "on": false})");
	for (int k = 0; k < 8; ++k) {
		wait(*l, 300);
	}
	const lab::ItemView again = item(*l, "copper");
	MESSAGE("stirred and settled again:" << told(again) << " (held up " << again.suspended << ")");
	REQUIRE(!again.strata.empty());
	CHECK(again.strata.back().rain); // (lifted and rained again: the top of it, at least)
	CHECK(again.strata.size() <= 8);
	CHECK(total(again) == doctest::Approx(lies(again)).epsilon(1e-4)); // (the strata hold what lies)
	CHECK(total(made) == doctest::Approx(lies(made)).epsilon(1e-4));
}

TEST_CASE("strata: tea leaves: sand stirred up and left to spin down gathers into a mound at the middle; a sludge stays level (Stage 473)") {
	auto l = open(bench(beaker("sand", 4, R"({"water": {"g": 100}, "copper_oxide": {"g": 2, "particles": 700000}})")));
	wait(*l, 1);
	ok(*l, R"({"do": "stir", "vessel": "sand", "on": true})");
	wait(*l, 30);
	const lab::ItemView up = item(*l, "sand");
	MESSAGE("stirred: held up " << up.suspended << ";" << told(up));
	ok(*l, R"({"do": "stir", "vessel": "sand", "on": false})");
	for (int k = 0; k < 12; ++k) {
		wait(*l, 5);
	}
	const lab::ItemView down = item(*l, "sand");
	MESSAGE("spun down and settled: held up " << down.suspended << ";" << told(down));
	CHECK(down.suspended == 0.0);
	double mound = 0.0;
	for (const lab::ItemView::Stratum &s : down.strata) {
		if (!s.rain && s.apex == 0.0) {
			mound += s.cm3;
		}
	}
	CHECK(mound > 0.15 * lies(down)); // (gathered while it slowed: 28 % at Stage 473, the rest landing as the swirl ended)
	CHECK(total(down) == doctest::Approx(lies(down)).epsilon(1e-4));
}

TEST_CASE("strata: drawn upright: what rained lies level under the heap gathered on it; a heap set out alone is drawn as before, on no level (Stage 473)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench(beaker("sand", 4, R"({"water": {"g": 100}, "copper_oxide": {"g": 2, "particles": 700000}})") + "," +
			beaker("heap", 10, R"({"water": {"g": 100}, "copper_oxide": {"g": 2, "particles": 700000}})")), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ok(ui->lab(), R"({"do": "wait", "seconds": 1})");
	ok(ui->lab(), R"({"do": "stir", "vessel": "sand", "on": true})");
	ok(ui->lab(), R"({"do": "wait", "seconds": 30})");
	ok(ui->lab(), R"({"do": "stir", "vessel": "sand", "on": false})");
	ok(ui->lab(), R"({"do": "wait", "seconds": 60})");
	ui->frame(1.0 / 60.0);
	const lab::OpticsScene scene = ui->optics();
	namespace L = lab::optics_layout;
	const auto vec = [&](int body, int k, int part) { return static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + k) * 4 + static_cast<size_t>(part)]); };
	const int sand = lab::optics_body(scene, "sand"), heap = lab::optics_body(scene, "heap");
	REQUIRE(sand >= 0);
	REQUIRE(heap >= 0);
	MESSAGE("stirred sand: its top " << vec(sand, L::FORM, 3) << " px, its heap's foot " << vec(sand, L::MORE, 2) << " px from its axis, its level " << vec(sand, L::MORE, 3) << " px; the heap set out: " << vec(heap, L::FORM, 3) << ", " << vec(heap, L::MORE, 2) << ", " << vec(heap, L::MORE, 3));
	CHECK(vec(heap, L::MORE, 3) == 0.0); // (one heap: no level)
	CHECK(vec(sand, L::MORE, 3) > 0.0); // (what rained, level)
	CHECK(vec(sand, L::FORM, 3) > vec(sand, L::MORE, 3)); // (the gathered heap over it)
	CHECK(vec(sand, L::MORE, 2) < vec(heap, L::MORE, 2)); // (a smaller heap than all of it)
	CHECK(vec(sand, L::FORM, 3) < vec(heap, L::FORM, 3)); // (and lower: the rest spread)
	// (Stage 476) its strata all of one solid: drawn in its own set's colour, no table (traced as before)
	const int sand_set = static_cast<int>(vec(sand, L::SET, 0));
	CHECK(scene.rows[static_cast<size_t>((sand_set * L::ROWS_PER_SET + L::TEMPS_ROW) * L::ROW + L::SEDIMENT_AT)] == 0.0f);
}

namespace {
double of(const lab::ItemView::Stratum &s, const std::string &species) {
	double cm3 = 0.0;
	for (const auto &[name, v] : s.solids) {
		cm3 += name == species ? v : 0.0;
	}
	return cm3;
}
std::string made_of(const lab::ItemView &v) {
	std::string out;
	for (const lab::ItemView::Stratum &s : v.strata) {
		out += s.rain ? " [rain" : " [point";
		for (const auto &[name, cm3] : s.solids) {
			out += " " + name + " " + std::to_string(cm3);
		}
		out += "]";
	}
	return out;
}
} // namespace

TEST_CASE("strata: each deposit holds the solids that arrived in it: copper oxide set out under the copper hydroxide rained on it; each solid's strata hold what lies of it (Stage 476)") {
	auto l = open(bench(beaker("copper", 4, R"({"water": {"g": 50}, "copper_sulfate_aq": {"mol": 0.01}, "copper_oxide": {"g": 1, "particles": 700000}})") + "," +
			beaker("base", 10, R"({"water": {"g": 25}, "sodium_hydroxide_aq": {"mol": 0.025}})")));
	wait(*l, 1);
	const lab::ItemView before = item(*l, "copper");
	MESSAGE("set out:" << made_of(before));
	REQUIRE(before.strata.size() == 1);
	CHECK(of(before.strata[0], "copper_oxide") == doctest::Approx(before.strata[0].cm3));
	ok(*l, R"({"do": "pour", "from": "base", "to": "copper", "ml": 25})");
	for (int k = 0; k < 8; ++k) {
		wait(*l, 300);
		const lab::ItemView v = item(*l, "copper");
		for (const lab::ItemView::Stratum &s : v.strata) {
			double sum = 0.0;
			for (const auto &[name, cm3] : s.solids) {
				sum += cm3;
			}
			CHECK(sum == doctest::Approx(s.cm3).epsilon(1e-9)); // (a stratum's volume its solids')
		}
	}
	const lab::ItemView after = item(*l, "copper");
	MESSAGE("made and settled:" << made_of(after));
	REQUIRE(after.strata.size() >= 2);
	CHECK(of(after.strata[0], "copper_oxide") > 0.99 * after.strata[0].cm3); // (the heap under it, its own)
	CHECK(of(after.strata[0], "copper_oxide") == doctest::Approx(of(before.strata[0], "copper_oxide")).epsilon(1e-6)); // (none of it lifted)
	CHECK(of(after.strata.back(), "copper_hydroxide") > 0.8 * after.strata.back().cm3); // (the precipitate over it: and the oxide
	// its hydroxide turned to in the cloud, some 10 % at Stage 476, rained with it)
}

TEST_CASE("strata: drawn by their own solids: copper hydroxide's sludge rained over copper oxide lies about it: a black heap over a blue level; each stratum's set its own solids' colour, its table its bands' tops (Stage 476)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench(beaker("copper", 4, R"({"water": {"g": 50}, "copper_sulfate_aq": {"mol": 0.01}, "copper_oxide": {"g": 12, "particles": 8400000}})") + "," +
			beaker("base", 10, R"({"water": {"g": 25}, "sodium_hydroxide_aq": {"mol": 0.025}})")), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ok(ui->lab(), R"({"do": "wait", "seconds": 1})");
	ok(ui->lab(), R"({"do": "pour", "from": "base", "to": "copper", "ml": 25})");
	for (int k = 0; k < 3; ++k) { // (a sludge still deep enough to be seen over the beaker's foot: later it packs under that)
		ok(ui->lab(), R"({"do": "wait", "seconds": 300})");
	}
	MESSAGE("strata:" << made_of(item(ui->lab(), "copper")));
	ui->frame(1.0 / 60.0);
	settled(*ui);
	const lab::OpticsScene scene = ui->optics();
	namespace L = lab::optics_layout;
	const auto vec = [&](int body, int k, int part) { return static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + k) * 4 + static_cast<size_t>(part)]); };
	const int b = lab::optics_body(scene, "copper");
	REQUIRE(b >= 0);
	const int set = static_cast<int>(vec(b, L::SET, 0));
	const float *table = &scene.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::TEMPS_ROW) * L::ROW + L::SEDIMENT_AT)];
	const int parts = static_cast<int>(table[0]), first = static_cast<int>(table[1]);
	// (each part's set: its key 0 the vessel's own, k the first's k-th)
	const auto set_of = [&](int part) { const int key = static_cast<int>(table[L::SEDIMENT_KEYS + part]); return key == 0 ? set : first + key - 1; };
	const double *lie = &scene.lies[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4];
	const auto reflects = [&](int s, int nm) { return static_cast<double>(scene.rows[static_cast<size_t>((s * L::ROWS_PER_SET + L::SOLID_ROW) * L::ROW + (nm - 380))]); };
	const auto blue = [&](int s) { return reflects(s, 450) / reflects(s, 650); }; // (copper hydroxide's blue; copper oxide is grey-black)
	std::string tops;
	for (int j = 0; j + 1 < parts; ++j) {
		tops += " " + std::to_string(table[2 + j]);
	}
	REQUIRE(parts >= 2); // (Stage 500: the sludge, which hides what it buries of the heap, and the heap standing out of it)
	const int lowest = set_of(0), top_band = set_of(parts - 2), pile = set_of(parts - 1);
	MESSAGE(parts << " parts, sets from " << first << "; its bands' tops (cm)" << tops << ", its level " << lie[22] << " cm, its pile " << lie[23] << " cm; blue (450 over 650 nm): all of it " << blue(set) << ", its lowest band " << blue(lowest) << ", its top band " << blue(top_band) << ", its pile " << blue(pile));
	CHECK(blue(top_band) > blue(set)); // (the sludge's band: bluer than all of it mixed)
	CHECK(blue(lowest) > blue(set)); // (Stage 500: and down to the floor: the heap it buries does not lie against the glass)
	CHECK(reflects(pile, 450) < reflects(top_band, 450));
	CHECK(lie[23] > 0.1); // (Stage 500: the sludge, packed, lies lower than the heap's top)
	CHECK(blue(pile) < blue(set)); // (the heap's own colour)
	for (int j = 0; j + 2 < parts; ++j) {
		CHECK(table[2 + j] < table[3 + j]);
	}
	CHECK(static_cast<double>(table[parts]) == doctest::Approx(lie[22]).epsilon(1e-6)); // (its top band's top the sediment's level)
	// as the truth sees it (12 g of it: under water the beaker's rounded foot bends every low line of sight up, over the
	// axis at some 0.9 cm, and a heap lower than that is not seen from the side): the heap on the axis, black; the sludge's band beside it, blue
	const double cm_per_px = vec(b, L::FORM, 1), base = vec(b, L::RECT, 1) + vec(b, L::RECT, 3), across = vec(b, L::RECT, 0) + 0.7 * vec(b, L::RECT, 2);
	const int under_row = static_cast<int>(base - (lie[22] + 0.5 * lie[23]) / cm_per_px), over_row = static_cast<int>(base - (lie[22] - 0.08) / cm_per_px);
	double under_rgb[3], over_rgb[3];
	lab::optics_truth(scene, static_cast<int>(vec(b, L::RECT, 0) + 0.5 * vec(b, L::RECT, 2)), under_row, under_rgb);
	lab::optics_truth(scene, static_cast<int>(across), over_row, over_rgb);
	MESSAGE("the truth at column " << static_cast<int>(across) << ": row " << under_row << " " << under_rgb[0] << " " << under_rgb[1] << " " << under_rgb[2] << "; row " << over_row << " " << over_rgb[0] << " " << over_rgb[1] << " " << over_rgb[2]);
	CHECK(over_rgb[2] / over_rgb[0] > under_rgb[2] / under_rgb[0]);
	// (Stage 679: the heap's pixel grey, not blue; how bright it is is what the bent line of sight meets beyond it, 0.56
	// at the old layout's eye and 0.80 with the room across the screen, so its blue no longer held under the band's)
	CHECK(under_rgb[2] < 1.1 * under_rgb[0]);
}

TEST_CASE("strata: what is held up drawn by its own solids: copper hydroxide's cloud over copper oxide lying is blue, not the mix of both; its key at SEDIMENT_CLOUD (Stage 487)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench(beaker("copper", 4, R"({"water": {"g": 50}, "copper_sulfate_aq": {"mol": 0.01}, "copper_oxide": {"g": 1, "particles": 700000}})") + "," +
			beaker("base", 10, R"({"water": {"g": 25}, "sodium_hydroxide_aq": {"mol": 0.025}})")), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ok(ui->lab(), R"({"do": "wait", "seconds": 1})");
	ok(ui->lab(), R"({"do": "pour", "from": "base", "to": "copper", "ml": 25})");
	ok(ui->lab(), R"({"do": "wait", "seconds": 1})"); // (made, and not yet settled: a sludge rains in some ten seconds)
	const lab::ItemView v = item(ui->lab(), "copper");
	MESSAGE("strata:" << made_of(v) << "; held up " << v.suspended);
	REQUIRE(v.suspended > 0.1);
	ui->frame(1.0 / 60.0);
	settled(*ui);
	lab::OpticsScene scene = ui->optics();
	namespace L = lab::optics_layout;
	const auto vec = [&](int body, int k, int part) { return static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + k) * 4 + static_cast<size_t>(part)]); };
	const int b = lab::optics_body(scene, "copper");
	REQUIRE(b >= 0);
	const int set = static_cast<int>(vec(b, L::SET, 0));
	const size_t at = static_cast<size_t>((set * L::ROWS_PER_SET + L::TEMPS_ROW) * L::ROW + L::SEDIMENT_AT);
	const int first = static_cast<int>(scene.rows[at + 1]), key = static_cast<int>(scene.rows[at + L::SEDIMENT_CLOUD]);
	REQUIRE(key > 0);
	const int cloud = first + key - 1;
	const auto reflects = [&](int s, int nm) { return static_cast<double>(scene.rows[static_cast<size_t>((s * L::ROWS_PER_SET + L::SOLID_ROW) * L::ROW + (nm - 380))]); };
	const auto blue = [&](int s) { return reflects(s, 450) / reflects(s, 650); };
	MESSAGE("blue (450 over 650 nm): all of it " << blue(set) << ", what is held up " << blue(cloud));
	CHECK(blue(cloud) > blue(set));
	// (its other rows its own's: its liquid, its glass)
	for (int nm : { 450, 550, 650 }) {
		CHECK(scene.rows[static_cast<size_t>((cloud * L::ROWS_PER_SET + L::LIQUID_ROW) * L::ROW + (nm - 380))] == scene.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::LIQUID_ROW) * L::ROW + (nm - 380))]);
	}
	// as the truth sees it, in its cloud over what lies: bluer than with what is held up coloured by the mix
	const double cm_per_px = vec(b, L::FORM, 1), base = vec(b, L::RECT, 1) + vec(b, L::RECT, 3), across = vec(b, L::RECT, 0) + 0.7 * vec(b, L::RECT, 2);
	const double *lie = &scene.lies[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4];
	const int row = static_cast<int>(0.5 * (base - (lie[22] + 0.3) / cm_per_px + vec(b, L::FORM, 2)));
	double own[3], mixed[3];
	lab::optics_truth(scene, static_cast<int>(across), row, own);
	scene.rows[at + L::SEDIMENT_CLOUD] = 0.0f;
	lab::optics_truth(scene, static_cast<int>(across), row, mixed);
	MESSAGE("the truth at column " << static_cast<int>(across) << ", row " << row << ": " << own[0] << " " << own[1] << " " << own[2] << "; coloured by the mix " << mixed[0] << " " << mixed[1] << " " << mixed[2]);
	CHECK(own[2] / own[0] > mixed[2] / mixed[0]);
}

namespace {
double grams(lab::Lab &l, const std::string &id, const std::string &species) {
	for (const lab::SubstanceView &c : item(l, id).contents) {
		if (c.species == species) {
			return c.g;
		}
	}
	return 0.0;
}
// a beaker of copper oxide (and `water` g of water) with malachite tipped onto it, over an empty one: two strata, the
// malachite on top
std::unique_ptr<lab::Lab> oxide_under_malachite(int water) {
	const std::string wet = water > 0 ? R"("water": {"g": )" + std::to_string(water) + "}, " : "";
	auto l = open(bench(beaker("bed", 4, "{" + wet + R"("copper_oxide": {"g": 20, "particles": 2000}})") + "," + beaker("under", 10, "{}") + "," +
			beaker("jar", 16, R"({"malachite": {"g": 6, "particles": 2000}})")));
	wait(*l, 1);
	ok(*l, R"({"do": "tip", "species": "malachite", "from": "jar", "to": "bed", "g": 5})");
	wait(*l, 120);
	const lab::ItemView v = item(*l, "bed");
	MESSAGE("set out and tipped:" << made_of(v));
	REQUIRE(v.strata.size() == 2);
	REQUIRE(of(v.strata.back(), "malachite") > 0.99 * v.strata.back().cm3);
	REQUIRE(of(v.strata[0], "copper_oxide") > 0.99 * v.strata[0].cm3);
	ok(*l, R"({"do": "hold", "item": "bed", "over": "under"})");
	return l;
}
// poured by hand at `tilt`: until the copper oxide begins to leave, then what malachite is left
double malachite_when_oxide_runs(lab::Lab &l, double tilt) {
	char text[160];
	std::snprintf(text, sizeof text, R"({"do": "pour", "from": "bed", "rate": %.17g})", tilt);
	ok(l, text);
	std::string why;
	for (int k = 0; k < 60 * 60; ++k) {
		if (grams(l, "bed", "copper_oxide") < 20.0 - 1e-3) {
			return grams(l, "bed", "malachite");
		}
		REQUIRE(l.advance(1, why));
	}
	FAIL("the copper oxide never ran");
	return -1.0;
}
} // namespace

TEST_CASE("strata: poured by hand, a dry sediment runs from its top stratum down: the malachite tipped on the copper oxide, then the oxide (Stage 482)") {
	auto l = oxide_under_malachite(0);
	const double left = malachite_when_oxide_runs(*l, 1.0);
	MESSAGE("malachite left as the oxide began to run: " << left << " g of 5");
	CHECK(left < 0.05); // (the top stratum gone first, but a few of its last quanta)
	std::string why;
	REQUIRE(l->advance(60 * 30, why));
	CHECK(grams(*l, "under", "copper_oxide") + grams(*l, "under", "malachite") == doctest::Approx(25.0).epsilon(1e-3));
	CHECK_FALSE(l->failed());
}

TEST_CASE("strata: poured by hand, under water: the water, then the malachite on top, then the copper oxide under it (Stage 482)") {
	auto l = oxide_under_malachite(60);
	const double left = malachite_when_oxide_runs(*l, 1.0);
	MESSAGE("malachite left as the oxide began to run: " << left << " g of 5");
	CHECK(left < 0.05);
	CHECK_FALSE(l->failed());
}

TEST_CASE("strata: settling is graded by fall: coarse copper oxide and fine malachite stirred up and left lie as the oxide under the malachite (Stage 482)") {
	auto l = open(bench(beaker("mix", 4, R"({"water": {"g": 100}, "copper_oxide": {"g": 2, "particles": 5000}, "malachite": {"g": 2, "particles": 7600000}})")));
	wait(*l, 1);
	ok(*l, R"({"do": "stir", "vessel": "mix", "on": true})");
	wait(*l, 60);
	ok(*l, R"({"do": "stir", "vessel": "mix", "on": false})");
	const double held = item(*l, "mix").suspended;
	for (int k = 0; k < 12; ++k) {
		wait(*l, 300);
	}
	const lab::ItemView v = item(*l, "mix");
	MESSAGE("stirred up (held up " << held << ") and settled:" << made_of(v) << " (held up " << v.suspended << ")");
	REQUIRE(held > 0.5);
	REQUIRE(v.strata.size() >= 2);
	CHECK(of(v.strata[0], "copper_oxide") > 0.75 * v.strata[0].cm3); // (the coarse first)
	CHECK(of(v.strata.back(), "malachite") > 0.75 * v.strata.back().cm3); // (the fines over it)
	CHECK(total(v) == doctest::Approx(lies(v)).epsilon(1e-4));
	CHECK_FALSE(l->failed());
}

namespace {
// its deposits' packing, as the view has them
std::string packs(const lab::ItemView &v) {
	std::string out;
	for (const lab::ItemView::Stratum &s : v.strata) {
		out += " " + std::to_string(s.cm3) + " cm3 at " + std::to_string(s.share) + " of " + std::to_string(s.grain_um) + " um" + (s.level ? " level;" : ";");
	}
	return out;
}
// its bed's share by its deposits' bulks
double by_bulk(const lab::ItemView &v) {
	double cm3 = 0.0, bulk = 0.0;
	for (const lab::ItemView::Stratum &s : v.strata) {
		cm3 += s.cm3;
		bulk += s.cm3 / s.share;
	}
	return bulk > 0.0 ? cm3 / bulk : 0.0;
}
const char *const OXIDE_AND_BASE = R"({"water": {"g": 50}, "copper_sulfate_aq": {"mol": 0.01}, "copper_oxide": {"g": 1, "particles": 700000}})";
} // namespace

TEST_CASE("strata: each deposit its own packing: copper oxide lies a heap's under copper hydroxide's loose sludge, which packs as it drains; the bed's share is theirs by bulk; of one solid, each deposit's the bed's (Stage 500)") {
	auto l = open(bench(beaker("copper", 4, OXIDE_AND_BASE) + "," + beaker("base", 10, R"({"water": {"g": 25}, "sodium_hydroxide_aq": {"mol": 0.025}})") + "," +
			beaker("one", 16, R"({"water": {"g": 50}, "copper_sulfate_aq": {"mol": 0.01}})") + "," + beaker("base2", 22, R"({"water": {"g": 25}, "sodium_hydroxide_aq": {"mol": 0.025}})")));
	wait(*l, 1);
	MESSAGE("set out:" << packs(item(*l, "copper")));
	ok(*l, R"({"do": "pour", "from": "base", "to": "copper", "ml": 25})");
	ok(*l, R"({"do": "pour", "from": "base2", "to": "one", "ml": 25})");
	for (const double s : { 1.0, 4.0, 10.0, 15.0, 30.0, 60.0, 180.0, 300.0, 900.0, 1800.0 }) {
		wait(*l, s);
		const lab::ItemView v = item(*l, "copper"), one = item(*l, "one");
		MESSAGE("after " << s << " s more: bed " << v.bed_share << " held up " << v.suspended << " flocs " << v.floc_um << " um of " << v.grain_um << " um, fine " << v.fine_share << ", " << v.floc_mm_s << " mm/s:" << packs(v) << " | one solid: bed " << one.bed_share << " held up " << one.suspended << " flocs " << one.floc_um << " of " << one.grain_um << " fine " << one.fine_share << ", " << one.floc_mm_s << " mm/s:" << packs(one));
		if (v.bed_share > 0.0 && !v.strata.empty()) {
			CHECK(v.bed_share == doctest::Approx(by_bulk(v)).epsilon(1e-9)); // (the bed's share its deposits', by their bulks)
		}
	}
}

TEST_CASE("strata: a load on a sludge packs it sooner: coarse copper oxide tipped on copper hydroxide's, against the same sludge with none (Stage 500)") {
	const auto blue = [](const char *id, int x) { return beaker(id, x, R"({"water": {"g": 50}, "copper_sulfate_aq": {"mol": 0.01}})"); };
	const auto base = [](const char *id, int x) { return beaker(id, x, R"({"water": {"g": 25}, "sodium_hydroxide_aq": {"mol": 0.025}})"); };
	auto l = open(bench(blue("loaded", 4) + "," + base("a", 9) + "," + blue("bare", 14) + "," + base("b", 19) + "," + beaker("jar", 25, R"({"copper_oxide": {"g": 4, "particles": 2000}})")));
	wait(*l, 1);
	ok(*l, R"({"do": "pour", "from": "a", "to": "loaded", "ml": 25})");
	ok(*l, R"({"do": "pour", "from": "b", "to": "bare", "ml": 25})");
	wait(*l, 300);
	wait(*l, 300);
	const double before = item(*l, "loaded").strata.at(0).share;
	ok(*l, R"({"do": "tip", "species": "copper_oxide", "from": "jar", "to": "loaded", "g": 2})");
	double was = before;
	for (int k = 0; k < 6; ++k) {
		wait(*l, 60);
		const lab::ItemView loaded = item(*l, "loaded"), bare = item(*l, "bare");
		MESSAGE("a minute more: loaded" << packs(loaded) << " | bare" << packs(bare));
		REQUIRE(loaded.strata.size() >= 2);
		CHECK(loaded.strata[0].share >= was); // (it packs, never loosens)
		was = loaded.strata[0].share;
	}
	const lab::ItemView loaded = item(*l, "loaded"), bare = item(*l, "bare");
	CHECK(loaded.strata[0].share > 1.5 * bare.strata[0].share);
	CHECK(loaded.strata.back().share == doctest::Approx(0.5).epsilon(0.01)); // (the oxide on it, a heap)
	CHECK(loaded.strata.back().grain_um > 100.0);
}

TEST_CASE("strata: a sludge made while a tipped powder is still falling lies as its own level deposits, and kept as several it packs as one: none of it a point's, none left loose under one packed (Stage 500)") {
	auto l = open(bench(beaker("tall", 4, R"({"water": {"g": 100}, "magnesium_sulfate_aq": {"mol": 0.01}})") + "," + beaker("base", 10, R"({"water": {"g": 24}, "sodium_hydroxide_aq": {"mol": 0.048}})") + "," +
			beaker("jar", 16, R"({"malachite": {"g": 5, "particles": 2500000}})")));
	wait(*l, 1);
	ok(*l, R"({"do": "tip", "species": "malachite", "from": "jar", "to": "tall", "all": true})");
	wait(*l, 5);
	ok(*l, R"({"do": "pour", "from": "base", "to": "tall", "ml": 12})");
	for (int k = 0; k < 12; ++k) {
		wait(*l, k < 6 ? 20 : 300);
		const lab::ItemView v = item(*l, "tall");
		MESSAGE(packs(v));
		double under = 1.0; // (the share of the sludge under, where no packed one lies between)
		for (const lab::ItemView::Stratum &s : v.strata) {
			const bool hydroxide = of(s, "magnesium_hydroxide") > 0.5 * s.cm3;
			CHECK_MESSAGE((!hydroxide || s.slope == 0.0), packs(v));
			if (hydroxide && s.share < 0.5) {
				CHECK_MESSAGE(s.share <= under * 1.05, packs(v)); // (looser toward its top: never one packed over one loose)
				under = s.share;
			} else {
				under = 1.0;
			}
		}
	}
	double loose = 0.0;
	for (const lab::ItemView::Stratum &s : item(*l, "tall").strata) {
		loose += s.level ? of(s, "magnesium_hydroxide") : 0.0;
	}
	CHECK(loose > 0.2);
}

TEST_CASE("strata: each deposit its own grains: a coarse heap keeps its size while fine grains of the same solid form in the cloud over it; the cloud clumps, falls and shades as with no heap under it (Stage 500)") {
	std::string why;
	const std::string base = R"({"water": {"g": 25}, "sodium_hydroxide_aq": {"mol": 0.025}})";
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench(beaker("heaped", 4, OXIDE_AND_BASE) + "," + beaker("a", 10, base) + "," + beaker("clear", 16, R"({"water": {"g": 50}, "copper_sulfate_aq": {"mol": 0.01}})") + "," + beaker("b", 22, base)), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ok(ui->lab(), R"({"do": "wait", "seconds": 1})");
	const double set_out = item(ui->lab(), "heaped").strata.at(0).grain_um;
	ok(ui->lab(), R"({"do": "pour", "from": "a", "to": "heaped", "ml": 25})");
	ok(ui->lab(), R"({"do": "pour", "from": "b", "to": "clear", "ml": 25})");
	namespace L = lab::optics_layout;
	for (int k = 0; k < 6; ++k) {
		ok(ui->lab(), R"({"do": "wait", "seconds": 10})");
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene scene = ui->optics();
		const auto haze = [&](const char *id) { return static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + lab::optics_body(scene, id) * L::BODY_VECS + L::MORE) * 4]); };
		const lab::ItemView heaped = item(ui->lab(), "heaped"), clear = item(ui->lab(), "clear");
		MESSAGE((k + 1) * 10 << " s: heaped held up " << heaped.suspended * heaped.solid_ml << " mL, grains " << heaped.grain_um << ", flocs " << heaped.floc_um << " um at " << heaped.floc_mm_s << " mm/s, haze " << haze("heaped") << packs(heaped) << " | clear " << clear.suspended * clear.solid_ml << " mL, grains " << clear.grain_um << ", flocs " << clear.floc_um << " um at " << clear.floc_mm_s << " mm/s, haze " << haze("clear"));
		CHECK(heaped.grain_um == doctest::Approx(clear.grain_um).epsilon(0.05));
		CHECK(heaped.floc_um == doctest::Approx(clear.floc_um).epsilon(0.1));
		CHECK(heaped.suspended * heaped.solid_ml == doctest::Approx(clear.suspended * clear.solid_ml).epsilon(0.05));
		if (k < 4) { // (later the heaped one's cloud holds more of the oxide made in it, so fine that it shades more: TDD 500, Open)
			CHECK(haze("heaped") == doctest::Approx(haze("clear")).epsilon(0.15));
		}
		CHECK(heaped.strata.at(0).grain_um == doctest::Approx(set_out).epsilon(0.05));
	}
	for (int k = 0; k < 4; ++k) {
		ok(ui->lab(), R"({"do": "wait", "seconds": 300})");
	}
	const lab::ItemView after = item(ui->lab(), "heaped");
	MESSAGE("settled:" << packs(after) << made_of(after));
	CHECK(after.strata.at(0).grain_um == doctest::Approx(set_out).epsilon(0.05));
}

TEST_CASE("strata: a heap of grains stands while a sludge rises about it: its pile goes under by no jump, the level under it rising; saved and loaded, it packs on alike (Stage 500)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench(beaker("copper", 4, OXIDE_AND_BASE) + "," + beaker("base", 10, R"({"water": {"g": 25}, "sodium_hydroxide_aq": {"mol": 0.025}})")), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ok(ui->lab(), R"({"do": "wait", "seconds": 1})");
	ok(ui->lab(), R"({"do": "pour", "from": "base", "to": "copper", "ml": 25})");
	namespace L = lab::optics_layout;
	std::vector<double> tops, piles;
	std::string series;
	for (int k = 0; k < 120; ++k) {
		ok(ui->lab(), R"({"do": "wait", "seconds": 0.5})");
		ui->frame(1.0 / 60.0);
		settled(*ui);
		const lab::OpticsScene scene = ui->optics();
		const int b = lab::optics_body(scene, "copper");
		const double *lie = &scene.lies[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4];
		tops.push_back(lie[22] + lie[23]);
		piles.push_back(lie[23]);
		if (k % 6 == 0) {
			series += " " + std::to_string(lie[22]).substr(0, 5) + "+" + std::to_string(lie[23]).substr(0, 5);
		}
	}
	MESSAGE("its level + its pile over it, cm, every 3 s:" << series);
	double jump = 0.0;
	for (size_t k = 1; k < tops.size(); ++k) {
		jump = std::max(jump, std::abs(tops[k] - tops[k - 1]));
	}
	MESSAGE("the most its top moves in half a second: " << jump << " cm");
	CHECK(jump < 0.1);
	CHECK(piles.front() > 0.2); // (the heap stands as the first flocs come down)
	CHECK(piles.back() < piles.front());

	std::string saved = ui->lab().save();
	std::unique_ptr<lab::Lab> again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	ok(ui->lab(), R"({"do": "wait", "seconds": 60})");
	ok(*again, R"({"do": "wait", "seconds": 60})");
	const lab::ItemView a = item(ui->lab(), "copper"), b = item(*again, "copper");
	CHECK(packs(a) == packs(b));
	CHECK(a.bed_share == b.bed_share);
	CHECK(ui->lab().digest() == again->digest());
}

TEST_CASE("strata: what floats is no part of the sediment: polypropylene's cream over copper oxide, the strata the oxide's alone; poured by hand, the cream runs before the oxide (Stage 485)") {
	auto l = open(bench(beaker("bed", 4, R"({"water": {"g": 60}, "copper_oxide": {"g": 20, "particles": 2000}, "polypropylene": {"g": 2, "particles": 4000000}})") + "," + beaker("under", 10, "{}")));
	wait(*l, 1);
	const lab::ItemView v = item(*l, "bed");
	MESSAGE("set out:" << made_of(v) << " and a cream of " << v.cream_ml << " mL");
	REQUIRE(v.strata.size() == 1);
	CHECK(of(v.strata[0], "polypropylene") == 0.0);
	CHECK(total(v) == doctest::Approx(20.0 * OXIDE_CM3_G).epsilon(0.02));
	CHECK(v.cream_ml > 2.0);
	ok(*l, R"({"do": "hold", "item": "bed", "over": "under"})");
	ok(*l, R"({"do": "pour", "from": "bed", "rate": 1})");
	std::string why;
	double left = -1.0;
	for (int k = 0; k < 60 * 60 && left < 0.0; ++k) {
		left = grams(*l, "bed", "copper_oxide") < 20.0 - 1e-3 ? grams(*l, "bed", "polypropylene") : -1.0;
		REQUIRE(l->advance(1, why));
	}
	MESSAGE("polypropylene left as the oxide began to run: " << left << " g of 2");
	CHECK(left >= 0.0);
	CHECK(left < 0.1);
	CHECK_FALSE(l->failed());
}

TEST_CASE("strata: what floats is drawn where it floats: polypropylene's cream a pale slab under the surface, the water under it clear, the oxide black on the floor; the pass as the truth (Stage 485)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench(beaker("bed", 4, R"({"water": {"g": 100}, "copper_oxide": {"g": 20, "particles": 2000}, "polypropylene": {"g": 6, "particles": 12000000}})")), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ok(ui->lab(), R"({"do": "wait", "seconds": 1})");
	const lab::ItemView v = item(ui->lab(), "bed");
	REQUIRE(v.slabs.size() == 1);
	MESSAGE("its slab " << v.slabs[0].from_ml << " to " << v.slabs[0].to_ml << " mL of " << v.condensed_ml << ", its sediment " << v.sediment_ml() << " cm3");
	// (Stage 645) about its waterline: polypropylene's density over water's of it under the surface, the rest over it
	const double waterline = v.condensed_ml - v.over_ml;
	CHECK(v.over_ml > 0.0);
	CHECK((waterline - v.slabs[0].from_ml) / (v.slabs[0].to_ml - v.slabs[0].from_ml) == doctest::Approx(0.905 / 0.998).epsilon(5e-3));
	CHECK(v.slabs[0].solids[0].second == doctest::Approx(6.0 / 0.905).epsilon(1e-3));
	ui->frame(1.0 / 60.0);
	const lab::OpticsScene scene = ui->optics();
	namespace L = lab::optics_layout;
	const auto vec = [&](int body, int k, int part) { return static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + k) * 4 + static_cast<size_t>(part)]); };
	const int b = lab::optics_body(scene, "bed");
	REQUIRE(b >= 0);
	const double *lie = &scene.lies[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4];
	const double lo = lie[L::SLABS_LIE], hi = std::min(lie[L::SLABS_LIE + 1], lie[15]);
	MESSAGE("from " << lo << " to " << hi << " cm, its surface " << lie[15] << " cm, its sediment's level " << lie[22] << " cm");
	REQUIRE(hi > lo + 0.1);
	CHECK(lo > lie[22] + 0.5);
	const double cm_per_px = vec(b, L::FORM, 1), base = vec(b, L::RECT, 1) + vec(b, L::RECT, 3);
	const int across = static_cast<int>(vec(b, L::RECT, 0) + 0.6 * vec(b, L::RECT, 2));
	const auto light = [&](double cm, double drawn[3]) {
		const int row = static_cast<int>(base - cm / cm_per_px);
		double truth[3], rgba[4];
		lab::optics_truth(scene, across, row, truth);
		lab::optics_pixel(scene, across, row, rgba);
		for (int c = 0; c < 3; ++c) {
			drawn[c] = rgba[c];
		}
		MESSAGE("at " << cm << " cm: the truth " << truth[0] << " " << truth[1] << " " << truth[2] << ", the pass " << rgba[0] << " " << rgba[1] << " " << rgba[2]);
		return truth[1];
	};
	double cream[3], bed[3];
	const double pale = light(0.5 * (lo + hi), cream), black = light(0.5 * (lie[22] + 0.35), bed);
	CHECK(pale > 4.0 * black);
	// (its cream's colour its own: no part of the oxide's in it)
	const int set = static_cast<int>(vec(b, L::SET, 0));
	const float *table = &scene.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::TEMPS_ROW) * L::ROW + L::SEDIMENT_AT)];
	const int key = static_cast<int>(table[L::SEDIMENT_SLABS]);
	REQUIRE(key > 0);
	const auto reflects = [&](int s) { return static_cast<double>(scene.rows[static_cast<size_t>((s * L::ROWS_PER_SET + L::SOLID_ROW) * L::ROW + 170)]); };
	MESSAGE("at 550 nm: the cream " << reflects(static_cast<int>(table[1]) + key - 1) << ", all its solids mixed " << reflects(set));
	CHECK(reflects(static_cast<int>(table[1]) + key - 1) > 1.5 * reflects(set));
}

// (Stage 1286, GAME_SPEC §6 Cells and profiles: one model, everywhere) a stratum is a deposit the one before it cannot
// hold: a deposit like its neighbour (the same arrival, slope, solids and grains) is one with it, never a second; one
// unlike stays its own (the test above: copper oxide under the copper hydroxide rained on it, Stage 476)
TEST_CASE("strata: the same solid tipped twice onto the same point is one stratum, not two: a stratum splits only where a deposit differs (Stage 1286)") {
	auto l = open(bench(beaker("jar", 4, R"({"copper_oxide": {"g": 4, "particles": 2000}})") + "," + beaker("dry", 10, "{}")));
	wait(*l, 1);
	ok(*l, R"({"do": "tip", "species": "copper_oxide", "from": "jar", "to": "dry", "g": 1})");
	wait(*l, 30);
	ok(*l, R"({"do": "tip", "species": "copper_oxide", "from": "jar", "to": "dry", "g": 1})");
	wait(*l, 30);
	const lab::ItemView dry = item(*l, "dry");
	MESSAGE("dry:" << told(dry));
	REQUIRE(dry.strata.size() == 1);
	CHECK(dry.strata[0].cm3 == doctest::Approx(2.0 * OXIDE_CM3_G).epsilon(0.02));
	CHECK(total(dry) == doctest::Approx(lies(dry)).epsilon(1e-4));
}
