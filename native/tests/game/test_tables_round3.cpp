// Stage 1712, the second review's mends and the Judge's rules for the third pass (GAME_SPEC §13.33): one panel at the right, Escape by one list,
// a name's card that belongs to the panel, a page to a table by the one ease; each test is made to FAIL with its mend taken out (the TDD lists
// the line each fails on).
#include "reference_hand.hpp"

#include "lab/play.hpp"
#include "lab/verify.hpp"
#include "lab/right_panel.hpp"
#include "lab/tutorial.hpp"

#include <filesystem>
#include <functional>
#include <fstream>
#include <map>
#include <sstream>

using namespace refbody;

namespace {

// the heading of the panel's body (under its two rows of buttons): the one to watch fade, a text no other page has
std::string strongest(Hand &hand, int &alpha) {
	const lab::DrawList &list = hand.ui->draw();
	std::string best;
	alpha = 0;
	for (const lab::DrawCommand &c : list.commands) {
		if (c.type != lab::DrawCommand::Text || c.x < 1340.0f || c.y < 245.0f || c.y > 300.0f) {
			continue;
		}
		const int a = static_cast<int>(c.color & 0xffu);
		if (a > alpha) {
			alpha = a;
			best = list.text.c_str() + c.first;
		}
	}
	return best;
}

// the press on BUTTON, sampled on EVERY frame from the click's own (the frame the pointer goes down) on: the strength of TEXT each frame
std::vector<int> fade_from_press(Hand &hand, const std::string &button, const std::string &text) {
	float px = 0.0f, py = 0.0f;
	REQUIRE_MESSAGE(hand.seen(button, px, py), button);
	hand.glide(px, py, 0.4);
	hand.pause(0.1);
	REQUIRE_MESSAGE(hand.ui->name_at(hand.x, hand.y) == button, hand.ui->name_at(hand.x, hand.y));
	std::vector<int> a;
	hand.held = true;
	hand.frame();
	hand.held = false;
	a.push_back(std::max(0, hand.alpha_of(text)));
	for (int k = 0; k < 40; ++k) {
		hand.frame();
		a.push_back(std::max(0, hand.alpha_of(text)));
	}
	return a;
}

void check_eased(const std::vector<int> &a, int full, const std::string &what) {
	REQUIRE(full > 0);
	int between = 0;
	for (size_t k = 0; k < a.size(); ++k) {
		between += a[k] > 0 && a[k] < full ? 1 : 0;
		if (k > 0) {
			INFO(what, ": frame ", k, ": ", a[k - 1], " to ", a[k]);
			CHECK(std::abs(a[k] - a[k - 1]) <= full / 4 + 1);
		}
	}
	CHECK_MESSAGE(between >= 4, what << ": the intermediate strengths seen: " << between << " (a jump has none)");
	CHECK(a.front() > 0); // (still there on the press's own frame)
	CHECK(a.back() == 0);
}

} // namespace

TEST_CASE("tables round 3: a page change fades the outgoing list on every frame from the click, none after it (SM1) (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	hand.press("booknote:tables");
	hand.pause(0.8);
	hand.press("tables:compounds");
	hand.pause(0.8);
	int full = 0;
	const std::string probe = strongest(hand, full);
	REQUIRE_FALSE(probe.empty());
	check_eased(fade_from_press(hand, "tables:densities", probe), full, "the list to the densities");
}

TEST_CASE("tables round 3: from an open compound's page to a table the page fades out as any page does, no list drawn in its place (SM1) (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	hand.press("booknote:tables");
	hand.pause(0.8);
	hand.press("tables:compounds");
	hand.pause(0.5);
	const std::vector<std::string> rows = hand.ui->compendium_rows();
	REQUIRE(!rows.empty());
	hand.press("compendium:open:" + rows.front());
	hand.pause(0.8);
	REQUIRE(hand.ui->compendium_page() == rows.front());
	int full = 0;
	const std::string probe = strongest(hand, full);
	REQUIRE_FALSE(probe.empty());
	const int list_before = hand.count_prefix("Compounds you have met");
	check_eased(fade_from_press(hand, "tables:densities", probe), full, "the page to the densities");
	CHECK(list_before == 0);
	// the list never shows, going out, in the page's place: replay it and look at every frame for the list's heading
	Hand again;
	again.remember(progress_of(many(), {}));
	again.pause(0.5);
	again.press("booknote:tables");
	again.pause(0.8);
	again.press("tables:compounds");
	again.pause(0.5);
	again.press("compendium:open:" + rows.front());
	again.pause(0.8);
	float px = 0.0f, py = 0.0f;
	REQUIRE(again.seen("tables:densities", px, py));
	again.glide(px, py, 0.4);
	again.pause(0.1);
	again.held = true;
	again.frame();
	again.held = false;
	int heading = 0;
	for (int k = 0; k < 20; ++k) {
		again.frame();
		heading += again.count_prefix("Compounds you have met");
	}
	CHECK_MESSAGE(heading == 0, "the list's heading drawn " << heading << " times while the page went out");
}

