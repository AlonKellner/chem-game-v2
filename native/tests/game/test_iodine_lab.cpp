// Iodine on the bench (Stage 382, GAME_SPEC §8 Iodine, §12 A gas's colour): its crystals sublime, its vapour fills
// the vessel's headspace, and the headspace is drawn by what the vapour absorbs.
#include "chem/builtin_ids.hpp"
#include "chem/optics.hpp"
#include "chem/species.hpp"
#include "chem/thermo.hpp"
#include "lab/a11y.hpp"
#include "lab/cloud.hpp"
#include "lab/colour.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

// two colours (linear sRGB) apart on the eye's metric (test_bent.cpp's)
double eye_apart(const double a[3], const double b[3]) {
	const auto seen = [](const double c[3]) {
		return lab::shown(chem::optics::Xyz{ 0.4124564 * c[0] + 0.3575761 * c[1] + 0.1804375 * c[2], 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2],
				0.0193339 * c[0] + 0.1191920 * c[1] + 0.9503041 * c[2] });
	};
	return lab::eye_difference(seen(a), seen(b));
}

const lab::ItemView *find(const lab::LabView &view, const std::string &id) {
	for (const lab::ItemView &v : view.items) {
		if (v.id == id) {
			return &v;
		}
	}
	return nullptr;
}

double held(const lab::ItemView &v, const std::string &species) {
	double mol = 0.0;
	for (const lab::SubstanceView &s : v.contents) {
		if (s.species == species) {
			mol += s.mol;
		}
	}
	return mol;
}

// the vapour pressure over the crystals the table implies, Pa (test_iodine.cpp's)
double sublimation_pa(double kelvin) {
	const chem::SpeciesTable &t = chem::builtin_species();
	const chem::SpeciesDef &c = t.species(chem::builtin::iodine), &g = t.species(chem::builtin::iodine_vapour);
	const double dh = (g.hf - c.hf) + (g.cp - c.cp) * (kelvin - chem::T0);
	const double ds = (g.s0 - c.s0) + (g.cp - c.cp) * std::log(kelvin / chem::T0);
	return chem::P_STANDARD * std::exp(-(dh - kelvin * ds) / (chem::GAS_CONSTANT * kelvin));
}

// a 250 mL beaker at a temperature with grams of iodine in it: a powder of a million grains (some 75 um each) by
// default, its surface enough to keep its air at the table's pressure as its mouth lets it out; or in `particles`
std::string bench(double celsius, double iodine_g, long particles = 1000000) {
	std::string contents = iodine_g > 0.0 ? R"("contents": {"iodine": {"g": )" + std::to_string(iodine_g) + R"(, "particles": )" + std::to_string(particles) + "}}" : R"("contents": {})";
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [10, 7], "celsius": )" +
		std::to_string(celsius) + ", " + contents + "}]}";
}

} // namespace

