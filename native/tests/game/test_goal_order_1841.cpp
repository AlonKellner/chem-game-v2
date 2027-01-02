// (Stage 1841, GAME_SPEC §13.10) the goals of one vessel stand under it in the list's order, the first at the top.
#include "lab/a11y.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

TEST_CASE("goal labels: under one cup, the three goals of \"Blue, yellow, blue\" read down 1, 2, 3, as the list does; the same zoomed out (Stage 1841)") {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/puzzles/blue_yellow_blue.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto frames = [&](int n) {
		for (int k = 0; k < n; ++k) {
			ui->frame(1.0 / 60.0);
			ui->draw();
		}
	};
	const auto read_down = [&](const char *when) {
		CAPTURE(when);
		std::vector<std::pair<float, std::string>> goals;
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name.rfind("label:cup:goal", 0) != 0) {
				continue;
			}
			for (const lab::Goal &g : ui->lab().view().goals) {
				if (e.label.find(g.label) != std::string::npos || e.value.find(g.label) != std::string::npos) {
					goals.push_back({ e.y, g.id });
				}
			}
		}
		std::sort(goals.begin(), goals.end());
		std::vector<std::string> down, listed;
		for (const auto &[y, id] : goals) {
			down.push_back(id);
		}
		for (const lab::Goal &g : ui->lab().view().goals) {
			listed.push_back(g.id);
		}
		CHECK(listed.size() == 3);
		CHECK(down == listed);
	};
	frames(40);
	read_down("as it opens");
	ui->whole_view();
	frames(60);
	read_down("whole view");
}
