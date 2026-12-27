// Stage 1649 (GAME_SPEC §13.27 the list, §13.28 a page, §13.33 the periodic table; §18 RB1; docs/TDD_1649_REFERENCE_BODY_IN_A_RECT.md;
// S5 of the screen-information redesign, q1792): the compendium's body drawn into a rectangle the screen gives (Screen's right-edge
// reference tab), with its presses, its names and its scroll, from one state shared with the notebook's reference page. Played at a
// person's pace: the pointer goes where a hand goes, a frame at a time, and finds a thing only where the screen shows it.
#include "reference_tab.hpp"

#include "lab/compendium.hpp"
#include "lab/periodic_table.hpp"

#include <chrono>
#include <set>
#include <thread>

using namespace refbody;

namespace {

const Box TALL{ 1500.0f, 60.0f, 380.0f, 900.0f }; // a tall narrow one at the right edge
const Box MID{ 1500.0f, 60.0f, 380.0f, 500.0f }; // half as tall: a page scrolls in it
const Box LEAST{ 1500.0f, 60.0f, 320.0f, 312.0f }; // the least that shows at 320 wide: the table's height (516 design px) at that scale, 311.6 px
const Box UNDER_H{ 1500.0f, 60.0f, 320.0f, 311.0f }; // a pixel under it in height (515 design px)
const Box UNDER_W{ 1500.0f, 60.0f, 317.0f, 700.0f }; // and in width (a scale under 60%)
const Box SMALL{ 900.0f, 300.0f, 330.0f, 420.0f }; // a small one: 62% of the body's width, 70% of its height

std::vector<lab::a11y::Element> in_body(Hand &hand) {
	std::vector<lab::a11y::Element> out;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (e.name.rfind("compendium:", 0) == 0 || e.name.rfind("ptable:", 0) == 0 || (e.name.rfind("page:", 0) == 0 && e.name.rfind("page:open:", 0) != 0)) {
			out.push_back(e);
		}
	}
	return out;
}

// the body's own, within its rectangle: what it draws, and what it is found at
void check_within(Hand &hand, const Box &box, const std::string &what) {
	const Extra body = body_of(hand, box);
	CHECK_MESSAGE(body.count > 5, what << ": the body drew " << body.count << " commands");
	CHECK_MESSAGE(check_RB1(body.list, body.first, body.count, box) == "", what << ": " << check_RB1(body.list, body.first, body.count, box));
	CHECK_MESSAGE(check_RB1_names(hand.ui->elements(), box) == "", what << ": " << check_RB1_names(hand.ui->elements(), box));
}

} // namespace

TEST_CASE("reference body: RB1 fires on a body that draws or answers outside its rectangle, and holds for one that does not (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	tab(hand, TALL);
	hand.pause(0.5);
	const Extra body = body_of(hand, TALL);
	REQUIRE(body.count > 5);
	CHECK(check_RB1(body.list, body.first, body.count, TALL) == "");
	// corrupted: a command moved out of its rectangle, one pushed past its right edge, a slot found elsewhere
	for (const size_t which : { body.first + 1, body.first + body.count / 2, body.first + body.count - 1 }) {
		lab::DrawList bad = body.list;
		bad.commands[which].x += 500.0f;
		if (bad.commands[which].type == lab::DrawCommand::Line) {
			bad.commands[which].w += 500.0f;
		}
		if (bad.commands[which].type == lab::DrawCommand::Polygon) {
			continue;
		}
		CHECK_MESSAGE(check_RB1(bad, body.first, body.count, TALL) != "", "command " << which << " moved out of the rectangle is not found");
	}
	lab::DrawList wide = body.list; // (a text run past the right edge)
	for (size_t k = body.first; k < body.first + body.count; ++k) {
		if (wide.commands[k].type == lab::DrawCommand::Text) {
			wide.commands[k].h *= 8.0f;
			break;
		}
	}
	CHECK(check_RB1(wide, body.first, body.count, TALL) != "");
	std::vector<lab::a11y::Element> tree = hand.ui->elements();
	CHECK(check_RB1_names(tree, TALL) == "");
	for (lab::a11y::Element &e : tree) {
		if (e.name == "compendium:search") {
			e.x += 700.0f;
		}
	}
	CHECK(check_RB1_names(tree, TALL) != "");
}

TEST_CASE("reference body: the list in a tall narrow rectangle at the right edge: the search, the door, the chips and the rows are found there and draw nothing outside it (RB1) (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	CHECK_FALSE(hand.seen("compendium:search")); // (the notebook shut, the tab not given)
	tab(hand, TALL);
	hand.pause(0.5);
	REQUIRE(hand.seen("compendium:search"));
	CHECK(hand.seen("compendium:ptable"));
	CHECK(hand.seen("compendium:filter:all"));
	CHECK(hand.seen("compendium:filter:ions"));
	const std::vector<std::string> rows = hand.ui->compendium_rows();
	REQUIRE(rows.size() > 10);
	int found = 0;
	for (const std::string &r : rows) {
		found += hand.seen("compendium:" + r) && hand.seen("compendium:open:" + r) ? 1 : 0;
	}
	CHECK_MESSAGE(found >= 8, found << " rows in sight");
	const std::vector<lab::a11y::Element> tree = in_body(hand);
	for (const lab::a11y::Element &e : tree) {
		CHECK_MESSAGE((e.x >= TALL.x - 0.75f && e.x + e.w <= TALL.x + TALL.w + 0.75f && e.y >= TALL.y - 0.75f && e.y + e.h <= TALL.y + TALL.h + 0.75f), e.name << " is outside the tab");
	}
	check_within(hand, TALL, "the list in the tall one");
	tab(hand, SMALL);
	hand.pause(0.5);
	CHECK(hand.seen("compendium:search"));
	check_within(hand, SMALL, "the list in the small one");
	// the body's own text is smaller in the narrower one: its scale is the width's
	tab(hand, TALL);
	hand.pause(0.3);
	float title = 0.0f;
	{
		const lab::DrawList &list = hand.ui->draw();
		for (const lab::DrawCommand &c : list.commands) {
			if (c.type == lab::DrawCommand::Text && std::string(list.text.c_str() + c.first).rfind("Compounds you have met", 0) == 0) {
				title = c.h;
			}
		}
	}
	CHECK(title == doctest::Approx(17.0f * 380.0f / 530.0f).epsilon(0.01));
}

