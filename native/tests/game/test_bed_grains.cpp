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
	// the limits, set before the play was read: two minutes of frames of 1/60 s from the save; a stratum's count of each
	// solid, where it holds that solid both frames, moves by under a thousandfold, and is finite and over nought
	const int MOST = 2 * 60 * 60;
	const double JUMP = 1e3;
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read_save("native/tests/data/nickel_crystals_specks.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	MESSAGE("the save at lab " << static_cast<double>(ui->lab().view().ticks) / lab::TICKS_PER_SECOND << " s");
	std::vector<lab::ItemView> was;
	int jumps = 0;
	for (int f = 0; f < MOST && jumps < 12; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::LabView v = ui->lab().view();
		const double now = static_cast<double>(v.ticks) / lab::TICKS_PER_SECOND;
		for (const lab::ItemView &i : v.items) {
			for (const lab::ItemView &p : was) {
				if (p.id != i.id) {
					continue;
				}
				for (size_t k = 0; k < i.strata.size() && k < p.strata.size(); ++k) {
					const auto &a = p.strata[k], &b = i.strata[k];
					for (size_t s = 0; s < b.solids.size() && s < b.grains.size(); ++s) {
						for (size_t r = 0; r < a.solids.size() && r < a.grains.size(); ++r) {
							if (a.solids[r].first != b.solids[s].first || !(a.solids[r].second > 0.0) || !(b.solids[s].second > 0.0)) {
								continue;
							}
							const double g0 = a.grains[r], g1 = b.grains[s];
							const bool bad = !std::isfinite(g1) || !(g1 > 0.0) || (g0 > 0.0 && (g1 / g0 > JUMP || g0 / g1 > JUMP));
							if (bad) {
								++jumps;
								MESSAGE("frame " << f << " (lab " << now << " s): " << i.id << "'s stratum " << k << " of " << i.strata.size() << ", " << b.solids[s].first << ": " << g0 << " grains (" << a.solids[r].second << " cm3, " << a.grain_um << " um) to " << g1 << " (" << b.solids[s].second << " cm3, " << b.grain_um << " um)");
							}
						}
					}
				}
			}
		}
		was = v.items;
	}
	CHECK(jumps == 0);
}