TEST_CASE("tables round 3: sliding shut, a press where a button was is the bench's: the panel's page is the one it had (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	float hx = 0.0f, hy = 0.0f;
	REQUIRE(hand.seen("booknote:tables", hx, hy));
	hand.press("booknote:tables");
	hand.pause(0.8);
	REQUIRE(hand.seen("tables:densities"));
	// the panel is shut (Escape) and starts to slide away; at the point the densities' button is drawn, a few frames in, a press
	hand.glide(900.0f, 700.0f, 0.4);
	hand.ui->key(lab::Ui::KeyEscape);
	float bx = 0.0f, by = 0.0f;
	for (int k = 0; k < 40; ++k) {
		hand.frame();
		const double share = hand.ui->booknotes_state().drawn[2];
		if (share > 0.2 && share < 0.8 && hand.seen("tables:densities", bx, by) && bx < 1900.0f) {
			break;
		}
	}
	const double share = hand.ui->booknotes_state().drawn[2];
	REQUIRE_MESSAGE((share > 0.0 && share < 1.0), "sliding: " << share);
	REQUIRE(hand.seen("tables:densities", bx, by));
	hand.x = bx;
	hand.y = by;
	hand.held = true;
	hand.frame();
	hand.held = false;
	hand.frame();
	hand.glide(900.0f, 700.0f, 0.2);
	hand.pause(1.0);
	// the panel opened again by its handle: its page is the one it had (a press the sliding panel took would have turned it to the densities)
	hand.press("booknote:tables");
	hand.pause(0.8);
	REQUIRE(hand.seen("tables:densities"));
	bool densities_page = false;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		densities_page = densities_page || e.name.rfind("reference:densities:", 0) == 0;
	}
	CHECK_FALSE(densities_page);
}

TEST_CASE("tables round 3: ONE panel at the right: the notices and the tables each ease the other shut and come back as they were, both ways (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	hand.press("booknote:tables");
	hand.pause(0.8);
	hand.press("tables:densities");
	hand.pause(0.6);
	const auto densities_rows = [&] {
		int n = 0;
		for (const lab::a11y::Element &e : hand.ui->elements()) {
			n += e.name.rfind("reference:densities:", 0) == 0 ? 1 : 0;
		}
		return n;
	};
	const int rows = densities_rows();
	REQUIRE(rows > 0);
	// the tables open, the notices opened: the tables shut (slid away), the notices are the ones standing
	hand.press("booknote:clock"); // (the clock's menu pinned by a press: it takes the tables' pin; the route by a rest is the next case)
	hand.press("notices");
	hand.glide(900.0f, 700.0f, 0.4); // (off the clock's menu, which hid the panel while the hand was in it: the panel does not come back over the notices)
	hand.pause(1.0);
	CHECK(hand.seen("notices:close"));
	CHECK_FALSE(hand.seen("tables:densities"));
	CHECK(densities_rows() == 0);
	hand.glide(900.0f, 700.0f, 0.4); // (the clock's menu, where the notices were opened, shut behind the hand)
	hand.pause(0.8);
	hand.press("notices"); // (the notices' own button shuts them: they are the ones standing)
	hand.pause(0.4);
	CHECK_FALSE(hand.seen("notices:close"));
	hand.press("notices");
	hand.pause(0.4);
	REQUIRE(hand.seen("notices:close"));
	// the tables' handle pressed over the notices: the notices shut, the tables back as they were (its page), its body pressed down to the notices' foot
	hand.press("booknote:tables");
	hand.pause(0.8);
	CHECK_FALSE(hand.seen("notices:close"));
	CHECK(hand.seen("tables:densities"));
	CHECK(densities_rows() == rows);
	hand.press("tables:compounds");
	hand.pause(0.5);
	CHECK(hand.seen("compendium:search"));
	// a rest on the handle opens nothing: the notices open, the pointer rests on the handle, and they stay
	hand.press("booknote:clock");
	hand.press("notices");
	hand.pause(0.5);
	REQUIRE(hand.seen("notices:close"));
	float hx = 0.0f, hy = 0.0f;
	REQUIRE(hand.seen("booknote:tables", hx, hy));
	hand.glide(hx, hy, 0.5);
	hand.pause(1.0);
	CHECK(hand.seen("notices:close"));
	CHECK_FALSE(hand.seen("tables:compounds"));
}

