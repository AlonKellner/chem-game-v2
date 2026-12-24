// The screen's side of the item kinds written as components (GAME_SPEC §13; Stage 183, docs/TDD_183_SCREEN_KINDS.md): every
// kind's lab entry has its screen entry and the other way round, and the jacks the screen draws on a kind are its lab
// entry's ports, by name (a lead's terminal is "<id>.<port>": a jack drawn that the lab does not know, or a port with no
// jack to press, would be a lead the player cannot make)
#include "../../game/src/ui_kinds.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <set>
#include <string>

TEST_CASE("Every kind written as components has its screen entry, its jacks its lab entry's ports (Stage 183)") {
	std::set<std::string> lab_names, ui_names;
	for (const lab::KindDef &k : lab::kind_defs()) {
		lab_names.insert(k.name);
	}
	for (const lab::UiKind &k : lab::ui_kinds()) {
		ui_names.insert(k.name);
	}
	// (Stage 185) the instruments' screen entries too
	CHECK(lab_names == ui_names);
	CHECK(lab_names == std::set<std::string>{ "viewer", "thermal", "balance", "spectrophotometer", "electrode", "multimeter", "supply", "led", "resistor", "rack", "centrifuge", "refractometer", "density_meter", "ultracentrifuge", "analytical_ultracentrifuge", "black_card", "water_tap" }); // (Stage 423: a rack; Stage 468: a centrifuge; Stage 474: a refractometer, a density meter; Stage 508: an ultracentrifuge; Stage 1164: a water tap)
	for (const lab::UiKind &k : lab::ui_kinds()) {
		CAPTURE(k.name);
		const lab::KindDef *def = lab::kind_def(k.name);
		REQUIRE(def != nullptr);
		std::set<std::string> ports(def->ports.begin(), def->ports.end()), jacks;
		size_t drawn = 0;
		for (const lab::Jack &j : lab::jacks_of(k.name, lab::Rect{ 0, 0, 100, 100 })) {
			jacks.insert(j.name);
			++drawn;
		}
		CHECK(jacks == ports);
		CHECK(drawn == jacks.size()); // (no jack drawn twice)
		CHECK((k.jacks == nullptr) == def->ports.empty());
		CHECK(k.w > 0.0f);
		CHECK(k.h > 0.0f);
		CHECK(k.body != nullptr);
		CHECK(k.readout != nullptr);
	}
	// the electrode: a rod, no jacks (a lead clips onto its top, by its own id)
	CHECK(lab::rod_kind("electrode"));
	CHECK_FALSE(lab::rod_kind("multimeter"));
	CHECK(lab::jacks_of("electrode", lab::Rect{ 0, 0, 7, 141 }).empty());
	CHECK(lab::settable_kind("supply"));
	CHECK_FALSE(lab::settable_kind("multimeter"));
	CHECK(lab::ui_kind("vessel") == nullptr);
}

TEST_CASE("An instrument's screen entry asks its lab entry where that says it: what stands on it, its commands (Stage 185)") {
	for (const lab::UiKind &k : lab::ui_kinds()) {
		CAPTURE(k.name);
		const lab::KindDef *def = lab::kind_def(k.name);
		REQUIRE(def != nullptr);
		// a stand where the lab's entry says a vessel stands on it, and its commands the lab entry's
		CHECK((k.stand != nullptr) == def->under);
		if (k.stand != nullptr) {
			CHECK(lab::kind_taking(k.stand->on) == def);
			CHECK(lab::kind_taking(k.stand->off) == def);
			CHECK(lab::stand_kind(k.name) == &k);
		}
		// a record button's reading is one its lab entry reads
		if (k.record != nullptr) {
			CHECK(std::find_if(def->reads.begin(), def->reads.end(), [&](const char *r) { return std::string(r) == k.record; }) != def->reads.end());
		}
	}
	// the gestures' kinds, by their lab entries' commands
	CHECK(lab::kind_takes("viewer", "probe"));
	CHECK(lab::kind_takes("thermal", "frame"));
	CHECK(lab::kind_takes("balance", "tare"));
	CHECK(lab::kind_takes("spectrophotometer", "blank"));
	CHECK_FALSE(lab::kind_takes("balance", "probe"));
	CHECK_FALSE(lab::kind_takes("vessel", "probe"));
	CHECK(lab::slider_kind("spectrophotometer") != nullptr);
	CHECK(lab::slider_kind("balance") == nullptr);
	CHECK(lab::ui_kind("balance")->stand->any);
	CHECK_FALSE(lab::ui_kind("spectrophotometer")->stand->any);
	CHECK(lab::ui_kind("viewer")->screen != nullptr);
	CHECK(lab::ui_kind("thermal")->screen != nullptr);
	CHECK(lab::bare_kind("viewer"));
	CHECK_FALSE(lab::bare_kind("balance"));
}