TEST_CASE("reference body: a rectangle too small for the body says so, finds nothing and answers no press (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	const Box narrow{ 1500.0f, 60.0f, 300.0f, 900.0f }, low{ 1000.0f, 60.0f, 530.0f, 300.0f };
	for (const Box &box : { narrow, low }) {
		tab(hand, box);
		hand.pause(0.5);
		CHECK_FALSE(hand.seen("compendium:search"));
		CHECK_FALSE(hand.seen("compendium:ptable"));
		CHECK(hand.ui->compendium_rows().size() > 10);
		const Extra body = body_of(hand, box);
		CHECK(check_RB1(body.list, body.first, body.count, box) == "");
		CHECK(body.count <= 2); // (a note, at most)
		const std::string before = hand.ui->compendium_view();
		hand.x = box.x + 100.0f;
		hand.y = box.y + 100.0f;
		hand.click();
		CHECK(hand.ui->compendium_view() == before);
		CHECK(hand.ui->compendium_page().empty());
	}
	// the least that shows (every body of it: the next test): 60% of the width (320 px of 530) and the table's height (LEAST.h)
	tab(hand, LEAST);
	hand.pause(0.3);
	CHECK(hand.seen("compendium:search"));
	check_within(hand, LEAST, "the least");
	// and a pixel under it, in either way: too small
	for (const Box &box : { UNDER_H, UNDER_W }) {
		tab(hand, box);
		hand.pause(0.3);
		CHECK_FALSE(hand.seen("compendium:search"));
		CHECK_FALSE(hand.seen("compendium:ptable"));
		const Extra body = body_of(hand, box);
		CHECK(check_RB1(body.list, body.first, body.count, box) == "");
		CHECK(body.count <= 2);
	}
}

TEST_CASE("reference body: a search, a chip, a row's page, back, the door to the table, a slot's page, and back to the list, all pressed in the tab at a person's pace: the notebook is left shut (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), { "Cu", "H", "O", "Fe", "C" }));
	tab(hand, TALL);
	hand.pause(0.5);
	const size_t all = hand.ui->compendium_rows().size();
	// the list's own chips: solids only, then all again
	hand.press("compendium:filter:solids");
	hand.pause(1.0);
	const size_t solids = hand.ui->compendium_rows().size();
	CHECK(solids > 0);
	CHECK(solids < all);
	hand.press("compendium:filter:all");
	hand.pause(1.0);
	CHECK(hand.ui->compendium_rows().size() == all);
	// a search typed in its field
	hand.press("compendium:search");
	hand.type("wat");
	hand.pause(1.0);
	const size_t found = hand.ui->compendium_rows().size();
	CHECK(found >= 1);
	CHECK(found < all);
	// a row's "›": its page, in the tab; the notebook stays shut
	hand.press("compendium:open:water");
	hand.pause(0.5);
	CHECK(hand.ui->compendium_page() == "water");
	CHECK_FALSE(hand.seen("notebook:close")); // (the notebook did not open)
	CHECK(hand.seen("page:back"));
	CHECK(hand.count_text("PROPERTIES") == 1);
	check_within(hand, TALL, "water's page in the tall one");
	hand.press("page:back");
	hand.pause(0.5);
	CHECK(hand.ui->compendium_page().empty());
	CHECK(hand.ui->compendium_view() == "substances");
	CHECK(hand.ui->compendium_rows().size() == found); // (the list as it was left)
	// the door: the table, eased
	hand.press("compendium:ptable");
	hand.pause(1.0);
	CHECK(hand.ui->compendium_view() == "periodic table");
	REQUIRE(hand.seen("ptable:29"));
	CHECK(hand.seen("ptable:compounds"));
	CHECK_FALSE(hand.seen("compendium:search"));
	check_within(hand, TALL, "the table in the tall one");
	// a slot: its element's page, back to the table, then the way back to the list
	hand.press("ptable:29");
	hand.pause(0.5);
	CHECK(hand.ui->compendium_page() == "element:Cu");
	check_within(hand, TALL, "copper's page in the tall one");
	hand.press("page:back");
	hand.pause(0.5);
	CHECK(hand.ui->compendium_view() == "periodic table");
	CHECK(hand.ui->compendium_page().empty());
	hand.press("ptable:compounds");
	hand.pause(1.0);
	CHECK(hand.ui->compendium_view() == "substances");
	CHECK(hand.seen("compendium:search"));
	CHECK_FALSE(hand.seen("notebook:close"));
}

TEST_CASE("reference body: the table fits the rectangle: its 118 slots and its two f-block rows lie within it, scaled by the width, the smallest rectangle too (RB1) (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), { "Cu", "H", "O", "Fe", "C", "Na" }));
	tab(hand, TALL);
	hand.pause(0.3);
	hand.press("compendium:ptable");
	hand.pause(1.0);
	REQUIRE(hand.ui->compendium_view() == "periodic table");
	for (const Box &box : { TALL, SMALL }) {
		tab(hand, box);
		hand.pause(0.5);
		float x0 = 0.0f, y0 = 0.0f, x1 = 0.0f, y1 = 0.0f;
		REQUIRE(hand.seen("ptable:1", x0, y0));
		REQUIRE(hand.seen("ptable:2", x1, y1));
		const float s = box.w / 530.0f;
		CHECK(y0 == doctest::Approx(y1).epsilon(1e-6)); // (hydrogen and helium on a row, 17 columns apart)
		CHECK(x1 - x0 == doctest::Approx(17.0f * 27.0f * s).epsilon(0.002));
		for (int z = 1; z <= lab::ptable::SLOTS; ++z) {
			CHECK_MESSAGE(hand.seen("ptable:" + std::to_string(z)), "slot " << z << " not found");
		}
		CHECK(hand.seen("ptable:lanthanides"));
		CHECK(hand.seen("ptable:actinides"));
		check_within(hand, box, "the table");
	}
	// a slot's cell is the notebook's 25 x 40 at the scale
	tab(hand, TALL);
	hand.pause(0.3);
	bool matched = false;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (e.name == "ptable:29") {
			CHECK(e.w == doctest::Approx(25.0f * 380.0f / 530.0f).epsilon(0.002));
			CHECK(e.h == doctest::Approx(40.0f * 380.0f / 530.0f).epsilon(0.002));
			matched = true;
		}
	}
	CHECK(matched);
}

TEST_CASE("reference body: one state in two hosts: a page opened in the tab is the page the notebook shows, the search and the door the same (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), { "Cu", "H", "O" }));
	hand.open_compendium();
	hand.press("notebook:close");
	hand.pause(0.5);
	tab(hand, TALL); // (800..1330 the notebook's, 1500..1880 the tab's: side by side)
	hand.pause(0.5);
	CHECK(hand.count_prefix("Compounds you have met") == 1);
	// a page opened in the tab: the notebook, opened after it, shows the page
	hand.press("compendium:search");
	hand.type("wat");
	hand.pause(0.8);
	hand.press("compendium:open:water");
	hand.pause(0.5);
	CHECK(hand.ui->compendium_page() == "water");
	CHECK(hand.count_text("PROPERTIES") == 1);
	hand.press("notebook");
	hand.pause(0.8);
	CHECK(hand.ui->compendium_page() == "water");
	CHECK(hand.count_text("PROPERTIES") == 2);
	// back, pressed where it is found first (the notebook's): both show the list, one query
	hand.press("page:back");
	hand.pause(0.8);
	CHECK(hand.ui->compendium_page().empty());
	CHECK(hand.count_prefix("Compounds you have met") == 2);
	hand.press("compendium:search");
	hand.type("e");
	hand.pause(0.8);
	CHECK_MESSAGE(hand.count_text("wate_") == 2, "the query shown " << hand.count_text("wate_") << " times");
	hand.ui->key(lab::Ui::KeyEscape);
	hand.ui->key(lab::Ui::KeyEscape);
	hand.pause(0.8);
	// the door, pressed in the notebook: both show the table; the tab's own way back
	hand.press("compendium:ptable");
	hand.pause(1.0);
	CHECK(hand.ui->compendium_view() == "periodic table");
	CHECK(hand.count_text("Compendium: periodic table") == 2);
	hand.press("ptable:compounds"); // (the notebook has the strip: found in the tab)
	hand.pause(1.0);
	CHECK(hand.ui->compendium_view() == "substances");
	CHECK(hand.count_prefix("Compounds you have met") == 2);
}

