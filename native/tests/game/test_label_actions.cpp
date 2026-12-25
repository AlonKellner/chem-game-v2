// A focused HUD label's ring of actions (GAME_SPEC §13.10, R-LESSON-2): reached by a press or Tab, its chips by the
// label's type; a solved bench's mystery label says whether its guess was right.
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <map>
#include <string>
#include <vector>

using nlohmann::json;

namespace {

json cup(const std::string &id, int col, json labels = nullptr) {
	json c = { { "id", id }, { "at", { col, 20 } }, { "kind", "vessel" }, { "volume_ml", 50 }, { "wall", "glass" }, { "wall_g", 20 },
		{ "contents", { { "water", { { "g", 20 } } } } } };
	if (!labels.is_null()) {
		c["labels"] = labels;
	}
	return c;
}

json goal(const char *item, int for_s) {
	return { { "id", "g" }, { "name", "keep it wet" }, { "slot", 1 }, { "item", item }, { "for_s", for_s },
		{ "terms", { { { "quantity", { { "what", "water" }, { "measure", "g" } } }, { "compare", "at_least" }, { "value", 1 } } } } };
}

std::string bench(const json &items, const json &goals = nullptr, bool secret = false) {
	json b = { { "format", "chem-bench/2" }, { "room", { { "celsius", 20 } } }, { "items", items } };
	if (!goals.is_null()) {
		b["goals"] = goals;
	}
	if (secret) {
		b["limits"] = { { "secret", true } };
	}
	return b.dump();
}

std::unique_ptr<lab::Ui> screen(const std::string &text) {
	std::string why;
	auto ui = lab::Ui::open(text, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	return ui;
}

void frames(lab::Ui &ui, int n) {
	for (int k = 0; k < n; ++k) {
		ui.frame(1.0 / 60.0);
		ui.draw();
	}
}

std::map<std::string, lab::a11y::Element> worn(lab::Ui &ui) {
	std::map<std::string, lab::a11y::Element> out;
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name.rfind("label:", 0) == 0) {
			out[e.name] = e;
		}
	}
	return out;
}

void tab_to(lab::Ui &ui, const std::string &name) {
	for (int k = 0; k < 80 && ui.focused() != name; ++k) {
		ui.key(lab::Ui::KeyTab);
		frames(ui, 1);
	}
	REQUIRE(ui.focused() == name);
}

void click(lab::Ui &ui, const std::string &what) {
	float x = 0, y = 0;
	REQUIRE_MESSAGE(ui.locate(what, x, y), what);
	ui.pointer(x, y, false);
	ui.pointer(x, y, true);
	ui.pointer(x, y, false);
}

size_t chips_of(lab::Ui &ui, const std::string &label) {
	size_t n = 0;
	for (const auto &[name, e] : worn(ui)) {
		n += name.rfind(label + ":", 0) == 0 ? 1u : 0u;
	}
	return n;
}

std::string own(lab::Ui &ui) {
	return ui.lab().view().items[0].second_label;
}

} // namespace

TEST_CASE("label actions: Tab reaches a HUD label, Enter opens its ring of chips, Escape closes it (Stage 1246)") {
	auto ui = screen(bench(json::array({ cup("cup", 20) }), json::array({ goal("cup", 100) })));
	frames(*ui, 3);
	tab_to(*ui, "label:cup:goal");
	CHECK(chips_of(*ui, "label:cup:goal") == 0);
	ui->key(lab::Ui::KeyEnter);
	frames(*ui, 20);
	auto seen = worn(*ui);
	REQUIRE(seen.count("label:cup:goal:counts") == 1);
	REQUIRE(seen.count("label:cup:goal:progress") == 1);
	CHECK(seen["label:cup:goal:counts"].role == lab::a11y::Role::Button);
	CHECK(seen["label:cup:goal:counts"].label == "what counts");
	// Tab goes on into the ring, which stays
	tab_to(*ui, "label:cup:goal:progress");
	CHECK(chips_of(*ui, "label:cup:goal") == 2);
	ui->key(lab::Ui::KeyEscape);
	frames(*ui, 20);
	CHECK(chips_of(*ui, "label:cup:goal") == 0);
}

