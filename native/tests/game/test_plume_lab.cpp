// A drop's plume where it lands, fading as the vessel blends it (Stage 716, GAME_SPEC §13.4 What it brings, where it
// lands, §18 SM1): a base's drops into an acid with phenolphthalein are pink where they sink and gone once stirred in.
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "lab/optics_scene.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace {

// a flask of dilute sulfuric acid with phenolphthalein, a little short of its end point, under a burette of 0.1 M base (150 mL:
// some 4 cm deep, for a drop's plume to sink in)
const char *const BENCH = R"({"format": "chem-bench/2", "seed": 7, "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "burette", "kind": "vessel", "glassware": "burette", "volume_ml": 50, "wall": "glass", "wall_g": 60, "at": [15, 17],
		"contents": {"water": {"g": 40}, "sodium_hydroxide_aq": {"mol": 0.004}}},
	{"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [22, 23],
		"contents": {"water": {"g": 150}, "sulfuric_acid_aq": {"mol": 0.0005}, "phenolphthalein_aq": {"g": 0.005}}}]})";

struct Seen {
	double pink = 0.0; // the most pink (red and blue over green) over its liquid's middle
	std::vector<double> grid; // the colours there, for SM1
};

// its liquid, in the bottom eighth of its picture (60 mL in a 250 mL flask), across its middle half
Seen seen(lab::Ui &ui) {
	const lab::OpticsScene &scene = ui.optics();
	const int b = lab::optics_body(scene, "flask");
	REQUIRE(b >= 0);
	float r[4] = {};
	std::copy_n(&scene.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + b * lab::optics_layout::BODY_VECS + lab::optics_layout::RECT) * 4], 4, r);
	Seen out;
	out.pink = -1.0;
	for (int j = 0; j < 3; ++j) {
		for (int i = 0; i < 7; ++i) {
			double c[3] = {};
			lab::optics_area_truth(scene, static_cast<int>(r[0] + (0.3f + 0.4f * static_cast<float>(i) / 6.0f) * r[2]), static_cast<int>(r[1] + (0.88f + 0.09f * static_cast<float>(j) / 2.0f) * r[3]), 1, c);
			out.pink = std::max(out.pink, 0.5 * (c[0] + c[2]) - c[1]);
			out.grid.insert(out.grid.end(), c, c + 3);
		}
	}
	return out;
}

// (a look: PLUME_SHOTS=dir writes the flask as the truth draws it, a PPM)
void shot(lab::Ui &ui, const std::string &name) {
	const char *dir = std::getenv("PLUME_SHOTS");
	if (dir == nullptr) {
		return;
	}
	const lab::OpticsScene &scene = ui.optics();
	const int b = lab::optics_body(scene, "flask");
	float r[4] = {};
	std::copy_n(&scene.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + b * lab::optics_layout::BODY_VECS + lab::optics_layout::RECT) * 4], 4, r);
	const int w = static_cast<int>(r[2]), h = static_cast<int>(r[3]);
	std::ofstream out(std::string(dir) + "/" + name + ".ppm", std::ios::binary);
	out << "P6\n" << w << " " << h << "\n255\n";
	for (int y = 0; y < h; ++y) {
		for (int x = 0; x < w; ++x) {
			double c[3] = {};
			lab::optics_area_truth(scene, static_cast<int>(r[0]) + x, static_cast<int>(r[1]) + y, 1, c);
			for (const double v : c) {
				const double s = v <= 0.0031308 ? 12.92 * v : 1.055 * std::pow(v, 1.0 / 2.4) - 0.055;
				out.put(static_cast<char>(std::clamp(static_cast<int>(s * 255.0 + 0.5), 0, 255)));
			}
		}
	}
}

} // namespace

TEST_CASE("plume: a base's drops into an acid with phenolphthalein are pink where they sink, and fade as the stirred flask blends them (Stage 716)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(BENCH, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->reset_view();
	const double frame = 1.0 / 60.0;
	const auto run = [&](const char *command) { REQUIRE_MESSAGE(ui->lab().command(command, why), command << ": " << why); };
	run(R"({"do": "attach", "item": "burette", "to": "flask"})");
	run(R"({"do": "stir", "vessel": "flask", "on": true})");
	// (its vortex settled first: a stirrer coming up to speed changes the picture over its first seconds)
	for (int k = 0; k < 900; ++k) {
		ui->frame(frame);
	}
	const Seen before = seen(*ui);
	shot(*ui, "before");
	run(R"({"do": "cap", "item": "burette", "to": 0.05})");
	// (a drop forms at the tip and falls: the first lands some seconds on)
	for (int k = 0; k < 240; ++k) {
		ui->frame(frame);
		if (k == 200) {
			shot(*ui, "running");
		}
	}
	run(R"({"do": "cap", "item": "burette", "to": 0})");
	std::vector<Seen> frames{ seen(*ui) };
	double most = before.pink;
	// (each frame while it comes, then each fifteenth as it fades: its fading is a closed form of the lab's time, no step
	// in it; what comes at once comes in the first frames)
	for (int k = 0; k < 900; ++k) {
		ui->frame(frame);
		if (k >= 120 && k % 15 != 14) {
			continue;
		}
		frames.push_back(seen(*ui));
		most = std::max(most, frames.back().pink);
		if (k == 0 || k == 30 || k == 120 || k == 300) {
			shot(*ui, "after_" + std::to_string(k));
		}
		if (k % 120 == 0 && !frames.empty()) {
			const lab::LabView v = ui->lab().view();
			const auto f = std::find_if(v.items.begin(), v.items.end(), [](const lab::ItemView &i) { return i.id == "flask"; });
			MESSAGE("frame " << k << ": pink " << frames.back().pink << "; landed " << f->landed_ml << " mL from '" << f->landed_from << "' (drops: " << f->landed_drops << "), blend " << f->blend_s << " s, the landing's " << f->landing_blend_s << " s");
		}
	}
	// (SM1: no frame changes it by more than a share of what the plume's coming and going does)
	const auto apart = [](const Seen &a, const Seen &b) {
		double d = 0.0;
		for (size_t i = 0; i < a.grid.size(); ++i) {
			d += std::fabs(a.grid[i] - b.grid[i]);
		}
		return d;
	};
	double whole = 0.0, step = 0.0;
	size_t worst = 0;
	for (size_t k = 1; k < frames.size(); ++k) {
		whole = std::max(whole, apart(frames.front(), frames[k]));
		if (k <= 120 && apart(frames[k - 1], frames[k]) > step) {
			step = apart(frames[k - 1], frames[k]);
			worst = k;
		}
	}
	MESSAGE("pink: before " << before.pink << ", most " << most << ", last " << frames.back().pink << "; the picture's change at most " << whole << ", a frame's " << step << " (frame " << worst << ")");
	CHECK(most > before.pink + 0.02); // (pink where it lands)
	CHECK(frames.back().pink < before.pink + 0.002); // (and gone once blended)
	CHECK(step < 0.35 * whole); // (and not at once)
}

