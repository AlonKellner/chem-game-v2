// Stage 1712, the second review's mends and the Judge's rules for the third pass (GAME_SPEC §13.33): one panel at the right, Escape by one list,
// a name's card that belongs to the panel, a page to a table by the one ease; each test is made to FAIL with its mend taken out (the TDD lists
// the line each fails on).
#include "reference_hand.hpp"

#include "lab/play.hpp"
#include "lab/verify.hpp"
#include "lab/right_panel.hpp"
#include "lab/tutorial.hpp"

#include <array>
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
	// (Stage 1714: the card has no door of its own; the name it is of opens the page) back on the name, and a click
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		CHECK_MESSAGE(e.name.rfind("page:open:", 0) != 0, e.name);
	}
	REQUIRE(name.rfind("element:", 0) == 0);
	hand.glide(nx, ny, 0.6);
	hand.pause(0.3);
	REQUIRE(hand.ui->name_at(hand.x, hand.y) == name);
	hand.click();
	hand.pause(0.8);
	CHECK(hand.ui->compendium_page() == name);
	CHECK(hand.seen("tables:compounds"));
}

TEST_CASE("tables round 3: at a person's pace, an element's name on a compound's card beside the open panel is reached and clicked: its page is in the panel, which stays (Stage 1714)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	hand.press("booknote:tables");
	hand.pause(0.8);
	hand.press("tables:compounds");
	hand.pause(0.5);
	hand.press("compendium:open:" + hand.ui->compendium_rows().front());
	hand.pause(0.8);
	// a name of the tree, KIND's, wholly on the panel or wholly beside it, and not AVOID
	const auto find = [&](const std::string &kind, bool on_panel, const std::string &avoid, float &x, float &y) {
		for (const lab::a11y::Element &e : hand.ui->elements()) {
			if (e.name.rfind(kind, 0) == 0 && e.name != avoid && (on_panel ? e.x >= 1340.0f && e.x + e.w < 1900.0f : e.x + e.w <= 1340.0f)) {
				x = e.x + 0.5f * e.w;
				y = e.y + 0.5f * e.h;
				return e.name;
			}
		}
		return std::string();
	};
	float x = 0.0f, y = 0.0f;
	const std::string first = find("element:", true, "", x, y);
	REQUIRE_FALSE(first.empty());
	hand.glide(x, y, 0.4);
	hand.click();
	hand.pause(0.8);
	REQUIRE(hand.ui->compendium_page() == first);
	// the element's page lists the compounds met with it: one rested on, its card beside the panel, another element's name on it
	std::string on_card;
	std::vector<std::pair<float, float>> names;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (e.name.rfind("name:", 0) == 0 && e.x >= 1340.0f && e.x + e.w < 1900.0f) {
			names.emplace_back(e.x + 0.5f * e.w, e.y + 0.5f * e.h);
		}
	}
	for (size_t k = 0; k < names.size() && on_card.empty(); ++k) {
		hand.glide(names[k].first, names[k].second, 0.4);
		hand.pause(0.8);
		on_card = find("element:", false, first, x, y);
	}
	REQUIRE_MESSAGE(!on_card.empty(), "no compound's card with another element, of " << names.size() << " names");
	hand.glide(x, y, 0.6);
	hand.pause(0.3);
	REQUIRE(hand.ui->name_at(hand.x, hand.y) == on_card);
	hand.click();
	for (int k = 0; k < 48; ++k) {
		hand.frame();
		const lab::Ui::Booknotes held = hand.ui->booknotes_state();
		REQUIRE_MESSAGE((held.open[2] == 6 || held.open[3] == 6), "the panel, frame " << k << " after the click");
	}
	CHECK(hand.ui->compendium_page() == on_card);
	CHECK(hand.seen("tables:compounds"));
	CHECK(std::none_of(hand.cards.begin(), hand.cards.end(), [](const lab::Ui::NameCardView &c) { return c.open && c.pinned; }));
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
	const auto bench = [](Hand &hand, const std::string &text) { // (another bench than the first, the hand on it)
		std::string why;
		hand.ui = lab::Ui::open(text, why);
		REQUIRE_MESSAGE(hand.ui != nullptr, why);
		hand.ui->whole_view();
		hand.remember(progress_of(many(), {}));
		hand.pause(0.5);
	};
	const auto lab_bench = [bench](Hand &hand, const std::vector<std::string> &commands) {
		bench(hand, pupil::read("data/benches/lab.json"));
		std::string why;
		for (const std::string &c : commands) {
			REQUIRE_MESSAGE(hand.ui->lab().command(c, why), c << ": " << why);
		}
		hand.pause(0.5);
	};
	const auto click_on = [](Hand &hand, const std::string &what) { // (a label, an inspector's row: name_at tells what lies under it)
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(hand.seen(what, x, y), what << " not on the screen");
		hand.glide(x, y, 0.4);
		hand.pause(0.1);
		hand.click();
		hand.pause(0.5);
	};
	const auto panel_first = [](Hand &hand) { // (what is carried is taken up with the panel open already)
		hand.press("booknote:tables");
		hand.pause(0.8);
		REQUIRE(hand.seen("tables:compounds"));
	};
	const auto authored = [](Hand &hand) {
		std::string why;
		REQUIRE_MESSAGE(hand.ui->author("fizz", why), why);
		hand.pause(0.5);
	};
	const auto labelled = [bench, click_on, panel_first](Hand &hand) {
		bench(hand, R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [20, 16], "contents": {"water": {"g": 20}}}]})");
		std::string why;
		REQUIRE_MESSAGE(hand.ui->lab().command(R"({"do": "relabel", "item": "cup", "text": "acid"})", why), why);
		hand.pause(0.5);
		panel_first(hand); // (a press on the handle after it would shut the ring, as any press elsewhere)
		click_on(hand, "label:cup:own");
	};
	const auto over = [bench, panel_first](Hand &hand, const std::string &onto) { // (a beaker clicked, in the hand, over the flask or over nothing)
		bench(hand, R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [)"
				R"({"id": "mix", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [10, 12], "contents": {"water": {"g": 20}}},)"
				R"({"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [25, 12]}]})");
		panel_first(hand);
		float x = 0.0f, y = 0.0f;
		REQUIRE(hand.seen("item:mix", x, y));
		hand.glide(x, y, 0.5);
		hand.click();
		REQUIRE(hand.seen(onto, x, y));
		hand.glide(x, y, 0.8);
		hand.pause(0.8);
	};
	openers["ring"] = labelled;
	openers["relabel field"] = [labelled, click_on](Hand &hand) {
		labelled(hand);
		click_on(hand, "label:cup:own:edit");
	};
	openers["author's name"] = [authored, click_on](Hand &hand) {
		authored(hand);
		click_on(hand, "author:name");
	};
	openers["inspector field"] = [authored, click_on](Hand &hand) {
		authored(hand);
		hand.press("item:flask");
		hand.press("booknote:details");
		click_on(hand, "inspect:label");
	};
	openers["tutorial author's field"] = [authored, click_on](Hand &hand) {
		authored(hand);
		click_on(hand, "author:tutorial");
		hand.press("booknote:details");
		click_on(hand, "tutor:title");
	};
	openers["brush"] = [authored, click_on](Hand &hand) {
		authored(hand);
		hand.ui->key(lab::Ui::KeyEscape); // (nothing chosen: the inspector tells the bench)
		hand.press("booknote:details");
		click_on(hand, "inspect:bench:scope:new");
	};
	openers["planner field"] = [](Hand &hand) {
		hand.press("booknote:clock");
		hand.press("notebook");
		hand.press("notebook:tab:planner");
		hand.press("notebook:plan:target");
	};
	openers["part or goal editor"] = [lab_bench](Hand &hand) {
		lab_bench(hand, {});
		hand.press("booknote:storage");
		hand.press("goal:4");
	};
	openers["tubing being laid"] = [lab_bench, panel_first](Hand &hand) {
		lab_bench(hand, {});
		panel_first(hand);
		hand.press("booknote:supplies");
		hand.pause(0.8);
		hand.press("tab:glass");
		hand.press("tubing:new");
	};
	openers["part in hand"] = [lab_bench, panel_first](Hand &hand) {
		lab_bench(hand, {});
		panel_first(hand);
		hand.press("booknote:supplies");
		hand.pause(0.8);
		hand.press("tab:parts");
		hand.press("drawer:alarm");
		hand.glide(700.0f, 300.0f, 0.5);
	};
	openers["probe in hand"] = [lab_bench, panel_first](Hand &hand) {
		lab_bench(hand, { R"({"do":"place","item":"viewer","at":[25,16]})" });
		panel_first(hand);
		hand.press("probe:viewer");
	};
	openers["camera frame in hand"] = [lab_bench, panel_first](Hand &hand) {
		lab_bench(hand, { R"({"do":"place","item":"camera","at":[17,1]})" });
		panel_first(hand);
		hand.press("frame:camera");
	};
	openers["line in hand"] = [bench, panel_first](Hand &hand) {
		bench(hand, pupil::read("data/benches/demo.json"));
		panel_first(hand);
		hand.press("outlet:condenser");
	};
	openers["vessel in hand"] = [over](Hand &hand) { over(hand, "square:18,6"); };
	openers["chips"] = [over](Hand &hand) { over(hand, "item:flask"); };
	openers["pour menu"] = [over](Hand &hand) {
		over(hand, "item:flask");
		hand.ui->pointer(hand.x, hand.y, true, lab::Ui::ModRight);
		hand.ui->frame(1.0 / 60.0);
		hand.ui->pointer(hand.x, hand.y, false, lab::Ui::ModRight);
		hand.pause(0.5);
	};
	const auto reported = [](Hand &hand, bool predict) { // (a lesson of one step: not done yet, its prediction is asked; done, its report)
		const nlohmann::json t = { { "format", "chem-tutorial/1" }, { "title", "one step" },
			{ "steps", nlohmann::json::array({ { { "title", "a step" }, { "text", "a step" }, { "why", "a step" }, { "checks", nlohmann::json::array({ { { "text", "the jar's malachite" }, { "when", { { "item", "jar" }, { "species", "malachite" }, { "below_g", predict ? 0.01 : 1000.0 } } } } }) } } }) },
			{ "report", nlohmann::json::array({ { { "label", "the flask's liquid" }, { "unit", "mL" }, { "truth", "flask.liquid_ml" }, { "tolerance", 1.0 }, { "why", "as it is" }, { "predict", predict } } }) } };
		std::string why;
		REQUIRE_MESSAGE(hand.ui->tutor(t.dump(), why), why);
		hand.pause(0.5);
		hand.press("booknote:details");
		hand.pause(0.5);
		hand.press(predict ? "predict:0" : "report:0");
	};
	openers["prediction field"] = [reported](Hand &hand) { reported(hand, true); };
	openers["report field"] = [reported](Hand &hand) { reported(hand, false); };
	// (these are opened with the panel shut, the panel's handle pressed after, or open the panel themselves first; the others in the open panel or beside it)
	const std::vector<std::string> beside = { "compendium search", "page", "source box", "supplies or storage search", "experiments' list" };
	for (const auto &t : list) {
		CHECK_MESSAGE(openers.count(t.first) != 0, "a taker of Escape in the list with no opener in this test: " << t.first);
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
		const bool opened_first = std::find(beside.begin(), beside.end(), name) == beside.end();
		if (opened_first) {
			open(hand);
			hand.pause(0.5);
		}
		if (const lab::Ui::Booknotes held = hand.ui->booknotes_state(); held.open[2] != 6 && held.open[3] != 6) {
			hand.press("booknote:tables");
			hand.pause(0.8);
			REQUIRE(hand.seen("tables:compounds"));
		}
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
		static const std::map<std::string, std::string> UNDER = { { "chips", "vessel in hand" }, { "pour menu", "vessel in hand" } }; // (a taker that lies over another: one Escape more, that one's; every other: none)
		if (const auto under = UNDER.find(name); under != UNDER.end()) {
			CHECK_MESSAGE((after.size() == 1 && after.front() == under->second), name << " shut: " << after.size() << " open, first " << (after.empty() ? std::string() : after.front()));
			hand.ui->key(lab::Ui::KeyEscape);
			hand.pause(0.8);
			const lab::Ui::Booknotes still = hand.ui->booknotes_state();
			CHECK_MESSAGE((still.open[2] == 6 || still.open[3] == 6), name << ": the panel shut with an Escape that was another's");
		}
		CHECK_MESSAGE(open_names(hand).empty(), name << ": something left open for more Escapes than its own");
		hand.ui->key(lab::Ui::KeyEscape);
		hand.pause(0.8);
		CHECK_MESSAGE(open_names(hand).empty(), name << ": something still open at the panel's own Escape");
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
	const Event all[] = { Event::HandlePressed, Event::PageOpened, Event::NoticesPressed, Event::Escape };
	uint64_t seed = 12345;
	const auto rnd = [&seed](int n) {
		seed = seed * 6364136223846793005ull + 1442695040888963407ull;
		return static_cast<int>((seed >> 33) % static_cast<uint64_t>(n));
	};
	for (int run = 0; run < 3000; ++run) {
		State s;
		for (int k = 0; k < 12; ++k) {
			const Event e = all[rnd(4)];
			s.covered = s.tables && rnd(3) == 0; // (the details over the tables or not: the screen reads it from what is drawn before each event)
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
			// (the inbox's ruling) pinned turns on only by the handle or a page, also under a cover; shown only by those two
			REQUIRE((!s.tables || was.tables || e == Event::HandlePressed || e == Event::PageOpened));
			REQUIRE((!s.shown() || was.shown() || e == Event::HandlePressed || e == Event::PageOpened));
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
namespace {

// what is DRAWN about a point of the screen: every command of the picture that touches a box about it, as numbers (a carried thing, a line or a
// frame in the hand shows here; the panel under it is in both of two pictures taken at the same point)
// (Stage 1905) the bodies of the optics pass whose middles are about a point
int bodies_about(Hand &hand, float cx, float cy, float zoom) {
	namespace L = lab::optics_layout;
	const lab::OpticsScene &scene = hand.ui->optics();
	int n = 0;
	for (int b = 0; b < (scene.table.empty() ? 0 : static_cast<int>(scene.table[0])); ++b) {
		const float *r = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4];
		n += std::fabs(r[0] + r[2] / 2 - cx) <= 24.0f * zoom && std::fabs(r[1] + r[3] / 2 - cy) <= 24.0f * zoom ? 1 : 0;
	}
	return n;
}

std::vector<std::array<float, 8>> drawn_about(Hand &hand, float cx, float cy) {
	std::vector<std::array<float, 8>> out;
	for (const lab::DrawCommand &c : hand.ui->draw().commands) {
		if (c.type == lab::DrawCommand::Text || c.type == lab::DrawCommand::Polygon) {
			continue;
		}
		const float x0 = std::min(c.x, c.type == lab::DrawCommand::Line ? c.w : c.x + c.w), x1 = std::max(c.x, c.type == lab::DrawCommand::Line ? c.w : c.x + c.w);
		const float y0 = std::min(c.y, c.type == lab::DrawCommand::Line ? c.h : c.y + c.h), y1 = std::max(c.y, c.type == lab::DrawCommand::Line ? c.h : c.y + c.h);
		if (c.type == lab::DrawCommand::Circle ? (std::fabs(c.x - cx) < 40.0f + c.w && std::fabs(c.y - cy) < 40.0f + c.w) : (x1 >= cx - 40.0f && x0 <= cx + 40.0f && y1 >= cy - 40.0f && y0 <= cy + 40.0f)) {
			out.push_back({ static_cast<float>(c.type), static_cast<float>(c.color), c.x, c.y, c.w, c.h, c.width, 0.0f });
		}
	}
	return out;
}

} // namespace

TEST_CASE("tables round 3: things CARRIED and let go over the open panel, over a real target of the bench under it: a line from a port or a sense, a camera's frame, a cabinet's part, a supply, a condenser's outlet: each was in the hand (drawn), and the lab is as it was, at 1x and zoomed (Stage 1712)") {
	// (a lead has no release: it begins and ends on presses, so a lead onto a jack under the panel is the press test above's, not a drag's; the port's and
	// the sense's drags here are from the handle, pressed and moved, let go on the target: a wire, a sensed vessel, a frame, a part, a copy, a drain, each made
	// at the release if the guard of the release is out)
	struct Take {
		std::string bench, what;
		bool supplies; // taken from the cabinet's drawer
		std::string tab;
		std::vector<std::string> setup; // commands, after the bench's own
		std::string target; // the thing the release lies on (a vessel), or empty: the free square (52,16)
		int zoom_about = 0; // 0: the release's point, 1: the handle (far from it)
	};
	const std::vector<Take> takes = {
		{ "data/benches/lab.json", "port:monitor1", false, "", { R"({"do":"part","kind":"alarm","at":[52,16]})" }, "" },
		{ "data/benches/lab.json", "sense:monitor1", false, "", { R"({"do":"place","item":"flask","at":[50,18]})" }, "item:flask" },
		{ "data/benches/lab.json", "frame:camera", false, "", { R"({"do":"place","item":"camera","at":[17,1]})" }, "", 1 },
		{ "data/benches/lab.json", "drawer:alarm", true, "tab:parts", {}, "" },
		{ "data/benches/lab.json", "item:chalk", true, "", {}, "" },
		{ "data/benches/demo.json", "outlet:condenser", false, "", { R"({"do":"place","item":"condenser","at":[43,12]})", R"({"do":"place","item":"beaker","at":[48,15]})" }, "item:beaker" },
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
				REQUIRE_MESSAGE(p.drag("drawer:monitor", "square:40,16", why), why);
			}
			for (const std::string &c : t.setup) {
				REQUIRE_MESSAGE(p.ui->lab().command(c, why), c << ": " << why);
			}
			p.ui->whole_view();
			p.frames(3);
			Hand hand;
			hand.ui = std::move(p.ui);
			hand.remember(progress_of(many(), {}));
			hand.pause(0.5);
			// the release's point: on the target, UNDER the panel (x from 1340) and on the bench (to 1520)
			float tx = 1450.0f, ty = 440.0f + 16.5f * 20.0f;
			if (!t.target.empty()) {
				REQUIRE_MESSAGE(hand.seen(t.target, tx, ty), t.target << " not on the screen");
			}
			if (zoom != 1.0f) {
				float ax = tx, ay = ty;
				if (t.zoom_about != 0) {
					float sx = 0.0f, sy = 0.0f;
					REQUIRE_MESSAGE(hand.seen(t.what, sx, sy), t.what << " not on the screen");
					ax = sx;
					ay = sy;
				}
				hand.ui->zoom(ax, ay, zoom); // (about the release's point: it stays where it is; or the handle)
				hand.pause(0.5);
				if (!t.target.empty()) {
					REQUIRE_MESSAGE(hand.seen(t.target, tx, ty), t.target << " not on the screen, zoomed");
				}
			}
			REQUIRE_MESSAGE((tx > 1345.0f && tx < 1520.0f && ty > 100.0f && ty < 1000.0f), "the release's point lies on the bench under the panel: " << tx << " " << ty);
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
			const auto lab_of = [&] { return nlohmann::json::parse(hand.ui->resume_point()).at("save").dump(); };
			const auto count = [&] { return hand.ui->lab().view().items.size(); };
			const std::string before = lab_of();
			const size_t items = count();
			hand.glide(tx, ty, 0.3); // (the picture at the point with nothing in the hand: the panel's, and the target's; no rest, no name's card)
			const auto bare = drawn_about(hand, tx, ty);
			const int bare_bodies = bodies_about(hand, tx, ty, zoom);
			hand.glide(px, py, 0.6);
			hand.pause(2.0);
			CHECK_MESSAGE(hand.ui->name_at(hand.x, hand.y) == t.what, "the press lies on the handle: " << hand.ui->name_at(hand.x, hand.y));
			hand.held = true;
			hand.frame();
			hand.glide(tx, ty, 0.9); // (carried onto the target under the open panel)
			hand.pause(0.2);
			// (in the hand: a line, a ghost, a frame's body, a supply's copy: what is drawn about the pointer is more than the panel's and the target's)
			float fx = -1000.0f, fy = -1000.0f;
			const bool framed = t.what == "frame:camera" && (hand.ui->locate("frame:camera", fx, fy) || true) && std::fabs(fx - hand.x) < 150.0f && std::fabs(fy - hand.y) < 150.0f;
			const bool copied = t.supplies && t.tab.empty() && count() == items + 1;
			// (Stage 1905) a signal part in the hand is the pass's own bodies, as it will stand, no lines of the screen's
			const bool part = t.what.rfind("drawer:", 0) == 0;
			const int part_in_hand = bodies_about(hand, tx, ty, zoom);
			CHECK_MESSAGE((!part || part_in_hand >= bare_bodies + 3), "a part in the hand is its bodies: " << part_in_hand << " about the pointer, " << bare_bodies << " without it");
			CHECK_MESSAGE((drawn_about(hand, tx, ty) != bare || framed || copied || part), "in the hand before the release: what is drawn is more than without");
			const auto carried_picture = drawn_about(hand, tx, ty);
			REQUIRE_MESSAGE(hand.seen("tables:elements"), "the panel open under what is carried");
			hand.held = false;
			hand.ui->pointer(hand.x, hand.y, false); // (the release, no frame after it)
			CHECK_MESSAGE(count() == items, "a supply's copy is gone with the release itself, not at the frame's end");
			CHECK_MESSAGE(lab_of() == before, "the lab as it was, at the release itself");
			hand.frame();
			hand.pause(0.5);
			CHECK(hand.seen("tables:elements"));
			CHECK_MESSAGE(lab_of() == before, "the lab as it was");
			CHECK_MESSAGE((!part || bodies_about(hand, tx, ty, zoom) == bare_bodies), "a part's bodies are gone with the release");
			CHECK_MESSAGE((count() == items && (t.what == "frame:camera" || copied || part || drawn_about(hand, tx, ty) != carried_picture)), "nothing is in the hand after it: the picture at the pointer is not the carried one");
		}
	}
}