TEST_CASE("label actions: the player's own label is edited in the field where it stands, and removed (Stage 1246)") {
	auto ui = screen(bench(json::array({ cup("cup", 20) })));
	std::string why;
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "relabel", "item": "cup", "text": "acid?"})", why), why);
	frames(*ui, 20);
	click(*ui, "label:cup:own");
	frames(*ui, 20);
	REQUIRE(chips_of(*ui, "label:cup:own") == 2);
	click(*ui, "label:cup:own:edit");
	frames(*ui, 2);
	float x = 0, y = 0;
	CHECK(ui->locate("relabel:cup", x, y));
	CHECK(chips_of(*ui, "label:cup:own") == 0);
	ui->key(lab::Ui::KeyBackspace);
	ui->key(lab::Ui::KeyText, '!');
	ui->key(lab::Ui::KeyEnter);
	frames(*ui, 20);
	CHECK(own(*ui) == "acid!");
	CHECK(worn(*ui)["label:cup:own"].value == "your label: \"acid!\"");
	click(*ui, "label:cup:own");
	frames(*ui, 20);
	click(*ui, "label:cup:own:remove");
	frames(*ui, 30);
	CHECK(own(*ui).empty());
	CHECK(worn(*ui).count("label:cup:own") == 0);
}

TEST_CASE("label actions: a goal's ring tells what counts and its progress, \"met\" once met (Stage 1246)") {
	auto ui = screen(bench(json::array({ cup("cup", 20) }), json::array({ goal("cup", 4) })));
	frames(*ui, 60);
	click(*ui, "label:cup:goal");
	frames(*ui, 20);
	const double p = ui->lab().view().goals[0].progress;
	REQUIRE(p > 0.5);
	REQUIRE(p < 1.0);
	auto seen = worn(*ui);
	const std::string counts = seen["label:cup:goal:counts"].value;
	CHECK(counts.find("at least 1") != std::string::npos);
	CHECK(counts.find("held for 4 s") != std::string::npos);
	CHECK(seen["label:cup:goal:progress"].value == std::to_string(static_cast<int>(std::floor(100.0 * ui->lab().view().goals[0].progress))) + " %");
	click(*ui, "label:cup:goal:counts");
	frames(*ui, 2);
	CHECK(ui->draw().text.find("held for 4 s") != std::string::npos);
	frames(*ui, 300);
	CHECK(worn(*ui)["label:cup:goal:progress"].value == "met");
	click(*ui, "label:cup:goal:progress");
	frames(*ui, 2);
	CHECK(ui->draw().text.find("progress: met") != std::string::npos);
}

TEST_CASE("label actions: a mystery label says nothing of its answer until the bench is solved, then right or wrong with what was held (Stage 1246)") {
	for (const bool right : { true, false }) {
		CAPTURE(right);
		json mystery = { { "type", "mystery" }, { "text", right ? "salt water" : "sugar water" }, { "right", right } };
		json c = cup("cup", 20, json::array({ mystery }));
		c["contents"]["sodium_chloride"] = { { "g", 2 } };
		auto ui = screen(bench(json::array({ c }), json::array({ goal("cup", 3) }), true));
		frames(*ui, 30);
		click(*ui, "label:cup:mystery");
		frames(*ui, 20);
		auto seen = worn(*ui);
		REQUIRE(seen.count("label:cup:mystery:answer") == 1);
		CHECK(seen["label:cup:mystery:answer"].label == "a guess, to check");
		CHECK(seen["label:cup:mystery:answer"].value.empty());
		CHECK(seen["label:cup:mystery:answer"].actions.empty());
		const std::string before = ui->draw().text;
		for (const lab::a11y::Element &e : ui->elements()) {
			for (const std::string &s : { e.label, e.value }) {
				CHECK(s.find("NaCl") == std::string::npos);
				CHECK(s.find("wrong") == std::string::npos);
				CHECK(s.find("it held") == std::string::npos);
			}
		}
		CHECK(before.find("it held") == std::string::npos);
		CHECK(before.find("NaCl") == std::string::npos);
		frames(*ui, 260);
		REQUIRE(ui->lab().view().solved);
		click(*ui, "label:cup:mystery");
		frames(*ui, 30);
		seen = worn(*ui);
		const std::string value = seen["label:cup:mystery"].value;
		if (right) {
			CHECK(value == "guess, right: \"salt water\"");
			CHECK(seen["label:cup:mystery:answer"].value == "right");
			CHECK(ui->draw().text.find("it held") == std::string::npos);
		} else {
			CHECK(value.rfind("guess, wrong: \"sugar water\"; it held ", 0) == 0);
			CHECK(value.find("Na") != std::string::npos);
			CHECK(value.find("H2O") != std::string::npos);
			CHECK(seen["label:cup:mystery:answer"].value.rfind("wrong: it held ", 0) == 0);
			CHECK(ui->draw().text.find("it held") != std::string::npos);
		}
	}
}

