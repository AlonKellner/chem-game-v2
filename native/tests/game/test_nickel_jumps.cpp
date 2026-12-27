// The user's play (2026-12-25, Stage 1413; their look at Stage 1196's nickel crystals, Stage 1358): a bottle of a nickel
// salt's solution boiled down on a burner. Walked for SM1 (GAME_SPEC §18: nothing on the bench changes at once;
// lab/smooth.hpp) at a person's pace, frames of 1/60 s, the bottle jumped twice: as its crystals were born (lab 1177.5 s:
// its haze gone for a frame) and as its film thinned to its bubble's width (lab 1319 s: its bubbles gone in a frame).
// Resume points of the user's save (native/tests/data/nickel_crystals_specks.json) a second or two before each.
#include "lab/lab.hpp"
#include "lab/smooth.hpp"
#include "lab/smooth_screen.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

std::string read_point(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// walked for `seconds` from a resume point: what SM1 finds
void walked(const std::string &relative, double seconds) {
	const std::string point = read_point(relative);
	const auto fresh = [point] {
		std::string why;
		std::unique_ptr<lab::Ui> u = lab::Ui::open(point, why);
		REQUIRE_MESSAGE(u != nullptr, why);
		return u;
	};
	std::unique_ptr<lab::Ui> ui = fresh();
	lab::SmoothScreen screen(*ui, fresh);
	lab::SmoothWalk walk(screen, lab::SmoothMeasure{});
	const int frames = static_cast<int>(seconds * 60.0);
	for (int f = 0; f < frames; ++f) {
		walk.frame(1.0 / 60.0);
		REQUIRE(ui->lab().failure().empty());
	}
	walk.finish();
	const lab::SmoothReport &r = walk.report();
	for (const lab::SmoothFound &f : r.found) {
		MESSAGE(relative << ": +" << f.screen_s << " s (lab " << f.lab_s << "): tile " << f.move.x << "," << f.move.y << " tiles " << f.move.tiles << " body " << f.move.body);
	}
	MESSAGE(relative << ": " << r.frames << " frames, " << r.found.size() << " found");
	CHECK(r.frames >= frames);
	CHECK(r.shown > 0);
	CHECK(r.found.empty());
}

} // namespace

TEST_CASE("nickel jumps: the user's bottle boiling down at a person's pace keeps its haze as its crystals are born through its liquid: nothing jumps (Stage 1413)") {
	walked("native/tests/data/nickel_point_1176.json", 3.0); // (lab 1176 to 1179 s; the jump was at 1177.5 s)
}

TEST_CASE("nickel jumps: the user's bottle boiling down at a person's pace keeps its bubbles as its film thins to their width: nothing jumps (Stage 1413)") {
	walked("native/tests/data/nickel_point_1317.json", 3.0); // (lab 1317.5 to 1320.5 s; the jump was at 1319 s)
}
