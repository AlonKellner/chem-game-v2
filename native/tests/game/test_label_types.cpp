// The label types a vessel wears (GAME_SPEC §13.10, R-LESSON-2): declared ones, a goal's and the player's own, each
// shown in the HUD the same size at every zoom, above its vessel, and told by the element tree.
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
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

json label(const char *type, const char *text) {
	return { { "type", type }, { "text", text } };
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

// the label elements of the tree, by name
std::map<std::string, lab::a11y::Element> worn(lab::Ui &ui) {
	std::map<std::string, lab::a11y::Element> out;
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name.rfind("label:", 0) == 0) {
			out[e.name] = e;
		}
	}
	return out;
}

bool overlap(const lab::a11y::Element &a, const lab::a11y::Element &b) {
	return a.x < b.x + b.w - 0.5f && b.x < a.x + a.w - 0.5f && a.y < b.y + b.h - 0.5f && b.y < a.y + a.h - 0.5f;
}

json crowd() {
	json items = json::array();
	const char *const marks[] = { "A", "B", "C", "D", "E" };
	for (int k = 0; k < 5; ++k) {
		json labels = { label("marker", marks[k]), label("given", "hydrochloric acid, 1 M") };
		if (k % 2 == 0) {
			labels.push_back(label("mystery", "salt water"));
		}
		items.push_back(cup("c" + std::to_string(k), 14 + 4 * k, labels));
	}
	return items;
}

} // namespace

TEST_CASE("label types: a bench's labels load, save and load again; an unknown type, a right not of a mystery, a long or empty text are refused with a reason (Stage 1245)") {
	json mystery = label("mystery", "salt water");
	mystery["right"] = true;
	const json labels = { label("given", "salt water, 5 %"), mystery, label("marker", "A") };
	std::string why;
	auto l = lab::Lab::open(bench(json::array({ cup("cup", 20, labels) })), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	const lab::ItemView v = l->view().items[0];
	REQUIRE(v.labels.size() == 3);
	CHECK(v.labels[1] == lab::VesselLabel{ "mystery", "salt water", true });
	CHECK(v.labels[2] == lab::VesselLabel{ "marker", "A", false });
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->view().items[0].labels == v.labels);
	CHECK(again->save() == l->save());
	const auto refused = [&](const json &one, const char *says) {
		std::string no;
		CHECK_MESSAGE(lab::Lab::open(bench(json::array({ cup("cup", 20, json::array({ one })) })), no) == nullptr, one.dump());
		CHECK_MESSAGE(no.find(says) != std::string::npos, no);
	};
	refused(label("warning", "x"), "warning");
	refused(label("goal", "x"), "goal");
	json given = label("given", "x");
	given["right"] = true;
	refused(given, "right");
	refused(label("marker", ""), "text");
	refused(label("given", "0123456789012345678901234567890123456789x"), "text");
}

TEST_CASE("label types: a goal of a vessel puts its label on it, not met until it is; the player's own is a label of its own (Stage 1245)") {
	const json goals = json::parse(R"([{"id": "g", "name": "warm it", "slot": 1, "item": "cup", "for_s": 2,
		"terms": [{"quantity": {"what": "water", "measure": "g"}, "compare": "at_least", "value": 1}]}])");
	auto ui = screen(bench(json::array({ cup("cup", 20) }), goals));
	frames(*ui, 3);
	auto seen = worn(*ui);
	REQUIRE(seen.count("label:cup:goal") == 1);
	CHECK(seen["label:cup:goal"].value == "goal, not met: \"#1 warm it\"");
	CHECK(seen["label:cup:goal"].role == lab::a11y::Role::Label);
	CHECK(seen["label:cup:goal"].actions == std::vector<std::string>{ "press" }); // (Stage 1246: focusable)
	frames(*ui, 200);
	CHECK(worn(*ui)["label:cup:goal"].value == "goal, met: \"#1 warm it\"");
	std::string why;
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "relabel", "item": "cup", "text": "acid?"})", why), why);
	frames(*ui, 12);
	seen = worn(*ui);
	REQUIRE(seen.count("label:cup:own") == 1);
	CHECK(seen["label:cup:own"].value == "your label: \"acid?\"");
	CHECK(seen["label:cup:own"].y + seen["label:cup:own"].h <= seen["label:cup:goal"].y); // (the player's over the goal's)
	CHECK(ui->draw().text.find("acid?") != std::string::npos);
}