TEST_CASE("label actions: a given label and a marker focused open no chips (Stage 1246)") {
	auto ui = screen(bench(json::array({ cup("cup", 20, json::array({ { { "type", "given" }, { "text", "water" } }, { { "type", "marker" }, { "text", "A" } } })) })));
	frames(*ui, 3);
	for (const char *name : { "label:cup:given", "label:cup:marker" }) {
		click(*ui, name);
		frames(*ui, 20);
		CHECK(chips_of(*ui, name) == 0);
		tab_to(*ui, name);
		ui->key(lab::Ui::KeyEnter);
		frames(*ui, 20);
		CHECK(chips_of(*ui, name) == 0);
		ui->key(lab::Ui::KeyEscape);
	}
}

namespace {

// the chips' outlines' alpha in a frame: the ring's fade as it is drawn
int chip_alpha(lab::Ui &ui, const std::string &words) {
	const lab::DrawList &list = ui.draw();
	for (const lab::DrawCommand &c : list.commands) {
		if (c.type == lab::DrawCommand::Text && list.text.substr(static_cast<size_t>(c.first), static_cast<size_t>(c.count)) == words) {
			return static_cast<int>(c.color & 0xffu);
		}
	}
	return 0;
}

} // namespace

TEST_CASE("label actions: at a person's pace the cursor carried to a goal label opens its ring fading in, its progress read, and an own label edited key by key (Stage 1246)") {
	auto ui = screen(bench(json::array({ cup("cup", 16), cup("other", 28) }), json::array({ goal("cup", 100) })));
	std::string why;
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "relabel", "item": "other", "text": "acid?"})", why), why);
	frames(*ui, 60);
	float cx = 10.0f, cy = 10.0f;
	const auto frame = [&] {
		ui->frame(1.0 / 60.0);
		ui->draw();
	};
	// carried over half a second, a frame at a time, then pressed and let go there
	const auto carry_and_click = [&](const std::string &name) {
		float tx = 0, ty = 0;
		REQUIRE_MESSAGE(ui->locate(name, tx, ty), name);
		for (int k = 1; k <= 30; ++k) {
			ui->pointer(cx + (tx - cx) * static_cast<float>(k) / 30.0f, cy + (ty - cy) * static_cast<float>(k) / 30.0f, false);
			frame();
		}
		ui->pointer(tx, ty, true);
		ui->pointer(tx, ty, false);
		cx = tx;
		cy = ty;
	};
	carry_and_click("label:cup:goal");
	int last = 0, rose = 0;
	for (int k = 0; k < 20; ++k) {
		frame();
		const int a = chip_alpha(*ui, "what counts");
		CHECK(a >= last);
		CHECK(a - last <= 40); // (never at once: 0.15 s is nine frames)
		rose += a > last ? 1 : 0;
		last = a;
	}
	CHECK(rose >= 7);
	CHECK(last == 0xff);
	carry_and_click("label:cup:goal:progress");
	frame();
	const auto seen = worn(*ui);
	REQUIRE(seen.count("label:cup:goal:progress") == 1); // (still open: the pointer went from the label to its chip)
	const int percent = static_cast<int>(std::floor(100.0 * ui->lab().view().goals[0].progress));
	CHECK(percent > 0);
	CHECK(seen.at("label:cup:goal:progress").value == std::to_string(percent) + " %");
	// on to the own label: the goal's ring goes, fading
	carry_and_click("label:other:own");
	for (int k = 0; k < 20; ++k) {
		frame();
	}
	CHECK(worn(*ui).count("label:cup:goal:progress") == 0);
	carry_and_click("label:other:own:edit");
	frame();
	std::string typed = "acid?";
	const auto field = [&] {
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name == "relabel:other") {
				return e.value;
			}
		}
		return std::string("(no field)");
	};
	REQUIRE(field() == typed);
	for (const char c : std::string(" no")) {
		ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
		typed += c;
		for (int f = 0; f < 15; ++f) {
			frame();
			REQUIRE(field() == typed);
		}
	}
	ui->key(lab::Ui::KeyEnter);
	for (int k = 0; k < 30; ++k) {
		frame();
	}
	CHECK(worn(*ui).at("label:other:own").value == "your label: \"acid? no\"");
	CHECK(ui->draw().text.find("acid? no") != std::string::npos);
}

