// (Stage 1547, GAME_SPEC §11 A sediment as strata) a bed stratum keeps its grains: the user's nickel bottle (Stage 1358's
// save), boiled on, its strata's grain counts never fall or rise a thousandfold in a frame, nor go to nothing or past
// every bound while their solid lies (Watch's finding, 2026-12-25: its third stratum's count fell a billionfold a frame)
#include "lab/lab.hpp"
#include "lab/signals.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string read_save(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

} // namespace

TEST_CASE("a bed's strata keep their grains: the user's nickel bottle boiled on, no stratum's grain count jumps a thousandfold in a frame (Stage 1547)") {
	// the limits, set before the play was read: the save boiled on, a second at a time to lab 1300 s (where Watch saw it
	// at 1318 s), then a minute of frames of 1/60 s; a stratum's count of each solid, where it holds that solid both times,
	// moves by under a thousandfold between two looks, and is finite and over nought
	const double JUMP = 1e3;
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read_save("native/tests/data/nickel_crystals_specks.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	MESSAGE("the save at lab " << static_cast<double>(ui->lab().view().ticks) / lab::TICKS_PER_SECOND << " s");
	std::vector<lab::ItemView> was;
	int jumps = 0;
	const auto look = [&](const char *by) {
		const lab::LabView v = ui->lab().view();
		const double now = static_cast<double>(v.ticks) / lab::TICKS_PER_SECOND;
		for (const lab::ItemView &i : v.items) {
			for (const lab::ItemView &p : was) {
				if (p.id != i.id) {
					continue;
				}
				for (size_t k = 0; k < i.strata.size() && k < p.strata.size(); ++k) {
					const auto &x = p.strata[k], &y = i.strata[k];
					for (size_t sb = 0; sb < y.solids.size() && sb < y.grains.size(); ++sb) {
						for (size_t r = 0; r < x.solids.size() && r < x.grains.size(); ++r) {
							if (x.solids[r].first != y.solids[sb].first || !(x.solids[r].second > 0.0) || !(y.solids[sb].second > 0.0)) {
								continue;
							}
							const double g0 = x.grains[r], g1 = y.grains[sb];
							if (!std::isfinite(g1) || !(g1 > 0.0) || (g0 > 0.0 && (g1 / g0 > JUMP || g0 / g1 > JUMP))) {
								++jumps;
								if (jumps <= 12) {
									MESSAGE(by << " (lab " << now << " s): " << i.id << "'s stratum " << k << " of " << i.strata.size() << ", " << y.solids[sb].first << ": " << g0 << " grains (" << x.solids[r].second << " cm3, " << x.grain_um << " um) to " << g1 << " (" << y.solids[sb].second << " cm3, " << y.grain_um << " um)");
								}
							}
						}
					}
				}
			}
		}
		was = v.items;
	};
	std::string told;
	for (int k = 0; k < 2000 && static_cast<double>(ui->lab().view().ticks) / lab::TICKS_PER_SECOND < 1300.0; ++k) {
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "wait", "seconds": 1})", told), told);
		look("a second");
	}
	for (int f = 0; f < 60 * 60; ++f) {
		ui->frame(1.0 / 60.0);
		look("a frame");
	}
	MESSAGE(jumps << " jumps");
	CHECK(jumps == 0);
}
