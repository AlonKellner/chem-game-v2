// Stage 1944 (GAME_SPEC §13.33): the periodic table's structure on the screen, by a hand at a person's pace: its heads, its card, its trend.
#include "reference_hand.hpp"

#include "lab/periodic_table.hpp"
#include "lab/text_metrics.hpp"
#include "look_b_read.hpp"

#include <cctype>
#include <map>
#include <set>

namespace {

using refbody::Hand;
namespace b = lab::look_b;

// the tables' tab open on the elements, every element but HIDDEN found
void open_table(Hand &h, const std::set<std::string> &hidden) {
	std::vector<std::string> looked;
	for (const lab::ElementFacts &e : lab::element_facts()) {
		if (hidden.count(e.symbol) == 0) {
			looked.push_back(e.symbol);
		}
	}
	h.remember(refbody::progress_of({}, looked));
	h.press("booknote:tables");
	h.pause(0.8);
	h.press("tables:elements");
	h.pause(1.5); // (the slots' fade over)
}

lab::DrawCommand panel_of(Hand &h) {
	float x = 0.0f, y = 0.0f;
	REQUIRE(h.seen("ptable:1", x, y));
	lab::DrawCommand out{};
	for (const lab::DrawCommand &c : h.ui->draw().commands) {
		if (c.type == lab::DrawCommand::Rect && c.color == b::CARD && c.w > 300.0f && c.h > 60.0f && x >= c.x && x < c.x + c.w && y >= c.y && y < c.y + c.h) {
			out = c;
		}
	}
	REQUIRE(out.w > 0.0f);
	return out;
}

std::vector<std::string> words_in(Hand &h, const lab::DrawCommand &panel) {
	std::vector<std::string> out;
	const lab::DrawList &d = h.ui->draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && (c.color & 0xffu) != 0 && c.x >= panel.x && c.x < panel.x + panel.w && c.y >= panel.y && c.y < panel.y + panel.h) {
			out.emplace_back(d.text.c_str() + c.first);
		}
	}
	return out;
}

bool holds(const std::vector<std::string> &all, const std::string &part) {
	return std::any_of(all.begin(), all.end(), [&](const std::string &s) { return s.find(part) != std::string::npos; });
}

// the area of the trend's fill in the panel
float filled(Hand &h, const lab::DrawCommand &panel) {
	float sum = 0.0f;
	for (const lab::DrawCommand &c : h.ui->draw().commands) {
		if (c.type == lab::DrawCommand::Rect && (c.color >> 8) == 0x8fc3eau && c.x >= panel.x && c.x < panel.x + panel.w) {
			sum += c.w * c.h;
		}
	}
	return sum;
}

} // namespace

TEST_CASE("periodic screen: a hand on a column's or a row's number hears of it in the card, every word read while it is lit, and the card is as it was once the hand is gone (Stage 1944)") {
	Hand h;
	open_table(h, { "Na", "Fe", "He", "Cs" });
	const lab::DrawCommand panel = panel_of(h);
	CHECK(holds(words_in(h, panel), "How to read it"));
	look_b_read::readable(h.ui->draw(), panel.x, panel.y, panel.w, "at rest");
	for (const auto &[head, title] : std::map<std::string, std::string>{ { "ptable:group:17", "alogens" }, { "ptable:group:1", "lkali metals" }, { "ptable:group:8", "8" }, { "ptable:period:3", "3" } }) {
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(h.seen(head, x, y), head);
		h.glide(x, y, 0.5);
		h.pause(0.6);
		CHECK_MESSAGE(h.ui->name_at(h.x, h.y) == head, head);
		const std::vector<std::string> now = words_in(h, panel);
		CHECK_MESSAGE(!holds(now, "How to read it"), head);
		const std::vector<lab::a11y::Element> tree = h.ui->elements();
		const auto told = std::find_if(tree.begin(), tree.end(), [&](const lab::a11y::Element &e) { return e.name == head; });
		REQUIRE_MESSAGE(told != tree.end(), head);
		CHECK_MESSAGE(told->label.find(title) != std::string::npos, head << ": " << told->label);
		CHECK_MESSAGE(holds(now, told->label), head << ": the card's title is not the tree's, " << told->label);
		look_b_read::readable(h.ui->draw(), panel.x, panel.y, panel.w, head);
	}
	h.glide(700.0f, 900.0f, 0.5);
	h.pause(0.6);
	CHECK(holds(words_in(h, panel), "How to read it"));
}