TEST_CASE("reference body: the wheel scrolls the list under the pointer in the tab, a row a notch, and a page's view (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	tab(hand, MID);
	hand.pause(0.5);
	const std::vector<std::string> rows = hand.ui->compendium_rows();
	REQUIRE(rows.size() > 12);
	float x = 0.0f, y0 = 0.0f, y1 = 0.0f;
	REQUIRE(hand.seen("compendium:" + rows[2], x, y0));
	hand.glide(x, y0, 0.4);
	hand.pause(0.1);
	for (int k = 0; k < 3; ++k) {
		hand.ui->zoom(hand.x, hand.y, 1.0f / 1.1f);
		hand.pause(0.15);
	}
	hand.pause(0.6);
	CHECK(hand.seen("compendium:" + rows[2], x, y1));
	// (a row a notch: three notches, three rows of 44 design px, at the tab's scale; the list is far longer than that)
	CHECK_MESSAGE(y0 - y1 == doctest::Approx(3.0f * 44.0f * 380.0f / 530.0f).epsilon(0.02), "the row went from " << y0 << " to " << y1);
	check_within(hand, MID, "the list scrolled");
	// a page: the wheel scrolls it, its parts stay within the tab's rectangle as they pass its edges
	hand.press("compendium:open:" + rows[4]);
	hand.pause(0.5);
	REQUIRE_FALSE(hand.ui->compendium_page().empty());
	float bx = 0.0f, by0 = 0.0f;
	REQUIRE(hand.seen("page:back", bx, by0));
	hand.glide(MID.x + 190.0f, MID.y + 450.0f, 0.4);
	for (int k = 0; k < 4; ++k) {
		hand.ui->zoom(hand.x, hand.y, 1.0f / 1.1f);
		hand.pause(0.15);
	}
	hand.pause(0.8);
	check_within(hand, MID, "a page scrolled");
}

TEST_CASE("reference body: a name in the tab opens its card beside the tab, on the screen, not over it (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	tab(hand, TALL);
	hand.pause(0.5);
	hand.press("compendium:search");
	hand.type("wat");
	hand.pause(1.0);
	float nx = 0.0f, ny = 0.0f;
	REQUIRE(hand.seen("name:water", nx, ny));
	CHECK(TALL.has(nx, ny)); // (the name is where the tab shows it)
	hand.glide(nx, ny, 0.5);
	hand.pause(0.8);
	const lab::Ui::NameCardView *card = hand.card("name:water");
	REQUIRE(card != nullptr);
	CHECK(card->x >= 0.0f);
	CHECK(card->y >= 0.0f);
	CHECK(card->x + card->w <= 1920.0f);
	CHECK(card->y + card->h <= 1080.0f);
	CHECK_MESSAGE((card->x + card->w <= TALL.x + 0.5f || card->x >= TALL.x + TALL.w - 0.5f), "the card (" << card->x << ", " << card->w << ") is over the tab");
	// the card's "open the page" opens the page in the tab
	float ox = 0.0f, oy = 0.0f;
	REQUIRE(hand.seen("page:open:water", ox, oy));
	hand.glide(ox, oy, 0.4);
	hand.pause(0.1);
	REQUIRE(hand.ui->name_at(hand.x, hand.y) == "page:open:water");
	hand.click();
	hand.pause(0.4);
	CHECK(hand.ui->compendium_page() == "water");
	CHECK_FALSE(hand.seen("notebook:close"));
	CHECK(hand.seen("page:back"));
}

TEST_CASE("reference body: at a person's pace, the door to the table in the tab eases: the list and the button fade out as the table fades in, no frame's jump (SM1) (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), { "Cu", "H", "O" }));
	tab(hand, TALL);
	hand.pause(0.5);
	float bx = 0.0f, by = 0.0f;
	REQUIRE(hand.seen("compendium:ptable", bx, by));
	hand.glide(bx, by, 0.4);
	hand.pause(0.1);
	REQUIRE(hand.ui->name_at(hand.x, hand.y) == "compendium:ptable");
	std::vector<int> button{ hand.alpha_of("periodic table") };
	std::vector<int> title{ hand.alpha_of("Compendium: periodic table") };
	for (int k = 0; k < 40; ++k) {
		hand.held = k == 0;
		hand.frame();
		button.push_back(hand.alpha_of("periodic table"));
		title.push_back(hand.alpha_of("Compendium: periodic table"));
	}
	CHECK(hand.ui->compendium_view() == "periodic table");
	CHECK(button.front() == 255);
	CHECK(button.back() <= 0);
	CHECK(title.back() == 255);
	const int step = static_cast<int>(std::ceil(255.0 * (1.0 / 60.0) / 0.15)) + 3;
	for (size_t k = 1; k < button.size(); ++k) {
		CHECK_MESSAGE(std::abs(std::max(button[k], 0) - std::max(button[k - 1], 0)) <= step, "the button, frame " << k << ": " << button[k - 1] << " to " << button[k]);
		CHECK_MESSAGE(std::abs(std::max(title[k], 0) - std::max(title[k - 1], 0)) <= step, "the table's title, frame " << k << ": " << title[k - 1] << " to " << title[k]);
	}
	// and back to the list by the table's own button, eased the same way
	float cx = 0.0f, cy = 0.0f;
	REQUIRE(hand.seen("ptable:compounds", cx, cy));
	hand.glide(cx, cy, 0.4);
	hand.pause(0.1);
	std::vector<int> back{ hand.alpha_of("compounds") };
	std::vector<int> head{ hand.alpha_of("Compounds you have met (30)") };
	for (int k = 0; k < 40; ++k) {
		hand.held = k == 0;
		hand.frame();
		back.push_back(hand.alpha_of("compounds"));
		head.push_back(std::max(hand.alpha_of("Compounds you have met (30)"), hand.alpha_of("Compounds you have met (29)")));
	}
	CHECK(hand.ui->compendium_view() == "substances");
	CHECK(back.back() <= 0);
	for (size_t k = 1; k < back.size(); ++k) {
		CHECK_MESSAGE(std::abs(std::max(back[k], 0) - std::max(back[k - 1], 0)) <= step, "the table's button, frame " << k << ": " << back[k - 1] << " to " << back[k]);
		CHECK_MESSAGE(std::abs(std::max(head[k], 0) - std::max(head[k - 1], 0)) <= step, "the list's title, frame " << k << ": " << head[k - 1] << " to " << head[k]);
	}
}

