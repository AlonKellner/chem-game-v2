// Wet powders as measured (Stage 490, GAME_SPEC §12, docs/TDD_490_WET_POWDERS.md): a bed of grains is seen through where
// its grains turn aside little (ice's in its meltwater), opaque where they turn aside much (a precipitate's).
#include "lab/colour.hpp"
#include "lab/colour_names.hpp"
#include "lab/mie.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string bench(const std::string &contents) {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "celsius": 0, "at": [12, 7], "contents": )" + contents + "}]}";
}

struct Seen {
	double bed = 0.0; // the beaker's MORE y
	lab::CieLab low, high; // its middle a fifth and three quarters of its height up
};

Seen seen(const std::string &contents) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench(contents), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	const lab::OpticsScene &scene = ui->optics();
	const int body = lab::optics_body(scene, "beaker");
	REQUIRE(body >= 0);
	namespace L = lab::optics_layout;
	const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS) * 4];
	Seen out;
	out.bed = scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::MORE) * 4 + 1];
	const auto at = [&](double up) {
		double rgb[3];
		lab::optics_truth(scene, static_cast<int>(rect[0] + rect[2] * 0.5f), static_cast<int>(rect[1] + rect[3] * (1.0 - up)), rgb);
		return lab::to_lab(chem::optics::Xyz{ 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2], 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2],
			0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2] });
	};
	out.low = at(0.2);
	out.high = at(0.75);
	return out;
}

} // namespace

TEST_CASE("wet powders: crushed ice in its meltwater is seen through, whiter where it stands out of it; a precipitate's bed is opaque, as before (Stage 490)") {
	// crushed ice (110 g, 2,000 pieces some 4.9 mm across: a freezer's, its bubbles data/grains.json's) in 100 g of water,
	// against the water alone; and a fine precipitate (barium sulfate, 1 um) lying in it
	const Seen water = seen(R"({"water": {"g": 100}})");
	const Seen ice = seen(R"({"ice": {"g": 110, "particles": 2000}, "water": {"g": 100}})");
	const Seen dry_ice = seen(R"({"ice": {"g": 110, "particles": 2000}})");
	const Seen baryte = seen(R"({"barium_sulfate": {"g": 1, "particles": 430000000000}, "water": {"g": 100}})");
	MESSAGE("water L " << water.low.l << " / " << water.high.l << "; ice in it L " << ice.low.l << " / " << ice.high.l << " (" << lab::eye_difference(water.low, ice.low) << " from the water low, its code " << ice.bed
			<< "); ice dry L " << dry_ice.low.l << "; baryte's bed L " << baryte.low.l << ", its code " << baryte.bed);
	CHECK(ice.bed > 0.0); // (seen through)
	CHECK(dry_ice.bed > 0.0);
	CHECK(baryte.bed == 0.0); // (opaque: a sediment, as before)
	// under the water, the ice all but vanishes: little paler than the water alone, a faint haze; out of it (its pile over
	// the water, and a pile with no water: the kernel keeps its pieces, Stage 490), white
	CHECK(ice.low.l >= water.low.l);
	CHECK(lab::eye_difference(water.low, ice.low) < 8.0);
	// KNOWN WRONG (Stage 779, inbox q509 B; data/simplifications.json wet_powders): with the bench at the screen's foot the
	// view stands 80.75 px lower, and the pixel of the ice out of the water reads 2.81 L* over the ice in it: printed, not held
	WARN(ice.high.l > ice.low.l + 3.0);
	CHECK(dry_ice.low.l > ice.low.l + 3.0);
}

TEST_CASE("wet powders: crushed ice a little frost settles on keeps its pieces; what grows past them is new crystals of the grain, by their area (Stage 490)") {
	// (Stage 71's mush counted all of a growing solid again as crystals of its grain, 100 um: 2,000 pieces of crushed ice
	// were 229 million in the first frame, as micrograms of the room's vapour settled on them)
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench(R"({"ice": {"g": 110, "particles": 2000}})"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	double grown = 0.0;
	int64_t pieces = 0;
	for (int k = 0; k < 120; ++k) {
		ui->frame(1.0 / 60.0);
	}
	for (const lab::ItemView &v : ui->lab().view().items) {
		for (const lab::SubstanceView &s : v.contents) {
			if (v.id == "beaker" && s.species == "ice" && !s.wall) { // (Stage 441: not the frost on its glass)
				grown = s.g - 110.0;
				pieces = s.particles;
			}
		}
	}
	MESSAGE("after 2 s: the ice " << grown * 1e3 << " mg more, its pieces " << pieces);
	CHECK(pieces >= 2000);
	CHECK(pieces < 2000 + 100000); // (what grew as crystals of 100 um: a few, not the whole mass again)
}

TEST_CASE("wet powders: a little water in crushed ice wets it as high as it fills the pores, dry over; a trace of meltwater wets none of it (Stage 490)") {
	// 110 g of crushed ice (its bulk some 240 mL at half packing, 120 mL of pores) and 10 g of water: its pores full to the
	// 20 mL of bulk that holds it, some 0.6 cm in a 250 mL beaker (its capillary fringe within that: a vessel does not drain)
	const auto wet_cm = [](const std::string &contents) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench(contents), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene &scene = ui->optics();
		const int body = lab::optics_body(scene, "beaker");
		namespace L = lab::optics_layout;
		const auto vec = [&](int k, int part) { return static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + k) * 4 + static_cast<size_t>(part)]); };
		const double cm_per_px = vec(L::FORM, 1), floor_row = vec(L::RECT, 1) + vec(L::RECT, 3) - vec(L::REFRACT, 2) / cm_per_px;
		return (floor_row - vec(L::FORM, 2)) * cm_per_px;
	};
	const double some = wet_cm(R"({"ice": {"g": 110, "particles": 2000}, "water": {"g": 10}})");
	const double trace = wet_cm(R"({"ice": {"g": 110, "particles": 2000}})"); // (its meltwater, a trace)
	MESSAGE("10 g of water: wet to " << some << " cm over its floor; a trace: " << trace << " cm");
	CHECK(some > 0.45);
	CHECK(some < 0.8);
	CHECK(trace < 0.05);
}