namespace {

// (Stage 1712) two vessels on a bench, the placed one so far from the screen's right that the pour chip, on the side of the one carried, straddles the panel's edge, so that the pair's chips lie over the open tables' panel: one carried over
// the other with the panel open, the menu pinned by the right button as a person opens it
nlohmann::json two_vessels(const bool solid) {
	nlohmann::json b = { { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 } } } };
	const nlohmann::json contents = solid ? nlohmann::json{ { "sodium_chloride", { { "g", 3 } } } } : nlohmann::json{ { "water", { { "g", 20 } } } };
	b["items"] = nlohmann::json::array({
			{ { "id", "mix" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 50 }, { "wall", "glass" }, { "wall_g", 40 }, { "at", { 36, 12 } }, { "contents", contents } },
			{ { "id", "flask" }, { "kind", "vessel" }, { "glassware", "conical_flask" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 80 }, { "at", { 31, 12 } } },
	});
	return b;
}

void carry_over(Hand &hand, const bool solid, const float zoom, const bool paused = false, const bool pinned = true) {
	std::string why;
	hand.ui = lab::Ui::open(two_vessels(solid).dump(), why);
	REQUIRE_MESSAGE(hand.ui != nullptr, why);
	hand.ui->whole_view();
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	if (paused) {
		hand.press("pause"); // (the clock stands: the save to compare is the hands' alone)
	}
	float fx = 0.0f, fy = 0.0f, mx = 0.0f, my = 0.0f;
	REQUIRE(hand.seen("item:flask", fx, fy));
	if (zoom != 1.0f) {
		hand.ui->zoom(fx, fy, zoom);
		hand.pause(0.5);
		REQUIRE(hand.seen("item:flask", fx, fy));
	}
	hand.press("booknote:tables");
	hand.pause(0.8);
	REQUIRE(hand.seen("tables:elements"));
	REQUIRE(hand.seen("item:mix", mx, my));
	hand.glide(mx, my, 0.5);
	hand.click(); // (taken up by a click: in the hand, carried over the other)
	hand.glide(fx, fy, 0.8);
	hand.pause(0.8);
	if (pinned) {
		hand.ui->pointer(hand.x, hand.y, false, lab::Ui::ModRight); // (the menu pinned by the right button)
		hand.ui->pointer(hand.x, hand.y, true, lab::Ui::ModRight);
		hand.ui->frame(1.0 / 60.0);
		hand.ui->pointer(hand.x, hand.y, false, lab::Ui::ModRight);
	}
	hand.pause(0.5);
}

