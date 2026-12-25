// The room's vent (GAME_SPEC §13.25, Stage 1280, docs/TDD_1280_WHAT_TAKES_THE_AIR.md): the room changes its air at
// OSHA's own rate, so what is breathed into it goes out of the building instead of standing in it for ever.
#include "lab/hood.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

// a bench whose air already holds ammonia, and nothing that makes more of it: what the vent alone does
std::string fouled(double ammonia_ppm, double changes_per_h = -1.0) {
	const std::string vent = changes_per_h < 0.0 ? "" : ", \"air_changes_per_h\": " + std::to_string(changes_per_h);
	return R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000, "air": {"ammonia": )" +
			std::to_string(ammonia_ppm * 1e-6 * 1000.0) + "}" + vent + R"(}, "items": [
		{"id": "cup", "at": [8, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80,
			"contents": {"water": {"g": 100}}}]})";
}

std::unique_ptr<lab::Lab> open(const std::string &bench) {
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void run(lab::Lab &l, double seconds) {
	std::string why;
	REQUIRE_MESSAGE(l.advance(static_cast<int64_t>(60 * seconds), why), why);
}

// a gas's share of the room's air, ppm by volume
double ppm_of(const lab::Lab &l, const std::string &gas) {
	double whole = 0.0, there = 0.0;
	for (const auto &[id, mol] : l.view().air_mol) {
		whole += mol;
		if (id == gas) {
			there = mol;
		}
	}
	return whole > 0.0 ? 1e6 * there / whole : 0.0;
}

} // namespace

TEST_CASE("the room's air: what is in it leaves at the rate OSHA gives, a sixth of it a tenth of an hour (Stage 1280)") {
	// (C.4(f): "Rate: 4-12 room air changes/hour is normally adequate"; a well mixed room's contaminant falls as
	// exp(-rate * t), so at six changes an hour a tenth of an hour leaves 1/e of what stood there)
	auto l = open(fouled(20.0));
	const double began = ppm_of(*l, "ammonia");
	CHECK(began == doctest::Approx(20.0).epsilon(0.02));

	const double constant_s = 3600.0 / lab::hood::room().changes_per_h;
	run(*l, constant_s);
	const double after = ppm_of(*l, "ammonia");
	CHECK(after == doctest::Approx(began / std::exp(1.0)).epsilon(0.1));

	run(*l, 4.0 * constant_s);
	CHECK(ppm_of(*l, "ammonia") < 0.05 * began); // (five time constants: under a twentieth of it)
}

TEST_CASE("the room's air: the bar fills again as the air is changed, having fallen (Stage 1280)") {
	// (15 ppm, under ammonia's long-term limit of 25: the bar is down but not empty. At 60 ppm it would read 0, the
	// limit being passed twice over, and a bar on its floor says nothing about filling again)
	auto l = open(fouled(15.0));
	run(*l, 1.0);
	const double fell = l->view().room_air;
	CHECK(fell < 0.9);
	CHECK(fell > 0.0);

	run(*l, 3600.0); // (an hour: six changes of the room's whole air)
	CHECK(l->view().room_air > fell);
	// (not quite 1: what went out is outside, and the outdoors is a hundred rooms, so the room settles at a hundred and
	// first of what it held -- a building's own re-entrainment. A thousand rooms would leave less, but the outdoors'
	// own energy in quanta of a nanojoule would then stand within an order of int64's end, which is no place to be)
	CHECK(l->view().room_air > 0.95);
}

TEST_CASE("the room's air: a bench may seal its room, and then nothing leaves (Stage 1280)") {
	auto l = open(fouled(20.0, 0.0));
	const double began = ppm_of(*l, "ammonia");
	run(*l, 3600.0);
	CHECK(ppm_of(*l, "ammonia") == doctest::Approx(began).epsilon(0.02));
}

TEST_CASE("the room's air: a bench's own rate is held to OSHA's range (Stage 1280)") {
	std::string why;
	CHECK(lab::Lab::open(fouled(20.0, 40.0), why) == nullptr);
	CHECK(why.find("air_changes_per_h") != std::string::npos);
	// (nought is no rate but a sealed room, and stands)
	CHECK(lab::Lab::open(fouled(20.0, 0.0), why) != nullptr);
	CHECK(lab::Lab::open(fouled(20.0, lab::hood::room().most), why) != nullptr);
}

TEST_CASE("the room's air: what leaves the room is outside it, not gone (Stage 1280)") {
	// (conservation, C1: the vent moves ammonia, it does not destroy it; the lab's own air and the outdoors together
	// hold what the bench began with)
	auto l = open(fouled(20.0));
	const auto whole_mol = [&](const lab::Lab &lab) {
		double sum = 0.0;
		for (const auto &[id, mol] : lab.view().air_mol) {
			if (id == "ammonia") {
				sum += mol;
			}
		}
		for (const auto &[id, mol] : lab.view().outdoors_mol) {
			if (id == "ammonia") {
				sum += mol;
			}
		}
		return sum;
	};
	const double began = whole_mol(*l);
	CHECK(began > 0.0);
	run(*l, 1800.0);
	CHECK(whole_mol(*l) == doctest::Approx(began).epsilon(0.001));
	CHECK(ppm_of(*l, "ammonia") < 5.0); // (it did leave the room)
}