namespace {

// (Stage 1753) the heap as the player sees it: the screen's pixel (optics_pixel: the display's light, gamut-mapped,
// sRGB-encoded) at the middle of the tan run up a 50 mL beaker's middle, as puzzle nothing_takes holds its sand
struct Heap {
	int px = 0; // the run's pixels
	double run_y = 0.0; // (the run's mean light: a surface's bright line going past one row is a 30th of it)
	double row = 0.0; // (its solids' row as the scene holds it, at 550 nm: what it reflects, the liquid in front of it apart)
	int rgb[3] = { 0, 0, 0 };
	double y = 0.0; // its light (linear, the luminance)
	lab::CieLab lab;
};

Heap seen(lab::Ui &ui) {
	const lab::OpticsScene &scene = ui.optics();
	const int body = lab::optics_body(scene, "beaker");
	REQUIRE(body >= 0);
	namespace L = lab::optics_layout;
	const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS) * 4];
	const int x = static_cast<int>(rect[0] + rect[2] * 0.5f);
	const auto tan = [&](int y, double p[4]) {
		lab::optics_pixel(scene, x, y, p);
		return p[3] > 0.0 && p[0] - p[2] > 0.04;
	};
	double p[4];
	int low = static_cast<int>(rect[1] + rect[3]), high = low;
	while (low > rect[1] && !tan(low, p)) {
		--low;
	}
	high = low;
	while (high > rect[1] && tan(high - 1, p)) {
		--high;
	}
	const auto linear = [](double c) { return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4); };
	Heap out;
	const int set = static_cast<int>(rect[static_cast<size_t>(L::SET * 4)]);
	out.row = static_cast<double>(scene.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::SOLID_ROW) * L::ROW + 170)]);
	out.px = low - high + 1;
	for (int y = high; y <= low; ++y) {
		lab::optics_pixel(scene, x, y, p);
		out.run_y += (0.2126729 * linear(p[0]) + 0.7151522 * linear(p[1]) + 0.0721750 * linear(p[2])) / out.px;
	}
	tan((low + high) / 2, p);
	const double r = linear(p[0]), g = linear(p[1]), b = linear(p[2]);
	for (int k = 0; k < 3; ++k) {
		out.rgb[k] = static_cast<int>(std::lround(p[k] * 255.0));
	}
	out.y = 0.2126729 * r + 0.7151522 * g + 0.0721750 * b;
	out.lab = lab::to_lab(chem::optics::Xyz{ 0.4124564 * r + 0.3575761 * g + 0.1804375 * b, 0.2126729 * r + 0.7151522 * g + 0.0721750 * b, 0.0193339 * r + 0.1191920 * g + 0.9503041 * b });
	return out;
}

// (and a bench of it: the beaker, and `more` beside it)
std::unique_ptr<lab::Ui> sand_bench(const std::string &contents, const std::string &more = "") {
	const std::string json = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [12, 7], "contents": )" + contents + "}" + more + "]}";
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(json, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	return ui;
}

Heap heap(const std::string &contents) {
	return seen(*sand_bench(contents));
}

// (Stage 1811) the sand's rows at 550 nm as the screen has them, read from a heap of it and not written in (they were
// Stage 1753's Grand Isle sand's, 0.244 dry and 0.101 under water): dry, and under water whole
struct SandRows {
	double dry = 0.0, wet = 0.0;
};
const SandRows &sand_rows() {
	static const SandRows rows{ heap(R"({"quartz": {"g": 1, "particles": 1000000}})").row, heap(R"({"quartz": {"g": 1, "particles": 1000000}, "water": {"g": 10}})").row };
	return rows;
}

} // namespace

TEST_CASE("wet powders: sand under water is darker than dry, as Kubelka and Munk have it from its grains' own scattering; tan both ways (Stage 1753)") {
	// puzzle nothing_takes's sand (1 g of quartz in a million grains, 89 um, in a 50 mL beaker), dry and under 10 g of
	// water, as the screen draws it: dry, its grains' measured reflectance (data/optics/quartz_sand.csv); under water, its
	// row made wet by Stage 457's wet_powders (mie::wet_row) and drawn as Stage 490's seen-through bed. Held to Kubelka
	// and Munk's account of a wet soil (Twomey, Bohren and Mergenthaler 1986), wet_powders' own law: K/S = (1 - R)^2 / 2R
	// grows by the grains' transport scattering in air over that in water (lab::mie::grain_transport: n 1.547), and the
	// bed turns back R = 1 + K/S - sqrt(K/S (K/S + 2)); at the dry heap's own light, within a tenth: the law applied
	// once (lost or doubled, this fails), not a measurement of wet sand
	const double dry_t = lab::mie::grain_transport(1.547, 89.0, 1.0, 0.0), wet_t = lab::mie::grain_transport(1.547, 89.0, 1.333, 0.0);
	const Heap dry = heap(R"({"quartz": {"g": 1, "particles": 1000000}})");
	const Heap wet = heap(R"({"quartz": {"g": 1, "particles": 1000000}, "water": {"g": 10}})");
	const double ks = (1.0 - dry.y) * (1.0 - dry.y) / (2.0 * dry.y) * dry_t / wet_t;
	const double law = (1.0 + ks - std::sqrt(ks * (ks + 2.0))) / dry.y;
	MESSAGE("sand dry: " << dry.px << " px of heap, drawn (" << dry.rgb[0] << ", " << dry.rgb[1] << ", " << dry.rgb[2] << "), light " << dry.y << ", L " << dry.lab.l << " a " << dry.lab.a << " b " << dry.lab.b);
	MESSAGE("sand wet: " << wet.px << " px of heap, drawn (" << wet.rgb[0] << ", " << wet.rgb[1] << ", " << wet.rgb[2] << "), light " << wet.y << ", L " << wet.lab.l << " a " << wet.lab.a << " b " << wet.lab.b);
	MESSAGE("wet over dry " << wet.y / dry.y << ", Kubelka and Munk's " << law << " (transport dry " << dry_t << ", wet " << wet_t << ")");
	REQUIRE(dry.px > 3);
	REQUIRE(wet.px > 3);
	CHECK(wet.y / dry.y == doctest::Approx(law).epsilon(0.1));
	// and tan both ways: yellow over blue, a little red (Stage 1811: the Ottawa sample under D65 alone, L* 72.4, a* 1.1, b* 7.3;
	// Stage 1753's Grand Isle sand L* 56.4, a* 0.6, b* 11.2)
	CHECK(dry.lab.b > 3.0);
	CHECK(dry.lab.a > 0.0);
	CHECK(wet.lab.b > 3.0);
}