TEST_CASE("tables round 3: a name in the panel's page has its card, and the panel stays while the pointer goes to it; its element name opens (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	hand.press("booknote:tables");
	hand.pause(0.8);
	REQUIRE(hand.seen("tables:compounds"));
	hand.press("tables:compounds");
	hand.pause(0.5);
	hand.press("compendium:open:" + hand.ui->compendium_rows().front());
	hand.pause(0.8);
	std::string name;
	float nx = 0.0f, ny = 0.0f;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (name.empty() && (e.name.rfind("name:", 0) == 0 || e.name.rfind("element:", 0) == 0) && e.x >= 1340.0f && e.x + e.w < 1900.0f) {
			name = e.name;
			nx = e.x + 0.5f * e.w;
			ny = e.y + 0.5f * e.h;
		}
	}
	REQUIRE_MESSAGE(!name.empty(), "a name on the page");
	hand.glide(nx, ny, 0.4);
	hand.pause(0.8);
	REQUIRE_MESSAGE(!hand.cards.empty(), "the name's card opened");
	const lab::Ui::NameCardView card = hand.cards.front();
	CHECK(card.x + card.w <= 1340.0f + 1.0f); // (to the panel's left)
	hand.glide(card.x + 0.5f * card.w, card.y + 0.5f * card.h, 0.6);
	hand.pause(0.8);
	const lab::Ui::Booknotes held = hand.ui->booknotes_state();
	CHECK((held.open[2] == 6 || held.open[3] == 6)); // (the panel still the open one: Tables)
	CHECK(hand.seen("tables:compounds"));
	CHECK_FALSE(hand.cards.empty());
	// the card's door to the page, on the card beside the panel, pressed: its page opens in the panel
	std::string element;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (element.empty() && e.name.rfind("page:open:", 0) == 0 && e.x + e.w < 1340.0f && e.x >= card.x - 1.0f) {
			element = e.name;
		}
	}
	{
		std::string seen_names;
		for (const lab::a11y::Element &e : hand.ui->elements()) {
			seen_names += e.x < 1340.0f && (e.name.find("element") != std::string::npos || e.name.find("card") != std::string::npos || e.name.find("name") != std::string::npos) ? e.name + " " : "";
		}
		INFO("names left of the panel: ", seen_names, " card at ", card.x, ",", card.y, " ", card.w, "x", card.h);
		REQUIRE_MESSAGE(!element.empty(), "an element's name on the card");
	}
	hand.press(element);
	hand.pause(0.8);
	CHECK(hand.ui->compendium_page().rfind("element:", 0) == 0);
	CHECK(hand.seen("tables:compounds"));
}

TEST_CASE("tables round 3: Escape goes through the ONE list of what is open, innermost first: each that can be opened here is, and the panel stays until the last (Stage 1712)") {
	Hand first;
	first.remember(progress_of(many(), {}));
	first.pause(0.5);
	const std::vector<std::pair<std::string, bool>> list = first.ui->escape_takers();
	REQUIRE(list.size() >= 20);
	for (const auto &t : list) {
		CHECK_MESSAGE(!t.second, t.first << " open on a fresh bench");
	}
	const auto open_names = [](Hand &hand) {
		std::vector<std::string> out;
		for (const auto &t : hand.ui->escape_takers()) {
			if (t.second) {
				out.push_back(t.first);
			}
		}
		return out;
	};

	// each opener, by name in the list: a hand's own way to open it
	std::map<std::string, std::function<void(Hand &)>> openers;
	openers["compendium search"] = [](Hand &hand) {
		hand.press("tables:compounds");
		hand.press("compendium:search");
	};
	openers["page"] = [](Hand &hand) {
		hand.press("tables:compounds");
		const std::vector<std::string> rows = hand.ui->compendium_rows();
		hand.press("compendium:open:" + rows.front());
	};
	openers["source box"] = [](Hand &hand) {
		hand.press("tables:densities");
		std::string cite;
		for (const lab::a11y::Element &e : hand.ui->elements()) {
			cite = cite.empty() && e.name.rfind("reference:densities:cite:", 0) == 0 ? e.name : cite;
		}
		REQUIRE(!cite.empty());
		hand.press(cite);
	};
	openers["supplies or storage search"] = [](Hand &hand) {
		float sx = 0.0f, sy = 0.0f;
		if (!hand.seen("search:supplies")) {
			REQUIRE(hand.seen("booknote:supplies", sx, sy));
			hand.glide(sx, sy, 0.4);
			hand.pause(0.8);
		}
		hand.press("search:supplies");
	};
	openers["calculator field"] = [](Hand &hand) { // (the notebook's own calculator, a field clicked in it)
		hand.press("booknote:clock");
		hand.press("notebook");
		hand.press("notebook:tab:calculator");
		hand.press("notebook:calc:field:0");
	};
	openers["note field"] = [](Hand &hand) {
		hand.press("booknote:clock");
		hand.press("notebook");
		float x = 0.0f, y = 0.0f;
		std::string field;
		for (const lab::a11y::Element &e : hand.ui->elements()) {
			field = field.empty() && e.name.rfind("notebook:write:", 0) == 0 ? e.name : field;
		}
		REQUIRE_MESSAGE(!field.empty(), "a note's write row");
		REQUIRE(hand.seen(field, x, y));
		hand.press(field);
	};
	openers["experiments' list"] = [](Hand &hand) { // (as a play's hand opens it: no press outside the panel)
		lab::Play p;
		std::string why;
		REQUIRE_MESSAGE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"to": "menu:experiments", "button": "click"}]})", p, why), why);
		while (p.next(*hand.ui)) {
			hand.frame();
		}
	};
	const std::vector<std::string> before = { "calculator field", "note field" }; // (opened in the notebook first, the panel's handle pressed after)
	// those the list names that this test has no hand's way to open: named here so a NEW name in the list that is in neither fails
	const std::vector<std::string> owed = { "relabel field", "ring", "tutorial author's field", "inspector field", "author's name", "tubing being laid", "prediction field", "report field",
		"planner field", "pour menu", "part or goal editor", "brush", "line in hand", "probe in hand", "camera frame in hand", "part in hand", "chips", "vessel in hand" };
	for (const auto &t : list) {
		const bool known = openers.count(t.first) != 0 || std::find(owed.begin(), owed.end(), t.first) != owed.end();
		CHECK_MESSAGE(known, "a taker of Escape in the list with no opener in this test and not named owed: " << t.first);
	}
	for (const auto &[name, open] : openers) {
		const bool listed = std::any_of(list.begin(), list.end(), [&](const auto &t) { return t.first == name; });
		CHECK_MESSAGE(listed, "an opener for a name the list does not hold: " << name);
	}
	for (const auto &[name, open] : openers) {
		INFO("taker: ", name);
		Hand hand;
		hand.remember(progress_of(many(), {}));
		hand.pause(0.5);
		const bool opened_first = std::find(before.begin(), before.end(), name) != before.end();
		if (opened_first) {
			open(hand);
			hand.pause(0.5);
		}
		hand.press("booknote:tables");
		hand.pause(0.8);
		REQUIRE(hand.seen("tables:compounds"));
		if (!opened_first) {
			open(hand);
		}
		hand.pause(0.8);
		const std::vector<std::string> now = open_names(hand);
		CHECK_MESSAGE(std::find(now.begin(), now.end(), name) != now.end(), name << " not open after its opener; open: " << now.size());
		if (name == "experiments' list") {
			hand.glide(900.0f, 600.0f, 0.4);
			hand.pause(0.8);
		}
		hand.ui->key(lab::Ui::KeyEscape);
		hand.pause(0.8);
		const std::vector<std::string> after = open_names(hand);
		CHECK_MESSAGE(std::find(after.begin(), after.end(), name) == after.end(), name << " still open after Escape");
		const lab::Ui::Booknotes held = hand.ui->booknotes_state();
		CHECK_MESSAGE((held.open[2] == 6 || held.open[3] == 6), name << ": the panel shut with the first Escape, the taker's");
		hand.ui->key(lab::Ui::KeyEscape);
		hand.pause(0.8);
		CHECK_MESSAGE(open_names(hand).empty(), name << ": something still open at the second Escape");
		CHECK_FALSE(hand.seen("tables:compounds"));
	}
}

