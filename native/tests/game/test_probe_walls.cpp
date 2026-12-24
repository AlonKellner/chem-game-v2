// PROBE (never landed): the flask's wall temperatures through kept.1's play, for Screen's infrared pixel.
#include "lab/lab.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {
std::string read(const std::string &relative) {
	std::ifstream in(relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}
} // namespace

TEST_CASE("PROBE: walls through the play (Stage 946)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	for (int i = 0; i < 2100 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
		if (i != 1900 && i != 1908 && i != 1914 && i != 1920 && i != 1950 && i != 1992 && i != 2050) {
			continue;
		}
		std::ostringstream line;
		line << "PROBEW frame " << i << " (" << play.mark() << ")";
		for (const lab::ItemView &v : ui->lab().view().items) {
			if (v.kind != "vessel" || v.place != "bench") {
				continue;
			}
			line << " | " << v.id << " c " << v.celsius << " walls";
			for (const double w : v.wall_c) {
				line << " " << w;
			}
		}
		MESSAGE(line.str());
	}
}
