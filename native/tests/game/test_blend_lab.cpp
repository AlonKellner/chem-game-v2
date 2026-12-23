// Blending in the lab (GAME_SPEC §6 Blending; Stage 697): a layered beaker stirred by its stir bar blends in Grenville's
// time, no faster than the turning's work pays for; the knob M12 off, as fast as the work pays, as before.
#include "lab/lab.hpp"
#include "lab/signals.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

std::unique_ptr<lab::Ui> open(const char *bench) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + bench);
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	auto ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	return ui;
}

void must(lab::Ui &ui, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(ui.lab().command(command, why), command << ": " << why);
}

lab::ItemView item(const lab::Lab &lab, const std::string &id) {
	for (const lab::ItemView &v : lab.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return lab::ItemView{};
}

double seconds(lab::Ui &ui) {
	return static_cast<double>(ui.lab().view().ticks) / lab::TICKS_PER_SECOND;
}

// the liquid layers a vessel shows (one while it is mixed)
int liquid_layers(const lab::ItemView &v) {
	int n = 0;
	for (const lab::LayerView &layer : v.layers) {
		n += layer.liquid_ml > 0.01 ? 1 : 0;
	}
	return v.layers.empty() ? (v.liquid_ml > 0.0 ? 1 : 0) : n;
}

// the layers bench's beaker (green nickel sulfate over blue copper sulfate, 80 g of water each, Stage 47) stirred: the
// seconds of the lab's clock until it is one layer (none in two minutes: -1); `blend` the knob M12
double stirred_to_one(bool blend) {
	auto ui = open("data/benches/layers.json");
	if (!blend) {
		must(*ui, R"({"do": "knob", "id": "mixing.blend", "on": false})");
	}
	REQUIRE(liquid_layers(item(ui->lab(), "beaker")) == 2);
	must(*ui, R"({"do": "stir", "vessel": "beaker", "on": true})");
	const double from = seconds(*ui);
	for (int f = 0; f < 60 * 120; ++f) {
		ui->frame(1.0 / 60.0);
		if (liquid_layers(item(ui->lab(), "beaker")) == 1) {
			return seconds(*ui) - from;
		}
	}
	return -1.0;
}

} // namespace

TEST_CASE("blend lab: a layered beaker stirred by its bar is one in Grenville's time, no sooner than its work alone made it one; the knob M12 off, as soon as the work pays, as before (Stage 697)") {
	const double blended = stirred_to_one(true), worked = stirred_to_one(false);
	MESSAGE("one layer, stirred: " << blended << " s (M12 off: " << worked << " s)");
	REQUIRE(blended > 0.0);
	REQUIRE(worked > 0.0);
	CHECK(blended >= worked);
	CHECK(blended < 60.0);
}
