#pragma once
// A share of the gestures' scripts (Stage 1438, GAME_SPEC §13.21, D36): each row of data/gestures.json played by hand, in
// files of their own so that ctest runs the shares beside each other.
#include "lab/gestures.hpp"
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <optional>
#include <set>
#include <string>

namespace gestures_share {

// every `of`-th row from the `k`-th: its script leaves its marks, and what is on its screens is listed
inline void play(int k, int of) {
	const auto data = [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); };
	std::string why;
	const std::optional<lab::gestures::List> list = lab::gestures::read(*data("gestures.json"), why);
	REQUIRE_MESSAGE(list.has_value(), why);
	std::set<std::string> families;
	for (size_t i = static_cast<size_t>(k); i < list->rows.size(); i += static_cast<size_t>(of)) {
		const lab::gestures::Row &row = list->rows[i];
		INFO(row.id << " at " << row.at); // (an exception's too)
		std::unique_ptr<lab::Ui> ui = lab::gestures::open(row.at, data, why);
		REQUIRE_MESSAGE(ui != nullptr, row.id << " at " << row.at << ": " << why);
		lab::HandPlayer player(std::move(ui), {}, "test");
		const lab::gestures::Played p = lab::gestures::play(player, *data("gestures/" + row.id + ".txt"), row.marks);
		CHECK_MESSAGE(p.ok, row.id << " (data/gestures/" << row.id << ".txt): " << p.why);
		families.insert(p.families.begin(), p.families.end());
	}
	for (const std::string &line : lab::gestures::unlisted(*list, lab::command_names(), families)) {
		CHECK_MESSAGE(false, line);
	}
}

} // namespace gestures_share
