// A drop's plume solved (GAME_SPEC §13.4; Stage 716): its share bands, its liquid conserved, its symmetry, its sinking
#include "lab/drop_plume.hpp"

#include "chem/thermo.hpp"
#include "chemdata/tables.hpp"
#include <nlohmann/json.hpp>
#include <fstream>

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>

using namespace lab::drop_plume;

namespace {

// a small, quick solve: 3 cells a radius, half a second
Options quick(int threads = 0) {
	Options o;
	o.cells_per_radius = 3;
	o.box_radii = 4.0;
	o.most_radii = 12.0;
	o.frame_s = 0.1;
	o.end_s = 0.5;
	o.threads = threads;
	return o;
}

// the depth (m) of the middle of what a frame's columns hold of the drop's liquid (each band at its knot's share)
double middle_depth(const Frames &f, size_t age) {
	double sum = 0.0, held = 0.0;
	for (int z = 0; z < f.grid_z; ++z) {
		for (int x = 0; x < f.grid_x; ++x) {
			for (int b = 0; b < BANDS; ++b) {
				const double m = static_cast<double>(f.at(age, x, z, b)) * KNOTS[static_cast<size_t>(b)];
				sum += m * (z + 0.5);
				held += m;
			}
		}
	}
	return held > 0.0 ? sum / held * f.height_m / f.grid_z : 0.0;
}

} // namespace

TEST_CASE("drop plume: a share's band weights are hats in its log between the knots, one in all, and under the last its share of it (Stage 716)") {
	for (double s = 0.0156; s <= 1.0; s *= 1.07) {
		const auto w = weights(s);
		double sum = 0.0;
		for (double x : w) {
			CHECK(x >= 0.0);
			sum += x;
		}
		if (s >= KNOTS[BANDS - 1]) {
			CHECK(sum == doctest::Approx(1.0).epsilon(1e-12));
		}
	}
	for (size_t b = 0; b < BANDS; ++b) {
		CHECK(weights(KNOTS[b])[b] == doctest::Approx(1.0));
	}
	CHECK(weights(KNOTS[BANDS - 1] / 2)[BANDS - 1] == doctest::Approx(0.5));
	CHECK(weights(0.0)[BANDS - 1] == 0.0);
	// continuous across a knot
	const double k = KNOTS[1];
	for (size_t b = 0; b < BANDS; ++b) {
		CHECK(std::fabs(weights(k * (1 + 1e-9))[b] - weights(k * (1 - 1e-9))[b]) < 1e-6);
	}
}

TEST_CASE("drop plume: a dense drop's liquid sinks as a ring about its axis, every bit of it kept, the same bits on any threads; a light one stays up (Stage 716)") {
	Drop d;
	d.ring_m_s = 0.02;
	const Frames f = solve(d, quick());
	REQUIRE(f.frames.size() == 6);
	// its liquid: the drop's whole volume, at every age (carried in flux form, none made or lost)
	const double volume = 4.0 / 3.0 * 3.141592653589793 * std::pow(d.radius_m, 3);
	CHECK(f.held.front() == doctest::Approx(volume).epsilon(0.1));
	for (double h : f.held) {
		CHECK(h == doctest::Approx(f.held.front()).epsilon(1e-9));
	}
	// what a view through it sees holds it too: each column's band lengths times their knots' shares, over the half
	// width's strips (each its width, both sides), the drop's volume within its grid's resolution
	double seen = 0.0;
	for (int z = 0; z < f.grid_z; ++z) {
		for (int x = 0; x < f.grid_x; ++x) {
			for (int b = 0; b < BANDS; ++b) {
				seen += static_cast<double>(f.at(0, x, z, b)) * KNOTS[static_cast<size_t>(b)];
			}
		}
	}
	seen *= 2.0 * (f.half_width_m / f.grid_x) * (f.height_m / f.grid_z);
	MESSAGE("its volume " << volume * 1e9 << " uL, held " << f.held.front() * 1e9 << ", seen through it " << seen * 1e9);
	CHECK(seen == doctest::Approx(f.held.front()).epsilon(0.15));
	// it sinks: its middle deeper at each age
	for (size_t a = 1; a < f.frames.size(); ++a) {
		CHECK(middle_depth(f, a) > middle_depth(f, a - 1));
	}
	MESSAGE("its middle " << middle_depth(f, 0) * 1e3 << " mm down at landing, " << middle_depth(f, 5) * 1e3 << " mm half a second on");
	// one thread or three: the same frames, to the bit
	const Frames one = solve(d, quick(1)), three = solve(d, quick(3));
	CHECK(one.frames == three.frames);
	// a light drop stays up
	Drop light = d;
	light.reduced_gravity = -0.044;
	light.ring_m_s = 0.0;
	const Frames up = solve(light, quick());
	CHECK(middle_depth(up, 5) <= middle_depth(up, 0) + 1e-4);
}

