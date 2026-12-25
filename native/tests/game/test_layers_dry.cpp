// The user's play (2026-12-24, Stage 1196): "Two layers" on a full burner, boiled dry. Its nickel sulfate kept all six waters
// at 540 C beside copper sulfate that had lost its own. Their save played on at a person's pace, frames of 1/60 s.
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <memory>
#include <sstream>
#include <string>

TEST_CASE("layers dry: the user's two-layer beaker boiled dry on a full burner leaves no nickel sulfate hexahydrate (Stage 1196)") {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/native/tests/data/two_layers_boil_hard_line.json");
	REQUIRE(static_cast<bool>(in));
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	double hot_from = -1.0, share = 1.0;
	for (int f = 0; f < 60 * 60 * 8 && !(hot_from >= 0.0 && static_cast<double>(ui->lab().view().ticks) / 6.0e7 - hot_from >= 60.0); ++f) {
		ui->frame(1.0 / 60.0);
		const lab::LabView view = ui->lab().view();
		for (const lab::ItemView &i : view.items) {
			if (i.id != "beaker") {
				continue;
			}
			double water = 0.0, wet = 0.0, dry = 0.0; // g of water; mol of nickel in the hexahydrate and in the drier solids
			for (const lab::SubstanceView &x : i.contents) {
				water += x.species == "water" && x.phase == 'l' ? x.g : 0.0;
				wet += x.species == "nickel_sulfate_hexahydrate" ? x.g / 262.86 : 0.0;
				dry += x.species == "nickel_sulfate_tetrahydrate" ? x.g / 226.83 : 0.0;
				dry += x.species == "nickel_sulfate_monohydrate" ? x.g / 172.79 : 0.0;
				dry += x.species == "nickel_sulfate" ? x.g / 154.77 : 0.0;
			}
			const bool hot = water < 1e-6 && i.celsius > 320.0;
			hot_from = !hot ? -1.0 : hot_from < 0.0 ? static_cast<double>(view.ticks) / 6.0e7 : hot_from;
			share = wet + dry > 0.0 ? wet / (wet + dry) : 1.0;
			if (f % 1800 == 0) {
				MESSAGE("frame " << f << ": " << i.celsius << " C, water " << water << " g, hexahydrate's nickel " << wet << " mol, drier " << dry);
			}
		}
	}
	REQUIRE_MESSAGE(hot_from >= 0.0, "the beaker was never dry and over 320 C for a minute");
	MESSAGE("a minute dry and over 320 C: " << 100.0 * share << " % of the nickel is still the hexahydrate");
	CHECK(share < 0.01);
}
