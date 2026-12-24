// A thin sediment covers by its depth (Stage 891, GAME_SPEC §11, docs/TDD_891_THIN_SEDIMENT.md): an opaque sediment
// lying level over its floor covers the share of it its grains' shadows do, not all of it from its first grain.
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <fstream>
#include <sstream>
#include <memory>
#include <string>
#include <vector>

namespace {

std::string read_bench(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	std::stringstream s;
	s << in.rdbuf();
	return s.str();
}

std::string bench(const std::string &contents) {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "celsius": 20, "at": [12, 7], "contents": )" +
		contents + "}]}";
}

struct Floor {
	double flag = 0.0; // the beaker's lie 19
};

// the beaker's sediment's flag (lie 19) as its scene has it
Floor floor_of(const std::string &contents) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench(contents), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	const lab::OpticsScene &scene = ui->optics();
	const int body = lab::optics_body(scene, "beaker");
	REQUIRE(body >= 0);
	namespace L = lab::optics_layout;
	Floor out;
	out.flag = scene.lies[static_cast<size_t>(body) * L::SHAPE_BLOCK * 4 + 19];
	return out;
}

} // namespace

TEST_CASE("thin sediment: a precipitate's first grains cover a share of its floor by their depth, a thick one all of it as before (Stage 891)") {
	// barium sulfate of 1 um grains (430 billion a gram) in 100 g of water: 1 g lies some 250 um deep over the beaker's floor,
	// hundreds of grains, its floor covered whole (e^-16 and past); a hundredth of that, some 2.5 um (phi 1.5/D h 1.9)
	const Floor full = floor_of(R"({"barium_sulfate": {"g": 1, "particles": 430000000000}, "water": {"g": 100}})");
	const Floor film = floor_of(R"({"barium_sulfate": {"g": 0.01, "particles": 4300000000}, "water": {"g": 100}})");
	const Floor clear = floor_of(R"({"water": {"g": 100}})");
	const double open = (film.flag - 1.0) / 0.49;
	MESSAGE("flags: thick " << full.flag << ", thin " << film.flag << " (its floor " << 100.0 * (1.0 - open) << " % covered), none " << clear.flag);
	CHECK(full.flag == 1.0); // (as before, bit for bit)
	CHECK(film.flag > 1.0);
	CHECK(film.flag < 1.49);
	// 1 - e^-(phi 1.5/D h): phi 0.5, D 1 um, h 0.01 g / 4.5 g/cm^3 / 0.5 over the floor: 85 % covered, a scatter
	CHECK(open > 0.05);
	CHECK(open < 0.95);
	CHECK(clear.flag == 0.0);
}

TEST_CASE("thin sediment: salt tipped onto crushed ice leaves the ice a bed seen through, salt's grains its share of opaque ones (Stage 891)") {
	// freezing_point's salt (no index known) tipped onto its ice bath: the bath's bed stayed seen through until its first
	// grain of salt, then all of it a white sediment at once (freezing_point 3, freezing_ideal 2)
	namespace L = lab::optics_layout;
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read_bench("data/benches/freezing_point.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto flag = [&]() {
		const lab::OpticsScene &scene = ui->optics();
		const int b = lab::optics_body(scene, "bath");
		REQUIRE(b >= 0);
		return scene.lies[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4 + 19];
	};
	for (int k = 0; k < 30; ++k) {
		ui->frame(1.0 / 60.0);
	}
	REQUIRE(flag() == 0.0); // (its ice a bed seen through)
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "tip", "from": "salt", "to": "bath", "species": "sodium_chloride", "all": true})", why), why);
	int opaque = 0;
	for (int k = 0; k < 40; ++k) {
		ui->frame(1.0 / 60.0);
		opaque += flag() > 0.5 ? 1 : 0;
	}
	CHECK(opaque == 0);
}
