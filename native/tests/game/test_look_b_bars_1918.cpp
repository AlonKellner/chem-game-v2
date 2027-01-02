// Look B's first part (Stage 1918, GAME_SPEC §13.1): the clock and its menu, the bars of the air and the person, the help, the view's buttons and
// the spoilt bench's card, by a hand at a person's pace: no colour outside look B's own set, every word read against what it stands on.
#include "look_b_read.hpp"
#include "pupil.hpp"
#include "reference_hand.hpp"

#include <nlohmann/json.hpp>

#include <initializer_list>
#include <set>
#include <string>

namespace {

namespace b = lab::look_b;
using Box = refbody::Box;

const std::set<uint32_t> &own_colours() {
	static const std::set<uint32_t> set = [] {
		std::set<uint32_t> out;
		for (const uint32_t c : { b::ICON_INK, b::CARD, b::INK, b::INK_QUIET, b::LINE, b::HEADING, b::HEADING_INK, b::TAB_REST, b::LINK, b::SECTION, b::SECTION_INK, b::ROW_POINTED, b::ROW_NEXT,
					 b::GOOD_INK, b::NEXT_INK, b::BAD_INK, b::ICON_COLOUR[0], b::ICON_COLOUR[1], b::ICON_COLOUR[2], b::ICON_COLOUR[3], b::ICON_TINT[1], b::ICON_TINT[2], b::ICON_TINT[3] }) {
			out.insert(c >> 8);
		}
		return out;
	}();
	return set;
}

double contrast(uint32_t one, uint32_t two) {
	const double a = look_b_read::luminance(one), c = look_b_read::luminance(two);
	return (std::max(a, c) + 0.05) / (std::min(a, c) + 0.05);
}

// what is wrong within AT: a colour that is not look B's, a word under 4.5 to 1 on what it stands on (4 on the open tab's blue, the
// user's own); ROOM, where given, is what a word stands on with nothing under it. WORDS gains how many were read; FROM, the
// first command read: a card's own, past what lies under it
std::string wrong_in(const lab::DrawList &d, const Box &at, int &words, uint32_t room = 0u, size_t from = 0) {
	std::string out;
	char said[160];
	for (size_t k = from; k < d.commands.size(); ++k) {
		const lab::DrawCommand &c = d.commands[k];
		const bool word = c.type == lab::DrawCommand::Text, flat = c.type == lab::DrawCommand::Rect || c.type == lab::DrawCommand::Outline;
		if ((!word && !flat) || !at.has(c.x, c.y) || (flat && (c.x + c.w > at.x + at.w + 1.0f || c.y + c.h > at.y + at.h + 1.0f)) || (c.color & 0xffu) < 0x80u) {
			continue;
		}
		if (own_colours().count(c.color >> 8) == 0) {
			std::snprintf(said, sizeof said, "%08x at %.0f, %.0f is none of look B's; ", c.color, static_cast<double>(c.x), static_cast<double>(c.y));
			out += said;
		}
		if (!word) {
			continue;
		}
		uint32_t ground = room;
		for (size_t g = 0; g < k; ++g) {
			const lab::DrawCommand &r = d.commands[g];
			if (r.type == lab::DrawCommand::Rect && (r.color & 0xffu) == 0xffu && c.x >= r.x && c.x < r.x + r.w && c.y - 0.3f * c.h >= r.y && c.y - 0.3f * c.h < r.y + r.h) {
				ground = r.color;
			}
		}
		const double ratio = contrast(c.color, ground);
		if (ratio < (ground == b::HEADING ? 4.0 : 4.5)) {
			std::snprintf(said, sizeof said, "\"%.60s\" %.2f: %08x on %08x; ", d.text.c_str() + c.first, ratio, c.color, ground);
			out += said;
		}
		++words;
	}
	return out;
}

lab::a11y::Element element(lab::Ui &ui, const std::string &name) {
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name == name) {
			return e;
		}
	}
	FAIL("no element " << name);
	return {};
}

constexpr Box TOP{ 1060.0f, 8.0f, 850.0f, 56.0f }; // the strip of the bars and the clock

} // namespace

TEST_CASE("look B, the top: the bars of the air and the person and the clock in its colours alone, each word readable, the gear worn and not worn told apart (Stage 1918; Stage 1957)") {
	std::string why;
	refbody::Hand h;
	nlohmann::json bench = nlohmann::json::parse(pupil::read("data/benches/fizz.json"));
	bench["gear"] = { "goggles", "gloves" };
	h.ui = lab::Ui::open(bench.dump(), why);
	REQUIRE_MESSAGE(h.ui != nullptr, why);
	h.pause(0.3);
	h.press("gear:goggles");
	CHECK(element(*h.ui, "gear:goggles").value == "worn");
	int words = 0;
	const std::string wrong = wrong_in(h.ui->draw(), TOP, words);
	CHECK_MESSAGE(wrong.empty(), wrong);
	CHECK(words >= 7); // the five bars' words, the time, the speed
	// (Stage 1957; the user, 2027-01-02: "Putting on safety gear should always be available") a piece the bench has not put out is drawn as one it has: both can be worn
	const auto ink = [&](const std::string &piece) {
		const lab::a11y::Element e = element(*h.ui, piece);
		uint32_t darkest = 0xffffffffu;
		for (const lab::DrawCommand &c : h.ui->draw().commands) {
			if ((c.type == lab::DrawCommand::Rect || c.type == lab::DrawCommand::Outline) && c.x >= e.x - 1 && c.y >= e.y - 1 && c.x + c.w <= e.x + e.w + 1 && c.y + c.h <= e.y + e.h + 1 &&
					look_b_read::luminance(c.color) < look_b_read::luminance(darkest)) {
				darkest = c.color;
			}
		}
		return darkest;
	};
	const uint32_t unasked = ink("gear:lab_coat"), offered = ink("gear:gloves");
	CHECK(offered == unasked);
	CHECK(contrast(offered, b::CARD) >= 4.5);
}

