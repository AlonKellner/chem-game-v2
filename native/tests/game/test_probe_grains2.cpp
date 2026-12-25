// probe (Stage 1426): when the nickel bottle's strata first lose their grains, from the user's save; resume points to POINTS_DIR
#include "chem/world.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

TEST_CASE("probe grains onset: the nickel bottle's strata from the save (Stage 1426)" * doctest::skip()) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/native/tests/data/nickel_crystals_specks.json");
	REQUIRE(static_cast<bool>(in));
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const char *dir = std::getenv("POINTS_DIR");
	const auto lab_s = [&] { return static_cast<double>(ui->lab().view().ticks) / chem::TICKS_PER_SECOND; };
	double next_point = 0.0;
	for (int f = 0; lab_s() < 1180.0; ++f) {
		ui->frame(1.0 / 60.0);
		if (f % 30 != 0) {
			continue;
		}
		for (const lab::ItemView &i : ui->lab().view().items) {
			if (i.id != "green") {
				continue;
			}
			double most = 0.0;
			std::ostringstream o;
			for (const lab::ItemView::Stratum &s : i.strata) {
				most = std::isfinite(s.grain_um) ? std::max(most, s.grain_um) : 1e300;
				o << " [" << s.cm3 << " cm3 " << s.grain_um << " um]";
			}
			MESSAGE("lab " << lab_s() << " strata " << i.strata.size() << " largest " << most << o.str());
		}
		if (dir != nullptr && lab_s() >= next_point) {
			next_point = std::floor(lab_s() / 30.0) * 30.0 + 30.0;
			std::ofstream out(std::string(dir) + "/grains_point_" + std::to_string(static_cast<int>(lab_s())) + ".json");
			out << ui->resume_point();
		}
	}
}