TEST_CASE("label types: a HUD label is the same size at every zoom, above its vessel's mouth, told after its vessel (Stage 1245)") {
	auto ui = screen(bench(json::array({ cup("cup", 20, { label("given", "water"), label("marker", "A") }) })));
	frames(*ui, 3);
	const auto whole = worn(*ui);
	REQUIRE(whole.size() == 2);
	std::vector<std::string> order;
	for (const lab::a11y::Element &e : ui->elements()) {
		if (e.name == "item:cup" || e.name.rfind("label:", 0) == 0) {
			order.push_back(e.name);
		}
	}
	CHECK(order == std::vector<std::string>{ "item:cup", "label:cup:marker", "label:cup:given" }); // (Stage 1790: the stack from the foot down, the marker first)
	CHECK(whole.at("label:cup:given").value == "given label: \"water\"");
	CHECK(whole.at("label:cup:marker").value == "marker: \"A\"");
	for (const float zoom : { 0.5f, 1.0f, 2.0f }) {
		ui->whole_view();
		float x = 0, y = 0;
		REQUIRE(ui->locate("item:cup", x, y));
		ui->zoom(x, y, zoom);
		frames(*ui, 30);
		float ix = 0, iy = 0;
		REQUIRE(ui->locate("item:cup", ix, iy));
		for (const auto &[name, e] : worn(*ui)) {
			CAPTURE(zoom);
			CAPTURE(name);
			CHECK(e.w == whole.at(name).w);
			CHECK(e.h == whole.at(name).h);
			CHECK(e.y > iy); // (Stage 1790: under the foot)
			CHECK(std::abs(e.x + e.w / 2 - ix) < 1.0f);
			float lx = 0, ly = 0;
			REQUIRE(ui->locate(name, lx, ly));
			CHECK(lx == doctest::Approx(e.x + e.w / 2));
			CHECK(ly == doctest::Approx(e.y + e.h / 2));
		}
		CHECK(worn(*ui).size() == 2);
	}
}

TEST_CASE("label types: on a crowded bench no two labels lie on each other (Stage 1245)") {
	auto ui = screen(bench(crowd()));
	for (const float zoom : { 1.0f, 0.5f, 2.0f }) {
		ui->whole_view();
		float x = 0, y = 0;
		REQUIRE(ui->locate("item:c2", x, y));
		ui->zoom(x, y, zoom);
		frames(*ui, 60);
		const auto seen = worn(*ui);
		if (zoom <= 1.0f) {
			REQUIRE(seen.size() == 13);
		}
		for (auto a = seen.begin(); a != seen.end(); ++a) {
			for (auto b = std::next(a); b != seen.end(); ++b) {
				CAPTURE(zoom);
				CHECK_MESSAGE(!overlap(a->second, b->second), a->first << " lies on " << b->first);
			}
		}
	}
}

TEST_CASE("label types: on a crowded bench each vessel has one leader line, and none crosses a label (Stage 1245)") {
	auto ui = screen(bench(crowd()));
	for (const float zoom : { 1.0f, 0.5f }) {
		ui->whole_view();
		float x = 0, y = 0;
		REQUIRE(ui->locate("item:c2", x, y));
		ui->zoom(x, y, zoom);
		frames(*ui, 90);
		const auto seen = worn(*ui);
		REQUIRE(seen.size() == 13);
		// the leaders as drawn: each a line with the dot at its mouth after it
		const lab::DrawList &list = ui->draw();
		std::vector<lab::DrawCommand> leaders;
		for (size_t k = 0; k + 1 < list.commands.size(); ++k) {
			const lab::DrawCommand &a = list.commands[k], &b = list.commands[k + 1];
			if (a.type == lab::DrawCommand::Line && b.type == lab::DrawCommand::Circle && a.color >> 8 == 0x555555u && b.color == a.color && b.w == 2.5f) {
				leaders.push_back(a);
			}
		}
		CAPTURE(zoom);
		REQUIRE(leaders.size() == 5);
		for (const lab::DrawCommand &l : leaders) {
			for (const auto &[name, e] : seen) {
				// the segment from (x, y) to (w, h) clipped to the label's rectangle, its own left out at its foot
				float t0 = 0.0f, t1 = 1.0f;
				const auto slab = [&](float from, float to, float lo, float hi) {
					const float d = to - from;
					if (std::abs(d) < 1e-6f) {
						return from > lo && from < hi;
					}
					const float a = (lo - from) / d, b = (hi - from) / d;
					t0 = std::max(t0, std::min(a, b));
					t1 = std::min(t1, std::max(a, b));
					return t0 < t1;
				};
				const bool crosses = slab(l.x, l.w, e.x + 0.5f, e.x + e.w - 0.5f) && slab(l.y, l.h, e.y + 0.5f, e.y + e.h - 0.5f);
				CHECK_MESSAGE(!crosses, "the line to " << l.w << "," << l.h << " crosses " << name);
			}
		}
	}
}

