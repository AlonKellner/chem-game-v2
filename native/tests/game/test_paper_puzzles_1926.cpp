// Stage 1926 (docs/TDD_1926_THE_PAPER_IS_THE_PLAYERS.md, GAME_SPEC §13.36): two puzzles whose funnel starts bare, a filter paper
// beside it and more in Supplies. Setting the paper is the player's own step: without it neither is won.
#include "lab/lab.hpp"
#include "puzzle_opened.hpp"
#include "pupil.hpp"
#include <doctest/doctest.h>
#include <nlohmann/json.hpp>
#include <memory>
#include <string>

namespace {

using J = nlohmann::json;

std::unique_ptr<lab::Lab> played(const std::string &puzzle, const J &steps) {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/" + puzzle + ".json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	for (const J &c : steps) {
		REQUIRE_MESSAGE(l->command(c.dump(), why), c.dump() << ": " << why);
	}
	return l;
}

bool won(const lab::Lab &l) {
	const lab::LabView v = l.view();
	REQUIRE(!v.goals.empty());
	for (const auto &g : v.goals) {
		if (!g.met) {
			return false;
		}
	}
	return true;
}

J solution(const std::string &puzzle) {
	return J::parse(pupil::read("native/tests/data/puzzle_solutions.json")).at("solutions").at(puzzle);
}

J without_paper(const J &steps) {
	J out = J::array();
	for (const J &c : steps) {
		if (c.at("do") != "line") {
			out.push_back(c);
		}
	}
	return out;
}

} // namespace

TEST_CASE("paper puzzles: the funnel starts bare, a paper beside it and more in Supplies (Stage 1926)") {
	for (const char *puzzle : { "cloud", "nothing_takes" }) {
		CAPTURE(puzzle);
		const auto l = played(puzzle, J::array());
		const lab::LabView v = l->view();
		int beside = 0, kept = 0;
		for (const auto &i : v.items) {
			if (i.id == "funnel") {
				CHECK(i.glassware == "funnel");
			}
			beside += i.glassware == "filter_paper" && i.place == "bench" ? 1 : 0;
		}
		for (const auto &s : v.supplies) {
			kept += s.glassware == "filter_paper" ? 1 : 0;
		}
		CHECK(beside == 1);
		CHECK(kept == 1);
	}
}

TEST_CASE("paper puzzles: each is won with the paper set in its funnel, from the bench or from Supplies, and not without one (Stage 1926)") {
	for (const char *puzzle : { "cloud", "nothing_takes" }) {
		CAPTURE(puzzle);
		const J steps = solution(puzzle);
		CHECK(won(*played(puzzle, steps)));
		const auto bare = played(puzzle, without_paper(steps));
		CHECK_FALSE(won(*bare));
		bool told = false; // (its player is told why)
		for (const lab::Notice &n : bare->view().notices) {
			told = told || n.says.find("no paper") != std::string::npos;
		}
		CHECK(told);
		J other = J::array({ J{ { "do", "take" }, { "supply", "papers" }, { "at", { 10, 10 } } }, J{ { "do", "line" }, { "item", "papers" }, { "in", "funnel" } } });
		for (const J &c : without_paper(steps)) {
			other.push_back(c);
		}
		CHECK(won(*played(puzzle, other)));
	}
}

TEST_CASE("paper puzzles: a paper taken from Supplies has its name written under it, as the one beside the funnel has (Stage 1926)") {
	for (const char *puzzle : { "cloud", "nothing_takes" }) {
		CAPTURE(puzzle);
		const auto ui = opened_puzzle(pupil::read("data/puzzles/" + std::string(puzzle) + ".json"), puzzle);
		const auto named = [&] {
			int n = 0;
			const lab::DrawList &d = ui->draw();
			for (const lab::DrawCommand &c : d.commands) {
				n += c.type == lab::DrawCommand::Text && std::string("filter paper") == &d.text[static_cast<size_t>(c.first)] ? 1 : 0;
			}
			return n;
		};
		CHECK(named() == 1);
		std::string why;
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "take", "supply": "papers", "at": [22, 18]})", why), why); // (in the opening view)
		for (int k = 0; k < 120; ++k) {
			ui->frame(1.0 / 60.0);
		}
		CHECK(named() == 2);
	}
}
