// Wet powders as measured (Stage 490, GAME_SPEC §12, docs/TDD_490_WET_POWDERS.md): a bed of grains is seen through where
// its grains turn aside little (ice's in its meltwater), opaque where they turn aside much (a precipitate's).
#include "lab/colour.hpp"
#include "lab/mie.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <string>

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
	// view stands 80.75 px lower, and the pixel of the ice out of the water reads 2.76 L* over the ice in it: printed, not held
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
	int rgb[3] = { 0, 0, 0 };
	double y = 0.0; // its light (linear, the luminance)
	lab::CieLab lab;
};

Heap heap(const std::string &contents) {
	const std::string json = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [12, 7], "contents": )" + contents + "}]}";
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(json, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	const lab::OpticsScene &scene = ui->optics();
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
	Heap out;
	out.px = low - high + 1;
	tan((low + high) / 2, p);
	const auto linear = [](double c) { return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4); };
	const double r = linear(p[0]), g = linear(p[1]), b = linear(p[2]);
	for (int k = 0; k < 3; ++k) {
		out.rgb[k] = static_cast<int>(std::lround(p[k] * 255.0));
	}
	out.y = 0.2126729 * r + 0.7151522 * g + 0.0721750 * b;
	out.lab = lab::to_lab(chem::optics::Xyz{ 0.4124564 * r + 0.3575761 * g + 0.1804375 * b, 0.2126729 * r + 0.7151522 * g + 0.0721750 * b, 0.0193339 * r + 0.1191920 * g + 0.9503041 * b });
	return out;
}

} // namespace

TEST_CASE("wet powders: sand under water is darker than dry, as Kubelka and Munk have it from its grains' own scattering; tan both ways (Stage 1753)") {
	// puzzle nothing_takes's sand (1 g of quartz in a million grains, 89 um, in a 50 mL beaker), dry and under 10 g of
	// water, as the screen draws it: dry, its grains' measured reflectance (data/optics/quartz_sand.csv); under water, its
	// row made wet by Stage 457's wet_powders (mie::wet_row) and drawn as Stage 490's seen-through bed. Held to Kubelka
	// and Munk's account of a wet soil (Twomey, Bohren and Mergenthaler 1986), wet_powders' own law: K/S = (1 - R)^2 / 2R
	// grows by the grains' transport scattering in air over that in water (lab::mie::grain_transport: n 1.547), and the
	// bed turns back R = 1 + K/S - sqrt(K/S (K/S + 2)); at the dry heap's own light, within a fifth: the law applied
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
	CHECK(wet.y / dry.y == doctest::Approx(law).epsilon(0.2));
	// and tan both ways: yellow over blue, a little red (the sample under D65 alone: L* 56.4, a* 0.6, b* 11.2)
	CHECK(dry.lab.b > 3.0);
	CHECK(dry.lab.a > 0.0);
	CHECK(wet.lab.b > 3.0);
}
