// The puzzles' sections as agreed in round 3 (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md): gases alone with the
// gases; what is used in excess and then taken away, and a metal's forms, sections of their own.
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

using Ids = std::vector<std::string>;

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

std::unique_ptr<lab::Ui> screen() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/puzzles/pour_apart.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, data_file), why);
	return ui;
}

} // namespace

TEST_CASE("puzzle sections: each stands in one stretch of the list, in the sections' own order, none without a puzzle (Stage 1914)") {
	const std::unique_ptr<lab::Ui> ui = screen();
	Ids stretches, sections;
	for (const lab::PuzzleView &p : ui->puzzle_list()) {
		if (stretches.empty() || stretches.back() != p.section) {
			stretches.push_back(p.section);
		}
	}
	const std::vector<lab::SectionView> all = ui->sections();
	for (const lab::SectionView &s : all) {
		sections.push_back(s.id);
		CHECK_MESSAGE(!s.title.empty(), s.id);
		CHECK_MESSAGE(!s.summary.empty(), s.id);
		CHECK_MESSAGE(!s.explain.empty(), s.id);
	}
	CHECK(stretches == sections);
}

TEST_CASE("puzzle sections: the gases keep the gases; \"Not that one\" closes the bases; the last four are in two sections of their own (Stage 1914)") {
	const std::unique_ptr<lab::Ui> ui = screen();
	const auto of = [&](const std::string &section) {
		Ids out;
		for (const lab::PuzzleView &p : ui->puzzle_list()) {
			if (p.section == section) {
				out.push_back(p.id);
			}
		}
		return out;
	};
	CHECK(of("gases") == Ids{ "base_leaves", "ammonia_keeps_copper" });
	CHECK(of("rest_away") == Ids{ "blue_no_acid", "red_out_of_black" });
	CHECK(of("metal_forms") == Ids{ "three_metals", "copper_round" });
	const Ids bases = of("bases");
	REQUIRE_FALSE(bases.empty());
	CHECK(bases.back() == "not_that_one");
}
