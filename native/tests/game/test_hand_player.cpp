// The game played by hand, by text (Stage 1039, GAME_SPEC §13.21; lab/hand_player.hpp)
#include "chem/error.hpp"
#include <algorithm>
#include "lab/a11y.hpp"
#include "lab/hand_player.hpp"
#include "lab/screen_replay.hpp"
#include "lab/tutorial.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstdio>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

void catalogued(lab::Ui &ui) {
	std::string why;
	REQUIRE_MESSAGE(ui.experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
}

bool has(const std::string &text, const std::string &part) {
	return text.find(part) != std::string::npos;
}

// an internal name told, "" with none: a word with a colon in it and no space after ("item:jar", "panel:tip:malachite")
std::string leaked(const std::string &text, const std::vector<lab::a11y::Element> &tree) {
	for (const lab::a11y::Element &e : tree) {
		if (e.name.find(':') != std::string::npos && has(text, e.name)) {
			return e.name;
		}
	}
	return {};
}

// a player that knows only what it is told: it finds a thing by its words, and goes to the place told with it
struct Blind {
	std::unique_ptr<lab::HandPlayer> t;
	std::string all; // everything it was told

	explicit Blind(const std::string &id) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/" + id + ".json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		catalogued(*ui);
		REQUIRE_MESSAGE(ui->choose(id, why), why);
		t = std::make_unique<lab::HandPlayer>(std::move(ui), lab::TextLimits{}, "test");
	}
	std::string say(const std::string &line) {
		const std::string out = t->act(line);
		all += out;
		CHECK_MESSAGE(leaked(out, t->ui().elements()) == "", line << ": " << out);
		return out;
	}
	// the place told of the first thing on the screen whose line holds `words`
	std::string place(const std::string &words) {
		const std::string now = say("screen");
		std::istringstream in(now);
		for (std::string line; std::getline(in, line);) {
			const size_t at = line.rfind(", middle at ");
			float x = 0.0f, y = 0.0f;
			if (has(line, words) && at != std::string::npos && line.rfind("The pointer", 0) != 0 && std::sscanf(line.c_str() + at, ", middle at %f,%f", &x, &y) == 2) {
				return std::to_string(static_cast<int>(x)) + "," + std::to_string(static_cast<int>(y));
			}
		}
		FAIL("not told: " << words << "\n" << now);
		return {};
	}
	std::string to(const std::string &words) { return say("move " + place(words)); }
	// (Stage 779) the clock's menu opened, as a hand does: the pointer on the clock's pill (where the bar's controls are)
	std::string menu() {
		for (const lab::a11y::Element &e : t->ui().elements()) {
			if (e.name == "booknote:clock") {
				char line[64];
				std::snprintf(line, sizeof line, "move %.0f,%.0f", static_cast<double>(e.x + e.w / 2.0f), static_cast<double>(e.y + e.h / 2.0f));
				const std::string out = say(line);
				say("wait 0.5"); // (a person rests on it: the menu opens once the pointer has stayed there)
				return out;
			}
		}
		return {}; // (none on this layer: the experiments' list)
	}
	std::string click(const std::string &words, bool right = false) {
		const std::string there = to(words);
		CHECK_MESSAGE(has(there, "over "), there);
		return say(right ? "click right" : "click");
	}
};

} // namespace

TEST_CASE("hand player: D35: fizz played to its end from what the answers say alone, no internal name told, and its journal replays (Stage 1039)") {
	Blind b("fizz");
	CHECK(has(b.say("screen"), "Step 1 of 3: Malachite into the acid"));
	CHECK(has(b.click("\"jar, beaker\""), "in your hand"));
	const std::string menu = b.click("\"flask, ", true);
	CHECK_MESSAGE(has(menu, "malachite"), menu);
	const std::string poured = b.click("button \"tip"); // (the menu's button)
	CHECK_MESSAGE(has(poured, "Step 2 of 3"), poured);
	b.to("tab \"supplies\"");
	b.say("wait 0.5"); // (Stage 1326: a person rests on it: its panel opens once the pointer has stayed there)
	CHECK(has(b.click("\"balloon"), "in your hand"));
	const std::string closed = b.click("\"flask, ");
	CHECK_MESSAGE(has(closed, "Step 3 of 3"), closed);
	for (int i = 0; i < 40 && b.t->ui().tutorial()->view().state == lab::TutorialView::Running; ++i) {
		b.say("wait 600");
	}
	CHECK(b.t->ui().tutorial()->view().state == lab::TutorialView::Complete);
	CHECK(has(b.all, "Tutorial complete"));

	const int64_t frames = b.t->frames();
	std::string why;
	std::unique_ptr<lab::ScreenReplay> r = lab::ScreenReplay::open(b.t->journal(), why, [](lab::Ui &ui) { catalogued(ui); });
	REQUIRE_MESSAGE(r != nullptr, why);
	CHECK_MESSAGE(r->verify(), r->difference());
	CHECK(r->frames() == frames);
}