TEST_CASE("plume: the lab counts what lands in a vessel, from which and as drops, what a drop's plume is solved by, and its mixes with the liquid it lands in are the kernel's solve of them, changing nothing (Stage 716)") {
	std::string why;
	std::unique_ptr<lab::Lab> lab = lab::Lab::open(BENCH, why);
	REQUIRE_MESSAGE(lab != nullptr, why);
	const auto run = [&](const char *command) { REQUIRE_MESSAGE(lab->command(command, why), command << ": " << why); };
	const auto flask = [&] {
		const lab::LabView v = lab->view();
		return *std::find_if(v.items.begin(), v.items.end(), [](const lab::ItemView &i) { return i.id == "flask"; });
	};
	CHECK(flask().landed_ml == 0.0);
	CHECK(flask().landed_from.empty());
	run(R"({"do": "attach", "item": "burette", "to": "flask"})");
	run(R"({"do": "cap", "item": "burette", "to": 0.05})");
	run(R"({"do": "wait", "seconds": 4})");
	const lab::ItemView f = flask();
	MESSAGE("landed " << f.landed_ml << " mL from '" << f.landed_from << "' (drops " << f.landed_drops << ", each " << f.landed_drop_ml << " mL at " << f.landed_m_s << " m/s, g' " << f.landed_g
	                  << " m/s^2), its liquid's nu " << f.landed_nu << " m^2/s and depth " << f.liquid_cm << " cm, the landing's blend " << f.landing_blend_s << " s");
	CHECK(f.landed_ml > 0.05);
	CHECK(f.landed_from == "burette");
	CHECK(f.landing_blend_s > 0.0);
	// what its plume is solved by: a burette's drop (Tate's law, some 0.05 mL), landing at a few tenths of a m/s, a 0.1 M
	// base a little denser than the acid it lands in (Delta rho / rho some 0.4 %), water's viscosity, the flask's depth
	CHECK(f.landed_drops);
	CHECK(f.landed_drop_ml > 0.02);
	CHECK(f.landed_drop_ml < 0.1);
	CHECK(f.landed_m_s > 0.1);
	CHECK(f.landed_g > 0.0);
	CHECK(f.landed_g < 0.2);
	CHECK(f.landed_nu == doctest::Approx(1.0e-6).epsilon(0.1));
	CHECK(f.liquid_cm > 1.0);
	run(R"({"do": "cap", "item": "burette", "to": 0})");
	CHECK(f.blend_s == 0.0); // (nothing stirs it)
	run(R"({"do": "stir", "vessel": "flask", "on": true})");
	run(R"({"do": "wait", "seconds": 1})");
	CHECK(flask().blend_s > 0.0);
	// the mixes: the base's share falling, phenolphthalein's coloured form with it (the flask stays acid as a whole)
	const std::string digest = lab->digest();
	const uint64_t stamp = lab->stamp();
	const std::vector<lab::LayerView> mixes = lab->mixed("flask", "burette", lab::PLUME_SHARES);
	CHECK(lab->digest() == digest);
	CHECK(lab->stamp() == stamp);
	REQUIRE(mixes.size() == lab::PLUME_SHARES.size());
	const auto mol = [](const lab::LayerView &l, const std::string &species) {
		double m = 0.0;
		for (const lab::SubstanceView &s : l.contents) {
			m += s.species == species ? s.mol : 0.0;
		}
		return m;
	};
	for (size_t k = 0; k < mixes.size(); ++k) {
		MESSAGE("share " << lab::PLUME_SHARES[k] << ": " << mixes[k].liquid_ml << " mL, hydroxide " << mol(mixes[k], "hydroxide_ion") << " mol, the pink form " << mol(mixes[k], "phenolphthalein_dianion") << " mol");
		CHECK(mixes[k].liquid_ml > 0.0);
	}
	CHECK(mol(mixes[0], "hydroxide_ion") > mol(mixes[3], "hydroxide_ion"));
	CHECK(mol(mixes[1], "phenolphthalein_dianion") > 10.0 * mol(mixes[3], "phenolphthalein_dianion")); // (pink where the base is a quarter)
	CHECK(lab->mixed("flask", "nothing", lab::PLUME_SHARES).empty());
}