TEST_CASE("reference body: a tab given and shut draws nothing and finds nothing, and the notebook alone shows the body as it did (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	tab(hand, TALL, false);
	hand.pause(0.3);
	CHECK_FALSE(hand.seen("compendium:search"));
	hand.open_compendium();
	hand.pause(0.5);
	float sx = 0.0f, sy = 0.0f;
	REQUIRE(hand.seen("compendium:search", sx, sy));
	CHECK_FALSE(TALL.has(sx, sy));
	tab(hand, TALL, true);
	hand.pause(0.3);
	float tx = 0.0f, ty = 0.0f;
	REQUIRE(hand.seen("compendium:search", tx, ty));
	CHECK(tx == doctest::Approx(sx)); // (the notebook's first, where both show it)
	CHECK(ty == doctest::Approx(sy));
	hand.press("notebook:close");
	hand.pause(0.5);
	REQUIRE(hand.seen("compendium:search", tx, ty)); // (the tab's now)
	CHECK(TALL.has(tx, ty));
}

namespace {

std::optional<lab::a11y::Element> element_of(Hand &hand, const std::string &name) {
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (e.name == name) {
			return e;
		}
	}
	return std::nullopt;
}

// the wheel, a person's, over the tab, until a part of the page is seen within the tab, BELOW px down it and no further than ABOVE px
bool wheel_to(Hand &hand, const Box &box, const std::string &what, float below, float above) {
	hand.glide(box.x + box.w * 0.5f, box.y + box.h * 0.5f, 0.3);
	float px = 0.0f, py = 0.0f;
	for (int notch = 0; notch < 120; ++notch) {
		if (hand.seen(what, px, py) && box.has(px, py) && py >= box.y + below && py <= box.y + above) {
			hand.pause(0.4);
			return hand.seen(what, px, py) && box.has(px, py);
		}
		hand.ui->zoom(hand.x, hand.y, 1.0f / 1.1f);
		hand.pause(0.45); // (the scroll's ease is done: what is seen is where it stands)
	}
	return false;
}

// the answer, waited for as it comes (the job's time is the wall's) and brought into the tab's view by the wheel, as a person reads on
bool wait_answer(Hand &hand, const Box &box) {
	const auto t0 = std::chrono::steady_clock::now();
	int frames = 0;
	while (!hand.seen("page:predict:result") && std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() < 20.0) {
		hand.frame();
		if (++frames % 40 == 0 && hand.ui->take_spoken().empty()) { // (a person reads on: the page a notch down while it works)
			hand.ui->zoom(box.x + box.w * 0.5f, box.y + box.h * 0.5f, 1.0f / 1.1f);
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(16));
	}
	hand.pause(1.0);
	return hand.seen("page:predict:result");
}

// an answer shown in the tab: its box's ground is painted (a box taller than the view too), and everything the tab drew is within it (RB1)
void check_answer_painted(Hand &hand, const Box &box, const std::string &what) {
	// the page read back up, a notch at a time: nothing drawn is outside the tab at any of them, and the answer's box (a ground as wide as the
	// page) is painted where it is in view
	hand.glide(box.x + box.w * 0.5f, box.y + box.h * 0.5f, 0.3);
	const float s = std::min(1.0f, box.w / 530.0f);
	bool ground = false;
	for (int notch = 0; notch < 40; ++notch) {
		const Extra body = body_of(hand, box);
		CHECK_MESSAGE(check_RB1(body.list, body.first, body.count, box) == "", what << ", notch " << notch << ": " << check_RB1(body.list, body.first, body.count, box));
		for (size_t k = body.first; k < body.first + body.count; ++k) {
			const lab::DrawCommand &c = body.list.commands[k];
			ground = ground || (c.type == lab::DrawCommand::Rect && c.w >= 0.9f * 490.0f * s && c.h >= 100.0f * s);
		}
		hand.ui->zoom(hand.x, hand.y, 1.1f);
		hand.pause(0.45);
	}
	CHECK_MESSAGE(ground, what << ": no ground of the answer's box is painted at any notch");
}

// silver nitrate's page, in the tab, the notebook shut
void open_silver(Hand &hand, bool many_met = false) {
	std::vector<std::string> met{ "silver_nitrate_aq", "sodium_chloride_aq" };
	if (many_met) { // (the search offers eight: a list that grows and shrinks as the typing goes)
		met = many();
		met.push_back("silver_nitrate_aq");
	}
	hand.remember(progress_of(met, {}));
	tab(hand, MID);
	hand.pause(0.5);
	hand.press("compendium:search");
	hand.type("agno");
	hand.pause(1.0);
	hand.press("compendium:open:silver_nitrate_aq");
	hand.pause(0.5);
	REQUIRE(hand.ui->compendium_page() == "silver_nitrate_aq");
}

} // namespace

TEST_CASE("reference body: a page's calculator in the tab: its fields typed into, its \"with\" search with the button low in the tab, its choices named and pressed only within the tab (RB1) (Stage 1649)") {
	Hand hand;
	open_silver(hand);
	// the button low in the tab: the search hangs under it, and must not leave the tab
	REQUIRE(wheel_to(hand, MID, "page:predict:with", 0.8f * MID.h, 0.9f * MID.h));
	hand.press("page:predict:with");
	hand.type("nacl");
	hand.pause(1.0);
	check_within(hand, MID, "the search open, its button low");
	// every choice is found only within the tab, and a press on it is the tab's
	bool any = false;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (e.name.rfind("page:predict:pick:", 0) == 0) {
			any = true;
			CHECK_MESSAGE(MID.has(e.x + 0.5f * e.w, e.y + 0.5f * e.h), e.name << " is at " << e.x << ", " << e.y << " outside the tab");
			float px = 0.0f, py = 0.0f;
			if (hand.ui->locate(e.name, px, py)) {
				CHECK_MESSAGE(MID.has(px, py), e.name << " is located at " << px << ", " << py << " outside the tab");
			}
		}
	}
	CHECK(any);
	// the pointer over the choice: its row lights, where the pointer is
	float cx = 0.0f, cy = 0.0f;
	REQUIRE(hand.seen("page:predict:pick:sodium_chloride_aq", cx, cy));
	REQUIRE(MID.has(cx, cy));
	hand.glide(MID.x + 20.0f, MID.y + 20.0f, 0.3);
	hand.pause(0.3);
	const lab::DrawList away = hand.ui->draw();
	hand.glide(cx, cy, 0.4);
	hand.pause(0.4);
	const lab::DrawList over = hand.ui->draw();
	bool lit = false;
	for (const lab::DrawCommand &c : over.commands) {
		if (c.type == lab::DrawCommand::Rect && c.x <= cx && cx < c.x + c.w && c.y <= cy && cy < c.y + c.h) {
			const bool before = std::any_of(away.commands.begin(), away.commands.end(), [&](const lab::DrawCommand &o) { return std::memcmp(&o, &c, sizeof o) == 0; });
			lit = lit || !before;
		}
	}
	CHECK_MESSAGE(lit, "the row under the pointer at " << cx << ", " << cy << " is not lit");
	hand.press("page:predict:pick:sodium_chloride_aq");
	hand.pause(0.5);
	REQUIRE(element_of(hand, "page:predict:with"));
	CHECK(element_of(hand, "page:predict:with")->value != "");
	CHECK_FALSE(hand.seen("page:predict:pick:sodium_chloride_aq"));
	check_within(hand, MID, "the second chosen");
}