TEST_CASE("look B, the clock's menu: opened by a hand's rest, white, every word readable, clear of the side tabs, each of its buttons its own under the hand (Stage 1918)") {
	refbody::Hand h;
	float x = 0.0f, y = 0.0f;
	REQUIRE(h.seen("booknote:clock", x, y));
	h.glide(x, y, 0.5);
	h.pause(0.6);
	REQUIRE(h.seen("pause", x, y));
	const lab::DrawList &d = h.ui->draw();
	Box menu;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Rect && c.color == b::CARD && std::fabs(c.w - 320.0f) < 1.0f && std::fabs(c.h - 400.0f) < 1.0f) {
			menu = { c.x, c.y, c.w, c.h };
		}
	}
	REQUIRE(menu.w > 0.0f);
	int words = 0;
	const std::string wrong = wrong_in(d, menu, words);
	CHECK_MESSAGE(wrong.empty(), wrong);
	CHECK(words >= 8);
	for (const char *tab : { "booknote:details", "booknote:tables" }) {
		CHECK_MESSAGE(menu.x + menu.w <= element(*h.ui, tab).x, tab);
	}
	// a hand on each button's right end, where a tab lay over it, is on that button
	for (const std::string button : { "debug", "notices", "check", "situation" }) {
		const lab::a11y::Element e = element(*h.ui, button);
		h.glide(e.x + e.w - 3.0f, e.y + e.h / 2, 0.3);
		CHECK_MESSAGE(h.ui->name_at(h.x, h.y) == button, button << ": " << h.ui->name_at(h.x, h.y));
	}
	const lab::a11y::Element debug = element(*h.ui, "debug");
	h.glide(debug.x + debug.w - 3.0f, debug.y + debug.h / 2, 0.3);
	h.click();
	h.pause(0.2);
	CHECK((element(*h.ui, "debug").state & lab::a11y::On) != 0);
}

TEST_CASE("look B, the help, the view's buttons and the spoilt bench's card: its colours alone, each word readable (Stage 1918)") {
	std::string why;
	refbody::Hand h;
	const auto file = [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); };
	REQUIRE_MESSAGE(h.ui->puzzles(pupil::puzzles_from_one(), why, file), why);
	h.ui->press("menu:experiments");
	h.pause(0.2);
	REQUIRE(h.ui->press("menu:puzzles"));
	h.pause(0.2);
	float x = 0.0f, y = 0.0f;
	REQUIRE(h.ui->locate("experiment:one_cup_short", x, y));
	REQUIRE(h.ui->press("experiment:one_cup_short"));
	h.pause(0.5);
	REQUIRE(h.seen("booknote:help", x, y));
	h.glide(x, y, 0.5);
	h.pause(0.8);
	int words = 0;
	const lab::a11y::Element tab = element(*h.ui, "booknote:help");
	std::string wrong = wrong_in(h.ui->draw(), { 699, tab.y + tab.h + 1, 542, 400 }, words); // (Stage 1941: the card, under its button)
	CHECK_MESSAGE(wrong.empty(), wrong);
	wrong = wrong_in(h.ui->draw(), { tab.x - 1, tab.y - 1, tab.w + 2, tab.h + 2 }, words);
	CHECK_MESSAGE(wrong.empty(), wrong);
	CHECK(words >= 4); // its tab, the puzzle's name, hint, walk-through
	h.glide(960.0f, 620.0f, 0.4);
	h.pause(0.6);
	words = 0;
	wrong = wrong_in(h.ui->draw(), { 1700, 1036, 219, 40 }, words, 0x8f8f8fffu); // (on the room: over the bench's front, darker than its wall)
	CHECK_MESSAGE(wrong.empty(), wrong);
	CHECK(words >= 2); // "whole" (or "fit") and the scale
	REQUIRE_MESSAGE(h.ui->lab().command(R"({"do": "pour", "from": "cup_c", "to": "cup_a", "all": true})", why), why);
	h.pause(20.0);
	const lab::a11y::Element card = element(*h.ui, "spoilt:card");
	words = 0;
	const lab::DrawList &d = h.ui->draw();
	size_t own = d.commands.size();
	for (size_t k = 0; k < d.commands.size(); ++k) { // (the card itself, the last thing painted of its size)
		const lab::DrawCommand &c = d.commands[k];
		own = c.type == lab::DrawCommand::Rect && c.color == b::CARD && std::fabs(c.w - 800.0f) < 1.0f && std::fabs(c.h - 330.0f) < 1.0f ? k : own;
	}
	REQUIRE(own < d.commands.size());
	wrong = wrong_in(d, { card.x - 1, card.y - 1, 802, 332 }, words, 0u, own);
	CHECK_MESSAGE(wrong.empty(), wrong);
	CHECK(words >= 5); // its heading, what happened, the hint, two buttons
	REQUIRE(h.seen("spoilt:on", x, y));
	h.glide(x, y, 0.4);
	h.click();
	h.pause(0.2);
	CHECK_FALSE(h.seen("spoilt:card"));
}