TEST_CASE("iodine: a powder of iodine in a warm open beaker fills its air with its vapour at the table's pressure, which its mouth lets out into the room; a lump of it, its surface a thousandth of theirs, leaves the air pale (Stage 382)") {
	// the vapour pressure in a beaker's air after a second, and what it lost in the two minutes after
	const auto run = [](long particles, double &pa, double &table, double &lost_mg) {
		std::string why;
		auto lab = lab::Lab::open(bench(60.0, 2.0, particles), why);
		REQUIRE_MESSAGE(lab != nullptr, why);
		REQUIRE_MESSAGE(lab->command(R"({"do": "wait", "seconds": 1})", why), why);
		const lab::LabView view = lab->view();
		const lab::ItemView *v = find(view, "beaker");
		REQUIRE(v != nullptr);
		REQUIRE(v->gas_ml > 0.0);
		const double vapour = held(*v, "iodine_vapour");
		REQUIRE(vapour > 0.0);
		// its share of the gas at the pressure there (the air's moles: the gas's volume at the room's pressure)
		double gas_mol = 0.0;
		for (const lab::SubstanceView &s : v->contents) {
			gas_mol += s.phase == 'g' ? s.mol : 0.0;
		}
		pa = vapour / gas_mol * chem::P_ATMOSPHERE;
		table = sublimation_pa(v->celsius + 273.15);
		const double before = held(*v, "iodine") + vapour;
		REQUIRE_MESSAGE(lab->command(R"({"do": "wait", "seconds": 120})", why), why);
		const lab::LabView later = lab->view();
		const lab::ItemView *w = find(later, "beaker");
		REQUIRE(w != nullptr);
		lost_mg = (before - held(*w, "iodine") - held(*w, "iodine_vapour")) * 253.809e3;
		CHECK(held(*w, "iodine") > 0.0);
		MESSAGE(particles << " crystals: " << pa << " Pa in its air at " << v->celsius << " C (the table's " << table << "); in two minutes it lost " << lost_mg << " mg, at " << w->celsius << " C");
	};
	double powder = 0.0, powder_table = 0.0, powder_lost = 0.0, lump = 0.0, lump_table = 0.0, lump_lost = 0.0;
	run(1000000, powder, powder_table, powder_lost);
	run(1, lump, lump_table, lump_lost);
	CHECK(powder == doctest::Approx(powder_table).scale(0.0).epsilon(0.05));
	CHECK(powder_lost > 0.0);
	CHECK(lump > 0.0);
	CHECK(lump < 0.02 * lump_table);
	CHECK(lump_lost < powder_lost);
}

TEST_CASE("iodine: the headspace of a warm beaker of iodine is drawn violet by its vapour's absorption, the pass as the truth; a beaker of air is not (Stage 382)") {
	namespace L = lab::optics_layout;
	std::string why;
	auto violet = lab::Ui::open(bench(60.0, 2.0), why);
	REQUIRE_MESSAGE(violet != nullptr, why);
	auto clear = lab::Ui::open(bench(60.0, 0.0), why);
	REQUIRE_MESSAGE(clear != nullptr, why);
	// (Stage 679) the bench whole: fitted to the room across the screen, one beaker comes to the view's most (4x), where
	// the pass's beam reads its chord off the truth by up to 0.01 of the room's light at 450 nm (as at 4x before)
	violet->whole_view();
	clear->whole_view();
	for (int k = 0; k < 3; ++k) {
		violet->frame(1.0 / 60.0);
		clear->frame(1.0 / 60.0);
	}
	// the beaker's body: its form a cylinder's (0), the tallest
	const auto beaker_of = [](const lab::OpticsScene &scene) {
		const int count = scene.table.empty() ? 0 : static_cast<int>(scene.table[0]);
		int best = -1;
		float h = 0.0f;
		for (int b = 0; b < count; ++b) {
			const float *r = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4];
			if (scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::FORM) * 4] == 0.0f && r[3] > h && r[0] < 3000.0f) { // (Stage 679: not a supply's, in its panel's space)
				best = b;
				h = r[3];
			}
		}
		return best;
	};
	const lab::OpticsScene &scene = violet->optics();
	const int body = beaker_of(scene);
	REQUIRE(body >= 0);
	// its gas row: the vapour's eps ln 10 c, c its moles over the gas's volume
	const int set = static_cast<int>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::SET) * 4]);
	const float *gas = &scene.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::GAS_ROW) * L::ROW)];
	const lab::LabView view = violet->lab().view();
	const lab::ItemView *v = find(view, "beaker");
	REQUIRE(v != nullptr);
	const double molar = held(*v, "iodine_vapour") / (v->gas_ml / 1000.0);
	const double e533 = chem::optics::spectrum(chem::builtin::iodine_vapour)[533 - 380];
	CHECK(gas[533 - 380] == doctest::Approx(e533 * std::log(10.0) * molar).scale(0.0).epsilon(0.003));
	MESSAGE("its gas: " << molar * 1000.0 << " mmol/L, " << gas[533 - 380] << " per cm at 533 nm");
	// a pixel in its headspace, half way up, on its axis: green taken, red and blue let through
	const float *r = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::RECT) * 4];
	const int x = static_cast<int>(r[0] + 0.5f * r[2]), y = static_cast<int>(r[1] + 0.4f * r[3]);
	double seen[3], plain[3];
	lab::optics_truth(scene, x, y, seen);
	lab::optics_truth(clear->optics(), x, y, plain);
	MESSAGE("its headspace against a beaker of air, the truth's colour: red " << seen[0] / plain[0] << ", green " << seen[1] / plain[1] << ", blue " << seen[2] / plain[2]);
	CHECK(seen[1] / plain[1] < 0.5);
	CHECK(seen[0] / plain[0] > 0.7);
	CHECK(seen[2] / plain[2] > seen[1] / plain[1] + 0.2);
	// a ray through it, by the pass's own source and by the truth's tracer, at three wavelengths: the same light, and
	// what the vapour takes, Beer-Lambert's along its chord
	for (const double nm : { 450.0, 533.0, 650.0 }) {
		const double pass = lab::optics_point(scene, x + 0.5, y + 0.5, nm), truth = lab::optics_point_truth(scene, x + 0.5, y + 0.5, nm);
		const double air = lab::optics_point_truth(clear->optics(), x + 0.5, y + 0.5, nm);
		MESSAGE(nm << " nm: the pass " << pass << ", the truth " << truth << ", through air " << air);
		// (the pass's beam reads the chord at its corners: where the vapour is darkest, exp of a mean against a mean of
		// exp, some 0.002 of the room's light)
		CHECK(std::abs(pass - truth) < 0.005);
		CHECK(truth < air);
	}
}