TEST_CASE("tables round 3: a new place that takes Escape in the screen's sources is not in the list until it is put there (Stage 1712)") {
	// the places in native/game/src/ui_*.cpp that name KeyEscape, counted: a taker added to type()'s chain changes a count and fails here until
	// it is put into Impl::escape_takers (the list) and this table
	const std::map<std::string, int> pinned = { { "ui_a11y.cpp", 2 }, { "ui_aids.cpp", 4 }, { "ui_author.cpp", 1 }, { "ui_compendium.cpp", 1 }, { "ui_compendium_page.cpp", 2 },
		{ "ui_controls.cpp", 3 }, { "ui_input.cpp", 10 }, { "ui_inspector.cpp", 1 }, { "ui_library.cpp", 1 }, { "ui_menu.cpp", 3 }, { "ui_packs.cpp", 2 }, { "ui_predict.cpp", 1 },
		{ "ui_reference.cpp", 1 }, { "ui_reports.cpp", 2 }, { "ui_settings.cpp", 3 }, { "ui_tubing.cpp", 1 }, { "ui_tutor_panel.cpp", 2 } };
	std::map<std::string, int> found;
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/native/game/src")) {
		const std::string file = f.path().filename().string();
		if (file.rfind("ui_", 0) != 0 || f.path().extension() != ".cpp" || file == "ui_tables.cpp") {
			continue;
		}
		std::ifstream in(f.path());
		std::ostringstream all;
		all << in.rdbuf();
		const std::string text = all.str();
		int n = 0;
		for (size_t at = text.find("KeyEscape"); at != std::string::npos; at = text.find("KeyEscape", at + 1)) {
			++n;
		}
		if (n > 0) {
			found[file] = n;
		}
	}
	CHECK_MESSAGE(found == pinned, "a place that takes Escape was added or taken away: put it in Impl::escape_takers (ui_tables.cpp), its opener in test_tables_round3.cpp, then its count here");
}

TEST_CASE("tables round 3: a calculator's field clicked and the notebook shut leaves no field in view: the panel's first Escape shuts it (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	hand.press("booknote:clock");
	hand.press("notebook");
	hand.press("notebook:tab:calculator");
	hand.press("notebook:calc:field:0");
	REQUIRE(hand.seen("notebook:calc:field:0"));
	hand.press("notebook:close");
	hand.pause(0.5);
	REQUIRE_FALSE(hand.seen("notebook:calc:field:0"));
	hand.press("booknote:tables");
	hand.pause(0.8);
	REQUIRE(hand.seen("tables:compounds"));
	for (const auto &t : hand.ui->escape_takers()) {
		CHECK_MESSAGE(!t.second, t.first << " open with the notebook shut");
	}
	hand.ui->key(lab::Ui::KeyEscape);
	hand.pause(0.8);
	CHECK_FALSE(hand.seen("tables:compounds"));
}