TEST_CASE("the room's air: a sealed room is still sealed when its lab is opened again (Stage 1280)") {
	// (the save keeps a bench's own rate: a room that kept what it gave off would otherwise open changing its air six
	// times an hour, and an experiment built on keeping it would quietly stop)
	auto l = open(fouled(20.0, 0.0));
	run(*l, 60.0);
	const std::string saved = l->save();
	REQUIRE(!saved.empty());
	std::string why;
	auto again = lab::Lab::load(saved, why); // a save is loaded, not opened: open takes a bench
	REQUIRE_MESSAGE(again != nullptr, why);
	const double held = ppm_of(*again, "ammonia");
	run(*again, 3600.0);
	CHECK(ppm_of(*again, "ammonia") == doctest::Approx(held).epsilon(0.02));
}

TEST_CASE("the room's air: a room at OSHA's own rate still changes its air when its lab is opened again (Stage 1280)") {
	// The save writes a bench's rate only where it differs from the room's own, so the field is absent from every
	// ordinary save; what is absent must mean the room's own rate and not nothing. It meant nothing once: a loaded lab
	// stopped ventilating, and because a pace point and a saved game are both a saved lab, a resumed play drifted from
	// the play it resumed. The two labs are held digest for digest, which is what caught it (GAME_SPEC §18: D2).
	auto l = open(fouled(20.0));
	run(*l, 60.0);
	const std::string saved = l->save();
	REQUIRE(!saved.empty());
	std::string why;
	auto again = lab::Lab::load(saved, why); // a save is loaded, not opened: open takes a bench
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	const double was = ppm_of(*again, "ammonia");
	run(*l, 600.0);
	run(*again, 600.0);
	CHECK(again->digest() == l->digest());
	// a tenth of an hour at six changes an hour: a sixth of a change, and the air is on its way out of both
	CHECK(ppm_of(*again, "ammonia") < 0.95 * was);
	CHECK(ppm_of(*again, "ammonia") == doctest::Approx(ppm_of(*l, "ammonia")).epsilon(1e-9));
}

TEST_CASE("the room's air: a supply taken out of the cabinet brings no second outside with it (Stage 1280)") {
	// Taking a supply out copies the cells of a template lab built from the supply's own bench, all but the ones the
	// two labs share: the room, its air and the mains. The outside of the building was not among them, so every item
	// taken out of the cabinet arrived with a stray cell named "<item>.outdoors", a thermal edge from it to the room
	// and a gas path from the room's air to it. Stage 42's viewer test found it as a world that a viewer changed;
	// this one names it.
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/lab.json");
	REQUIRE(static_cast<bool>(in));
	std::ostringstream text;
	text << in.rdbuf();
	auto l = open(text.str());
	const auto outsides = [](const lab::Lab &lab) {
		const std::string save = lab.save();
		size_t found = 0;
		for (size_t at = save.find("\"outdoors\""); at != std::string::npos; at = save.find("\"outdoors\"", at + 1)) {
			++found; // the cell's own name, and the lab's reference to it
		}
		return found;
	};
	const size_t before = outsides(*l);
	std::string why;
	REQUIRE_MESSAGE(l->command(R"({"do":"place","item":"flask","at":[8,4]})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do":"place","item":"burner","at":[8,11]})", why), why);
	CHECK(outsides(*l) == before);
	CHECK(l->save().find(".outdoors") == std::string::npos);
}

TEST_CASE("the vent: a save from before this stage opens, can be looked at and can be stepped (Stage 1280)") {
	// Watch's finding on 061ef2755, and the case that would have caught it. The gate's lab_tests.layers_boil_line.2
	// crashed with SIGSEGV where it opens the user's own two-layer save: a save from before this stage carries no
	// `outdoors` and no `vent` field, so both ids stay at CellId's own -1, and Lab::view() handed that -1 to
	// snapshot_cell, which indexes its vector with no check and read off the front of it. Undefined, so it returned
	// rubbish on a Mac and faulted on a Linux runner -- which is why eight of this file's cases, all of them saving and
	// loading a lab THIS stage made, could not have found it: both fields are in a file that 1280 wrote.
	// What matters here is not the vent's rate but that an old save opens, shows itself and runs at all.
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/native/tests/data/two_layers_boil_hard_line.json");
	REQUIRE(static_cast<bool>(in));
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	const std::unique_ptr<lab::Ui> ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);

	// looked at: this is the call that crashed, and `outdoors_mol` is simply empty where there is no outdoors
	const lab::LabView view = ui->lab().view();
	CHECK(view.outdoors_mol.empty());
	CHECK_FALSE(view.air_mol.empty()); // (the room's own air is there, as it always was)

	// and stepped: a minute of it, looked at every second, which is what a player would do with it
	for (int f = 1; f <= 60 * 60; ++f) {
		ui->frame(1.0 / 60.0);
		if (f % 60 == 0) {
			const lab::LabView each = ui->lab().view();
			REQUIRE(each.outdoors_mol.empty());
			REQUIRE_FALSE(each.air_mol.empty());
		}
	}
}