TEST_CASE("reference body: a calculator's answer in the tab: a grey name not yet met is pressed and its card stays open; a source's box opens within the tab (RB1) (Stage 1649)") {
	Hand hand;
	open_silver(hand);
	REQUIRE(wheel_to(hand, MID, "page:predict:with", 0.0f, 0.4f * MID.h));
	// the conditions' fields: pressed and typed into, at a person's pace
	hand.press("page:calc:minutes");
	hand.type("5");
	hand.ui->key(lab::Ui::KeyEnter);
	hand.pause(0.1);
	REQUIRE(element_of(hand, "page:calc:minutes"));
	CHECK(element_of(hand, "page:calc:minutes")->value == "5");
	hand.press("page:calc:celsius");
	hand.type("30");
	hand.ui->key(lab::Ui::KeyEnter);
	hand.pause(0.1);
	CHECK(element_of(hand, "page:calc:celsius")->value == "30");
	hand.press("page:predict:with");
	hand.type("nacl");
	hand.pause(0.5);
	hand.press("page:predict:pick:sodium_chloride_aq");
	hand.press("page:predict:run");
	REQUIRE(wait_answer(hand, MID));
	hand.pause(0.8);
	const std::vector<std::string> before = hand.ui->met_substances();
	CHECK(std::find(before.begin(), before.end(), "silver_chloride") == before.end());
	REQUIRE(wheel_to(hand, MID, "page:predict:unmet:silver_chloride", 0.0f, 0.9f * MID.h));
	check_within(hand, MID, "the answer shown");
	float ux = 0.0f, uy = 0.0f;
	REQUIRE(hand.seen("page:predict:unmet:silver_chloride", ux, uy));
	hand.glide(ux, uy, 0.4);
	hand.pause(0.1);
	REQUIRE(hand.ui->name_at(hand.x, hand.y) == "page:predict:unmet:silver_chloride");
	// the press, frame by frame: from the first frame its card exists it stands beside the tab, level with the name pressed (SM1: it does not
	// appear at the word's place of the design and move)
	hand.held = true;
	int seen_frames = 0;
	for (int k = 0; k < 12; ++k) {
		hand.frame();
		hand.held = false;
		if (const lab::Ui::NameCardView *c = hand.card("name:silver_chloride")) {
			++seen_frames;
			const bool left = c->x + c->w <= MID.x + 40.0f && c->x + c->w >= MID.x - 40.0f, right = c->x >= MID.x + MID.w - 40.0f && c->x <= MID.x + MID.w + 40.0f;
			CHECK_MESSAGE((left || right), "frame " << k << ": the card at " << c->x << ", " << c->w << " is not beside the tab");
			const bool level = c->y - 8.0f <= uy && uy <= c->y + c->h + 8.0f;
			CHECK_MESSAGE(level, "frame " << k << ": the card (" << c->y << ", " << c->h << ") is not level with the name at " << uy);
		}
	}
	CHECK_MESSAGE(seen_frames >= 10, "the card was open in " << seen_frames << " of the 12 frames after the press");
	hand.pause(0.4);
	REQUIRE(hand.card("name:silver_chloride") != nullptr);
	const std::vector<std::string> after = hand.ui->met_substances();
	CHECK(std::find(after.begin(), after.end(), "silver_chloride") != after.end());
	hand.pause(1.0);
	CHECK_MESSAGE(hand.card("name:silver_chloride") != nullptr, "the card closed on the next frames: the word it follows is not where the name stood");
	// a source's box: pressed, open, within the tab
	REQUIRE(wheel_to(hand, MID, "page:source:predict:share:0", 0.0f, 0.9f * MID.h));
	hand.press("page:source:predict:share:0");
	hand.pause(0.6);
	check_within(hand, MID, "a source's box open");
}

TEST_CASE("reference body: a page's door to another page in the tab (page:goto) and its source's box on a property row (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), { "Cu" }));
	tab(hand, TALL);
	hand.pause(0.5);
	hand.press("compendium:ptable");
	hand.pause(1.0);
	hand.press("ptable:29");
	hand.pause(0.5);
	REQUIRE(hand.ui->compendium_page() == "element:Cu");
	REQUIRE(wheel_to(hand, TALL, "page:goto:copper", 0.0f, 0.9f * TALL.h));
	hand.press("page:goto:copper");
	hand.pause(0.6);
	CHECK(hand.ui->compendium_page() == "copper");
	CHECK_FALSE(hand.seen("notebook:close"));
	REQUIRE(wheel_to(hand, TALL, "page:source:molar_mass", 0.0f, 0.9f * TALL.h));
	hand.press("page:source:molar_mass");
	hand.pause(0.6);
	check_within(hand, TALL, "a property's source open");
}

TEST_CASE("reference body: the tab covers the room: a burner card's knob and the tree's items under it are not the room's (Stage 1649)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/demo.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	ui->frame(1.0 / 60.0);
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("item:burner", x, y));
	ui->pointer(x, y, false, lab::Ui::ModShift);
	ui->pointer(x, y, true, lab::Ui::ModShift);
	ui->pointer(x, y, false, lab::Ui::ModShift);
	ui->pointer(960.0f, 200.0f, false);
	ui->frame(1.0 / 60.0);
	float kx = 0.0f, ky = 0.0f;
	REQUIRE(ui->locate("knob:gas:burner@0", kx, ky));
	REQUIRE(ui->locate("item:burner", x, y));
	CHECK(ui->covered("item:burner").empty());
	const auto valve = [&]() {
		for (const lab::ItemView &v : ui->lab().view().items) {
			if (v.id == "burner") {
				return v.valve;
			}
		}
		return -1.0;
	};
	// the tab over the knob and the burner
	const float bx = std::clamp(std::min(kx, x) - 100.0f, 0.0f, 1500.0f), by = std::clamp(std::min(ky, y) - 100.0f, 0.0f, 800.0f);
	ui->set_reference_tab(bx, by, 380.0f, 500.0f, true);
	for (int k = 0; k < 20; ++k) {
		ui->frame(1.0 / 60.0);
	}
	REQUIRE(Box{ bx, by, 380.0f, 500.0f }.has(kx, ky));
	CHECK_MESSAGE(ui->covered("item:burner") == "reference tab", "covered by: " << ui->covered("item:burner"));
	ui->pointer(kx, ky, false);
	ui->frame(1.0 / 60.0);
	ui->pointer(kx, ky, true);
	ui->frame(1.0 / 60.0);
	ui->pointer(kx + 40.0f, ky + 40.0f, true);
	ui->frame(1.0 / 60.0);
	ui->pointer(kx + 40.0f, ky + 40.0f, false);
	ui->frame(1.0 / 60.0);
	CHECK_MESSAGE(valve() == doctest::Approx(0.0), "the knob under the tab took the press: valve " << valve());
}