TEST_CASE("hand player: a name is no place, and a line not understood moves nothing and costs no action (Stage 1039)") {
	Blind b("fizz");
	const int64_t frames = b.t->frames();
	const std::string before = b.t->ui().lab().digest();
	for (const char *line : { "move item:jar", "click item:jar", "move", "move 5", "move 5,", "move 1,2,3", "move 1920,5", "move -1,5", "move 5,5 in", "move 5,5 in 0", "move 5,5 in 90", "release", "wheel", "wheel left",
				 "wheel up 0", "pan 3", "drag 1,1 to 2,2", "hover 3,3", "right 3,3", "look", "read", "screen 1,2", "here", "screen", "help", "", "key space", "move nan,5" }) {
		const std::string out = b.t->act(line);
		CHECK_MESSAGE(!out.empty(), line);
		CHECK_MESSAGE(b.t->actions() == 0, line << ": " << out);
	}
	CHECK(b.t->frames() == frames);
	CHECK(b.t->ui().lab().digest() == before);
}

TEST_CASE("hand player: a press held, a move and a release are a drag, and the pointer is told where it is (Stage 1039)") {
	Blind b("fizz");
	CHECK(has(b.say("move 700,300"), "The pointer is at 700,300, over "));
	CHECK(has(b.say("press"), "its button down"));
	CHECK(has(b.say("press"), "The button is down already"));
	const int64_t was = b.t->frames();
	CHECK(has(b.say("move 720,320 760,300 in 2"), "The pointer is at 760,300, its button down"));
	CHECK(b.t->frames() - was >= 120);
	CHECK(!has(b.say("release"), "its button down"));
	CHECK(b.say("release") == "No button is down.\n");
}

TEST_CASE("hand player: what it tells under the pointer is what the screen has there: every button and thing told, on the bench and in the experiments' list, pointed at in its middle (Stage 1039)") {
	Blind b("titration");
	const auto pointed = [&](int least) {
		int told = 0;
		std::string other;
		b.menu(); // (Stage 779: the bar's controls in the clock's menu, which a hand opens first)
		for (const lab::a11y::Element &e : b.t->ui().elements()) {
			if ((e.role != lab::a11y::Role::Button && e.role != lab::a11y::Role::Item && e.role != lab::a11y::Role::Row) || e.actions.empty() || e.label == lab::a11y::words_of(e.name) || told >= 30) {
				continue;
			}
			b.menu(); // (a hand comes by the pill each time, the screen as the tree was taken: the menu shuts when it leaves)
			// (Stage 779) where it is on the screen now: the clock's menu, opened by the click that opened the experiments'
			// list, shut once the hand left it, and there is no pill over the list to open it again
			const std::vector<lab::a11y::Element> now = b.t->ui().elements();
			const auto here = std::find_if(now.begin(), now.end(), [&](const lab::a11y::Element &n) { return n.name == e.name; });
			if (here == now.end()) {
				continue;
			}
			char line[64];
			std::snprintf(line, sizeof line, "move %.0f,%.0f", static_cast<double>(here->x + here->w / 2.0f), static_cast<double>(here->y + here->h / 2.0f));
			const std::string out = b.say(line);
			const size_t at = out.rfind("The pointer is at ");
			REQUIRE(at != std::string::npos);
			++told;
			other += has(out.substr(at), "\"" + e.label + "\"") ? "" : e.name + " -> " + out.substr(at);
		}
		CHECK(told >= least);
		CHECK_MESSAGE(other == "", other);
	};
	pointed(8);
	CHECK(b.menu() != "");
	const std::string list = b.click("\"experiments: ");
	CHECK_MESSAGE(has(list, "+ "), list);
	pointed(20);
}