// where a chip of the pair lies (its centre), by name; false if not shown
bool chip_at_name(Hand &hand, const std::string &name, float &cx, float &cy) {
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (e.name == name) {
			cx = e.x + 0.5f * e.w;
			cy = e.y + 0.5f * e.h;
			return true;
		}
	}
	return false;
}

double liquid_of(Hand &hand, const std::string &id) {
	for (const lab::ItemView &v : hand.ui->lab().view().items) {
		if (v.id == id) {
			return v.liquid_ml;
		}
	}
	return -1.0;
}

// what the open panel shows, as the names of its parts: the same before and after a press the panel did not get
std::string panel_names(Hand &hand) {
	std::string out;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (e.x + e.w > 1340.0f && e.y > 90.0f && e.y < 1010.0f && e.name.rfind("panel:", 0) != 0 && e.name.rfind("item:", 0) != 0 && e.name.rfind("card:", 0) != 0) {
			out += e.name + "@" + std::to_string(std::lround(e.y)) + ";";
		}
	}
	return out;
}

} // namespace

TEST_CASE("tables round 3: a vessel carried with the pour chips shown, pressed on the bench between them and slid onto a chip over the open panel, is let go there: it goes back, the lab as it was (Stage 1712)") {
	for (const float zoom : { 1.0f, 2.5f }) {
		INFO("zoom ", zoom);
		Hand hand;
		carry_over(hand, false, zoom, true, false);
		float cx = 0.0f, cy = 0.0f;
		std::string chip;
		for (const lab::a11y::Element &e : hand.ui->elements()) { // (a chip of the pair lying over the open panel)
			if (chip.empty() && e.name.rfind("panel:", 0) == 0 && e.name != "panel:amount" && e.name.rfind("panel:slider", 0) != 0 && e.x + 0.5f * e.w > 1345.0f && e.y > 100.0f && e.y < 1000.0f) {
				chip = e.name;
				cx = e.x + 0.5f * e.w;
				cy = e.y + 0.5f * e.h;
			}
		}
		REQUIRE_MESSAGE(!chip.empty(), "a chip lies over the open panel");
		const auto lab_of = [&] { return nlohmann::json::parse(hand.ui->resume_point()).at("save").dump(); };
		const std::string before = lab_of();
		float fx = 0.0f, fy = 0.0f;
		REQUIRE(hand.seen("item:flask", fx, fy));
		float bx = 0.0f, by = 0.0f;
		for (const std::array<float, 2> d : { std::array<float, 2>{ -150.0f, 250.0f }, { -300.0f, -250.0f }, { 0.0f, -330.0f }, { -450.0f, 100.0f }, { 150.0f, -300.0f } }) {
			if (bx == 0.0f && hand.ui->name_at(fx + d[0], fy + d[1]).rfind("square:", 0) == 0) {
				bx = fx + d[0];
				by = fy + d[1];
			}
		}
		REQUIRE_MESSAGE(bx > 0.0f, "a place of the bench clear of the chips");
		hand.glide(bx, by, 0.5);
		hand.pause(0.3);
		hand.held = true; // (pressed there: the vessel in the hand is put down by this press, and is let go where the button is)
		hand.frame();
		hand.glide(fx, fy, 0.5); // (carried back over the other with the button down: its chips shown again)
		hand.pause(0.3);
		REQUIRE_MESSAGE(chip_at_name(hand, chip, cx, cy), "its chips shown again");
		hand.glide(cx, cy, 0.5); // (slid onto the chip: it is only the RELEASE that lies on it)
		REQUIRE_MESSAGE(hand.ui->name_at(hand.x, hand.y) == chip, hand.ui->name_at(hand.x, hand.y));
		REQUIRE_MESSAGE(hand.ui->hand_busy(), "still in the hand");
		hand.held = false;
		hand.frame();
		hand.pause(0.5);
		CHECK_FALSE(hand.ui->hand_busy());
		// (the save as it was, but for the hand: the vessel was in it, and is back on its place now)
		const nlohmann::json changes = nlohmann::json::diff(nlohmann::json::parse(nlohmann::json::parse(before).get<std::string>()), nlohmann::json::parse(nlohmann::json::parse(lab_of()).get<std::string>()));
		for (const nlohmann::json &c : changes) {
			const std::string path = c.at("path").get<std::string>();
			CHECK_MESSAGE((path.size() > 8 && path.compare(path.size() - 8, 8, "/in_hand") == 0), "the lab changed at the release: " << c.dump());
		}
	}
}

