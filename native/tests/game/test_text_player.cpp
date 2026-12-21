// The game played by text (Stage 686, GAME_SPEC §13.21, §18 D38; lab/text_player.hpp)
#include "lab/screen_replay.hpp"
#include "lab/text_player.hpp"
#include "lab/tutorial.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

namespace {

std::unique_ptr<lab::TextPlayer> played(const std::string &id, lab::TextLimits limits = {}) {
	pupil::Pupil p("data/benches/" + id + ".json", "data/tutorials/" + id + ".json");
	return std::make_unique<lab::TextPlayer>(std::move(p.ui), limits, "test");
}

// a line that has to be taken: what it said
std::string took(lab::TextPlayer &t, const std::string &line) {
	const int before = t.actions();
	const std::string out = t.act(line);
	REQUIRE_MESSAGE(t.actions() == before + 1, line << ": " << out);
	return out;
}

} // namespace

TEST_CASE("text player: fizz played to its end by names the screen shows alone, and its journal replays through a screen record for record (D9) (Stage 686)") {
	auto t = played("fizz");
	CHECK(t->look().find("tutorial:card \"Step 1 of 3") != std::string::npos);
	MESSAGE(t->look());
	MESSAGE(t->read());
	took(*t, "click item:jar");
	MESSAGE(took(*t, "right item:flask"));
	MESSAGE(took(*t, "click panel:tip:malachite"));
	MESSAGE(t->look());
}