TEST_CASE("hand player: a thing behind an open side panel is told to be under it, at the place told, until the panel shuts (Stage 1341)") {
	Blind p("job"); // (its beaker stands behind the supplies panel at the opening view)
	const auto line_of = [&](const std::string &words) {
		std::istringstream in(p.say("screen"));
		for (std::string line; std::getline(in, line);) {
			if (has(line, words)) {
				return line;
			}
		}
		return std::string();
	};
	const std::string beaker = "\"mix, beaker\"", under = "under the open supplies panel";
	const std::string open = line_of(beaker);
	REQUIRE(open != "");
	CHECK(!has(open, "under the open"));
	const std::string at = p.place(beaker), tab = p.place("tab \"supplies\"");
	p.say("move " + tab);
	p.say("click"); // (pinned open)
	p.say("move 1100,300");
	CHECK_MESSAGE(has(line_of(beaker), under), line_of(beaker));
	CHECK(!has(line_of("\"fe, bottle\""), "under the open")); // (far from it)
	CHECK(!has(p.say("move " + at), "over item \"mix"));
	p.say("move " + tab);
	p.say("click"); // (let go)
	p.say("move 1100,300");
	CHECK_MESSAGE(!has(line_of(beaker), "under the open"), line_of(beaker));
	CHECK(has(p.say("move " + at), "over item \"mix"));
}

TEST_CASE("hand player: over the open notebook the pointer is told to be over it, never over the bench's square behind it (Stage 1341)") {
	Blind p("standard_addition");
	CHECK(has(p.say("move 1100,650"), "over the bench's square"));
	p.menu(); // (Stage 779: the notebook's button in the clock's menu, which a hand opens first)
	const std::string book = p.place("button \"notebook");
	p.say("move " + book);
	p.say("click");
	const std::string over = p.say("move 1100,650");
	CHECK_MESSAGE(has(over, "over the open notebook"), over);
	CHECK(!has(over, "bench's square"));
	CHECK(has(p.say("move 400,600"), "over the bench's square")); // (beside it the bench is pressed)
	p.menu(); // (Stage 779: by the clock's pill again)
	p.say("move " + p.place("button \"notebook"));
	p.say("click"); // (shut)
	CHECK(has(p.say("move 1100,650"), "over the bench's square"));
}

TEST_CASE("hand player: a thing with nothing to call it is told as one, and the check for internal names finds one (Stage 1039)") {
	Blind b("fizz");
	const std::vector<lab::a11y::Element> tree = b.t->ui().elements();
	CHECK(leaked("button item:jar", tree) == "item:jar");
	CHECK(leaked(b.t->look(), tree) == "");
	CHECK(b.menu() != ""); // (Stage 779: pause in the clock's menu)
	CHECK(has(b.t->look(), "button \"pause\"")); // (one word is a label, drawn as it is)
}

// (Stage 1349, Playtest round 2 on bff954172) with something in the hand, the hand on a vessel tells what it is over, as
// with an empty hand: job's player took up the iron's pipette and pointed at the cuvettes, and was told "Nothing that can
// be told changed" over both (an empty hand: "empty cuvette, for x = 0.5"); holding something is when one chooses where
// to pour
TEST_CASE("hand player: at a person's pace: with a pipette in hand, pointing at each cuvette tells which it is, its label as with an empty hand (Stage 1349)") {
	Blind b("job");
	const auto middle = [&](const char *name) { // (where the screen has it: a hand points there)
		for (const lab::a11y::Element &e : b.t->ui().elements()) {
			if (e.name == name) {
				return std::to_string(static_cast<int>(e.x + e.w / 2)) + "," + std::to_string(static_cast<int>(e.y + e.h / 2));
			}
		}
		FAIL("not on the screen: " << name);
		return std::string();
	};
	const std::string m5 = middle("item:m5"), m1 = middle("item:m1");
	const std::string empty = b.say("move " + m5);
	INFO("an empty hand on m5: " << empty);
	REQUIRE(has(empty, "x = 0.5"));
	b.say("move " + m1);
	b.say("move " + middle("item:pfe")); // the iron's pipette taken up
	b.say("click");
	for (const auto &[at, words] : { std::pair{ m5, "x = 0.5" }, std::pair{ m1, "x = 0.1" } }) {
		const std::string told = b.say("move " + at);
		INFO("with the pipette, on " << words << ": " << told);
		CHECK(has(told, words));
		CHECK_FALSE(has(told, "Nothing that can be told changed"));
	}
}