TEST_CASE("wet powders: dry quartz sand is drawn as much brighter than Stage 1753's Grand Isle sand as the two measured sands are, and darker wet than dry (Stage 1811)") {
	// the user (2026-12-31): the dry sand brighter, as beach sands are. The law, set before any number was read: the samples
	// under D65 alone, Y 0.4423 (Ottawa GDS74, data/optics/quartz_sand.csv) over 0.2430 (Grand Isle, Stage 1753's row), 1.820;
	// the drawn dry heap's light over the light main drew it at before this stage (GRAND_ISLE, read from the Stage 1753
	// test's message on main at 43d474737c, on the runners: 0.27227) by that ratio, within a fifth (the display's mapping and the pixel read)
	constexpr double GRAND_ISLE = 0.27227, SAMPLES = 0.44228 / 0.24299;
	constexpr double DRY_ROW = 0.44178, WET_ROW = 0.24070; // (sand_rows() on the runners at this stage's land)
	const Heap dry = heap(R"({"quartz": {"g": 1, "particles": 1000000}})");
	const Heap wet = heap(R"({"quartz": {"g": 1, "particles": 1000000}, "water": {"g": 10}})");
	MESSAGE("quartz sand dry: light " << dry.y << " (Stage 1753's " << GRAND_ISLE << ", " << dry.y / GRAND_ISLE << " of it; the samples' " << SAMPLES << "), wet " << wet.y);
	REQUIRE(dry.px > 3);
	REQUIRE(wet.px > 3);
	CHECK(dry.y / GRAND_ISLE == doctest::Approx(SAMPLES).epsilon(0.2));
	CHECK(wet.y < dry.y);
	// the rows the damp tests read (sand_rows), pinned to what they read as this stage landed, within 1 % each
	MESSAGE("quartz sand's rows at 550 nm: dry " << sand_rows().dry << ", under water " << sand_rows().wet);
	CHECK(sand_rows().dry == doctest::Approx(DRY_ROW).epsilon(0.01));
	CHECK(sand_rows().wet == doctest::Approx(WET_ROW).epsilon(0.01));
}

// (Stage 1753, GAME_SPEC §12, SM1) A heap's row is its dry one and its wet one by the share of its bed its liquid wets: the bulk
// under the level its liquid fills its pores to (Stage 490). It was wet whole at the first drop. The law, set before any number
// was read: 2 g of quartz at a heap's packing has 2 / 2.65 = 0.755 mL of pores, so 0.05 g of water wets 0.066 of it (to a 128th
// up: 9/128), and its light is the dry one less that share of the way to the fully wet one (a fortieth for the display's
// mapping and the pixel read)
TEST_CASE("wet powders: a drop of water on sand wets the share of it the drop fills the pores of, the rest of the heap as dry (Stage 1753)") {
	const Heap dry = heap(R"({"quartz": {"g": 2, "particles": 2000000}})");
	const Heap drop = heap(R"({"quartz": {"g": 2, "particles": 2000000}, "water": {"g": 0.05}})");
	const Heap wet = heap(R"({"quartz": {"g": 2, "particles": 2000000}, "water": {"g": 10}})");
	const double share = 9.0 / 128.0, law = 1.0 - share * (1.0 - wet.y / dry.y);
	MESSAGE("sand dry: light " << dry.y << "; 0.05 g of water on it: " << drop.y << "; under 10 g: " << wet.y << "; the drop's over dry " << drop.y / dry.y << ", the law's " << law);
	REQUIRE(dry.px > 3);
	REQUIRE(drop.px > 3);
	REQUIRE(wet.y < 0.6 * dry.y); // (fully wet as before: Kubelka and Munk's, above)
	CHECK(drop.y / dry.y == doctest::Approx(law).epsilon(0.025));
	CHECK(drop.y / dry.y > 0.9); // (near dry: under a tenth of the way)
}

