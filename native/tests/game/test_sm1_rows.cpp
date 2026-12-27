// SM1 rows of main's walk made smooth (Stage 1636, GAME_SPEC §18 SM1; docs/TDD_1636_SM1_ROWS.md): each played at a
// person's pace and walked over a window of its play alone (sm1_walk.hpp), as chem_tool smooth plays and walks it.
#include "lab/optics_scene.hpp"

#include "sm1_walk.hpp"

#include <doctest/doctest.h>

#include <string>

namespace {

// of what changed at once, the rows a viewer's probe drew: its ring, its handle, its cable (ui_compose, Stage 42)
int probe_rows(const sm1::Walked &w) {
	return sm1::rows_of(w, [](const lab::OpticsScene &scene, int body) {
		for (int k = 0; k < 6; ++k) {
			for (const char *part : { "viewer/probe cable ", "viewer/probe ring " }) {
				if (lab::optics_part(scene, part + std::to_string(k)) == body) {
					return true;
				}
			}
		}
		return lab::optics_part(scene, "viewer/probe handle") == body;
	});
}

} // namespace

TEST_CASE("flames: the barium carried to the burner at a person's pace past the viewer's probe: nothing of the probe changes at once (Stage 1636)") {
	// main's walk (run 52045730524; on 1616's tip, its walk in TDD_1636): step 21 at 288.4 s, body 52 (the probe's
	// cable) by 110.9 over 2 tiles, and 12 frames after it alike. Walked from step 21, the hand at rest, to step 22's start
	const sm1::Walked w = sm1::walked("data/benches/flames.json", "data/tutorials/flames.json", 21, 0.0, 22, 0.0);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(probe_rows(w) == 0, w.verdict);
}