namespace {

namespace cl = lab::cloud;
namespace ff = lab::flame_field;

// what a cloud's tint takes from the light at its most at a place (m across its axis, m over its mouth) at a phase
// (cycles; under nought its mean), as the pass reads its MANTLE channel: 1 - e^-depth
double taken_at(const cl::Cloud &c, double x, double z, double cycles = -1.0) {
	const ff::Field &f = c.field;
	if (f.height_m <= 0.0 || std::fabs(x) > f.half_width_m || z < 0.0 || z > f.height_m || c.absorb.empty()) {
		return 0.0;
	}
	const ff::Field shown = cycles >= 0.0 ? f.at_phase(cycles, 0.0) : f;
	const double row_half = f.half_width_m * (c.foot + (1.0 - c.foot) * z / f.height_m); // (its rows the wider the higher)
	const double fx = std::clamp((x / row_half * 0.5 + 0.5) * ff::GRID_X - 0.5, 0.0, ff::GRID_X - 1.0);
	const double fz = std::clamp(std::sqrt(z / f.height_m) * ff::GRID_Z - 0.5, 0.0, ff::GRID_Z - 1.0);
	const int i = std::min(static_cast<int>(fx), ff::GRID_X - 2), j = std::min(static_cast<int>(fz), ff::GRID_Z - 2);
	const double ax = fx - i, az = fz - j;
	const auto at = [&](int a, int b) { return static_cast<double>(shown.at(a, b, ff::MANTLE)); };
	const double col = std::max((1 - ax) * ((1 - az) * at(i, j) + az * at(i, j + 1)) + ax * ((1 - az) * at(i + 1, j) + az * at(i + 1, j + 1)), 0.0);
	return 1.0 - std::exp(-col * c.absorb_most);
}

// the most any place's share taken moves between two clouds, over a grid 0.4 m wide and 1 m high
double taken_step(const cl::Cloud &a, const cl::Cloud &b, double cycles = -1.0) {
	double most = 0.0;
	for (int k = 0; k < 40; ++k) {
		for (int j = 0; j < 80; ++j) {
			const double x = (k + 0.5) / 40.0 * 0.4 - 0.2, z = (j + 0.5) / 80.0;
			most = std::max(most, std::fabs(taken_at(a, x, z, cycles) - taken_at(b, x, z, cycles)));
		}
	}
	return most;
}

// a warm beaker of iodine's source, as the lab sends it out (after a second)
cl::Source iodine_source(double celsius) {
	std::string why;
	auto lab = lab::Lab::open(bench(celsius, 2.0), why);
	REQUIRE_MESSAGE(lab != nullptr, why);
	REQUIRE_MESSAGE(lab->command(R"({"do": "wait", "seconds": 1})", why), why);
	const lab::LabView view = lab->view();
	const lab::ItemView *v = find(view, "beaker");
	REQUIRE(v != nullptr);
	return v->cloud;
}

} // namespace

