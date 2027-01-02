// Stage 1968 (GAME_SPEC §12.7): what an open panel holds stays inside it and reads plainly.
#include "lab/text_metrics.hpp"
#include "reference_hand.hpp"
#include <doctest/doctest.h>
#include <string>

TEST_CASE("open panels: what a Storage slot asks stays inside the slot, its amounts in plain words with the unit once and no needless zeros (Stage 1968)") {
	refbody::Hand h("data/puzzles/one_cup_short.json");
	h.press("booknote:storage");
	h.pause(1.0);
	const lab::DrawList &d = h.ui->draw();
	int seen = 0;
	std::string all;
	for (const lab::DrawCommand &c : d.commands) {
		// (the slots' small print: 10 px, three slots of 100 px, 104 px apart, the first at x 68)
		if (c.type != lab::DrawCommand::Text || c.h > 10.5f || c.y < 860.0f || c.x < 68.0f || c.x > 380.0f) {
			continue;
		}
		const std::string s = d.text.c_str() + c.first;
		const float slot = 68.0f + 104.0f * static_cast<float>(static_cast<int>((c.x - 68.0f) / 104.0f));
		const double right = c.x + lab::typeset::width(s, c.h);
		CHECK_MESSAGE(right <= slot + 100.0, "'" << s << "' ends at " << right << ", its slot at " << slot + 100.0f);
		all += s + " | ";
		++seen;
	}
	MESSAGE(all);
	CHECK(seen >= 12);
	for (const char *never : { "(mol)", "(g)", "(aq)", "(l)", "H2O", "C6H12", "36.000", "0.03900", "0.00100" }) {
		CHECK_MESSAGE(all.find(never) == std::string::npos, never);
	}
	for (const char *said : { "water", "36 g", "0.039 mol" }) {
		CHECK_MESSAGE(all.find(said) != std::string::npos, said);
	}
}