// (Stage 1753, SM1) Water poured onto sand at once darkens it over the 0.3 s the water comes in over (Stage 1746). The law, set
// before any number was read: a smoothstep's greatest speed is 1.5 times its mean, so no frame of it moves the heap's row (what
// its solids reflect, the scene's) by more than 1.5 dt / 0.3 of its whole way (and a tenth of that for rounding); and it gets
// there. Its pixels' light (the run's mean up its middle) is told: the water coming in front of it comes on its own curve
// (its surface's height, Stage 1746), so their sum is no one smoothstep
TEST_CASE("wet powders: water poured onto sand at once darkens the heap over 0.3 s, at no frame by more than a smoothstep's most (Stage 1753)") {
	constexpr double DT = 1.0 / 60.0, MOST = 1.1 * 1.5 * DT / 0.3;
	const std::unique_ptr<lab::Ui> ui = sand_bench(R"({"quartz": {"g": 2, "particles": 2000000}})", R"(, {"id": "jug", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [20, 7], "contents": {"water": {"g": 10}}})");
	for (int k = 0; k < 30; ++k) {
		ui->frame(DT);
	}
	const Heap first = seen(*ui);
	REQUIRE(first.px > 3);
	std::string why;
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "pour", "from": "jug", "to": "beaker", "all": true})", why), why);
	std::vector<Heap> frames{ first };
	for (int k = 0; k < 60; ++k) {
		ui->frame(DT);
		frames.push_back(seen(*ui));
	}
	double most = 0.0, most_light = 0.0;
	std::ostringstream rows, lights;
	for (size_t k = 1; k < frames.size(); ++k) {
		most = std::max(most, std::fabs(frames[k].row - frames[k - 1].row));
		most_light = std::max(most_light, std::fabs(frames[k].run_y - frames[k - 1].run_y));
	}
	for (size_t k = 0; k < 24; ++k) {
		rows << " " << frames[k].row;
		lights << " " << frames[k].run_y;
	}
	const double way = first.row - frames.back().row, light_way = first.run_y - frames.back().run_y;
	MESSAGE("sand's row at 550 nm, frame by frame:" << rows.str() << "; the way " << way << ", at most " << most << " a frame, " << most / way << " of it (the law's " << MOST << ")");
	MESSAGE("its pixels' light:" << lights.str() << "; the way " << light_way << ", at most " << most_light << " a frame, " << most_light / light_way << " of it");
	CHECK(way > 0.3 * first.row); // (it got there: wet)
	CHECK(most <= MOST * way);
}

// (Stage 1753, SM1; the review) A drop too small to raise the level by a twentieth of a pixel (Stage 1746 eases none such) still
// wets its share of a small heap over 0.3 s. The law as above, set before any number was read: the least a pour gives (a drop,
// 0.078 mL) into a 250 mL beaker, on a bench seen at half the scale, on 0.5 g of sand (its pores 0.19 mL) wets about two fifths
// of it, no frame by more than a smoothstep's most of the way
TEST_CASE("wet powders: a drop too small to raise the level wets its share of a small heap of sand over 0.3 s, not at once (Stage 1753)") {
	constexpr double DT = 1.0 / 60.0, MOST = 1.1 * 1.5 * DT / 0.3;
	std::string why;
	const std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [24, 14], "contents": {"quartz": {"g": 0.5, "particles": 500000}}},
		{"id": "jug", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [36, 14], "contents": {"water": {"g": 10}}}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int k = 0; k < 30; ++k) {
		ui->frame(DT);
	}
	const Heap first = seen(*ui);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "pour", "from": "jug", "to": "beaker", "ml": 0.01})", why), why);
	std::vector<double> rows{ first.row };
	for (int k = 0; k < 60; ++k) {
		ui->frame(DT);
		rows.push_back(seen(*ui).row);
	}
	double most = 0.0;
	std::ostringstream told;
	for (size_t k = 1; k < rows.size(); ++k) {
		most = std::max(most, std::fabs(rows[k] - rows[k - 1]));
	}
	for (size_t k = 0; k < 24; ++k) {
		told << " " << rows[k];
	}
	for (const lab::ItemView &i : ui->lab().view().items) {
		if (i.id == "beaker") {
			MESSAGE("the beaker holds " << i.liquid_ml << " mL of liquid on " << i.solid_ml << " mL of sand");
		}
	}
	const double way = first.row - rows.back();
	MESSAGE("a small heap's row at 550 nm, frame by frame:" << told.str() << "; the way " << way << " (dry " << first.row << "), at most " << most << " a frame, " << most / way << " of it (the law's " << MOST << ")");
	CHECK(way > 0.1 * first.row); // (a share of it wet)
	CHECK(way < 0.5 * first.row); // (not all of it)
	CHECK(most <= MOST * way);
}

// (Stage 1753, SM1; the review) Grains that come with their liquid were never dry: damp sand tipped into an empty beaker (a tip
// takes its pores' liquid with its grains, Stage 473) is drawn as damp as it is from the first frame its heap is seen. The law,
// set before any number was read: no frame's row further from the heap's settled one than a twentieth of the way from dry to it
TEST_CASE("wet powders: damp sand tipped into an empty beaker is drawn damp from its first frame, never dry and then darkening (Stage 1753)") {
	constexpr double DT = 1.0 / 60.0;
	std::string why;
	const std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [24, 14]},
		{"id": "jar", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [36, 14], "contents": {"quartz": {"g": 2, "particles": 2000000}, "water": {"g": 0.2}}}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int k = 0; k < 30; ++k) {
		ui->frame(DT);
	}
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "tip", "from": "jar", "to": "beaker", "species": "quartz", "g": 1})", why), why);
	std::vector<Heap> frames;
	for (int k = 0; k < 180; ++k) { // (3 s: past its fall, TIP_S)
		ui->frame(DT);
		frames.push_back(seen(*ui));
	}
	for (const lab::ItemView &i : ui->lab().view().items) {
		if (i.id == "beaker") {
			MESSAGE("the beaker holds " << i.liquid_ml << " mL of liquid on " << i.solid_ml << " mL of sand");
		}
	}
	const double settled = frames.back().row;
	std::ostringstream told;
	double far = 0.0;
	int first = -1;
	for (size_t k = 0; k < frames.size(); ++k) {
		if (frames[k].px > 3) {
			first = first < 0 ? static_cast<int>(k) : first;
			far = std::max(far, std::fabs(frames[k].row - settled));
		}
		if (k < 24) {
			told << " " << (frames[k].px > 3 ? frames[k].row : -1.0);
		}
	}
	const double dry = sand_rows().dry; // (the dry row of the same sand; Stage 1811: read, not written in)
	MESSAGE("the tipped heap's row at 550 nm, frame by frame (-1: not yet seen):" << told.str() << "; settled " << settled << ", dry " << dry << "; furthest from settled " << far << ", first seen at frame " << first);
	REQUIRE(first >= 0);
	CHECK(settled < dry - 0.01); // (it is damp)
	CHECK(far <= 0.05 * (dry - settled));
}