TEST_CASE("iodine: a warm beaker of iodine sends its vapour up in a plume of its warm air, drawn by what the vapour absorbs, violet, with no fog; at the room's temperature it sends none up (Stage 382)") {
	const cl::Source src = iodine_source(60.0);
	REQUIRE(src.any());
	double iodine_mol_s = 0.0;
	for (const cl::Source::Gas &g : src.gases) {
		iodine_mol_s += g.species == chem::builtin::iodine_vapour.index ? g.mol_s : 0.0;
	}
	const cl::Rise rise = cl::rise_of(src);
	MESSAGE("at 60 C: " << iodine_mol_s * 253.809e6 << " ug of iodine a second out of its mouth; the plume rises by " << rise.heat_w << " W, " << rise.moles_s << " mol/s of its gas at " << rise.kelvin - 273.15 << " C");
	CHECK(iodine_mol_s > 0.0);
	CHECK(rise.heat_w > 0.0); // (its warm air's: the vapour alone is heavier than the room's)
	REQUIRE(rise.tinted.size() == 1);
	const cl::Cloud c = cl::make(src, 5);
	REQUIRE(!c.empty());
	CHECK(!c.fog);
	REQUIRE(c.absorb.size() == static_cast<size_t>(chem::optics::COUNT));
	// what it takes is the vapour's spectrum: most in the green, little in the red and the blue
	const size_t peak = static_cast<size_t>(std::max_element(c.absorb.begin(), c.absorb.end()) - c.absorb.begin());
	CHECK(c.absorb[peak] == doctest::Approx(1.0));
	CHECK(peak + 380 >= 520);
	CHECK(peak + 380 <= 560);
	CHECK(c.absorb[650 - 380] < 0.1f);
	CHECK(c.absorb[420 - 380] < 0.2f);
	// over its mouth, its axis: green taken, by a share the eye sees
	const double mouth = taken_at(c, 0.0, 0.01), higher = taken_at(c, 0.0, 0.1), high = taken_at(c, 0.0, 0.5);
	MESSAGE("its box " << c.field.half_width_m * 200.0 << " cm wide (its foot " << c.foot * 100.0 << " % of it), " << c.field.height_m * 100.0 << " cm high; at its most, a cm over the mouth " << mouth << " of the green taken, 10 cm over it " << higher << ", 50 cm " << high);
	CHECK(mouth > 0.05);
	CHECK(high < higher);
	// at the room's temperature: its vapour leaves by diffusion alone, with nothing to carry it up
	const cl::Source cold = iodine_source(20.0);
	CHECK(cl::make(cold, 5).empty());
}

