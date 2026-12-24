// The lab's spirit lamp beside a measured one (docs/TDD_1096_SPIRIT_HEAT_BY_ITS_PLUME.md): 100 g of water over it, its
// temperature, the fuel burnt and the heats of its flame, printed. Nothing of the lab is changed by this.
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <string>

namespace {

std::string heating_bench(const std::string &glassware, int ml, int wall_g) {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},
		"items": [
			{"id": "lamp", "kind": "spirit_burner", "fuel_g": 30, "at": [10, 12]},
			{"id": "flask", "kind": "vessel", "glassware": ")" + glassware + R"(", "volume_ml": )" + std::to_string(ml) +
			R"(, "wall": "glass", "wall_g": )" + std::to_string(wall_g) + R"(, "at": [16, 7], "contents": {"water": {"g": 100}}}
		]})";
}

lab::ItemView of(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &i : l.view().items) {
		if (i.id == id) {
			return i;
		}
	}
	FAIL("no item " << id);
	return lab::ItemView{};
}

double ethanol_g(const lab::Lab &l) {
	double g = 0.0;
	for (const lab::SubstanceView &s : of(l, "lamp").contents) {
		g += s.species == "ethanol" || s.species == "ethanol_vapour" ? s.g : 0.0;
	}
	return g;
}

// eight minutes of the lab's time, its heats taken each second
void heat(const std::string &name, const std::string &text, double wick) {
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(R"({"do": "heat", "burner": "lamp", "vessel": "flask"})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "light", "burner": "lamp"})", why), why);
	if (wick > 0.0) {
		REQUIRE_MESSAGE(l->command(R"({"do": "valve", "burner": "lamp", "to": 1})", why), why);
	}
	const double cold = of(*l, "flask").celsius, fuel = ethanol_g(*l);
	double released = 0.0, vessel = 0.0, plume = 0.0;
	double next = 20.0;
	for (int s = 1; s <= 480; ++s) {
		REQUIRE_MESSAGE(l->advance(60, why), why);
		const lab::ItemView lamp = of(*l, "lamp"), flask = of(*l, "flask");
		released += lamp.released_w, vessel += lamp.vessel_w, plume += lamp.plume_w;
		const bool reached = next <= 60.0 && flask.celsius - cold >= next;
		if (reached || s % 30 == 0) {
			MESSAGE(name << std::string(reached ? " REACHED" : "") << " t " << s << " s: water " << flask.celsius << " C (+" << flask.celsius - cold << " K), burnt "
					<< fuel - ethanol_g(*l) << " g; mean W released " << released / s << ", to the vessel " << vessel / s << ", plume " << plume / s);
		}
		next += reached ? 20.0 : 0.0;
	}
	CHECK(of(*l, "flask").celsius > cold);
}

} // namespace

TEST_CASE("spirit burner: 100 g of water over it, its temperature, fuel and heats printed beside a measured lamp's (Stage 1096)") {
	const std::string flask = heating_bench("conical_flask", 250, 110);
	heat("flask, wick as made", flask, 0.0);
	heat("flask, wick up", flask, 1.0);
	heat("beaker, wick up", heating_bench("beaker", 250, 100), 1.0);
}