// (Stage 1753, SM1; the review) And as it dries: half of a small heap damp with a drop tipped out takes all of the drop with it
// (a tip takes what the bed it leaves could keep), and the half left behind dries over 0.3 s, never at once. The law, set before
// any number was read: no frame by more than a smoothstep's most of the way
TEST_CASE("wet powders: half a damp small heap tipped out takes its drop, and the half left dries over 0.3 s, not at once (Stage 1753)") {
	constexpr double DT = 1.0 / 60.0, MOST = 1.1 * 1.5 * DT / 0.3;
	std::string why;
	const std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [24, 14], "contents": {"quartz": {"g": 0.5, "particles": 500000}}},
		{"id": "jug", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [36, 14], "contents": {"water": {"g": 10}}},
		{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [12, 14]}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int k = 0; k < 30; ++k) {
		ui->frame(DT);
	}
	const Heap dry = seen(*ui);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "pour", "from": "jug", "to": "beaker", "ml": 0.01})", why), why);
	for (int k = 0; k < 60; ++k) {
		ui->frame(DT);
	}
	const Heap wet = seen(*ui);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "tip", "from": "beaker", "to": "dish", "species": "quartz", "g": 0.25})", why), why);
	std::vector<double> rows{ wet.row };
	for (int k = 0; k < 60; ++k) {
		ui->frame(DT);
		rows.push_back(seen(*ui).row);
	}
	for (const lab::ItemView &i : ui->lab().view().items) {
		if (i.id == "beaker") {
			MESSAGE("the beaker holds " << i.liquid_ml << " mL of liquid on " << i.solid_ml << " mL of sand");
		}
	}
	double most = 0.0;
	std::ostringstream told;
	for (size_t k = 1; k < rows.size(); ++k) {
		most = std::max(most, std::fabs(rows[k] - rows[k - 1]));
	}
	for (size_t k = 0; k < 24; ++k) {
		told << " " << rows[k];
	}
	const double way = rows.back() - wet.row;
	MESSAGE("the half left's row at 550 nm as it dries, frame by frame:" << told.str() << "; the way " << way << " (dry " << dry.row << ", wet " << wet.row << "), at most " << most << " a frame, " << most / way << " of it (the law's " << MOST << ")");
	CHECK(way > 0.1 * dry.row); // (it dried)
	CHECK(most <= MOST * way);
}

namespace {

// (Stage 1753, SM1; the third review) a tip from or onto a damp heap, the beaker's row frame by frame from before it: the law, set
// before any number was read, no frame by more than a smoothstep's most of the way it goes, or a fiftieth of the way from dry
// sand to sand under water (sand_rows: 0.244 and 0.101 for Stage 1753's Grand Isle sand), the larger
// (its law's limit returned: the steepest frame a tip alone may take. first_limit and then_limit set (the user, 2026-12-30
// 12:58Z, the case with two tips): each frame held instead to the steeper of the limits of the tips then running, each tip's
// own from its case alone)
double tipped_smoothly(const char *what, const std::string &items, const std::string &tip, const std::string &then = "", int then_at = 0, double first_limit = 0.0, double then_limit = 0.0) {
	constexpr double DT = 1.0 / 60.0, MOST = 1.1 * 1.5 * DT / 0.3;
	const double SPAN = sand_rows().dry - sand_rows().wet;
	std::string why;
	const std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [)" + items + "]}", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int k = 0; k < 30; ++k) {
		ui->frame(DT);
	}
	// (its pores, at sand's packing of half (bed_share), as many as its solids; the share in 128ths; its row the dry one and
	// the one under water mixed by it)
	const auto settles = [&] {
		double share = 0.0;
		for (const lab::ItemView &i : ui->lab().view().items) {
			share = i.id == "beaker" && i.solid_ml > 0.0 ? std::ceil(128.0 * std::min(i.liquid_ml / i.solid_ml, 1.0)) / 128.0 : share;
		}
		return sand_rows().dry - share * SPAN;
	};
	std::vector<double> rows{ seen(*ui).row };
	const double was = settles();
	REQUIRE_MESSAGE(ui->lab().command(tip, why), why);
	for (int k = 0; k < 120; ++k) {
		if (!then.empty() && k == then_at) {
			REQUIRE_MESSAGE(ui->lab().command(then, why), why); // (a second tip while the first one's grains fall)
		}
		ui->frame(DT);
		rows.push_back(seen(*ui).row);
	}
	const double way = std::fabs(rows.back() - rows.front()), law = std::max(MOST * way, SPAN / 50.0);
	const bool own = first_limit > 0.0;
	double most = 0.0, over = 0.0; // (over: the most a frame went past its limit)
	std::ostringstream told;
	for (size_t k = 1; k < rows.size(); ++k) {
		const double step = std::fabs(rows[k] - rows[k - 1]), limit = !own ? law : static_cast<int>(k) <= then_at ? first_limit : std::max(first_limit, then_limit);
		most = std::max(most, step);
		over = std::max(over, step - limit);
	}
	for (size_t k = 0; k < 30; ++k) {
		told << " " << rows[k];
	}
	const double is = settles();
	const std::string held = own ? "; held to each tip's own: " + std::to_string(first_limit) + ", then the steeper of it and " + std::to_string(then_limit) : std::string();
	MESSAGE(std::string(what) << ": the beaker's heap's row at 550 nm, frame by frame from before the tip:" << told.str() << "; the way " << way << ", at most " << most << " a frame (the law's " << law << held << "); its first " << rows.front() << " and last " << rows.back() << ", the shares its liquid wets " << was << " and " << is);
	CHECK(std::fabs(rows.front() - was) <= SPAN / 50.0); // (as wet as its liquid has it, before and after)
	CHECK(std::fabs(rows.back() - is) <= SPAN / 50.0);
	CHECK(over <= 0.0);
	return law;
}

} // namespace