TEST_CASE("iodine: a smooth change of the iodine a mouth sends, or of the mouth's temperature, is a smooth change of its tint at every phase, from nothing; and of the time (R-LIQ-8's row for a coloured gas) (Stage 382)") {
	const cl::Source warm = iodine_source(60.0);
	struct Sweep {
		const char *what;
		std::function<cl::Source(double)> at;
	};
	const std::vector<Sweep> sweeps = {
		{ "the iodine sent, from nothing to twice 60 C's", [&](double u) {
			 cl::Source s = warm;
			 for (cl::Source::Gas &g : s.gases) {
				 if (g.species == chem::builtin::iodine_vapour.index) {
					 g.mol_s *= 2.0 * u;
					 g.x_mouth *= 2.0 * u;
				 }
			 }
			 return s;
		 } },
		{ "the mouth's temperature over the room's, from a tenth to twice 60 C's", [&](double u) {
			 cl::Source s = warm;
			 const double k = 0.1 + 1.9 * u;
			 s.mouth_k = s.room_k + k * (warm.mouth_k - warm.room_k);
			 s.sensible_w *= k;
			 return s;
		 } },
	};
	constexpr int STEPS = 400;
	for (const Sweep &sw : sweeps) {
		for (const double cycles : { -1.0, 0.0, 0.37 }) {
			cl::Cloud was = cl::make(cl::rounded(sw.at(0.0)), 3);
			double biggest = 0.0;
			for (int k = 1; k <= STEPS; ++k) {
				const cl::Source src = sw.at(static_cast<double>(k) / STEPS);
				const cl::Cloud now = cl::make(cl::rounded(src), 3);
				const double step = taken_step(was, now, cycles);
				if (step > 0.02 && std::getenv("IODINE_WHY") != nullptr) {
					const cl::Rise rise = cl::rise_of(cl::rounded(src));
					MESSAGE("step " << k << ": " << step << "; heat " << rise.heat_w << " W, tint " << (rise.tinted.empty() ? 0.0 : rise.tinted[0].second) << "; box " << was.field.half_width_m << " -> " << now.field.half_width_m << " m half wide, " << was.field.height_m << " -> " << now.field.height_m << " high, foot " << was.foot << " -> " << now.foot << ", most " << was.absorb_most << " -> " << now.absorb_most);
				}
				biggest = std::max(biggest, step);
				was = now;
			}
			MESSAGE(std::string(sw.what) << std::string(cycles < 0.0 ? " (its mean)" : " (at a phase)") << ": a step's share taken moves at most " << biggest);
			CHECK(biggest < 0.03);
		}
	}
	const cl::Cloud c = cl::make(warm, 3);
	double biggest = 0.0;
	for (int k = 0; k < 200; ++k) {
		double most = 0.0;
		for (int i = 0; i < 40; ++i) {
			for (int j = 0; j < 80; ++j) {
				const double x = (i + 0.5) / 40.0 * 0.4 - 0.2, z = (j + 0.5) / 80.0;
				most = std::max(most, std::fabs(taken_at(c, x, z, k / 200.0) - taken_at(c, x, z, (k + 1) / 200.0)));
			}
		}
		biggest = std::max(biggest, most);
	}
	MESSAGE("the time: a 200th of a cycle's step moves the share taken by at most " << biggest);
	CHECK(biggest < 0.05);
}

TEST_CASE("iodine: on the screen, at a person's pace, a warm beaker of iodine's plume is a body of its own whose violet the pass draws as the truth; its key holds while the beaker cools a little (Stage 382)") {
	namespace L = lab::optics_layout;
	std::string why;
	auto ui = lab::Ui::open(bench(60.0, 2.0), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	// its tint's body: a cone (FORM.x 5) whose field is a gas that absorbs (MORE.y 5)
	const auto vapour_of = [](const lab::OpticsScene &scene) {
		const int count = scene.table.empty() ? 0 : static_cast<int>(scene.table[0]);
		for (int b = 0; b < count; ++b) {
			if (scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::FORM) * 4] == 5.0f &&
				scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::MORE) * 4 + 1] == 5.0f) {
				return b;
			}
		}
		return -1;
	};
	constexpr int FRAMES = 20 * 60;
	int seen = 0, made = 0;
	uint64_t key_was = 0;
	for (int k = 0; k < FRAMES; ++k) {
		ui->frame(1.0 / 60.0);
		seen += vapour_of(ui->optics()) >= 0 ? 1 : 0;
		const lab::LabView now = ui->lab().view();
		const lab::ItemView *v = find(now, "beaker");
		REQUIRE(v != nullptr);
		const uint64_t key = v->cloud.any() ? cl::key(cl::rounded(v->cloud)) : 0;
		made += key != key_was ? 1 : 0;
		key_was = key;
	}
	MESSAGE("over " << FRAMES / 60 << " s: its plume drawn in " << seen << " frames, made " << made << " times");
	CHECK(seen > FRAMES - 10);
	CHECK(made < FRAMES / 4);
	// a pixel over its mouth on its axis, its mean (the phase none): the pass as the truth, and green taken
	lab::OpticsScene scene = ui->optics();
	scene.phase = -1.0f;
	const int body = vapour_of(scene);
	REQUIRE(body >= 0);
	const int set = static_cast<int>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::SET) * 4]);
	const float *gas = &scene.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::GAS_ROW) * L::ROW)];
	CHECK(*std::max_element(gas, gas + L::ROW) == doctest::Approx(1.0));
	const float *r = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::RECT) * 4];
	const double x = r[0] + 0.5 * r[2], y = r[1] + r[3] - 3.0;
	lab::OpticsScene without = scene;
	without.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::MORE) * 4 + 3] = 0.0f; // (its scale nought: none)
	for (const double nm : { 450.0, 533.0, 650.0 }) {
		const double pass = lab::optics_point(scene, x, y, nm), truth = lab::optics_point_truth(scene, x, y, nm), none = lab::optics_point_truth(without, x, y, nm);
		MESSAGE(nm << " nm, " << r[1] + r[3] - y << " px over its mouth: the pass " << pass << ", the truth " << truth << ", with none " << none);
		CHECK(std::abs(pass - truth) < 0.005);
		if (nm == 533.0) {
			CHECK(truth < 0.9 * none);
		}
	}
}

