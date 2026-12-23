// PROBE950 (to be removed): what the freezing_point tubes hold at the steps around the walk's jumps
#include "lab/lab.hpp"
#include "lab/signals.hpp"
#include "lab/verify.hpp"
#include "lab/tutorial.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <cstdio>
#include <functional>
#include <string>

namespace lab {
extern std::function<void()> probe950_hook;
}

TEST_CASE("probe950 freezing_point (Stage 950)") {
	pupil::Pupil p("data/benches/freezing_point.json", "data/tutorials/freezing_point.json");
	int64_t last = -1;
	std::string why;
	double shown = -100.0;
	int64_t seen = -1;
	lab::probe950_hook = [&] {
		const lab::Lab &lab = p.ui->lab();
		if (lab.step() == seen) {
			return;
		}
		seen = lab.step();
		const double t = static_cast<double>(lab.ticks()) / lab::TICKS_PER_SECOND;
		static int was_step = -1;
		if (p.ui->tutorial() != nullptr && p.ui->tutorial()->view().step != was_step) {
			was_step = p.ui->tutorial()->view().step;
			std::printf("P950 tutorial step %d at %.4f\n", was_step + 1, t);
		}
		if (!((t > 72.0 && t < 86.0) || (t > 204.0 && t < 211.0) || (t > 228.0 && t < 233.0))) {
			return;
		}
		for (const lab::ItemView &v : lab.view().items) {
			if (v.id != "water" && v.id != "solution" && v.id != "bath") {
				continue;
			}
			double in_l = 0, in_s = 0, out_l = 0, out_s = 0;
			for (const auto &d : v.deposits) {
				(d.outside ? (d.liquid ? out_l : out_s) : (d.liquid ? in_l : in_s)) += d.mol;
			}
			std::printf("P950 t %.4f %s susp %.4f off %.4f over %.4f rise %.4f cream %.4f slabs %zu layers %zu:", t, v.id.c_str(), v.suspended, v.off_ml, v.over_ml, v.rise_held, v.cream_ml, v.slabs.size(), v.layers.size());
			std::printf(" cap %.4f wcos %.4f dcos %.4f outk %.3f oaw %.4f prof:", v.capillary_cm, v.wall_cos, v.dry_cos, v.outside_k, v.outside_air_w);
			for (const auto &pr : v.wall_profile) {
				std::printf(" %.3g/%.4g", pr.first, pr.second);
			}
			for (const auto &d : v.deposits) {
				std::printf(" <%s r%zu %s%s %.3g:", d.species.c_str(), d.ring, d.outside ? "out" : "in", d.liquid ? "l" : "s", d.mol);
				for (const double k : d.knots) {
					std::printf(" %.2g", k);
				}
				std::printf(">");
			}
			for (const auto &sl : v.slabs) {
				std::printf(" [%.3f-%.3f a %.3f s %.3f]", sl.from_ml, sl.to_ml, sl.apex, sl.slope);
			}
			for (const auto &ly : v.layers) {
				std::printf(" {l %.3f s %.3f off %.3f T %.2f}", ly.liquid_ml, ly.solid_ml, ly.off_ml, ly.celsius);
			}
			std::printf("\n");
		}
	};
	const bool ok = lab::follow_through(p, 3600, why, nullptr, {}, [&](const lab::Lab &lab, int, const std::string &, int) {
		if (lab.step() == last) {
			return;
		}
		last = lab.step();
		const double t = static_cast<double>(lab.ticks()) / static_cast<double>(lab::TICKS_PER_SECOND);
		if (t > shown + 20.0) {
			shown = t;
			std::printf("P950 at %.2f step %lld\n", t, static_cast<long long>(lab.step()));
		}
		if (!((t > 72.0 && t < 86.0) || (t > 204.0 && t < 211.0) || (t > 228.0 && t < 233.0))) {
			return;
		}
		for (const lab::ItemView &v : lab.view().items) {
			if (v.id != "water" && v.id != "solution" && v.id != "bath") {
				continue;
			}
			double in_l = 0, in_s = 0, out_l = 0, out_s = 0;
			for (const auto &d : v.deposits) {
				(d.outside ? (d.liquid ? out_l : out_s) : (d.liquid ? in_l : in_s)) += d.mol;
			}
			std::printf("P950 t %.4f %s T %.3f liq %.4f sol %.4f dep in l %.3g s %.3g out l %.3g s %.3g\n", t, v.id.c_str(), v.celsius, v.liquid_ml, v.solid_ml, in_l, in_s, out_l, out_s);
		}
	});
	lab::probe950_hook = nullptr;
	std::printf("P950 ok %d why %s\n", ok ? 1 : 0, why.c_str());
}