TEST_CASE("wet powders: a damp heap half tipped out, what it keeps drawn from as wet as it was, not wetter at once (Stage 1753)") {
	tipped_smoothly("the giver, held damp before and at its share after", R"({"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [24, 14], "contents": {"quartz": {"g": 2, "particles": 2000000}, "water": {"g": 0.5}}},
		{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [36, 14]})",
		R"({"do": "tip", "from": "beaker", "to": "dish", "species": "quartz", "g": 1})");
}

TEST_CASE("wet powders: damp sand tipped onto a heap as damp stays as damp, never drier at once and then darkening (Stage 1753)") {
	tipped_smoothly("the taker, held damp before and at its share after", R"({"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [24, 14], "contents": {"quartz": {"g": 1, "particles": 1000000}, "water": {"g": 0.25}}},
		{"id": "jar", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [36, 14], "contents": {"quartz": {"g": 2, "particles": 2000000}, "water": {"g": 0.5}}})",
		R"({"do": "tip", "from": "jar", "to": "beaker", "species": "quartz", "g": 1})");
}

TEST_CASE("wet powders: dry sand tipped onto a damp heap pales it as its grains land, never at once (Stage 1753)") {
	tipped_smoothly("a dry tip's taker, held damp before and at its share after", R"({"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [24, 14], "contents": {"quartz": {"g": 1, "particles": 1000000}, "water": {"g": 0.25}}},
		{"id": "jar", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [36, 14], "contents": {"quartz": {"g": 2, "particles": 2000000}}})",
		R"({"do": "tip", "from": "jar", "to": "beaker", "species": "quartz", "g": 1})");
}

TEST_CASE("wet powders: damp sand tipped onto a soaked heap pales it as much as it should, never darker for a moment (Stage 1753)") {
	tipped_smoothly("a soaked taker, held at its share before and after", R"({"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [24, 14], "contents": {"quartz": {"g": 1, "particles": 1000000}, "water": {"g": 0.4}}},
		{"id": "jar", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [36, 14], "contents": {"quartz": {"g": 2, "particles": 2000000}, "water": {"g": 0.2}}})",
		R"({"do": "tip", "from": "jar", "to": "beaker", "species": "quartz", "g": 1})");
}

// (Stage 1753, the review of the dry tip's mend) two tips within a fall's 0.4 s, one of them bringing liquid: damp sand, and
// dry sand 0.2 s after it while the damp grains still fall; and the other way about. tipped_smoothly's law was set before any
// number was read, on the net way, first row to last; the dry tip pales the heap and the damp one then darkens it back, so the
// net way is short of the way each tip goes, and the dry tip's own steepest frame (0.0033, within its own case's 0.0043) read
// past it (0.00286). The user (2026-12-30 12:58Z, by the inbox): "Yes, hold each tip of sand to its own limit in the test
// with two tips." So each tip is run alone on this bench for its own limit, and each frame of the two is held to the steeper
// of the limits of the tips then running (the first's, then from the second's tip on the steeper of both). Every other case
// keeps its law
TEST_CASE("wet powders: dry and damp sand tipped onto a heap one 0.2 s after the other move its colour over frames, never at once (Stage 1753)") {
	const std::string bench = R"({"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [24, 14], "contents": {"quartz": {"g": 1, "particles": 1000000}, "water": {"g": 0.25}}},
		{"id": "jar", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [36, 14], "contents": {"quartz": {"g": 2, "particles": 2000000}, "water": {"g": 0.5}}},
		{"id": "dry", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [12, 14], "contents": {"quartz": {"g": 2, "particles": 2000000}}})";
	const char *damp = R"({"do": "tip", "from": "jar", "to": "beaker", "species": "quartz", "g": 1})", *dry = R"({"do": "tip", "from": "dry", "to": "beaker", "species": "quartz", "g": 1})";
	const double damp_limit = tipped_smoothly("damp alone", bench, damp), dry_limit = tipped_smoothly("dry alone", bench, dry);
	tipped_smoothly("damp, then dry while it falls", bench, damp, dry, 12, damp_limit, dry_limit);
	tipped_smoothly("dry, then damp while it falls", bench, dry, damp, 12, dry_limit, damp_limit);
}

// (Stage 1753, the seventh review) the giver of a whole tip, its row on every frame of its grains' fall (TIP_S, 0.4 s): as wet
// as it was, within a fiftieth of the way from dry to under water, never wetter as its grains drawn grow fewer
TEST_CASE("wet powders: a damp heap tipped out whole goes as damp as it was, never darkening as it leaves (Stage 1753)") {
	constexpr double DT = 1.0 / 60.0;
	const double SPAN = sand_rows().dry - sand_rows().wet;
	std::string why;
	const std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [24, 14], "contents": {"quartz": {"g": 2, "particles": 2000000}, "water": {"g": 0.25}}},
		{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [36, 14]}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int k = 0; k < 30; ++k) {
		ui->frame(DT);
	}
	double share = 0.0; // (its pores, at sand's packing of half, as many as its solids; in 128ths)
	for (const lab::ItemView &i : ui->lab().view().items) {
		share = i.id == "beaker" && i.solid_ml > 0.0 ? std::ceil(128.0 * std::min(i.liquid_ml / i.solid_ml, 1.0)) / 128.0 : share;
	}
	const double was = sand_rows().dry - share * SPAN;
	std::vector<double> rows{ seen(*ui).row };
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "tip", "from": "beaker", "to": "dish", "species": "quartz", "g": 2})", why), why);
	for (int k = 0; k < 21; ++k) { // (the fall's first 0.35 s: its last grains still drawn)
		ui->frame(DT);
		rows.push_back(seen(*ui).row);
	}
	std::ostringstream told;
	double far = 0.0;
	for (const double row : rows) {
		told << " " << row;
		far = std::max(far, std::fabs(row - was));
	}
	MESSAGE("the giver's row at 550 nm, frame by frame from before the tip:" << told.str() << "; its share's " << was << ", at most " << far << " from it");
	CHECK(std::fabs(rows.front() - was) <= SPAN / 50.0);
	CHECK(far <= SPAN / 50.0);
}

