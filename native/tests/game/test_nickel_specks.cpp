// The user's play (2026-12-25, Stage 1358; their look at Stage 1196's nickel crystals): a bottle of a nickel salt's
// solution boiled down on a burner, its crystals growing. Their save (native/tests/data/nickel_crystals_specks.json)
// played on at a person's pace, frames of 1/60 s (GAME_SPEC §11 boiling). "The bubble texture stops below the top": the
// bubbles a boil draws reach its surface, the one its vapour swells it to (Stage 1357 mended where they end).
// (Their flickering specks are the renderer's grain on the growing heap, Screen's: the exploring commit 7bbdad859 has
// the walks, the pixel counts and the pictures that showed it.)
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

std::string read_save(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

} // namespace

TEST_CASE("nickel bubbles: the user's bottle boiling down at a person's pace draws its bubbles to its surface, the one its vapour swells it to (Stage 1358)") {
	// the limits, set before the play was read: in a full boil from the save's first frame, every frame's bubbles reach the
	// drawn surface (ItemView::depth_cm, swollen by the vapour: Stage 768) to a pixel's width (some 0.046 cm here)
	const int MOST = 60 * 60; // a minute of frames
	const double PIXEL_CM = 0.05;
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read_save("native/tests/data/nickel_crystals_specks.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	int boiling = 0, short_of = 0;
	double most_gap = 0.0;
	for (int f = 0; f < MOST; ++f) {
		ui->frame(1.0 / 60.0);
		for (const lab::ItemView &i : ui->lab().view().items) {
			if (i.id != "green" || !i.boiling) {
				continue;
			}
			++boiling;
			const double gap = i.depth_cm - i.bubbles_end_cm;
			most_gap = std::max(most_gap, gap);
			short_of += !i.bubbles_surface || gap > PIXEL_CM ? 1 : 0;
		}
	}
	MESSAGE(boiling << " boiling frames, " << short_of << " with the bubbles short of the surface (by " << most_gap << " cm at most)");
	CHECK(boiling > MOST / 2);
	CHECK(short_of == 0);
}