TEST_CASE("reference body: at the least rectangle every body lies within it: the list, the table, an element's page, a substance's page, the calculator's search open, a source's box; a pixel under it says 'too small' and answers nothing (RB1) (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), { "Cu", "H", "O", "Fe", "C", "Na" }));
	tab(hand, LEAST);
	hand.pause(0.5);
	check_within(hand, LEAST, "the list at the least");
	hand.press("compendium:ptable");
	hand.pause(1.0);
	REQUIRE(hand.ui->compendium_view() == "periodic table");
	check_within(hand, LEAST, "the table at the least");
	// the table's last slot (lawrencium) is found within it
	float lx = 0.0f, ly = 0.0f;
	REQUIRE(hand.seen("ptable:103", lx, ly));
	CHECK_MESSAGE(LEAST.has(lx, ly + 0.5f * 40.0f * LEAST.w / 530.0f), "the last row at " << lx << ", " << ly);
	hand.press("ptable:29");
	hand.pause(0.5);
	REQUIRE(hand.ui->compendium_page() == "element:Cu");
	check_within(hand, LEAST, "an element's page at the least");
	hand.press("page:back");
	hand.pause(0.5);
	hand.press("ptable:compounds");
	hand.pause(1.0);
	hand.press("compendium:search");
	hand.type("wat");
	hand.pause(1.0);
	hand.press("compendium:open:water");
	hand.pause(0.5);
	REQUIRE(hand.ui->compendium_page() == "water");
	check_within(hand, LEAST, "a substance's page at the least");
	// a pixel under: nothing found, nothing answered
	for (const Box &box : { UNDER_H, UNDER_W }) {
		tab(hand, box);
		hand.pause(0.3);
		CHECK_FALSE(hand.seen("page:back"));
		const std::string page = hand.ui->compendium_page();
		hand.x = box.x + 100.0f;
		hand.y = box.y + 100.0f;
		hand.click();
		CHECK(hand.ui->compendium_page() == page);
	}
}

TEST_CASE("reference body: at the least rectangle a calculator's search open and a source's box open, and an answer's box painted whole of what is in view (RB1) (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of({ "silver_nitrate_aq", "sodium_chloride_aq" }, {}));
	tab(hand, LEAST);
	hand.pause(0.5);
	hand.press("compendium:search");
	hand.type("agno");
	hand.pause(1.0);
	hand.press("compendium:open:silver_nitrate_aq");
	hand.pause(0.5);
	REQUIRE(wheel_to(hand, LEAST, "page:predict:with", 0.0f, 0.5f * LEAST.h));
	hand.press("page:predict:with");
	hand.type("nacl");
	hand.pause(1.0);
	check_within(hand, LEAST, "the search open at the least");
	hand.press("page:predict:pick:sodium_chloride_aq");
	REQUIRE(wheel_to(hand, LEAST, "page:predict:run", 0.0f, 0.9f * LEAST.h));
	hand.press("page:predict:run");
	REQUIRE(wait_answer(hand, LEAST));
	hand.pause(1.0);
	check_answer_painted(hand, LEAST, "the silver chloride answer at the least");
	REQUIRE(wheel_to(hand, LEAST, "page:source:predict:share:0", 0.0f, 0.9f * LEAST.h));
	hand.press("page:source:predict:share:0");
	hand.pause(0.6);
	check_within(hand, LEAST, "a source's box open at the least");
}

TEST_CASE("reference body: a long source in the least rectangle: its box is held within the tab, above or below its marker (RB1) (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of({ "sodium_chloride", "potassium_nitrate_aq" }, {}));
	tab(hand, LEAST);
	hand.pause(0.5);
	hand.press("compendium:search");
	hand.type("nacl");
	hand.pause(1.0);
	hand.press("compendium:open:sodium_chloride");
	hand.pause(0.5);
	REQUIRE(wheel_to(hand, LEAST, "page:predict:with", 0.0f, 0.5f * LEAST.h));
	hand.press("page:predict:with");
	hand.type("potassium");
	hand.pause(0.5);
	hand.press("page:predict:pick:potassium_nitrate_aq");
	REQUIRE(wheel_to(hand, LEAST, "page:predict:run", 0.0f, 0.9f * LEAST.h));
	hand.press("page:predict:run");
	REQUIRE(wait_answer(hand, LEAST));
	hand.pause(1.0);
	check_answer_painted(hand, LEAST, "the K against Q answer at the least");
	// the K source's marker brought down the tab from below, at three heights of it (the lowest first): its box, a long one, within the tab
	int opened = 0;
	for (const float at : { 0.7f, 0.45f, 0.2f }) {
		if (!wheel_to(hand, LEAST, "page:source:predict:k", at * LEAST.h, (at + 0.12f) * LEAST.h)) {
			continue;
		}
		hand.press("page:source:predict:k");
		hand.pause(0.6);
		++opened;
		check_within(hand, LEAST, "the K source open at " + std::to_string(at));
		hand.press("page:source:predict:k"); // (shut again)
		hand.pause(0.4);
	}
	CHECK_MESSAGE(opened >= 1, "the K source reached at " << opened << " of three heights");
}

TEST_CASE("reference body: with the search open a page scrolled under it moves the list as the button moves: no frame jumps it (SM1) (Stage 1649)") {
	Hand hand;
	open_silver(hand);
	REQUIRE(wheel_to(hand, MID, "page:predict:with", 0.2f * MID.h, 0.45f * MID.h)); // (the list opens under the button)
	hand.press("page:predict:with");
	hand.type("nacl");
	hand.pause(1.0);
	float lx = 0.0f, ly = 0.0f, bx = 0.0f, by = 0.0f;
	REQUIRE(hand.seen("page:predict:pick:sodium_chloride_aq", lx, ly));
	REQUIRE(hand.seen("page:predict:with", bx, by));
	CHECK(ly > by);
	// the page scrolled back up (the button goes down the tab, past where the list would no longer fit under it), a frame at a time
	hand.glide(MID.x + MID.w * 0.5f, MID.y + MID.h * 0.5f, 0.3);
	float worst = 0.0f, last = ly;
	for (int notch = 0; notch < 14; ++notch) {
		hand.ui->zoom(hand.x, hand.y, 1.1f);
		for (int k = 0; k < 20; ++k) {
			hand.frame();
			float nx = 0.0f, ny = 0.0f;
			if (hand.seen("page:predict:pick:sodium_chloride_aq", nx, ny)) {
				worst = std::max(worst, std::fabs(ny - last));
				last = ny;
			}
		}
	}
	CHECK_MESSAGE(worst <= 8.0f, "the list moved " << worst << " px in a frame");
}