// (Stage 1753, the eighth review) pieces under standing liquid tipped out whole (few grains: no slurry; one piece holds no
// pores' liquid): drawn as wet as they lay, the liquid left behind counted as well as what went with them
TEST_CASE("wet powders: a lump of quartz tipped out of water goes as wet as it lay, never dry at once (Stage 1753)") {
	constexpr double DT = 1.0 / 60.0;
	const double SPAN = sand_rows().dry - sand_rows().wet;
	std::string why;
	const std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [24, 14], "contents": {"quartz": {"g": 2, "particles": 1}, "water": {"g": 20}}},
		{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [36, 14]}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int k = 0; k < 30; ++k) {
		ui->frame(DT);
	}
	std::vector<double> rows{ seen(*ui).row };
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "tip", "from": "beaker", "to": "dish", "species": "quartz", "g": 2})", why), why);
	for (int k = 0; k < 21; ++k) { // (the fall's first 0.35 s: the piece still drawn)
		ui->frame(DT);
		rows.push_back(seen(*ui).row);
	}
	std::ostringstream told;
	double far = 0.0;
	for (const double row : rows) {
		told << " " << row;
		far = std::max(far, std::fabs(row - rows.front()));
	}
	MESSAGE("the lump's row at 550 nm, frame by frame from before the tip:" << told.str() << "; at most " << far << " from its first");
	CHECK(far <= SPAN / 50.0);
}

// (Stage 1753, the ninth review) two pieces under less water than fills their pores, tipped out whole: what stays and what
// goes with them each counted once, as the liquid going eases out
TEST_CASE("wet powders: two damp pieces of quartz tipped out go as damp as they lay, never wetter at once (Stage 1753)") {
	constexpr double DT = 1.0 / 60.0;
	const double SPAN = sand_rows().dry - sand_rows().wet;
	std::string why;
	const std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [24, 14], "contents": {"quartz": {"g": 2, "particles": 2}, "water": {"g": 0.4}}},
		{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [36, 14]}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int k = 0; k < 30; ++k) {
		ui->frame(DT);
	}
	double share = 0.0; // (the tenth review: damp, not only steady: its pores, at sand's packing of half, as many as its solids)
	for (const lab::ItemView &i : ui->lab().view().items) {
		share = i.id == "beaker" && i.solid_ml > 0.0 ? std::ceil(128.0 * std::min(i.liquid_ml / i.solid_ml, 1.0)) / 128.0 : share;
	}
	const double pieces_wet = heap(R"({"quartz": {"g": 2, "particles": 2}, "water": {"g": 20}})").row; // (Stage 1811: read; 0.096 for Grand Isle)
	const double was = sand_rows().dry - share * (sand_rows().dry - pieces_wet); // (the eleventh review: between dry and these pieces' own row under water)
	std::vector<double> rows{ seen(*ui).row };
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "tip", "from": "beaker", "to": "dish", "species": "quartz", "g": 2})", why), why);
	for (int k = 0; k < 21; ++k) { // (the fall's first 0.35 s: the pieces still drawn)
		ui->frame(DT);
		rows.push_back(seen(*ui).row);
	}
	std::ostringstream told;
	double far = 0.0;
	for (const double row : rows) {
		told << " " << row;
		far = std::max(far, std::fabs(row - rows.front()));
	}
	MESSAGE("the pieces' row at 550 nm, frame by frame from before the tip:" << told.str() << "; at most " << far << " from its first, its share's " << was);
	CHECK(std::fabs(rows.front() - was) <= SPAN / 50.0);
	CHECK(far <= SPAN / 50.0);
}

// (Stage 1753, the final read) Every damp bed with a grain index takes its row by the share of its bed its liquid wets, not sand
// alone: the puzzles' ice baths (100 g of crushed ice with 15 g of water, in the cold) were drawn wet throughout, and are now
// near their dry row. The law, set before any number was read: 100 g of ice at 0.917 g/mL is 109 mL of solids and as much of
// pores at a heap's packing, so 15 g of water wets 0.138 of it (to a 128th up: 18/128); its row (the scene's, 550 nm) is the dry
// one less that share of the way to the one under 110 g, which fills them all (within a hundredth)
TEST_CASE("wet powders: an ice bath of crushed ice and a little water takes the share of its bed the water wets, near its dry row, as sand does (Stage 1753)") {
	const auto row = [](const std::string &contents) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench(contents), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene &scene = ui->optics();
		const int body = lab::optics_body(scene, "beaker");
		REQUIRE(body >= 0);
		namespace L = lab::optics_layout;
		const int set = static_cast<int>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::SET) * 4]);
		return static_cast<double>(scene.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::SOLID_ROW) * L::ROW + 170)]);
	};
	const double dry = row(R"({"ice": {"g": 100, "particles": 2000}})");
	const double damp = row(R"({"ice": {"g": 100, "particles": 2000}, "water": {"g": 15}})");
	const double wet = row(R"({"ice": {"g": 100, "particles": 2000}, "water": {"g": 110}})");
	const Seen dry_seen = seen(R"({"ice": {"g": 100, "particles": 2000}})"), damp_seen = seen(R"({"ice": {"g": 100, "particles": 2000}, "water": {"g": 15}})"),
			   wet_seen = seen(R"({"ice": {"g": 100, "particles": 2000}, "water": {"g": 110}})");
	const double share = 18.0 / 128.0, law = dry - share * (dry - wet);
	MESSAGE("ice's row at 550 nm: dry " << dry << ", with 15 g of water " << damp << " (the law's " << law << "), with 110 g " << wet << "; L* a fifth up: dry " << dry_seen.low.l << ", damp " << damp_seen.low.l << ", wet " << wet_seen.low.l);
	REQUIRE(dry - wet > 0.05); // (wet is darker: the law has a way to go)
	CHECK(damp == doctest::Approx(law).epsilon(0.01));
}