// (Stage 1349, Playtest round 2 on bff954172) a side panel pinned is told: an open panel and a pinned one both read
// "selected", and the press that pins or unpins said nothing changed; job's player pinned the supplies unknowing, and
// they covered step 5's beaker
TEST_CASE("hand player: at a person's pace: the press on a booknote that pins its panel says it is pinned, and the press that unpins says so (Stage 1349)") {
	Blind b("job");
	std::string at;
	for (const lab::a11y::Element &e : b.t->ui().elements()) {
		if (e.name == "booknote:supplies") {
			at = std::to_string(static_cast<int>(e.x + e.w / 2)) + "," + std::to_string(static_cast<int>(e.y + e.h / 2));
		}
	}
	REQUIRE_FALSE(at.empty());
	const std::string over = b.say("move " + at);
	INFO("the hand on it: " << over);
	CHECK_FALSE(has(over, "pinned open"));
	const std::string pinned = b.say("click");
	INFO("pressed: " << pinned);
	CHECK(has(pinned, "pinned open"));
	const std::string unpinned = b.say("click");
	INFO("pressed again: " << unpinned);
	CHECK_FALSE(has(unpinned, "Nothing that can be told changed"));
	CHECK(has(unpinned, "not pinned"));
}

TEST_CASE("hand player: pointed at, a vessel's label is told, not the bench's square behind it, and pressed it opens what it has to say (Stage 1438)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/fizz.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	catalogued(*ui);
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
	REQUIRE_MESSAGE(ui->choose("pour_apart", why), why);
	lab::HandPlayer t(std::move(ui), lab::TextLimits{}, "test");
	const std::vector<lab::a11y::Element> tree = t.ui().elements();
	const auto goal = std::find_if(tree.begin(), tree.end(), [](const lab::a11y::Element &e) { return e.name == "label:cup_c:goal"; });
	REQUIRE(goal != tree.end());
	const std::string there = t.act("move " + std::to_string(static_cast<int>(goal->x + goal->w / 2)) + "," + std::to_string(static_cast<int>(goal->y + goal->h / 2)));
	CHECK_MESSAGE(has(there, "over label \"cup c label\", goal, not met"), there);
	const std::string opened = t.act("click");
	CHECK_MESSAGE(has(opened, "what counts"), opened);
}

TEST_CASE("hand player: the last thing pointed at gone with Supplies' tab, the details read no thing past the screen's own (Stage 1438)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/fizz.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	std::vector<std::string> wrong;
	const struct Sink {
		~Sink() { chem::set_error_sink({}); }
	} sink;
	chem::set_error_sink([&](const char *message) { wrong.emplace_back(message); });
	lab::HandPlayer t(std::move(ui), lab::TextLimits{}, "test");
	const auto to = [&](const std::string &name) {
		const std::vector<lab::a11y::Element> tree = t.ui().elements();
		const auto e = std::find_if(tree.begin(), tree.end(), [&](const lab::a11y::Element &x) { return x.name == name; });
		REQUIRE_MESSAGE(e != tree.end(), name);
		t.act("move " + std::to_string(static_cast<int>(e->x + e->w / 2)) + "," + std::to_string(static_cast<int>(e->y + e->h / 2)));
	};
	to("booknote:supplies");
	t.act("wait 1"); // (Stage 1326: a rested booknote opens after its rest, and slides)
	to("tab:parts");
	const std::string parts = t.act("click");
	CHECK_MESSAGE(has(parts, "monitor"), parts);
	CHECK_MESSAGE(wrong.empty(), (wrong.empty() ? std::string() : wrong.front()));
}
