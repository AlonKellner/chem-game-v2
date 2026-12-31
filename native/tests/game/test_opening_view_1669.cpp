// (Stage 1669, the user, 2026-12-29: "puzzles open with unreasonably far zoomed out scales") the opening view of every shipped puzzle
#include "lab/ui.hpp"
#include "lab/view.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

// every puzzle opens with its vessels all in view, clear of the goal strip, and no wider than the grid (the farthest zoom out)
TEST_CASE("opening view: every shipped puzzle shows its vessels whole, clear of the panels, and no wider than the grid (Stage 1669)") {
	std::vector<std::string> names;
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/puzzles")) {
		if (f.path().extension() == ".json") {
			names.push_back(f.path().filename().string());
		}
	}
	std::sort(names.begin(), names.end());
	int checked = 0;
	for (const std::string &n : names) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/puzzles/" + n), why);
		if (!ui) {
			continue;
		}
		for (int k = 0; k < 60; ++k) {
			ui->frame(1.0 / 60.0);
			ui->draw();
		}
		++checked;
		const lab::LabView lv = ui->lab().view();
		const lab::View v = ui->view();
		const float square = std::min(1120.0f / static_cast<float>(lv.cols), 600.0f / static_cast<float>(lv.rows));
		// what the goal strip covers
		std::vector<std::array<float, 4>> panels;
		for (const auto &g : lv.goals) {
			float gx = 0, gy = 0;
			if (ui->locate("goals:" + g.id, gx, gy)) {
				panels.push_back({ gx - 160.0f, gy - 26.0f, gx + 160.0f, gy + 26.0f });
			}
		}
		for (const auto &i : lv.items) {
			if (i.col < 0 || i.under >= 0) {
				continue;
			}
			float cx = 0, cy = 0;
			if (!ui->locate("item:" + i.id, cx, cy)) {
				continue;
			}
			const bool whole = cx >= 40.0f && cy >= 104.0f && cx <= 1880.0f && cy <= 1040.0f;
			CHECK_MESSAGE(whole, n << ": " << i.id << " is in view at " << cx << "," << cy);
			for (const auto &pn : panels) {
				const bool clear = cx <= pn[0] || cx >= pn[2] || cy <= pn[1] || cy >= pn[3];
				CHECK_MESSAGE(clear, n << ": " << i.id << " is clear of the goal strip");
			}
		}
		const float least = std::min(1920.0f / (static_cast<float>(lv.cols) * square), 1016.0f / std::min(static_cast<float>(lv.rows) * square + 44.0f, 1080.0f - 440.0f));
		CHECK_MESSAGE(v.scale >= least - 1e-3f, n << ": no wider than the grid");
	}
	CHECK(checked > 60);
}