TEST_CASE("label actions: a mystery poured away before the bench is solved still says what its cup held at the start, saved and loaded too (Stage 1292)") {
	const json mystery = { { "type", "mystery" }, { "text", "sugar water" }, { "right", false } };
	json c = cup("cup", 20, json::array({ mystery }));
	c["contents"]["sodium_chloride"] = { { "g", 2 } };
	json fuller = goal("other", 3);
	fuller["terms"][0]["value"] = 30; // (more water than it starts with: met only once poured)
	json other = cup("other", 26);
	c["glassware"] = other["glassware"] = "beaker"; // (poured from and into)
	auto ui = screen(bench(json::array({ c, other }), json::array({ fuller }), true));
	lab::Lab &l = ui->lab();
	std::string why;
	frames(*ui, 260);
	REQUIRE_FALSE(l.view().solved);
	REQUIRE_MESSAGE(l.command(R"({"do": "pour", "from": "cup", "to": "other", "all": true})", why), why);
	frames(*ui, 900);
	REQUIRE(l.view().solved);
	REQUIRE(l.view().items[0].liquid_ml < 1.0);
	const std::string held = worn(*ui)["label:cup:mystery"].value;
	CHECK(held.rfind("guess, wrong: \"sugar water\"; it held ", 0) == 0);
	CHECK(held.find("H2O(l)  20.0000 g") != std::string::npos);
	CHECK(held.find("NaCl(s)  2.0000 g") != std::string::npos);
	CHECK(held.find("O2") == std::string::npos); // (no air: what the bench put in it)
	const std::string saved = l.save();
	auto again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->save() == saved);
	const auto before = l.view().items[0].started, after = again->view().items[0].started;
	REQUIRE(before.size() == 2);
	REQUIRE(after.size() == before.size());
	for (size_t k = 0; k < before.size(); ++k) {
		CHECK(after[k].species == before[k].species);
		CHECK(after[k].g == before[k].g);
	}
	CHECK(again->view().items[1].started.empty()); // (no mystery: nothing kept)
}

TEST_CASE("label actions: a mystery on a bench that is not secret is warned of by its item, and the bench opens (Stage 1292)") {
	const json mystery = { { "type", "mystery" }, { "text", "water" }, { "right", true } };
	for (const bool secret : { false, true }) {
		CAPTURE(secret);
		auto ui = screen(bench(json::array({ cup("jar", 20, json::array({ mystery })) }), json::array({ goal("jar", 3) }), secret));
		size_t warned = 0;
		for (const lab::Notice &n : ui->lab().view().notices) {
			if (n.level == lab::Notice::Warning && n.item == "jar" && n.says.find("mystery label") != std::string::npos) {
				CHECK(n.says.find("jar") != std::string::npos);
				CHECK(n.says.find("not secret") != std::string::npos);
				++warned;
			}
		}
		CHECK(warned == (secret ? 0u : 1u));
	}
}