TEST_CASE("drop plume: a run packed and read back is the same, its columns within a level of the solve's (Stage 716)") {
	Drop d;
	d.ring_m_s = 0.02;
	const Frames f = solve(d, quick());
	const double unit = std::sqrt(d.radius_m / d.reduced_gravity);
	const Run r = run_of(f, d.radius_m, unit, 23.0, 1.8, 12.0);
	const std::vector<uint8_t> bytes = pack(r);
	Run back;
	REQUIRE(unpack(bytes.data(), bytes.size(), back));
	CHECK(back.levels == r.levels);
	CHECK(back.ages == r.ages);
	CHECK(back.grid_x == f.grid_x);
	CHECK(back.height_radii == doctest::Approx(f.height_m / d.radius_m));
	MESSAGE(r.levels.size() << " levels packed into " << bytes.size() << " bytes");
	CHECK(bytes.size() < r.levels.size());
	// each column within half a level's step of the solve's (the levels the square roots of the share of the most)
	double worst = 0.0;
	for (size_t a = 0; a < f.frames.size(); ++a) {
		for (int z = 0; z < f.grid_z; ++z) {
			for (int x = 0; x < f.grid_x; ++x) {
				for (int b = 0; b < BANDS; ++b) {
					const double most = static_cast<double>(r.most[static_cast<size_t>(b)]), solved = static_cast<double>(f.at(a, x, z, b)) / d.radius_m;
					const double level = std::sqrt(solved / most) * 255.0;
					const double step = most * (2.0 * level + 1.0) / (255.0 * 255.0);
					worst = std::max(worst, std::fabs(back.column(a, x, z, b) - solved) - 0.5 * step);
				}
			}
		}
	}
	CHECK(worst <= 1e-12);
	// what is not a run is refused
	std::vector<uint8_t> bad = bytes;
	bad[0] ^= 1u;
	CHECK_FALSE(unpack(bad.data(), bad.size(), back));
	CHECK_FALSE(unpack(bytes.data(), bytes.size() - 1, back));
}

namespace {
nlohmann::json plume_data() {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/drop_plume.json");
	REQUIRE(static_cast<bool>(in));
	return nlohmann::json::parse(in);
}
} // namespace

TEST_CASE("measured: the drop plume's water is the kernel's water at 20 C (Stage 716)") {
	std::string why;
	const auto set = chemdata::load_tables(chemdata::directory(std::string(CHEM_REPO_ROOT) + "/data"), why);
	REQUIRE_MESSAGE(set != nullptr, why);
	const double nu = plume_data().at("solve").at("viscosity_m2_s").get<double>();
	const double kernel = chem::solvent_viscosity(set->table(), 293.15) / 998.2; // (the IAPWS density at 20 C)
	MESSAGE("the plume's " << nu << " m^2/s, the kernel's " << kernel);
	CHECK(nu == doctest::Approx(kernel).epsilon(0.02));
}

TEST_CASE("measured: a drop's ring starts at a sixth of its landing speed, within Peck and Sigurdson's 0.15 to 0.22 (Stage 716)") {
	// Peck and Sigurdson 1995: a 2.6 mm water drop at 0.80 and 0.68 m/s makes a ring of Re_D 320 to 390 (D its
	// diameter, nu 1e-6): 0.12 to 0.15 m/s
	const double share = plume_data().at("ring_of_landing").get<double>();
	const double least = 320 * 1e-6 / 2.6e-3 / 0.80, most = 390 * 1e-6 / 2.6e-3 / 0.80;
	MESSAGE("their rings " << least << " to " << most << " of the landing speed (at 0.68 m/s up to " << 390 * 1e-6 / 2.6e-3 / 0.68 << "); taken " << share);
	CHECK(share >= least);
	CHECK(share <= 390 * 1e-6 / 2.6e-3 / 0.68);
}

TEST_CASE("drop plume: every run has its light twin, and a drop under nought takes a light run, its liquid down on its ring and then up (Stage 1146)") {
	int dense = 0, light = 0;
	for (const Run &r : runs()) {
		(r.reynolds < 0.0 ? light : dense) += 1;
	}
	CHECK(light == dense);
	REQUIRE(light > 0);
	for (const Run &r : runs()) {
		if (r.reynolds > 0.0) {
			const Run &twin = nearest(-r.reynolds, r.ring, r.floor_radii);
			CHECK(twin.reynolds == -r.reynolds);
			CHECK(twin.ring == r.ring);
			CHECK(twin.floor_radii == r.floor_radii);
			CHECK(nearest(r.reynolds, r.ring, r.floor_radii).reynolds == r.reynolds);
		}
	}
	// past the runs' numbers: the nearest of the same side
	CHECK(nearest(-500.0, 1.0, 30.0).reynolds == -60.0);
	CHECK(nearest(500.0, 1.0, 30.0).reynolds == 60.0);
	// down and then up, at every run: its liquid's middle deeper than it landed, then shallower again
	for (const Run &r : runs()) {
		if (!(r.reynolds < 0.0)) {
			continue;
		}
		std::vector<double> deep;
		for (size_t a = 0; a < r.ages.size(); ++a) {
			double sum = 0.0, held = 0.0;
			for (int z = 0; z < r.grid_z; ++z) {
				for (int x = 0; x < r.grid_x; ++x) {
					for (int b = 0; b < BANDS; ++b) {
						const double m = r.column(a, x, z, b) * KNOTS[static_cast<size_t>(b)];
						sum += m * (z + 0.5) * r.height_radii / r.grid_z;
						held += m;
					}
				}
			}
			deep.push_back(held > 0.0 ? sum / held : 0.0);
		}
		const double lowest = *std::max_element(deep.begin(), deep.end());
		CAPTURE(r.reynolds);
		CAPTURE(r.ring);
		CAPTURE(r.floor_radii);
		MESSAGE("re " << r.reynolds << " ring " << r.ring << " floor " << r.floor_radii << ": " << deep.front() << " radii down, " << lowest << " at its deepest, " << deep.back() << " at its end");
		CHECK(lowest > 1.5 * deep.front());
		CHECK(deep.back() < 0.8 * lowest);
	}
}
