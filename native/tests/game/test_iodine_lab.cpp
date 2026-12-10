// Iodine on the bench (Stage 382, GAME_SPEC §8 Iodine, §12 A gas's colour): its crystals sublime, its vapour fills
// the vessel's headspace, and the headspace is drawn by what the vapour absorbs.
#include "chem/builtin_ids.hpp"
#include "chem/optics.hpp"
#include "chem/species.hpp"
#include "chem/thermo.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <string>

namespace {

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

std::string bench(double celsius, double iodine_g) {
	std::string contents = iodine_g > 0.0 ? R"("contents": {"iodine": {"g": )" + std::to_string(iodine_g) + "}}" : R"("contents": {})";
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [10, 7], "celsius": )" +
		std::to_string(celsius) + ", " + contents + "}]}";
}

} // namespace

TEST_CASE("iodine: crystals in a warm beaker fill its air with their vapour at its vapour pressure, which its open mouth lets out into the room (Stage 382)") {
	std::string why;
	auto lab = lab::Lab::open(bench(60.0, 2.0), why);
	REQUIRE_MESSAGE(lab != nullptr, why);
	REQUIRE_MESSAGE(lab->command(R"({"do": "wait", "seconds": 1})", why), why);
	const lab::LabView view = lab->view();
	const lab::ItemView *v = find(view, "beaker");
	REQUIRE(v != nullptr);
	REQUIRE(v->gas_ml > 0.0);
	const double vapour = held(*v, "iodine_vapour");
	REQUIRE(vapour > 0.0);
	// its share of the gas at the pressure there is the table's over the crystals at its temperature (the air's
	// moles: the gas's volume at the room's pressure)
	double gas_mol = 0.0;
	for (const lab::SubstanceView &s : v->contents) {
		if (s.phase == 'g') {
			gas_mol += s.mol;
		}
	}
	const double kelvin = v->celsius + 273.15;
	MESSAGE("at " << v->celsius << " C: " << vapour * 253.809e3 << " mg of iodine in its " << v->gas_ml << " mL of air, " << vapour / gas_mol * chem::P_ATMOSPHERE << " Pa (the table's " << sublimation_pa(kelvin) << ")");
	CHECK(vapour / gas_mol * chem::P_ATMOSPHERE == doctest::Approx(sublimation_pa(kelvin)).scale(0.0).epsilon(0.01));
	// open, it loses iodine to the room's air, the crystals making it good
	const double before = held(*v, "iodine") + vapour;
	REQUIRE_MESSAGE(lab->command(R"({"do": "wait", "seconds": 120})", why), why);
	const lab::LabView later = lab->view();
	const lab::ItemView *w = find(later, "beaker");
	REQUIRE(w != nullptr);
	const double after = held(*w, "iodine") + held(*w, "iodine_vapour");
	MESSAGE("in two minutes it lost " << (before - after) * 253.809e3 << " mg of its " << before * 253.809e3 << " mg; at " << w->celsius << " C");
	CHECK(after < before);
	CHECK(held(*w, "iodine") > 0.0);
}

TEST_CASE("iodine: the headspace of a warm beaker of iodine is drawn violet by its vapour's absorption, the pass as the truth; a beaker of air is not (Stage 382)") {
	namespace L = lab::optics_layout;
	std::string why;
	auto violet = lab::Ui::open(bench(60.0, 2.0), why);
	REQUIRE_MESSAGE(violet != nullptr, why);
	auto clear = lab::Ui::open(bench(60.0, 0.0), why);
	REQUIRE_MESSAGE(clear != nullptr, why);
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
			if (scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::FORM) * 4] == 0.0f && r[3] > h) {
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
