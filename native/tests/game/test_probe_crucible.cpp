// PROBE (never landed): the crucible's rings, to see what Stage 924's floor does to the heat it can pass
#include "lab/glassware.hpp"
#include "lab/walls.hpp"

#include <doctest/doctest.h>
#include <cstdio>
#include <string>

TEST_CASE("PROBE: the crucible's rings") {
	for (const char *kind : { "crucible", "beaker" }) {
		const lab::glass::Vessel *g = lab::glass::find(kind, kind == std::string("crucible") ? 30.0 : 250.0);
		if (g == nullptr) {
			std::printf("PROBEC %s: none\n", kind);
			continue;
		}
		std::printf("PROBEC %s foot %.4f cm\n", kind, lab::walls::foot(*g));
		int k = 0;
		for (const lab::walls::Ring &r : lab::walls::rings_of(*g)) {
			std::printf("PROBEC %s ring %d %s from %.4f to %.4f  glass %.4f cm3  inside %.4f  outside %.4f  across %.4f  thick %.4f  base %.4f\n",
					kind, k++, r.floor ? "floor" : "wall ", r.from, r.to, r.glass_cm3, r.inside_cm2, r.outside_cm2, r.across_cm2, r.thickness_cm, r.base_cm2);
		}
	}
}
