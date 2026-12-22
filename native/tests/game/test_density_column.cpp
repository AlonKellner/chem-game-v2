// A density column (Stage 485, T-SEP-11; docs/TDD_485_FLOATING_AND_BANDING.md): four tinted salt solutions poured
// densest first into a measuring cylinder, then plastic beads dropped in, each resting on the first liquid denser than
// it, read by its mark on the cylinder's scale.
#include <doctest/doctest.h>

#include <fstream>
#include <algorithm>
#include <cmath>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

namespace {

using nlohmann::json;

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}
void ok(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return {};
}
// where a solid rests in the cylinder, the truth (-1: none there)
double rests(const lab::ItemView &v, const std::string &species) {
	for (const lab::SubstanceView &s : v.contents) {
		if (s.species == species && !s.wall) {
			return s.rests_ml;
		}
	}
	return -1.0;
}

} // namespace

TEST_CASE("density column: four salt solutions poured gently, densest first, stand in four layers, and each kind of bead rests on the first liquid denser than it (Stage 485)") {
	std::string why;
	auto l = lab::Lab::open(read("data/benches/density_column.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	for (const std::string from : { "salt_26", "salt_20", "salt_10", "water" }) {
		ok(*l, json{ { "do", "pour" }, { "from", from }, { "to", "cylinder" }, { "all", true }, { "gentle", true } });
		ok(*l, json{ { "do", "wait" }, { "seconds", 5 } });
	}
	// (each 20 mL, laid on the last: their salt from the top down 0, 10, 20 and 26 %, an interface's few millimetres
	// graded between)
	const lab::ItemView poured = item(*l, "cylinder");
	REQUIRE(poured.layers.size() >= 4);
	double was = -1.0;
	for (const lab::LayerView &y : poured.layers) {
		double salt = 0.0, water = 0.0;
		for (const lab::SubstanceView &s : y.contents) {
			salt += s.species == "sodium_ion" ? s.g * 58.44 / 22.99 : 0.0;
			water += s.species == "water" ? s.g : 0.0;
		}
		const double share = salt / (salt + water);
		CHECK(share >= was - 1e-6); // (none lighter under one denser)
		was = share;
	}
	CHECK(was > 0.25);
	for (const std::string from : { "pp", "hdpe", "ps", "nylon", "pmma", "pet" }) {
		ok(*l, json{ { "do", "tip" }, { "from", from }, { "to", "cylinder" }, { "all", true } });
		ok(*l, json{ { "do", "wait" }, { "seconds", 5 } });
	}
	ok(*l, json{ { "do", "wait" }, { "seconds", 60 } });
	const lab::ItemView c = item(*l, "cylinder");
	for (const lab::SubstanceView &s : c.contents) {
		if (s.phase == 's' && !s.wall) {
			MESSAGE(s.species << ": rests at " << s.rests_ml << " mL, read " << s.read_rests_ml.value_or(-1.0) << " mL");
		}
	}
	// polypropylene (0.905) and polyethylene (0.95) float on the water; polystyrene (1.05) rests on the 10 % salt
	// (1.071), nylon (1.14) on the 20 % (1.148), PMMA (1.19) on the 26 % (1.197); PET (1.39) on the floor
	CHECK(rests(c, "polypropylene") == doctest::Approx(c.condensed_ml).epsilon(0.01));
	CHECK(rests(c, "polyethylene") == doctest::Approx(c.condensed_ml).epsilon(0.01));
	CHECK(rests(c, "polystyrene") == doctest::Approx(62.6).epsilon(0.03));
	CHECK(rests(c, "nylon_66") == doctest::Approx(41.7).epsilon(0.03));
	CHECK(rests(c, "pmma") == doctest::Approx(20.9).epsilon(0.03));
	CHECK(rests(c, "pet") == 0.0);
	// (the picture's: four slabs, from the lowest: PMMA, nylon, polystyrene, the two that float; PET alone on the floor)
	REQUIRE(c.slabs.size() == 4);
	const char *const on[] = { "pmma", "nylon_66", "polystyrene" };
	for (size_t k = 0; k < 3; ++k) {
		REQUIRE(c.slabs[k].solids.size() == 1);
		CHECK(c.slabs[k].solids[0].first == on[k]);
		CHECK(c.slabs[k].from_ml == doctest::Approx(rests(c, on[k])).epsilon(1e-6));
		CHECK(c.slabs[k].to_ml < c.slabs[k + 1].from_ml);
	}
	CHECK(c.slabs[3].solids.size() == 2);
	// (Stage 645) the two that float stand about their waterline, part of them over their liquid's surface
	CHECK(c.over_ml > 0.0);
	CHECK(c.slabs[3].from_ml < c.condensed_ml - c.over_ml);
	CHECK(c.slabs[3].to_ml > c.condensed_ml - c.over_ml);
	REQUIRE(c.strata.size() == 1);
	CHECK(c.strata[0].solids[0].first == "pet");
}

TEST_CASE("density column: the solutions poured at once, not laid gently, mix as they land, and the beads sort only into what floats on the mixture and what sinks in it (Stage 485)") {
	std::string why;
	auto l = lab::Lab::open(read("data/benches/density_column.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	for (const std::string from : { "salt_26", "salt_20", "salt_10", "water" }) {
		ok(*l, json{ { "do", "pour" }, { "from", from }, { "to", "cylinder" }, { "all", true } });
		ok(*l, json{ { "do", "wait" }, { "seconds", 5 } });
	}
	for (const std::string from : { "ps", "nylon" }) {
		ok(*l, json{ { "do", "tip" }, { "from", from }, { "to", "cylinder" }, { "all", true } });
	}
	ok(*l, json{ { "do", "wait" }, { "seconds", 10 } });
	const lab::ItemView c = item(*l, "cylinder");
	MESSAGE("mixed: polystyrene at " << rests(c, "polystyrene") << " mL, nylon at " << rests(c, "nylon_66") << " mL of " << c.condensed_ml);
	// (the mixture some 1.10 g/cm3: polystyrene floats on it, nylon sinks through it)
	CHECK(rests(c, "polystyrene") == doctest::Approx(c.condensed_ml).epsilon(0.01));
	CHECK(rests(c, "nylon_66") == 0.0);
}

// (the user's look, 2026-12-15: a strip of each liquid's colour on the far side of the beads, the bands' tops found from
// their liquids' volume alone)
TEST_CASE("density column: the picture's boundaries stand where the liquids' are, each bed of beads drawn on one: the liquid under it one colour, over it another's (Stage 485)") {
	std::string why;
	auto ui = lab::Ui::open(read("data/benches/density_column.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	namespace L = lab::optics_layout;
	// a layer's salt, g/mL, the k-th from the floor
	const auto salt = [](const lab::ItemView &v, size_t from_floor) {
		const lab::LayerView &y = v.layers[v.layers.size() - 1 - from_floor];
		double na = 0.0;
		for (const lab::SubstanceView &s : y.contents) {
			na += s.species == "sodium_ion" ? s.g : 0.0;
		}
		return na / y.liquid_ml;
	};
	// each of the cylinder's bands as drawn, from its floor: its top, cm, with what the lab has under that top, mL, and its
	// highest layer (Stage 537: layers alike to the bit are one band: as many pairs of neighbours as there are layers more
	// than bands, those whose salt is nearest)
	std::vector<size_t> highest;
	const auto bands = [&](lab::OpticsScene &scene, int &body) {
		for (int k = 0; k < 20; ++k) { // (the screen on for the 0.3 s a layer it had not shown takes to come in, Stage 666)
			ui->frame(1.0 / 60.0);
		}
		scene = ui->optics();
		body = lab::optics_body(scene, "cylinder");
		REQUIRE(body >= 0);
		const int set = static_cast<int>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::SET) * 4]);
		const float *row = &scene.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::BANDS_ROW) * L::ROW)];
		const lab::ItemView v = item(ui->lab(), "cylinder");
		const size_t count = static_cast<size_t>(row[0]);
		REQUIRE(count <= v.layers.size());
		std::vector<std::pair<double, double>> out;
		double ml = v.sediment_ml();
		highest.clear();
		std::vector<std::pair<double, size_t>> apart; // each layer's salt from that of the one over it
		for (size_t k = 0; k + 1 < v.layers.size(); ++k) {
			apart.emplace_back(std::fabs(salt(v, k) - salt(v, k + 1)), k);
		}
		std::sort(apart.begin(), apart.end());
		std::vector<bool> runs_on(v.layers.size(), false);
		for (size_t k = 0; k < v.layers.size() - count; ++k) {
			CHECK(apart[k].first < 1e-3); // (of one liquid)
			runs_on[apart[k].second] = true;
		}
		size_t next = 0;
		for (size_t k = 0; k < count; ++k) {
			do {
				const lab::LayerView &y = v.layers[v.layers.size() - 1 - next++];
				ml += y.solution_ml() + y.off_ml;
			} while (runs_on[next - 1]);
			highest.push_back(next - 1);
			out.emplace_back(row[3 + L::BAND_STRIDE * static_cast<int>(k)], ml);
		}
		CHECK(ml == doctest::Approx(v.condensed_ml).epsilon(1e-6)); // (its layers are all it holds)
		return out;
	};
	for (const std::string from : { "salt_26", "salt_20", "salt_10", "water" }) {
		ok(ui->lab(), json{ { "do", "pour" }, { "from", from }, { "to", "cylinder" }, { "all", true }, { "gentle", true } });
		ok(ui->lab(), json{ { "do", "wait" }, { "seconds", 5 } });
	}
	lab::OpticsScene scene;
	int body = -1;
	const lab::ItemView poured = item(ui->lab(), "cylinder");
	const lab::glass::Vessel *g = lab::glass::find(poured.glassware, poured.nominal_ml);
	REQUIRE(g != nullptr);
	const std::vector<std::pair<double, double>> plain = bands(scene, body);
	// (no beads: each boundary at its liquids' mark on the scale, its curve the surface's own: a glass's edge stands higher)
	const double curve = scene.lies[static_cast<size_t>(body) * L::SHAPE_BLOCK * 4 + 15] - g->level(poured.condensed_ml);
	for (size_t k = 0; k + 1 < plain.size(); ++k) {
		CHECK(std::fabs(plain[k].first - curve - g->level(plain[k].second)) < 0.01);
	}
	for (const std::string from : { "pp", "hdpe", "ps", "nylon", "pmma", "pet" }) {
		ok(ui->lab(), json{ { "do", "tip" }, { "from", from }, { "to", "cylinder" }, { "all", true } });
		ok(ui->lab(), json{ { "do", "wait" }, { "seconds", 5 } });
	}
	ok(ui->lab(), R"({"do": "wait", "seconds": 60})"_json);
	const std::vector<std::pair<double, double>> laid = bands(scene, body);
	const lab::ItemView v = item(ui->lab(), "cylinder");
	REQUIRE(v.slabs.size() == 4);
	const double *lie = &scene.lies[static_cast<size_t>(body) * L::SHAPE_BLOCK * 4];
	for (size_t k = 0; k < 3; ++k) {
		const double foot = lie[L::SLABS_LIE + 2 * static_cast<int>(k)];
		size_t at = 0;
		for (size_t j = 1; j < laid.size(); ++j) {
			at = std::fabs(laid[j].first - foot) < std::fabs(laid[at].first - foot) ? j : at;
		}
		MESSAGE(v.slabs[k].solids[0].first << ": its foot drawn at " << foot << " cm, the nearest boundary at " << laid[at].first);
		CHECK(std::fabs(laid[at].first - foot) < 0.01);
		// (and it is the boundary of two liquids: their salt)
		REQUIRE(at + 1 < laid.size());
		CHECK(salt(v, highest[at]) > 1.2 * salt(v, highest[at] + 1));
	}
}
