// Stage 278 (GAME_SPEC §13.18, its third part; §18 D30): every drag a twin, every control a key, targets of 24 pixels
#include "lab/a11y.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace {

// every bench the game ships
std::vector<std::string> benches() {
	std::vector<std::string> out;
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/benches")) {
		if (f.path().extension() == ".json") {
			out.push_back("data/benches/" + f.path().filename().string());
		}
	}
	std::sort(out.begin(), out.end());
	return out;
}

// D30's targets: about every target's centre, a press anywhere in the 24-pixel square takes it, or something whose
// centre is nearer the press; each fault named once
std::string target_faults(const lab::Ui &ui, float least) {
	const std::vector<lab::Ui::PressTarget> targets = ui.press_targets();
	std::map<std::string, const lab::Ui::PressTarget *> by_name;
	for (const lab::Ui::PressTarget &t : targets) {
		by_name[t.name] = &t;
	}
	std::string out;
	for (const lab::Ui::PressTarget &t : targets) {
		for (const float dx : { -11.5f, -6.0f, 0.0f, 6.0f, 11.5f }) {
			bool fault = false;
			for (const float dy : { -11.5f, -6.0f, 0.0f, 6.0f, 11.5f }) {
				const float x = t.x + dx, y = t.y + dy;
				const std::string took = ui.press_takes(x, y, least);
				if (took == t.name) {
					continue;
				}
				const auto other = by_name.find(took);
				const float mine = dx * dx + dy * dy;
				if (other != by_name.end()) {
					const float ox = other->second->x - x, oy = other->second->y - y;
					if (ox * ox + oy * oy <= mine) {
						continue; // (a nearer centre's)
					}
				}
				out += t.name + " at (" + std::to_string(static_cast<int>(dx)) + ", " + std::to_string(static_cast<int>(dy)) + "): " + (took.empty() ? std::string("nothing") : took) + "; ";
				fault = true;
				break;
			}
			if (fault) {
				break;
			}
		}
	}
	return out;
}

} // namespace

TEST_CASE("a11y twins: D30: on every bench, a press anywhere in the 24-pixel square about an item's or a handle's centre takes it, or something whose centre is nearer; its self-test: areas left at 12 pixels are found (Stage 278)") {
	int targets = 0;
	for (const std::string &bench : benches()) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read(bench), why);
		const std::string opened = bench + ": " + why;
		REQUIRE_MESSAGE(ui != nullptr, opened);
		ui->frame(1.0 / 60.0);
		targets += static_cast<int>(ui->press_targets().size());
		const std::string faults = target_faults(*ui, 24.0f);
		const std::string said = bench + ": " + faults;
		CHECK_MESSAGE(faults.empty(), said);
	}
	CHECK(targets > 300);
	// the self-test: a bench of parts and their ports with every area at 12 pixels
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/battery.json"), why);
	REQUIRE(ui != nullptr);
	ui->frame(1.0 / 60.0);
	CHECK(!target_faults(*ui, 12.0f).empty());
}
