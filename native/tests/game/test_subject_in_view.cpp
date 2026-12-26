// (Stage 1607, docs/TDD_1607_THE_SUBJECT_IN_VIEW.md) The guard of the tests that zoom to a thing (tests/support/reach.hpp) fires where
// the thing, or the room for a flame over its burner, is past the screen, and nowhere else.
#include <doctest/doctest.h>

#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <memory>
#include <string>

namespace {

std::unique_ptr<lab::Ui> opened(const char *bench) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read(bench), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	ui->frame(1.0 / 60.0);
	return ui;
}

void zoomed(lab::Ui &ui, const std::string &at, float dy, float by) {
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui.locate(at, x, y));
	ui.zoom(x, y + dy, by);
	for (int i = 0; i < 30 || (ui.view_moving() && i < 900); ++i) {
		ui.frame(1.0 / 60.0);
	}
}

} // namespace

TEST_CASE("subject in view: a beaker is seen whole in the whole view, and told cut off once the zoom leaves its top past the screen (Stage 1607)") {
	const std::unique_ptr<lab::Ui> ui = opened("data/benches/precipitate.json");
	CHECK(reach::cut_off(*ui, "item:beaker") == "");
	zoomed(*ui, "item:beaker@0.5,0.95", 0.0f, 16.0f);
	const std::string said = reach::cut_off(*ui, "item:beaker");
	MESSAGE("zoomed 16x about its foot: " << said);
	CHECK(said.find("0.5,0.0") != std::string::npos);
	CHECK(reach::cut_off(*ui, "item:nothing_here") != "");
}

TEST_CASE("subject in view: a burner's flame is told cut off where the zoom leaves no room over the burner (Stage 1607)") {
	const std::unique_ptr<lab::Ui> ui = opened("data/benches/flames.json");
	CHECK(reach::flame_cut_off(*ui, "item:burner") == "");
	zoomed(*ui, "item:burner@0.5,0.9", 0.0f, 8.0f);
	const std::string said = reach::flame_cut_off(*ui, "item:burner");
	MESSAGE("zoomed 8x about its foot: " << said);
	CHECK(said != "");
}
