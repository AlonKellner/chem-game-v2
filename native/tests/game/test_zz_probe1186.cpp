// (Stage 1186 probe, temporary) band 0's volume and moments in the built runs
#include "lab/drop_plume.hpp"
#include <doctest/doctest.h>
#include <cmath>
#include <cstdio>
TEST_CASE("probe1186 runs band volumes") {
	namespace dp = lab::drop_plume;
	for (const dp::Run &r : dp::runs()) {
		if (r.reynolds < 0) continue;
		const double cx = r.half_width_radii / r.grid_x, cz = r.height_radii / r.grid_z;
		std::printf("run Re %g ring %g floor %g half %g height %g grid %d x %d ages %zu\n", r.reynolds, r.ring, r.floor_radii, r.half_width_radii, r.height_radii, r.grid_x, r.grid_z, r.ages.size());
		for (size_t k = 0; k < r.ages.size() && r.ages[k] <= 8.0; ++k) {
			double v[4] = { 0, 0, 0, 0 }, zm = 0, z2 = 0, x2 = 0, top = 1e9, bot = -1;
			for (int z = 0; z < r.grid_z; ++z)
				for (int x = 0; x < r.grid_x; ++x)
					for (int b = 0; b < 4; ++b) {
						const double c = r.column(k, x, z, b) * cx * cz * 2.0;
						v[b] += c;
						if (b == 0 && c > 0) {
							const double zz = (z + 0.5) * cz, xx = (x + 0.5) * cx;
							zm += c * zz, z2 += c * zz * zz, x2 += c * xx * xx;
							if (r.column(k, x, z, 0) > 0.05) { top = std::fmin(top, zz); bot = std::fmax(bot, zz); }
						}
					}
			const double vol = 4.0 / 3.0 * M_PI;
			zm /= v[0] > 0 ? v[0] : 1;
			std::printf("  age %.3f  band vols/drop %.3f %.3f %.3f %.3f  solute~ %.3f  b0 z %.2f sdz %.2f rmsx %.2f rows %.2f..%.2f\n", r.ages[k], v[0] / vol, v[1] / vol, v[2] / vol, v[3] / vol, (v[0] + 0.25 * v[1] + 0.0625 * v[2] + 0.015625 * v[3]) / vol, zm, std::sqrt(std::fmax(z2 / (v[0] > 0 ? v[0] : 1) - zm * zm, 0)), std::sqrt(x2 / (v[0] > 0 ? v[0] : 1)), top, bot);
		}
	}
}