TEST_CASE("reference body: the least rectangle is computed from the layout, not chosen: the table's last row and its foot line stand within it, tight to it; the API says where it is (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), { "Cu", "H", "O", "Fe", "C", "Na" }));
	tab(hand, TALL);
	hand.pause(0.3);
	hand.press("compendium:ptable");
	hand.pause(1.0);
	REQUIRE(hand.ui->compendium_view() == "periodic table");
	// where the table's last row ends in the body's own px (lawrencium: the actinides' row), from the tab it is drawn in
	const float s_tall = TALL.w / 530.0f;
	float cx = 0.0f, cy = 0.0f;
	REQUIRE(hand.seen("ptable:103", cx, cy));
	const float last_bottom = (cy + 20.0f * s_tall - TALL.y) / s_tall;
	float lw = 0.0f, lh = 0.0f;
	lab::Ui::reference_least(320.0f, lw, lh);
	CHECK(lw == doctest::Approx(320.0f));
	const float body = lh / (lw / 530.0f); // the body's design px at the least
	// the foot line (12 px) stands under the last row, and the floor is no taller than that and its room (a table made taller than the floor
	// moves this, or the floor)
	CHECK_MESSAGE(body >= last_bottom + 12.0f, "the floor " << body << " design px; the last row ends at " << last_bottom);
	CHECK_MESSAGE(body <= last_bottom + 36.0f, "the floor " << body << " design px; the last row ends at " << last_bottom << ": the floor is not tight");
	// the floor's own rectangle shows the body, a pixel under it does not, and the width's floor is the same by scale
	const Box at{ 1500.0f, 60.0f, lw, lh + 0.5f }, under{ 1500.0f, 60.0f, lw, lh - 1.0f };
	tab(hand, at);
	hand.pause(0.3);
	CHECK(hand.seen("ptable:103"));
	check_within(hand, at, "the table at the floor the API gives");
	tab(hand, under);
	hand.pause(0.3);
	CHECK_FALSE(hand.seen("ptable:103"));
	// the list and a page need no more than the table: the list's window holds rows, a page's view its title and fields (RB1 at the floor)
	lab::Ui::reference_least(530.0f, lw, lh);
	CHECK(lw == doctest::Approx(530.0f));
	CHECK(lh == doctest::Approx(body)); // (at the body's own width the design is the px)
	lab::Ui::reference_least(100.0f, lw, lh);
	CHECK(lw == doctest::Approx(318.0f).epsilon(0.001)); // (a narrower one is raised to 60%)
}

namespace {

// where a text is on the screen now (its baseline's y), -1 where it is not drawn
float text_y(Hand &hand, const std::string &text, bool prefix = false) {
	const lab::DrawList &list = hand.ui->draw();
	for (const lab::DrawCommand &c : list.commands) {
		if (c.type != lab::DrawCommand::Text) {
			continue;
		}
		const std::string s = list.text.c_str() + c.first;
		if (prefix ? s.rfind(text, 0) == 0 : s == text) {
			return c.y;
		}
	}
	return -1.0f;
}

// the search list's foot note's y (its box's foot), whatever it says
float list_foot_y(Hand &hand) {
	const float a = text_y(hand, "only substances met", true);
	return a >= 0.0f ? a : text_y(hand, "none met matches", true);
}

// the search opened on the silver page with its button LOW in the tab (the list stands over it), "nacl" typed
void open_search_low(Hand &hand) {
	open_silver(hand);
	REQUIRE(wheel_to(hand, MID, "page:predict:with", 0.8f * MID.h, 0.9f * MID.h));
	hand.press("page:predict:with");
	hand.type("nacl");
	hand.pause(1.0);
	REQUIRE(list_foot_y(hand) > 0.0f);
}

} // namespace

TEST_CASE("reference body: the search list shut by its own button, Esc or a press elsewhere fades where it stood: no frame moves it (SM1) (Stage 1649)") {
	for (const int how : { 0, 1, 2 }) {
		CAPTURE(how);
		Hand hand;
		open_search_low(hand);
		float bx = 0.0f, by = 0.0f;
		REQUIRE(hand.seen("page:predict:with", bx, by));
		const float before = list_foot_y(hand);
		if (how == 0) {
			hand.glide(bx, by, 0.4);
			hand.pause(0.1);
		} else if (how == 2) {
			hand.glide(MID.x + 30.0f, MID.y + 40.0f, 0.4);
			hand.pause(0.1);
		}
		float worst = 0.0f, last = before;
		int seen_frames = 0;
		if (how == 1) {
			hand.ui->key(lab::Ui::KeyEscape);
		} else {
			hand.held = true;
		}
		for (int k = 0; k < 24; ++k) {
			hand.frame();
			hand.held = false;
			const float y = list_foot_y(hand);
			if (y >= 0.0f) {
				++seen_frames;
				worst = std::max(worst, std::fabs(y - last));
				last = y;
			}
		}
		CHECK_MESSAGE(seen_frames >= 3, "the list faded in " << seen_frames << " frames");
		CHECK_MESSAGE(worst <= 1.0f, "the list moved " << worst << " px in a frame while it faded (its foot was at " << before << ")");
		CHECK_MESSAGE(std::fabs(last - before) <= 1.0f, "the list faded at " << last << ", not where it stood, " << before);
	}
}

TEST_CASE("reference body: the list over a low button stands on it, its foot at the button, and gains and loses rows as the typing goes: its foot stays, its top moves by a step a frame (SM1) (Stage 1649)") {
	Hand hand;
	open_silver(hand, true);
	REQUIRE(wheel_to(hand, MID, "page:predict:with", 0.8f * MID.h, 0.9f * MID.h));
	hand.press("page:predict:with");
	hand.pause(1.0);
	float bx = 0.0f, by = 0.0f;
	REQUIRE(hand.seen("page:predict:with", bx, by));
	const float s = MID.w / 530.0f;
	const auto offered = [&]() {
		int n = 0;
		for (const lab::a11y::Element &e : hand.ui->elements()) {
			n += e.name.rfind("page:predict:pick:", 0) == 0 ? 1 : 0;
		}
		return n;
	};
	// eight rows to start, the foot of the box on the button
	REQUIRE(offered() == 8);
	const float foot = list_foot_y(hand);
	REQUIRE(foot > 0.0f);
	const bool near = by - foot >= 0.0f && by - foot <= 60.0f * s;
	CHECK_MESSAGE(near, "the list's foot note is at " << foot << ", the button at " << by);
	// a letter at a time to fewer rows, then a letter deleted at a time back to eight: each frame, the foot where it was and the field's top
	// by a step (seven rows of 30 design px eased over 9 frames at 0.72: some 7 px a frame; the jump was 20 px and more)
	float worst_top = 0.0f, worst_foot = 0.0f;
	std::string query;
	float last_top = text_y(hand, "_");
	REQUIRE(last_top > 0.0f);
	int fewest = 8, most_after = 0;
	const auto frames = [&]() {
		for (int k = 0; k < 16; ++k) {
			hand.frame();
			const float y = text_y(hand, query + "_");
			if (y >= 0.0f) {
				worst_top = std::max(worst_top, std::fabs(y - last_top));
				last_top = y;
			}
			const float f = list_foot_y(hand);
			if (f >= 0.0f) {
				worst_foot = std::max(worst_foot, std::fabs(f - foot));
			}
		}
	};
	for (const char c : std::string("nacl")) {
		hand.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
		query += c;
		frames();
		fewest = std::min(fewest, offered());
	}
	CHECK_MESSAGE(fewest < 8, "typing \"nacl\" left " << fewest << " rows: no row was taken away");
	for (int k = 0; k < 4; ++k) {
		hand.ui->key(lab::Ui::KeyBackspace);
		query.pop_back();
		frames();
		most_after = std::max(most_after, offered());
	}
	CHECK_MESSAGE(most_after == 8, "deleting the letters brought back " << most_after << " rows, not eight");
	CHECK_MESSAGE(worst_top <= 10.0f, "the search field moved " << worst_top << " px in a frame as the list narrowed or grew");
	CHECK_MESSAGE(worst_foot <= 1.5f, "the list's foot moved " << worst_foot << " px: it is not on the button as rows come and go");
	check_within(hand, MID, "the list grown again");
}