TEST_CASE("tables round 3: an amount typed in the pinned menu, the pointer resting on the open panel: Enter pours it and leaves the panel as it was, a tip's grams the same, at 1x and zoomed (Stage 1712)") {
	for (const bool solid : { false, true }) {
		for (const float zoom : { 1.0f, 2.5f }) {
			INFO(std::string(solid ? "tip" : "pour"), " at zoom ", zoom);
			Hand hand;
			carry_over(hand, solid, zoom);
			REQUIRE_MESSAGE(hand.seen(solid ? "panel:tip:sodium_chloride" : "panel:pour"), "the chip");
			hand.type("1");
			float rx = 0.0f, ry = 0.0f;
			REQUIRE(hand.seen("tables:elements", rx, ry));
			hand.glide(rx, ry, 0.5); // (resting on the open panel, as a person reading it)
			hand.pause(0.5);
			const std::string panel_before = panel_names(hand);
			const double flask_before = liquid_of(hand, "flask");
			float sg = 0.0f;
			for (const lab::ItemView &v : hand.ui->lab().view().items) {
				sg += v.id == "flask" ? static_cast<float>(lab::grams(v, "sodium_chloride")) : 0.0f;
			}
			hand.ui->key(lab::Ui::KeyEnter);
			hand.pause(0.5);
			float tipped = 0.0f;
			for (const lab::ItemView &v : hand.ui->lab().view().items) {
				tipped += v.id == "flask" ? static_cast<float>(lab::grams(v, "sodium_chloride")) : 0.0f;
			}
			if (solid) {
				CHECK_MESSAGE(tipped - sg == doctest::Approx(1.0).epsilon(1e-3), "the grams typed tipped: " << tipped - sg);
			} else {
				CHECK_MESSAGE(liquid_of(hand, "flask") - flask_before == doctest::Approx(1.0).epsilon(0.05), "the mL typed poured: " << liquid_of(hand, "flask") - flask_before);
			}
			CHECK_MESSAGE(panel_names(hand) == panel_before, "the panel as it was: no row of it was pressed");
		}
	}
}

