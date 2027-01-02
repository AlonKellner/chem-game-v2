// (Stage 1979, GAME_SPEC §12.3 "A thin film seen", §12.8, SM1) A film that comes to a dry floor in one of the lab's steps, or leaves it
// in one, moves its surface by nothing seen, and its floor turns wet or dry all the same: it is eased as what raises a level is.
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>
#include <algorithm>
#include <cmath>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

namespace L = lab::optics_layout;
constexpr double DT = 1.0 / 60.0;

// how far from air's the index of a vessel's liquid is, at 589 nm, as the scene has it
double bends(lab::Ui &ui, const char *id) {
	const lab::OpticsScene &scene = ui.optics();
	const int b = lab::optics_body(scene, id);
	REQUIRE(b >= 0);
	const float *t = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4];
	return static_cast<double>(scene.rows[(static_cast<size_t>(t[L::SET * 4]) * L::ROWS_PER_SET + 3) * L::ROW + 209]) - 1.0;
}

} // namespace

TEST_CASE("a film's worth of water poured into a dry beaker, and poured out of it, wets and dries its floor over some frames, not in one (Stage 1979)") {
	std::string why;
	const std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "seed": 1, "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "jug", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [20, 9], "contents": {"water": {"g": 100}}},
		{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [32, 9], "contents": {}}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int k = 0; k < 30; ++k) {
		ui->frame(DT);
	}
	const double whole = bends(*ui, "jug"); // (water's own)
	REQUIRE(whole > 0.3);
	const auto after = [&](const char *command) {
		REQUIRE_MESSAGE(ui->lab().command(command, why), why);
		std::vector<double> out;
		for (int k = 0; k < 40; ++k) {
			ui->frame(DT);
			out.push_back(bends(*ui, "cup"));
		}
		std::ostringstream told;
		for (size_t k = 0; k < 24; ++k) {
			told << " " << out[k];
		}
		double holds = 0.0;
		for (const lab::ItemView &v : ui->lab().view().items) {
			holds = v.id == "cup" ? v.liquid_ml : holds;
		}
		MESSAGE(std::string(command) << ": the cup holds " << holds << " mL:" << told.str());
		return out;
	};
	// the least a lip lets go, some 76 uL: 20 um over its floor, which moves its surface by nothing seen
	const std::vector<double> comes = after(R"({"do": "pour", "from": "jug", "to": "cup", "ml": 0.02})");
	const double film = comes.back();
	REQUIRE(film > 0.2 * whole);
	REQUIRE(film < 1.01 * whole);
	CHECK(comes.front() < 0.2 * film); // (from nothing)
	for (size_t k = 1; k < comes.size(); ++k) {
		CAPTURE(k);
		CHECK(std::fabs(comes[k] - comes[k - 1]) <= 0.5 * film);
	}
	// and gone: to nothing, before its floor is an empty one's
	const std::vector<double> goes = after(R"({"do": "pour", "from": "cup", "to": "jug", "all": true})");
	const auto dry = std::min_element(goes.begin(), goes.end()); // (after it the empty glass's row, which is water's: none of it is seen)
	CHECK(*dry < 0.2 * film);
	double was = film;
	for (auto k = goes.begin(); k <= dry; ++k) {
		CHECK(std::fabs(*k - was) <= 0.5 * film);
		was = *k;
	}
}
