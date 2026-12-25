// probe (Stage 1426): the nickel bottle's strata grains a frame, from a resume point
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <memory>
#include <sstream>
#include <string>

TEST_CASE("probe grains: the nickel bottle's strata grains (Stage 1426)" * doctest::skip()) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/native/tests/data/nickel_point_1317.json");
	REQUIRE(static_cast<bool>(in));
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int f = 0; f < 12; ++f) {
		ui->frame(1.0 / 60.0);
		for (const lab::ItemView &i : ui->lab().view().items) {
			if (i.id != "green") {
				continue;
			}
			std::ostringstream o;
			o << "frame " << f << " ticks " << ui->lab().view().ticks;
			for (const lab::ItemView::Stratum &s : i.strata) {
				o << " [" << s.cm3 << " cm3 grain " << s.grain_um << " um:";
				for (size_t k = 0; k < s.solids.size(); ++k) {
					o << " " << s.solids[k].first << " " << s.solids[k].second << " cm3 " << (k < s.grains.size() ? s.grains[k] : -1.0) << " grains";
				}
				o << "]";
			}
			MESSAGE(o.str());
		}
	}
}