TEST_CASE("tables round 3: a held chip pressed and let go at once somewhere else than on it, on the open panel or just off its edge, acts as a click (Stage 1712)") {
	// (no chip of the pour that is HELD lies over the panel, the ring being clear of the vessel on the side of the one carried; the let-go place is the panel's)
	for (const float zoom : { 1.0f, 2.5f }) {
		for (const bool on_row : { true, false }) {
			INFO("zoom ", zoom, std::string(on_row ? " let go on a tab of the panel" : " let go just off the panel's edge"));
			Hand hand;
			carry_over(hand, false, zoom, false, false); // (hovered, not pinned: a held chip is let go as a click)
			float cx = 0.0f, cy = 0.0f;
			REQUIRE_MESSAGE(chip_at_name(hand, "panel:pour", cx, cy), "the pour chip");
			const double flask_before = liquid_of(hand, "flask");
			hand.glide(cx, cy, 0.4);
			REQUIRE_MESSAGE(hand.ui->name_at(hand.x, hand.y) == "panel:pour", hand.ui->name_at(hand.x, hand.y));
			hand.held = true;
			hand.frame();
			float rx = 1335.0f, ry = 600.0f;
			if (on_row) {
				REQUIRE(hand.seen("tables:densities", rx, ry));
			}
			hand.x = rx; // (let go in the first moments, away from it: a click, all of it at once)
			hand.y = ry;
			hand.frame();
			hand.held = false;
			hand.frame();
			hand.pause(0.5);
			CHECK_MESSAGE(liquid_of(hand, "flask") > flask_before + 0.5, "the chip's pour done: " << liquid_of(hand, "flask") - flask_before);
		}
	}
}