namespace {

// (Stage 1753, SM1; the inbox, request 2024) dry sand tipped onto a heap while a drop's wetting still eases in (a drop: the
// 0.1 mL on 2 g of quartz): the heap's row frame by frame at 60 a second, from before the drop. The law
// was set before any number was read, and it is the one the tips above are held to: no frame by more than a smoothstep's most of the
// larger way it goes (darker as the drop wets it, paler as the dry grains thin its share), or a fiftieth of the way from dry sand
// to sand under water, the larger; the last row is at the share its liquid wets on the doubled bed, within that fiftieth, as
// tipped_smoothly's. (q2028, the inbox for the user: while a heap's wetting eases or its grains fall it is drawn as it is,
// not held by Stage 496's colour hold nor in 128ths, whose steps on top of the ease's broke this law: the TDD's "Tests".)
void tipped_while_easing(double after_s) {
	constexpr double DT = 1.0 / 60.0, MOST = 1.1 * 1.5 * DT / 0.3;
	const double SPAN = sand_rows().dry - sand_rows().wet;
	CAPTURE(after_s);
	std::string why;
	const std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [24, 14], "contents": {"quartz": {"g": 2, "particles": 2000000}}},
		{"id": "jug", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [36, 14], "contents": {"water": {"g": 10}}},
		{"id": "jar", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [12, 14], "contents": {"quartz": {"g": 2, "particles": 2000000}}}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int k = 0; k < 30; ++k) {
		ui->frame(DT);
	}
	const auto settles = [&] { // (its pores, as many as its solids; in 128ths: tipped_smoothly's)
		double share = 0.0;
		for (const lab::ItemView &i : ui->lab().view().items) {
			share = i.id == "beaker" && i.solid_ml > 0.0 ? std::ceil(128.0 * std::min(i.liquid_ml / i.solid_ml, 1.0)) / 128.0 : share;
		}
		return sand_rows().dry - share * SPAN;
	};
	std::vector<double> rows{ seen(*ui).row };
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "pour", "from": "jug", "to": "beaker", "ml": 0.1})", why), why);
	const int tip_at = static_cast<int>(std::lround(after_s / DT));
	for (int k = 0; k < 150; ++k) {
		if (k == tip_at) {
			REQUIRE_MESSAGE(ui->lab().command(R"({"do": "tip", "from": "jar", "to": "beaker", "species": "quartz", "g": 2})", why), why);
		}
		ui->frame(DT);
		rows.push_back(seen(*ui).row);
	}
	double most = 0.0, lowest = rows.front();
	std::ostringstream told;
	for (size_t k = 1; k < rows.size(); ++k) {
		most = std::max(most, std::fabs(rows[k] - rows[k - 1]));
		lowest = std::min(lowest, rows[k]);
	}
	for (size_t k = 0; k < 40; ++k) {
		told << " " << rows[k];
	}
	const double way = std::max(rows.front() - lowest, rows.back() - lowest), limit = std::max(MOST * way, SPAN / 50.0), is = settles();
	MESSAGE("dry sand tipped " << after_s << " s after a drop: the heap's row at 550 nm, frame by frame from before the drop:" << told.str() << "; the larger way " << way << ", at most " << most << " a frame (the law's " << limit << "); first " << rows.front() << ", darkest " << lowest << ", last " << rows.back() << " (its share's " << is << ")");
	CHECK(rows.front() - lowest > SPAN / 50.0); // (the drop wet it, more than the floor: the case can tell)
	CHECK(std::fabs(rows.back() - is) <= SPAN / 50.0); // (it ends on what is there)
	CHECK(most <= limit);
}

} // namespace

TEST_CASE("wet powders: dry sand tipped onto a heap while a drop still wets it moves its colour over frames, never at once (Stage 1753)") {
	tipped_while_easing(0.1);
	tipped_while_easing(0.2);
}

TEST_CASE("wet powders: pink rock salt's heap is drawn pink, its iron oxide taking the blue and green (Stage 1805)") {
	// the heap as the pink salt puzzles hold it (6.5 g in 5720 grains), dry, as the screen draws it. The bound, set before any
	// number was read (2027-01-01T08:28Z): red over green and over blue, green not over blue by more than a tenth (not
	// cream or orange), and named a pink. Its row was 0.85 with one dip at 430 nm: cream
	const Heap salt = heap(R"({"pink_rock_salt": {"g": 6.5, "particles": 5720}})");
	const double r = std::pow((salt.rgb[0] / 255.0 + 0.055) / 1.055, 2.4), g = std::pow((salt.rgb[1] / 255.0 + 0.055) / 1.055, 2.4), b = std::pow((salt.rgb[2] / 255.0 + 0.055) / 1.055, 2.4);
	const lab::ColourName named = lab::colour_name(salt.lab);
	MESSAGE("pink rock salt: " << salt.px << " px of heap, drawn (" << salt.rgb[0] << ", " << salt.rgb[1] << ", " << salt.rgb[2] << "), L " << salt.lab.l << " a " << salt.lab.a << " b " << salt.lab.b << ": " << lab::colour_words(named));
	REQUIRE(salt.px > 3);
	CHECK(r > g);
	CHECK(r > b);
	CHECK(g <= 1.10 * b);
	CHECK(named.name.find("pink") != std::string::npos);
}
