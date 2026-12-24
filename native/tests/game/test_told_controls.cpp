// The report and the multimeter told to who reads the screen (Stage 1120, GAME_SPEC §13.18; Playtest q991/q1013)
#include "lab/a11y.hpp"
#include "lab/tutorial.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <cstdlib>
#include <string>
#include <vector>

namespace {

using lab::a11y::Element;

void dump(lab::Ui &ui, const std::string &when) {
	if (!std::getenv("TOLD_PRINT")) {
		return;
	}
	for (const Element &e : ui.elements()) {
		const bool unnamed = !e.actions.empty() && e.label == lab::a11y::words_of(e.name);
		if (unnamed || e.label.find("+ ") != std::string::npos || e.value.find("+ ") != std::string::npos || e.name.rfind("clip:", 0) == 0 || e.name.rfind("jack:", 0) == 0 || e.name.rfind("lead", 0) == 0 || e.name.rfind("report:", 0) == 0 || e.name.rfind("item:meter", 0) == 0) {
			MESSAGE(when << " | " << e.name << " | " << lab::a11y::role_name(e.role) << " | " << e.label << " | " << e.value);
		}
	}
}

} // namespace

TEST_CASE("told controls: probe (Stage 1120)") {
	const char *id = std::getenv("TOLD_ID");
	const std::string which = id ? id : "galvanic_cell";
	pupil::Pupil p("data/benches/" + which + ".json", "data/tutorials/" + which + ".json");
	p.frames(2);
	const auto running = [&] { return p.ui->tutorial()->view().state == lab::TutorialView::Running; };
	for (int guard = 0; guard < 400 && running(); ++guard) {
		const int step = p.ui->tutorial()->view().step;
		for (const lab::TutorialGesture &g : std::vector<lab::TutorialGesture>(p.ui->tutorial()->gestures())) {
			p.play(g);
			dump(*p.ui, which + (" step " + std::to_string(step) + " after " + std::string(g.drag ? "drag " : "click ") + g.what + (g.to.empty() ? std::string() : " to " + g.to)));
			if (p.ui->tutorial()->view().step != step) {
				break;
			}
		}
		p.frames(1);
		if (p.ui->tutorial()->waiting()) {
			p.resume();
			p.watch([&] { return p.ui->tutorial()->view().step != step || !running(); }, 36000.0, 0.25);
			p.frames(1);
		}
	}
	dump(*p.ui, "end");
}
