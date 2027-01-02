#pragma once
// (Stage 1921) A puzzle's bench opened from the puzzles' list, as a player does, TEXT in its file's place: opened by itself it is an
// experiment, and writes no plain name under its glass (Stage 1790).
#include "pupil.hpp"

#include <memory>
#include <optional>
#include <string>

inline std::unique_ptr<lab::Ui> opened_puzzle(const std::string &text, const std::string &bench) {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/benches/fizz.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, bench << ": " << why);
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, [&](const std::string &q) -> std::optional<std::string> { return q == "puzzles/" + bench + ".json" ? text : pupil::read("data/" + q); }), why);
	REQUIRE_MESSAGE(ui->choose(bench, why), bench << ": " << why);
	for (int k = 0; k < 120; ++k) {
		ui->frame(1.0 / 60.0);
	}
	return ui;
}