TEST_CASE("tables round 3: the clock's menu opened by RESTING on its pill with the tables pinned, the notices pressed: they stay open when the hand leaves (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	hand.press("booknote:tables");
	hand.pause(0.8);
	hand.press("tables:densities");
	hand.pause(0.6);
	float cx = 0.0f, cy = 0.0f;
	REQUIRE(hand.seen("booknote:clock", cx, cy));
	hand.glide(cx, cy, 0.5);
	hand.pause(1.0); // (rested on the pill: the menu opens, the tables' pin under it)
	REQUIRE(hand.seen("notices"));
	hand.press("notices");
	hand.glide(900.0f, 700.0f, 0.5); // (the hand leaves the menu: the pinned panel, if it were still pinned, is shown again)
	hand.pause(1.5);
	CHECK(hand.seen("notices:close"));
	CHECK_FALSE(hand.seen("tables:densities"));
	// asked for again, the panel comes back as it was: its page the densities
	hand.press("booknote:tables");
	hand.pause(0.8);
	CHECK(hand.seen("tables:densities"));
	CHECK_FALSE(hand.seen("notices:close"));
}

TEST_CASE("tables round 3: a rest on the handle opens nothing (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	float hx = 0.0f, hy = 0.0f;
	REQUIRE(hand.seen("booknote:tables", hx, hy));
	hand.glide(hx, hy, 0.5);
	hand.pause(2.0);
	CHECK_FALSE(hand.seen("tables:elements"));
	CHECK(hand.ui->booknotes_state().open[2] != 6);
}

// the panel's states under every sequence of the events a player makes: the one function (lab/right_panel.hpp) and the screen it writes
TEST_CASE("tables round 3: thousands of seeded sequences of events: at most one panel open, the last asked for the one open, nothing opens unasked (Stage 1712)") {
	using lab::right_panel::Event;
	using lab::right_panel::State;
	const Event all[] = { Event::HandlePressed, Event::PageOpened, Event::NoticesPressed, Event::Escape, Event::CoverOpened, Event::CoverClosed };
	uint64_t seed = 12345;
	const auto rnd = [&seed](int n) {
		seed = seed * 6364136223846793005ull + 1442695040888963407ull;
		return static_cast<int>((seed >> 33) % static_cast<uint64_t>(n));
	};
	for (int run = 0; run < 3000; ++run) {
		State s;
		for (int k = 0; k < 12; ++k) {
			const Event e = all[rnd(6)];
			const State was = s;
			s = lab::right_panel::next(s, e);
			INFO("run ", run, " step ", k, " event ", static_cast<int>(e));
			REQUIRE_FALSE((s.shown() && s.notices)); // at most one panel open
			REQUIRE_FALSE((s.covered && !s.tables));
			if (e == Event::PageOpened) {
				REQUIRE(s.shown());
			}
			if (e == Event::NoticesPressed && !was.notices) {
				REQUIRE(s.notices);
				REQUIRE_FALSE(s.tables); // (the last asked for: the pin under it is gone)
			}
			if (e == Event::HandlePressed) { // acts on what is SHOWN: in sight it shuts, not in sight it opens, whatever is pinned
				REQUIRE(s.shown() == !was.shown());
			}
			if (e == Event::Escape) {
				REQUIRE((s.shown() == false));
				REQUIRE(s.notices == was.notices);
				REQUIRE(s.tables == (was.tables && !was.shown())); // (a pin hidden under the details is not Escape's to drop)
			}
			// nothing opens unasked
			// (the inbox's ruling) pinned turns on only by the handle or a page, also under a cover; shown only by those two, or by a cover's going where it was pinned before
			REQUIRE((!s.tables || was.tables || e == Event::HandlePressed || e == Event::PageOpened));
			REQUIRE((!s.shown() || was.shown() || e == Event::HandlePressed || e == Event::PageOpened || (e == Event::CoverClosed && was.tables)));
			REQUIRE((!s.notices || was.notices || e == Event::NoticesPressed));
		}
	}
}

