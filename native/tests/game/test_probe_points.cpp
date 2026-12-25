// probe (Stage 1413): resume points of the user's nickel save before its two jumps, written where POINTS_DIR says
#include "chem/world.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cstdlib>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

TEST_CASE("probe points: the nickel save's resume points before its jumps (Stage 1413)" * doctest::skip()) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/native/tests/data/nickel_crystals_specks.json");
	REQUIRE(static_cast<bool>(in));
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const char *dir = std::getenv("POINTS_DIR");
	REQUIRE(dir != nullptr);
	const auto lab_s = [&] { return static_cast<double>(ui->lab().view().ticks) / chem::TICKS_PER_SECOND; };
	for (const double at : { 1176.0, 1317.5 }) {
		while (lab_s() < at) {
			ui->frame(1.0 / 60.0);
		}
		std::ofstream out(std::string(dir) + "/nickel_point_" + std::to_string(static_cast<int>(at)) + ".json");
		out << ui->resume_point();
		MESSAGE("point at lab " << lab_s() << " ticks " << ui->lab().view().ticks);
	}
}