TEST_CASE("label types: a secret vessel shows its given label's text and no substance (Stage 1245)") {
	json salt = cup("cup", 20, json::array({ label("given", "unknown A") }));
	salt["contents"]["sodium_chloride"] = { { "g", 10 } };
	auto ui = screen(bench(json::array({ salt }), nullptr, true));
	frames(*ui, 3);
	CHECK(worn(*ui)["label:cup:given"].value == "given label: \"unknown A\"");
	for (const lab::a11y::Element &e : ui->elements()) {
		CHECK(e.value.find("NaCl") == std::string::npos);
		CHECK(e.value.find("sodium") == std::string::npos);
	}
	CHECK(ui->draw().text.find("unknown A") != std::string::npos);
}

TEST_CASE("label types: a labelled vessel carried at a person's pace takes its labels with it, no frame's jump, and set down they settle (Stage 1245)") {
	auto ui = screen(bench(json::array({ cup("cup", 16, { label("marker", "A"), label("given", "water") }), cup("other", 26, json::array({ label("given", "salt water, 5 %") })) })));
	frames(*ui, 10);
	const char *const names[] = { "label:cup:given", "label:cup:marker", "label:other:given" };
	std::map<std::string, std::pair<float, float>> last;
	float most = 0.0f, carried_most = 0.0f;
	const auto look = [&] {
		for (const std::string name : names) {
			float x = 0, y = 0;
			REQUIRE_MESSAGE(ui->locate(name, x, y), name);
			if (const auto was = last.find(name); was != last.end()) {
				const float moved = std::hypot(x - was->second.first, y - was->second.second);
				(name.find(":cup:") != std::string::npos ? carried_most : most) = std::max(name.find(":cup:") != std::string::npos ? carried_most : most, moved);
			}
			last[name] = { x, y };
		}
	};
	look();
	const auto first = last;
	const auto frame = [&] {
		ui->frame(1.0 / 60.0);
		ui->draw();
		look();
	};
	float x0 = 0, y0 = 0;
	REQUIRE(ui->locate("item:cup", x0, y0));
	// chosen by the right button, picked up by a left click, carried across over two seconds, set down by a click
	ui->pointer(x0, y0, false, lab::Ui::ModRight);
	ui->pointer(x0, y0, true, lab::Ui::ModRight);
	ui->pointer(x0, y0, false, lab::Ui::ModRight);
	frame();
	ui->pointer(x0, y0, false);
	ui->pointer(x0, y0, true);
	ui->pointer(x0, y0, false);
	float ox = 0, oy = 0;
	REQUIRE(ui->locate("item:other", ox, oy));
	const float across = ox - x0 + 300.0f, lift = -40.0f; // past the other vessel, its own labels through the other's
	const int STEPS = static_cast<int>(across / 5.0f);
	float x = x0, y = y0;
	for (int k = 1; k <= STEPS; ++k) {
		x = x0 + across * static_cast<float>(k) / STEPS;
		y = y0 + lift * std::min(1.0f, static_cast<float>(k) / 30.0f);
		ui->pointer(x, y, false);
		frame();
		float ix = 0, iy = 0;
		REQUIRE(ui->locate("item:cup", ix, iy));
		for (const std::string name : { names[0], names[1] }) {
			REQUIRE(last[name].second > iy); // (Stage 1790: under the vessel every frame)
		}
	}
	for (int k = 1; k <= 30; ++k) { // lowered again, as gently, and clicked down
		ui->pointer(x, y - lift * static_cast<float>(k) / 30.0f, false);
		frame();
	}
	ui->pointer(x, y - lift, true);
	ui->pointer(x, y - lift, false);
	for (int k = 0; k < 90; ++k) {
		frame();
	}
	// A label that finds a new place eases to it at 1500 px/s at most, 25 px a frame: less than a tier (36 px), so none
	// jumps one. The carried labels go with the mouth besides, whose picture moves at most twice the pointer's 5 px
	MESSAGE("carried " << carried_most << " px a frame at most, the other " << most);
	CHECK(carried_most <= 36.0f);
	CHECK(most > 5.0f); // (the other's labels gave way, and came back)
	CHECK(last.at(names[0]).first - first.at(names[0]).first > across - 100.0f); // (they went with it)
	CHECK(most <= 25.5f);
	const auto settled = last;
	frame();
	for (const std::string name : names) {
		CHECK(std::hypot(last[name].first - settled.at(name).first, last[name].second - settled.at(name).second) < 0.5f);
	}
}