TEST_CASE("iodine: the experiment, at a person's pace: the burner lit under the bath, the flask of iodine stoppered and stood in it, within its walls, turns violet as it warms; the open warm beaker beside it stays pale, its plume faint (Stage 382)") {
	namespace L = lab::optics_layout;
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/iodine.json");
	REQUIRE(static_cast<bool>(in));
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	auto ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	// a person's pace: a second and a half to read and reach before each gesture, the screen's frames running
	const auto pause = [&](double seconds) {
		for (int k = 0; k < static_cast<int>(seconds * 60.0); ++k) {
			ui->frame(1.0 / 60.0);
		}
	};
	// what the truth shows half way up a vessel's headspace, on its axis (its body: the vessel's, by its item)
	const auto headspace_green = [&](const std::string &id) {
		const lab::LabView view = ui->lab().view();
		const lab::ItemView *v = find(view, id);
		REQUIRE(v != nullptr);
		const lab::OpticsScene &scene = ui->optics();
		const int count = scene.table.empty() ? 0 : static_cast<int>(scene.table[0]);
		float wx = 0.0f, wy = 0.0f;
		REQUIRE(reach::locate(*ui, "item:" + id, wx, wy));
		int body = -1;
		float best = 1e9f;
		for (int b = 0; b < count; ++b) {
			const float *r = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4];
			// (the narrowest vessel whose middle is the item's: a flask stood in a bath shares its middle)
			const float off = std::fabs(r[0] + 0.5f * r[2] - wx);
			if (scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::FORM) * 4] == 0.0f && off < 0.25f * r[2] && r[2] < best) {
				best = r[2];
				body = b;
			}
		}
		REQUIRE(body >= 0);
		const float *r = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::RECT) * 4];
		// (Stage 441: under its neck, which the bath's steam fogs as it stands in it, above the bath's water)
		return lab::optics_point_truth(scene, r[0] + 0.5 * r[2], r[1] + 0.3 * r[3], 533.0);
	};
	pause(1.5);
	const double cold = headspace_green("flask");
	std::string missed;
	REQUIRE_MESSAGE(lab::drag(*ui, "item:burner", "item:bath", missed), missed);
	pause(1.5);
	REQUIRE_MESSAGE(lab::tap(*ui, "item:burner", missed), missed);
	pause(1.0);
	REQUIRE_MESSAGE(lab::tap(*ui, "valve:burner@0.5", missed), missed);
	pause(1.5);
	REQUIRE_MESSAGE(lab::drag(*ui, "item:stopper", "item:flask", missed), missed);
	pause(1.5);
	REQUIRE_MESSAGE(lab::drag(*ui, "item:flask", "item:bath", missed), missed);
	pause(1.0);
	REQUIRE_MESSAGE(lab::tap(*ui, "panel:stand", missed), missed);
	{
		const lab::LabView view = ui->lab().view();
		const lab::ItemView *flask = find(view, "flask"), *stopper = find(view, "stopper");
		REQUIRE(flask != nullptr);
		REQUIRE(stopper != nullptr);
		CHECK(flask->place == "in");
		CHECK(stopper->place == "on");
		// stood in the bath, it is drawn within the bath's walls (the user's look: it stood through them)
		ui->frame(1.0 / 60.0);
		const lab::a11y::Element *f = nullptr, *b = nullptr;
		const std::vector<lab::a11y::Element> tree = ui->elements();
		for (const lab::a11y::Element &e : tree) {
			f = e.name == "item:flask" ? &e : f;
			b = e.name == "item:bath" ? &e : b;
		}
		REQUIRE(f != nullptr);
		REQUIRE(b != nullptr);
		// (the train's look: Le Chatelier's tubes, squeezed by the inside at the floor alone, stood in one another) at
		// every height it stands to, its outside within the bath's inside there
		const lab::glass::Vessel *beaker = lab::glass::find("beaker", 2000.0), *own = lab::glass::find(flask->glassware, flask->nominal_ml);
		REQUIRE(beaker != nullptr);
		REQUIRE(own != nullptr);
		const double px_cm = b->w / (2.0 * beaker->widest()), off = std::fabs((f->x + 0.5 * f->w) - (b->x + 0.5 * b->w));
		MESSAGE("the bath " << b->x << " to " << b->x + b->w << ", the flask " << f->x << " to " << f->x + f->w << " (" << off << " px off its centre)");
		for (int s = 1; s < 32; ++s) {
			const double y = std::fmin(own->height, beaker->height - beaker->floor) * s / 32.0;
			CAPTURE(y);
			CHECK(off + own->radius_outside(y) * px_cm <= beaker->radius_inside(beaker->floor + y) * px_cm + 0.01);
		}
	}
	// the clock sped up ten times for a minute and a half of the lab's, as a person does to watch it warm
	pause(1.5);
	REQUIRE_MESSAGE(lab::tap(*ui, "speed:10", missed), missed);
	int plume_frames = 0;
	for (int k = 0; k < 9 * 60; ++k) {
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene &scene = ui->optics();
		const int count = scene.table.empty() ? 0 : static_cast<int>(scene.table[0]);
		for (int b = 0; b < count; ++b) {
			if (scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::FORM) * 4] == 5.0f && scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::MORE) * 4 + 1] == 5.0f) {
				++plume_frames;
				break;
			}
		}
	}
	const lab::LabView view = ui->lab().view();
	const lab::ItemView *flask = find(view, "flask"), *warm = find(view, "warm");
	REQUIRE(flask != nullptr);
	REQUIRE(warm != nullptr);
	const double hot = headspace_green("flask"), open = headspace_green("warm");
	MESSAGE("the flask's headspace at 533 nm: " << cold << " at " << 20 << " C, " << hot << " at " << flask->celsius << " C; the warm beaker's " << open << " at " << warm->celsius << " C; a violet plume drawn in " << plume_frames << " of " << 9 * 60 << " frames");
	CHECK(flask->celsius > 40.0);
	CHECK(hot < 0.6 * cold);
	// (its crystals give the vapour slower than the open mouth lets it out: its air pale beside the stoppered flask's)
	CHECK(open > hot + 0.3);
	CHECK(plume_frames > 9 * 60 / 2);
	// (the user's look: seen through the bath's water, the flask's image stretched, its violet stopped at its own outline:
	// the gas of a vessel standing in another was read where the ray met the bath, not along its way) a row through the
	// water: the violet where the bent rays go into the flask's gas, none at its outline on either side (there they meet
	// its wall aslant from the water and are turned back by it, all of them: its bright edge), so no step there; the pass
	// as the truth
	{
		const lab::OpticsScene &scene = ui->optics();
		const int count = scene.table.empty() ? 0 : static_cast<int>(scene.table[0]);
		float fx = 0.0f, fy = 0.0f;
		REQUIRE(reach::locate(*ui, "item:flask", fx, fy));
		int body = -1;
		float best = 1e9f;
		for (int b = 0; b < count; ++b) {
			const float *r = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4];
			if (scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::FORM) * 4] == 0.0f && std::fabs(r[0] + 0.5f * r[2] - fx) < 0.25f * r[2] && r[2] < best) {
				best = r[2];
				body = b;
			}
		}
		REQUIRE(body >= 0);
		const float *r = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::RECT) * 4];
		const double y = r[1] + 0.75 * r[3]; // (a quarter up from its foot: under the bath's water)
		const auto violet = [&](double x, bool truth) { // what is taken at 533 nm against 650: one, none
			return truth ? lab::optics_point_truth(scene, x, y, 533.0) / std::max(lab::optics_point_truth(scene, x, y, 650.0), 1e-9)
						 : lab::optics_point(scene, x, y, 533.0) / std::max(lab::optics_point(scene, x, y, 650.0), 1e-9);
		};
		std::ostringstream row;
		for (double x = r[0] - 8.0; x <= r[0] + r[2] + 8.0; x += 4.0) {
			row << " " << static_cast<int>(x - r[0]) << ":" << static_cast<int>(100.0 * violet(x, true)) << "/" << static_cast<int>(100.0 * violet(x, false));
		}
		MESSAGE("a row under the water, x from the flask's left (its outline 0 and " << r[2] << " px), 533 over 650 in %, the truth's and the pass's:" << row.str());
		CHECK(violet(r[0] + 0.5 * r[2], true) < 0.3);
		for (const double edge : { static_cast<double>(r[0]), static_cast<double>(r[0] + r[2]) }) {
			for (const bool truth : { true, false }) {
				// (each side's mean over two pixels: a point there is one ray's, and the truth's own points dip to 0.8 alone)
				double outside = 0.0, inside = 0.0;
				for (int k = 1; k <= 8; ++k) {
					outside += violet(edge - 0.25 * k, truth) / 8.0;
					inside += violet(edge + 0.25 * k, truth) / 8.0;
				}
				CAPTURE(edge);
				CAPTURE(truth);
				CHECK(outside > 0.85);
				CHECK(inside > 0.85);
			}
		}
		// (the user's look again: the crop stayed where the pixels' histories start again, and came and went at 1x: a pixel's
		// beam, its fixed estimate, read the flask's gas where the ray met the bath) the row as the screen's own frames draw
		// it, in double and in single precision: the first frame, its beams' reading alone, clear at the outline as the
		// truth is (the beams read its gas along their middle rays' ways); settled (its corrections taken), each pixel as the
		// truth's rays bring it, within what the eye sees
		const int x0 = static_cast<int>(r[0]) - 8, w = static_cast<int>(r[2]) + 17, yi = static_cast<int>(y);
		const auto green_over_red = [](const double c[3]) { return c[1] / std::max(c[0], 1e-9); };
		for (const bool single : { false, true }) {
			CAPTURE(single);
			lab::OpticsFrames frames(x0, yi, w, 1, 16.0, 1, single);
			frames.frame(scene);
			for (const double edge : { static_cast<double>(r[0]), static_cast<double>(r[0] + r[2]) }) {
				for (const double off : { -1.0, 1.0 }) {
					double first[3];
					frames.colour(scene, static_cast<int>(edge + off), yi, first);
					CAPTURE(edge + off - r[0]);
					CHECK(green_over_red(first) > 0.85);
				}
			}
			int settling = 1;
			for (; settling < 600 && (settling < 8 || frames.asked() > 0.0); ++settling) {
				frames.frame(scene);
			}
			std::ostringstream drawn;
			double worst = 0.0;
			int worst_x = 0;
			for (int x = x0; x < x0 + w; ++x) {
				double shown[3], is[3];
				frames.colour(scene, x, yi, shown);
				lab::optics_truth(scene, x, yi, is);
				const double apart = eye_apart(shown, is);
				if (apart > worst) {
					worst = apart;
					worst_x = x;
				}
				if ((x - x0) % 4 == 0) {
					drawn << " " << x - static_cast<int>(r[0]) << ":" << static_cast<int>(100.0 * green_over_red(shown)) << "/" << static_cast<int>(100.0 * green_over_red(is));
				}
			}
			MESSAGE("settled in " << settling << " frames; the row's green over red in %, the frames' and the truth's:" << drawn.str() << "; the most apart " << worst << " at " << worst_x - static_cast<int>(r[0]));
			CHECK(worst < lab::EYE_VISIBLE);
		}
	}
}
