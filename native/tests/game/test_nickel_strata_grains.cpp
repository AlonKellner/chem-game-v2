// The user's play (2026-12-25, Stage 1426; their look at Stage 1196's nickel crystals, Stage 1358): a bottle of a nickel
// salt's solution boiled down on a burner. Its crystals came to lie in strata (GAME_SPEC §11 A sediment as strata, Each
// deposit its own packing), and every stratum over the deepest lost all but a billionth of its grains a step: their grain
// size past a metre, then infinite, read by each stratum's packing. From a resume point of the user's save
// (native/tests/data/nickel_grains_1170.json, lab 1170 s, one stratum of 15 um grains), played at a person's pace.
#include "chem/world.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

TEST_CASE("nickel strata grains: the user's bottle boiling down at a person's pace keeps every stratum's grains no wider than its floor (Stage 1426)") {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/native/tests/data/nickel_grains_1170.json");
	REQUIRE(static_cast<bool>(in));
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto lab_s = [&] { return static_cast<double>(ui->lab().view().ticks) / chem::TICKS_PER_SECOND; };
	int frames = 0, strata_seen = 0, wider = 0;
	double widest_um = 0.0, floor_um = 0.0;
	while (lab_s() < 1260.0) { // (past the crystals' landing at lab 1177.5 s, by a minute and a half)
		ui->frame(1.0 / 60.0);
		REQUIRE(ui->lab().failure().empty());
		++frames;
		for (const lab::ItemView &i : ui->lab().view().items) {
			if (i.id != "green") {
				continue;
			}
			const lab::glass::Vessel *g = lab::glass::find(i.glassware, i.nominal_ml);
			REQUIRE(g != nullptr);
			floor_um = 2.0 * g->radius_inside(g->floor + 1e-3) * 1e4; // (the bottle's floor's width)
			for (const lab::ItemView::Stratum &s : i.strata) {
				++strata_seen;
				const bool ok = std::isfinite(s.grain_um) && s.grain_um <= floor_um;
				widest_um = std::isfinite(s.grain_um) ? std::max(widest_um, s.grain_um) : 1e300;
				if (!ok && wider++ < 5) {
					MESSAGE("lab " << lab_s() << ": a stratum of " << s.cm3 << " cm3, its grain " << s.grain_um << " um (the floor " << floor_um << " um)");
				}
			}
		}
	}
	MESSAGE(frames << " frames, " << strata_seen << " strata seen, " << wider << " wider than the floor, the widest " << widest_um << " um");
	CHECK(strata_seen > frames); // (more than one stratum, most frames)
	CHECK(wider == 0);
}
