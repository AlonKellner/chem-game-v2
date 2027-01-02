// A cup filtered and left ("Where a crystal starts" without its seed: ledger reported:1798817287) breaks no law: the air of the
// flask under the funnel is never warmer than what warms it (Stage 1876, GAME_SPEC §6, T1; docs/TDD_1876_PART_EXTREMES.md).
#include "chem/error.hpp"
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>
#include <vector>

TEST_CASE("paper heat: a cup cooled, filtered and left half an hour on the paper keeps T1 at every step, with the table salt too (Stage 1876)") {
	using nlohmann::json;
	const json bench = json::parse(pupil::read("data/puzzles/first_crystal.json"));
	for (const bool salted : { false, true }) {
		CAPTURE(salted);
		std::string why;
		const std::unique_ptr<lab::Lab> l = lab::Lab::open(bench.dump(), why);
		REQUIRE_MESSAGE(l != nullptr, why);
		l->set_checking(true);
		std::vector<std::string> said;
		chem::set_error_sink([&said](const char *m) { said.emplace_back(m); });
		std::string refused;
		const auto run = [&](const json &c) {
			if (!l->command(c.dump(), why) && refused.empty()) {
				refused = c.dump() + ": " + why;
			}
		};
		run({ { "do", "stand" }, { "item", "cup" }, { "in", "bath" } });
		run({ { "do", "wait" }, { "seconds", 600 } });
		if (salted) {
			run({ { "do", "tip" }, { "from", "salt_grain" }, { "to", "cup" }, { "species", "sodium_chloride" }, { "all", true } });
			run({ { "do", "stir" }, { "vessel", "cup" }, { "on", true } });
		}
		run({ { "do", "wait" }, { "seconds", 900 } });
		if (salted) {
			run({ { "do", "stir" }, { "vessel", "cup" }, { "on", false } });
		}
		run({ { "do", "place" }, { "item", "cup" }, { "at", { 5, 22 } } });
		run({ { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
		run({ { "do", "pour" }, { "from", "cup" }, { "to", "funnel" }, { "all", true } });
		for (int k = 0; k < 30; ++k) {
			run({ { "do", "wait" }, { "seconds", 60 } });
		}
		chem::set_error_sink(nullptr);
		CHECK_MESSAGE(refused.empty(), refused);
		CHECK_MESSAGE(said.empty(), (said.empty() ? std::string() : said.front()));
		CHECK(l->view().conserved);
	}
}
