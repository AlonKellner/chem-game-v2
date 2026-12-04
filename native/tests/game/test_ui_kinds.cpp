// The screen's side of the item kinds written as components (GAME_SPEC §13; Stage 183, docs/TDD_183_SCREEN_KINDS.md): every
// kind's lab entry has its screen entry and the other way round, and the jacks the screen draws on a kind are its lab
// entry's ports, by name (a lead's terminal is "<id>.<port>": a jack drawn that the lab does not know, or a port with no
// jack to press, would be a lead the player cannot make)
#include "../../game/src/ui_kinds.hpp"

#include <doctest/doctest.h>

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
	// (Stage 184) the instruments' lab entries come before their screen's (Stage 185)
	for (const char *later : { "viewer", "thermal", "balance", "spectrophotometer" }) {
		CHECK(lab_names.erase(later) == 1);
	}
	CHECK(lab_names == ui_names);
	CHECK(lab_names == std::set<std::string>{ "electrode", "multimeter", "supply", "led", "resistor" });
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