TEST_CASE("tables round 3: seeded random presses at a person's pace: at most one panel is open on the screen and the last asked for stays (Stage 1712)") {
	uint64_t seed = 777;
	const auto rnd = [&seed](int n) {
		seed = seed * 6364136223846793005ull + 1442695040888963407ull;
		return static_cast<int>((seed >> 33) % static_cast<uint64_t>(n));
	};
	for (int run = 0; run < 6; ++run) {
		Hand hand;
		hand.remember(progress_of(many(), {}));
		hand.pause(0.5);
		int last = 0; // 0 none, 1 tables, 2 notices
		for (int k = 0; k < 8; ++k) {
			const int e = rnd(6);
			INFO("run ", run, " step ", k, " event ", e);
			if (e == 0) {
				hand.press("booknote:tables");
				last = last == 1 ? 0 : 1;
			} else if (e == 1) {
				if (!hand.seen("tables:compounds")) {
					hand.press("booknote:tables");
				}
				hand.press("tables:compounds");
				hand.press("compendium:open:" + hand.ui->compendium_rows().front());
				last = 1;
			} else if (e == 2) {
				float cx = 0.0f, cy = 0.0f;
				REQUIRE(hand.seen("booknote:clock", cx, cy));
				hand.glide(cx, cy, 0.4);
				hand.pause(1.0); // (the menu by a rest)
				if (hand.seen("notices")) {
					hand.press("notices");
					last = last == 2 ? 0 : 2;
				}
				hand.glide(900.0f, 700.0f, 0.4);
			} else if (e == 3) {
				const bool page = !hand.ui->compendium_page().empty();
				hand.ui->key(lab::Ui::KeyEscape); // (a page open: Escape goes back first, the panel stays)
				last = last == 1 && !page ? 0 : last;
			} else if (e == 5) {
				float dx = 0.0f, dy = 0.0f; // (the details by a rest: over what is pinned, asked for nothing of the panels at the right)
				REQUIRE(hand.seen("booknote:details", dx, dy));
				hand.glide(dx, dy, 0.4);
				hand.pause(1.2);
				hand.glide(900.0f, 700.0f, 0.4);
				hand.pause(0.8);
				if (last == 1) {
					hand.press("booknote:tables"); // (the pinned tables, under the details no more: one press shuts them, they are in sight)
					last = 0;
				}
			} else {
				float hx = 0.0f, hy = 0.0f;
				REQUIRE(hand.seen("booknote:tables", hx, hy));
				hand.glide(hx, hy, 0.4); // (a rest on the handle: nothing)
				hand.pause(0.8);
			}
			hand.glide(900.0f, 700.0f, 0.4);
			hand.pause(1.2);
			const bool tables = hand.seen("tables:compounds") || hand.seen("tables:elements"), notices = hand.seen("notices:close");
			CHECK_FALSE((tables && notices));
			CHECK(tables == (last == 1));
			CHECK(notices == (last == 2));
			if (tables == notices && last == 0) {
				continue;
			}
		}
	}
}

TEST_CASE("tables round 3: the panel open over the lab, a press on every place of it changes nothing in the lab, at 1x and zoomed (Stage 1712)") {
	for (const float zoom : { 1.0f, 2.5f }) {
		Hand hand("data/benches/battery.json");
		hand.remember(progress_of(many(), {}));
		hand.pause(0.5);
		if (zoom != 1.0f) {
			hand.ui->zoom(900.0f, 540.0f, zoom);
			hand.pause(0.5);
		}
		std::vector<std::pair<float, float>> tools, others; // (the jacks and clips where the bench shows them, before the panel covers them)
		for (const lab::a11y::Element &e : hand.ui->elements()) {
			if ((e.name.rfind("jack:", 0) == 0 || e.name.rfind("clip:", 0) == 0) && e.x > 1340.0f && e.x < 1860.0f && e.y > 92.0f && e.y < 1012.0f) {
				tools.emplace_back(e.x + 0.5f * e.w, e.y + 0.5f * e.h);
			} else if ((e.name.rfind("jack:", 0) == 0 || e.name.rfind("clip:", 0) == 0) && e.x > 100.0f && e.x < 1300.0f && e.y > 92.0f && e.y < 1012.0f) {
				others.emplace_back(e.x + 0.5f * e.w, e.y + 0.5f * e.h);
			}
		}
		hand.press("booknote:tables");
		hand.pause(0.8);
		REQUIRE(hand.seen("tables:compounds"));
		REQUIRE_MESSAGE((zoom != 1.0f || !tools.empty()), "a jack or a clip under the panel's place at 1x");
		const auto lab_of = [&] { return nlohmann::json::parse(hand.ui->resume_point()).at("save").dump(); };
		const std::string before = lab_of();
		int presses = 0;
		for (float y = 120.0f; y < 1000.0f; y += 40.0f) {
			for (float x = 1360.0f; x < 1880.0f; x += 40.0f) {
				hand.ui->pointer(x, y, false);
				hand.ui->pointer(x, y, true);
				hand.ui->pointer(x, y, false);
				++presses;
				if (!hand.seen("tables:compounds") && !hand.seen("tables:elements")) {
					hand.press("booknote:tables"); // (a press on a button's row may have shut nothing; if it did, ask for it again)
				}
			}
		}
		for (const auto &[tx, ty] : tools) { // (a press, a drag and a release on each tool under the panel)
			hand.ui->pointer(tx, ty, false);
			hand.ui->pointer(tx, ty, true);
			hand.ui->pointer(tx - 30.0f, ty - 30.0f, true);
			hand.ui->pointer(tx - 30.0f, ty - 30.0f, false);
			if (!others.empty()) { // (a lead begun on that tool would end on this one: a wire, and the lab's save would differ)
				hand.ui->pointer(others.front().first, others.front().second, false);
				hand.ui->pointer(others.front().first, others.front().second, true);
				hand.ui->pointer(others.front().first, others.front().second, false);
			}
			++presses;
			if (!hand.seen("tables:compounds") && !hand.seen("tables:elements")) {
				hand.press("booknote:tables");
			}
		}
		CHECK(presses > 100);
		INFO("zoom ", zoom);
		CHECK(lab_of() == before);
	}
}