TEST_CASE("reference body: typing goes to the field pressed last, in the notebook or in the tab, the other's focus given up (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of({ "silver_nitrate_aq", "sodium_chloride_aq" }, {}));
	hand.press("notebook");
	hand.press("notebook:tab:calculator");
	hand.press("notebook:calc:mass");
	tab(hand, TALL);
	hand.pause(0.5);
	const size_t all = hand.ui->compendium_rows().size();
	const auto drawn = [&](const std::string &text) { return hand.ui->draw().text.find(text) != std::string::npos; };
	// the tab's search first, then the notebook's field (a formula): the letters are the field's
	hand.press("compendium:search");
	hand.type("agno");
	hand.pause(0.8);
	const size_t found = hand.ui->compendium_rows().size();
	CHECK(found < all);
	hand.press("notebook:calc:field:0");
	hand.type("AuCl3");
	hand.pause(0.5);
	CHECK_MESSAGE(hand.ui->compendium_rows().size() == found, "the tab's search took letters typed in the notebook's field: " << hand.ui->compendium_rows().size() << " rows, " << found << " before");
	CHECK_MESSAGE(drawn("the tables know no Au"), "the notebook's field did not take its formula");
	// and back: the field first, then the tab's search: the field keeps its formula
	hand.press("compendium:search");
	hand.type("e");
	hand.pause(0.8);
	CHECK_MESSAGE(drawn("the tables know no Au"), "the notebook's field took letters typed in the tab's search");
	CHECK_MESSAGE(drawn("agnoe"), "the tab's search did not take its letter");
	hand.ui->key(lab::Ui::KeyBackspace);
	hand.pause(0.5);
	hand.press("compendium:open:silver_nitrate_aq");
	hand.pause(0.5);
	// a page's own field in the tab, then the notebook's
	REQUIRE(wheel_to(hand, TALL, "page:calc:grams", 0.0f, 0.8f * TALL.h));
	hand.press("page:calc:grams");
	hand.type("5");
	CHECK(element_of(hand, "page:calc:grams")->value == "5");
	hand.press("notebook:calc:field:0");
	hand.type("Cu2CO3(OH)2");
	hand.pause(0.3);
	CHECK_MESSAGE(element_of(hand, "page:calc:grams")->value == "5", "a page's field took letters typed in the notebook's: " << element_of(hand, "page:calc:grams")->value);
	CHECK_MESSAGE(drawn("M = 221.114 g/mol"), "the notebook's field did not take its formula after a page's field");
	// the "with ..." search open in the tab, then the notebook's field
	REQUIRE(wheel_to(hand, TALL, "page:predict:with", 0.0f, 0.8f * TALL.h));
	hand.press("page:predict:with");
	hand.press("notebook:calc:field:0");
	hand.type("AuCl3");
	hand.pause(0.3);
	CHECK_MESSAGE(drawn("the tables know no Au"), "the notebook's field did not take its formula with the search open");
	CHECK_FALSE(hand.seen("page:predict:search"));
}

TEST_CASE("reference body: the least rectangle at any width shows the body: the width's own floor, as the API returns it, without a pixel added (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	int refused = 0, tried = 0;
	float first_refused = 0.0f;
	hand.frame();
	// every width a hundredth of a px apart (a float's rounding in the last bit refuses one in 21 000 of them: 529.26 was one), asked of the tree
	for (int k = 31800; k < 70000; ++k) {
		const float w = static_cast<float>(k) / 100.0f;
		float lw = 0.0f, lh = 0.0f;
		lab::Ui::reference_least(w, lw, lh);
		tab(hand, Box{ 1200.0f, 40.0f, lw, lh });
		float px = 0.0f, py = 0.0f;
		++tried;
		if (!hand.ui->locate("compendium:search", px, py)) {
			first_refused = refused == 0 ? w : first_refused;
			++refused;
		}
	}
	CHECK_MESSAGE(refused == 0, refused << " of " << tried << " widths' least rectangles are refused, the first at " << first_refused);
}

TEST_CASE("reference body: a press outside the body gives up its focus before any handler that takes the press: a Supplies search, a burner's knob (Stage 1649)") {
	Hand hand("data/benches/demo.json");
	hand.remember(progress_of(many(), {}));
	tab(hand, TALL);
	hand.pause(0.5);
	hand.press("compendium:search");
	hand.type("wat");
	hand.pause(0.8);
	const size_t found = hand.ui->compendium_rows().size();
	const size_t all = [&]() {
		hand.ui->key(lab::Ui::KeyBackspace);
		hand.ui->key(lab::Ui::KeyBackspace);
		hand.ui->key(lab::Ui::KeyBackspace);
		hand.pause(0.8);
		const size_t n = hand.ui->compendium_rows().size();
		for (const char c : std::string("wat")) {
			hand.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
		}
		hand.pause(0.8);
		return n;
	}();
	REQUIRE(found < all);
	// the Supplies search: its press is a handler of its own that returns; the letters that follow are its, not the compendium's
	hand.press("booknote:supplies");
	hand.press("search:supplies");
	hand.type("zz");
	hand.ui->key(lab::Ui::KeyEnter);
	hand.pause(0.5);
	CHECK_MESSAGE(hand.ui->compendium_rows().size() == found, "the compendium's search took letters typed in the Supplies search: " << hand.ui->compendium_rows().size() << " rows, " << found << " before");
	// a burner's knob, pressed after the compendium's search was pressed again
	hand.press("booknote:supplies"); // (shut again)
	float bx = 0.0f, by = 0.0f;
	REQUIRE(hand.seen("item:burner", bx, by));
	hand.ui->pointer(bx, by, false, lab::Ui::ModShift); // (chosen, not taken up)
	hand.ui->pointer(bx, by, true, lab::Ui::ModShift);
	hand.ui->pointer(bx, by, false, lab::Ui::ModShift);
	hand.x = 960.0f;
	hand.y = 200.0f;
	hand.pause(0.3);
	float kx = 0.0f, ky = 0.0f;
	REQUIRE(hand.ui->locate("knob:gas:burner@0", kx, ky));
	REQUIRE_FALSE(TALL.has(kx, ky));
	hand.press("compendium:search");
	hand.glide(kx, ky, 0.4);
	hand.pause(0.1);
	hand.click();
	hand.pause(0.2);
	hand.type("zz");
	hand.pause(0.5);
	CHECK_MESSAGE(hand.ui->compendium_rows().size() == found, "the compendium's search took letters typed after a knob was pressed: " << hand.ui->compendium_rows().size() << " rows, " << found << " before");
}