TEST_CASE("periodic screen: no head, no card and no trend tells what a hidden slot holds, each walked by the hand (Stage 1944)") {
	Hand h;
	const std::set<std::string> hidden{ "Na", "Fe", "He", "Cs", "Cl" };
	open_table(h, hidden);
	const lab::DrawCommand panel = panel_of(h);
	std::set<std::string> secret;
	for (const lab::ElementFacts &e : lab::element_facts()) {
		if (hidden.count(e.symbol) != 0) {
			secret.insert(e.symbol);
			secret.insert(e.name);
		}
	}
	REQUIRE(secret.size() == 2 * hidden.size());
	const auto clean = [&](const std::string &where) {
		std::vector<std::string> all = words_in(h, panel);
		for (const lab::a11y::Element &e : h.ui->elements()) {
			if (e.name.rfind("ptable:", 0) == 0) {
				all.push_back(e.label + " " + e.value);
			}
		}
		for (const std::string &line : all) {
			std::string word;
			for (const char c : line + " ") {
				if (std::isalpha(static_cast<unsigned char>(c)) != 0) {
					word += c;
					continue;
				}
				std::string low = word;
				std::transform(low.begin(), low.end(), low.begin(), [](unsigned char k) { return static_cast<char>(std::tolower(k)); });
				CHECK_MESSAGE((secret.count(word) == 0 && (low.size() < 3 || secret.count(low) == 0)), where << ": \"" << line << "\" tells " << word);
				word.clear();
			}
		}
	};
	clean("at rest");
	for (int k = 1; k <= 25; ++k) {
		const std::string head = k <= 18 ? "ptable:group:" + std::to_string(k) : "ptable:period:" + std::to_string(k - 18);
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(h.seen(head, x, y), head);
		h.glide(x, y, 0.3);
		h.pause(0.4);
		clean(head);
	}
	h.press("ptable:show:weight");
	h.pause(0.6);
	clean("the trend");
	// a hidden slot has no fill: its weight would be its name to who knows the table
	const lab::DrawList &d = h.ui->draw();
	for (const int z : { 2, 11, 17, 26, 55 }) {
		float x = 0.0f, y = 0.0f;
		REQUIRE(h.seen("ptable:" + std::to_string(z), x, y));
		for (const lab::DrawCommand &c : d.commands) {
			CHECK_MESSAGE(!(c.type == lab::DrawCommand::Rect && (c.color >> 8) == 0x8fc3eau && x >= c.x && x < c.x + c.w && c.y < y + 15.0f && c.y + c.h > y - 15.0f), "slot " << z << " is filled");
		}
	}
}

TEST_CASE("periodic screen: a press on \"atomic weight\" fills the found tiles a little each frame, and \"families\" brings the colours back (Stage 1944)") {
	Hand h;
	open_table(h, { "Na" });
	const lab::DrawCommand panel = panel_of(h);
	CHECK(filled(h, panel) == 0.0f);
	h.press("ptable:show:weight");
	h.pause(1.0);
	const float full = filled(h, panel);
	CHECK(full > 0.0f);
	CHECK(holds(words_in(h, panel), "a full tile would be 300"));
	look_b_read::readable(h.ui->draw(), panel.x, panel.y, panel.w, "the trend");
	float x = 0.0f, y = 0.0f;
	REQUIRE(h.seen("ptable:show:families", x, y));
	h.glide(x, y, 0.4);
	h.held = true;
	float last = full, most = 0.0f;
	for (int k = 0; k < 40; ++k) {
		h.frame();
		h.held = false;
		const float now = filled(h, panel);
		most = std::max(most, std::fabs(now - last));
		last = now;
	}
	CHECK(last == 0.0f);
	CHECK_MESSAGE(most < 0.15f * full, "in one frame " << most << " of " << full);
}

TEST_CASE("periodic screen: each group's name stands within its own head, the longest too (Stage 1944)") {
	Hand h;
	open_table(h, {});
	const lab::DrawCommand panel = panel_of(h);
	const lab::DrawList &d = h.ui->draw();
	const std::vector<lab::a11y::Element> tree = h.ui->elements();
	int names = 0;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type != lab::DrawCommand::Text || c.width < 3.0f || c.x < panel.x || c.x > panel.x + panel.w || c.y < panel.y || c.y > panel.y + panel.h) {
			continue; // (the words turned to read upward: the heads' names)
		}
		const std::string said = d.text.c_str() + c.first;
		const float top = c.y - static_cast<float>(lab::typeset::width(said, c.h, lab::typeset::Face::Bold));
		bool within = false;
		for (const lab::a11y::Element &e : tree) {
			within = within || (e.name.rfind("ptable:group:", 0) == 0 && c.x - 0.8f * c.h >= e.x && c.x + 0.25f * c.h <= e.x + e.w && top >= e.y + 1.0f && c.y <= e.y + e.h);
		}
		CHECK_MESSAGE(within, said << " stands out of its head: from y " << c.y << " up to " << top);
		++names;
	}
	CHECK(names == 8); // (groups 1, 2 and 13 to 18)
}