TEST_CASE("tables round 3: a row pressed in the NOTEBOOK's own densities table turns the notebook to the page as before; the panel does not open (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	hand.press("booknote:clock");
	hand.press("notebook");
	hand.press("notebook:tab:reference");
	hand.press("notebook:ref:densities");
	hand.pause(0.5);
	std::string row;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		row = row.empty() && e.name.rfind("reference:densities:", 0) == 0 && e.role == lab::a11y::Role::Row ? e.name : row;
	}
	REQUIRE_MESSAGE(!row.empty(), "a density row in the notebook");
	hand.press(row);
	hand.pause(0.8);
	CHECK(hand.ui->compendium_page() != "");
	CHECK(hand.seen("notebook:tab:reference")); // (the notebook still open, on the page)
	CHECK_FALSE(hand.seen("tables:compounds")); // (the same page not shown twice, side by side)
}

TEST_CASE("tables round 3: the tables' play (data/plays/tables_tab.json) reaches every step: its panel opens by the press it makes (Stage 1712)") {
	Hand hand("data/benches/lab.json");
	lab::Play play;
	std::string why;
	REQUIRE_MESSAGE(lab::Play::read(pupil::read("data/plays/tables_tab.json"), play, why), why);
	bool opened = false;
	for (int i = 0; i < 4000 && play.next(*hand.ui); ++i) {
		hand.frame();
		opened = opened || (play.mark() == "open" && hand.seen("tables:elements"));
	}
	CHECK_MESSAGE(opened, "the panel is open during the play's 'open' step");
	CHECK(play.over());
	CHECK_MESSAGE(play.missed().empty(), "not reached: " << play.missed());
}

TEST_CASE("tables round 3: the tables pinned and the details over them: ONE press on the handle brings them, one more shuts them (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	hand.press("booknote:tables");
	hand.pause(0.8);
	REQUIRE(hand.seen("tables:elements"));
	float dx = 0.0f, dy = 0.0f;
	REQUIRE(hand.seen("booknote:details", dx, dy));
	hand.glide(dx, dy, 0.5);
	hand.pause(1.5); // (the details by their rest: over the pinned tables)
	REQUIRE_FALSE(hand.seen("tables:elements"));
	hand.press("booknote:tables");
	hand.pause(0.8);
	CHECK(hand.seen("tables:elements")); // (what is asked for is in sight after one press)
	hand.press("booknote:tables");
	hand.pause(0.8);
	CHECK_FALSE(hand.seen("tables:elements")); // (and shut after the next)
}

