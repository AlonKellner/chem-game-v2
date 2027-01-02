// (Stage 1978, docs/TDD_1978_POINTED_ONCE.md) what a frame costs while the keys are on a vessel
#include "lab/ui.hpp"
#include <cstdint>
#include <memory>
#include <string>

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

namespace {

// how often a place's name is sought in 30 frames at rest, the keys on the square of the first of COUNT beakers
int64_t sought(int count) {
	nlohmann::json items = nlohmann::json::array();
	for (int k = 0; k < count; ++k) {
		items.push_back({ { "id", "b" + std::to_string(k) }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 100 },
				{ "at", { 2 + 6 * (k % 8), 3 + 14 * (k / 8) } }, { "contents", { { "water", { { "g", 100.0 } } } } } });
	}
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(nlohmann::json{ { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 25 } } }, { "items", items } }.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE(ui->lab().view().items.size() >= static_cast<size_t>(count));
	const auto frames = [&](int n) {
		for (int f = 0; f < n; ++f) {
			ui->frame(1.0 / 60.0);
			ui->draw();
		}
	};
	frames(5);
	const lab::LabView v = ui->lab().view();
	ui->focus("square:" + std::to_string(v.items[0].col) + "," + std::to_string(v.items[0].row));
	frames(60);
	CHECK_MESSAGE(ui->focus_means() == "item:b0", ui->focus_means());
	const int64_t before = ui->names_sought();
	frames(30);
	return ui->names_sought() - before;
}

} // namespace

TEST_CASE("keys cost: with the keys on a vessel, a frame seeks no more names on a bench of sixteen vessels than on a bench of one (Stage 1978)") {
	const int64_t one = sought(1), sixteen = sought(16);
	MESSAGE("names sought in 30 frames: " << one << " with one vessel, " << sixteen << " with sixteen");
	CHECK(sixteen <= one);
}