TEST_CASE("tables round 3: a pour chip lying over the open panel is in front of it: a press on it pours, the vessel stays in the hand, the pinned menu closes (Stage 1712)") {
	nlohmann::json b = { { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 } } } };
	b["items"] = nlohmann::json::array({
			{ { "id", "mix" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 50 }, { "wall", "glass" }, { "wall_g", 40 }, { "at", { 8, 12 } },
				{ "contents", { { "water", { { "g", 20 } } } } } },
			{ { "id", "flask" }, { "kind", "vessel" }, { "glassware", "conical_flask" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 80 }, { "at", { 42, 12 } } },
	});
	// the chip over the panel's place, pressed with the vessel in the hand, with the panel open and without it: what the screen shows after is the same
	const auto run = [&](const bool panel_open, const bool pinned, const bool cancel, std::string &chip_out) {
		Hand hand;
		std::string why;
		hand.ui = lab::Ui::open(b.dump(), why);
		REQUIRE_MESSAGE(hand.ui != nullptr, why);
		hand.ui->whole_view();
		hand.remember(progress_of(many(), {}));
		hand.pause(0.5);
		if (panel_open) {
			hand.press("booknote:tables");
			hand.pause(0.8);
			REQUIRE(hand.seen("tables:elements"));
		}
		float mx = 0.0f, my = 0.0f, fx = 0.0f, fy = 0.0f;
		REQUIRE(hand.seen("item:mix", mx, my));
		REQUIRE(hand.seen("item:flask", fx, fy));
		hand.glide(mx, my, 0.5);
		hand.click(); // (taken up by a click: in the hand, carried over the other)
		hand.glide(fx, fy, 0.8);
		hand.pause(0.8);
		if (pinned) { // (the menu pinned by the right button, as a person opens it)
			hand.ui->pointer(hand.x, hand.y, false, lab::Ui::ModRight);
			hand.ui->pointer(hand.x, hand.y, true, lab::Ui::ModRight);
			hand.ui->frame(1.0 / 60.0);
			hand.ui->pointer(hand.x, hand.y, false, lab::Ui::ModRight);
			hand.pause(0.5);
		}
		std::string chip;
		float cx = 0.0f, cy = 0.0f;
		for (const lab::a11y::Element &e : hand.ui->elements()) {
			if (chip.empty() && e.name.rfind("panel:", 0) == 0 && (e.name == "panel:cancel") == cancel && e.name.rfind("panel:slider", 0) != 0 && e.x + 0.5f * e.w > 1340.0f) {
				chip = e.name;
				cx = e.x + 0.5f * e.w;
				cy = e.y + 0.5f * e.h;
			}
		}
		REQUIRE_MESSAGE(!chip.empty(), "a chip lying over the panel's place");
		chip_out = chip;
		hand.glide(cx, cy, 0.4);
		REQUIRE_MESSAGE(hand.ui->name_at(hand.x, hand.y) == chip, hand.ui->name_at(hand.x, hand.y));
		hand.click();
		hand.pause(0.5);
		std::ostringstream o;
		o << "busy " << hand.ui->hand_busy() << " msg [" << hand.ui->message() << "]";
		for (const lab::a11y::Element &e : hand.ui->elements()) {
			o << (e.name.rfind("panel:", 0) == 0 ? " " + e.name : std::string());
		}
		for (const lab::ItemView &v : hand.ui->lab().view().items) {
			o << " " << v.id << " " << std::lround(v.liquid_ml * 10.0); // (a tenth of a mL: the clock differs by the panel's own presses)
		}
		return o.str();
	};
	for (const bool cancel : { false, true }) { // (a chip that acts, and "cancel": the vessel is still in the hand after it)
	for (const bool pinned : { false, true }) {
		INFO("pinned menu: ", pinned, " cancel: ", cancel);
		std::string chip, chip_without;
		const std::string with = run(true, pinned, cancel, chip), without = run(false, pinned, cancel, chip_without);
		INFO("chip ", chip, " / ", chip_without);
		CHECK(chip == chip_without);
		CHECK(with.find("no place to set a thing down") == std::string::npos);
		CHECK(with == without);
	}
	}
}
TEST_CASE("tables round 3: things CARRIED and let go over the open panel: a line from a port or a sense, a camera's frame, a cabinet's part, a supply, a condenser's outlet: each was in the hand, and the lab is as it was, at 1x and zoomed (Stage 1712)") {
	// (a lead has no release: it begins and ends on presses, so a lead onto a jack under the panel is the press test above's, not a drag's)
	struct Take {
		std::string bench, what;
		bool supplies; // taken from the cabinet's drawer
		std::string tab;
	};
	const std::vector<Take> takes = {
		{ "data/benches/lab.json", "port:monitor1", false, "" },
		{ "data/benches/lab.json", "sense:monitor1", false, "" },
		{ "data/benches/lab.json", "frame:camera", false, "" },
		{ "data/benches/lab.json", "drawer:alarm", true, "tab:parts" },
		{ "data/benches/lab.json", "item:chalk", true, "" },
		{ "data/benches/demo.json", "outlet:condenser", false, "" },
	};
	for (const Take &t : takes) {
		for (const float zoom : { 1.0f, 2.5f }) {
			INFO(t.what, " at zoom ", zoom);
			lab::Pupil p;
			std::string why;
			p.ui = lab::Ui::open(pupil::read(t.bench), why);
			REQUIRE_MESSAGE(p.ui != nullptr, why);
			p.frames(2);
			REQUIRE_MESSAGE(p.click("pause", why), why);
			p.frames(2);
			if (t.bench.find("lab.json") != std::string::npos) {
				REQUIRE_MESSAGE(p.drag("item:flask", "square:25,27", why), why);
				REQUIRE_MESSAGE(p.drag("drawer:monitor", "square:15,16", why), why);
				REQUIRE_MESSAGE(p.ui->lab().command(R"({"do":"place","item":"camera","at":[17,1]})", why), why);
			}
			p.ui->whole_view();
			p.frames(3);
			Hand hand;
			hand.ui = std::move(p.ui);
			hand.remember(progress_of(many(), {}));
			hand.pause(0.5);
			hand.press("booknote:tables");
			hand.pause(0.8);
			REQUIRE(hand.seen("tables:elements"));
			if (t.supplies) {
				hand.press("booknote:supplies");
				hand.pause(0.8);
				if (!t.tab.empty()) {
					hand.press(t.tab);
				}
			}
			float px = 0.0f, py = 0.0f;
			REQUIRE_MESSAGE(hand.seen(t.what, px, py), "not on the screen");
			if (zoom != 1.0f) {
				hand.ui->zoom(px, py, zoom);
				hand.pause(0.5);
				REQUIRE_MESSAGE(hand.seen(t.what, px, py), "not on the screen, zoomed");
			}
			const auto lab_of = [&] { return nlohmann::json::parse(hand.ui->resume_point()).at("save").dump(); };
			const auto count = [&] { return hand.ui->lab().view().items.size(); };
			const std::string before = lab_of();
			const size_t items = count();
			hand.glide(px, py, 0.6);
			hand.pause(0.1);
			hand.held = true;
			hand.frame();
			hand.glide(1600.0f, 600.0f, 0.9); // (carried onto the open panel)
			hand.pause(0.2);
			REQUIRE_MESSAGE(hand.ui->hand_busy(), "in the hand before the release");
			REQUIRE_MESSAGE(hand.seen("tables:elements"), "the panel open under what is carried");
			hand.held = false;
			hand.ui->pointer(hand.x, hand.y, false); // (the release, no frame after it)
			CHECK_MESSAGE(count() == items, "a supply's copy is gone with the release itself, not at the frame's end");
			hand.frame();
			hand.pause(0.5);
			CHECK_FALSE(hand.ui->hand_busy());
			CHECK(hand.seen("tables:elements"));
			CHECK_MESSAGE(lab_of() == before, "the lab as it was");
		}
	}
}
