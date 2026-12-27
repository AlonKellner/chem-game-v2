// Stage 1649 (GAME_SPEC §13.27 the list, §13.28 a page, §13.33 the periodic table; §18 RB1; docs/TDD_1649_REFERENCE_BODY_IN_A_RECT.md;
// S5 of the screen-information redesign, q1792): the compendium's body drawn into a rectangle the screen gives (Screen's right-edge
// reference tab), with its presses, its names and its scroll, from one state shared with the notebook's reference page. Played at a
// person's pace: the pointer goes where a hand goes, a frame at a time, and finds a thing only where the screen shows it.
#include "reference_hand.hpp"

#include "lab/compendium.hpp"
#include "lab/periodic_table.hpp"

#include <set>

using namespace refbody;

namespace {

const Box TALL{ 1500.0f, 60.0f, 380.0f, 900.0f }; // a tall narrow one at the right edge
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
	hand.tab(TALL);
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
	hand.tab(TALL);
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
	hand.tab(SMALL);
	hand.pause(0.5);
	CHECK(hand.seen("compendium:search"));
	check_within(hand, SMALL, "the list in the small one");
	// the body's own text is smaller in the narrower one: its scale is the width's
	hand.tab(TALL);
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
		hand.tab(box);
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
	// the least that shows: 60% of the width (320 px of 530), 420 design px of height (255 of them)
	const Box least{ 1500.0f, 60.0f, 320.0f, 255.0f };
	hand.tab(least);
	hand.pause(0.3);
	CHECK(hand.seen("compendium:search"));
	check_within(hand, least, "the least");
}

TEST_CASE("reference body: a search, a chip, a row's page, back, the door to the table, a slot's page, and back to the list, all pressed in the tab at a person's pace: the notebook is left shut (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), { "Cu", "H", "O", "Fe", "C" }));
	hand.tab(TALL);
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
	hand.tab(TALL);
	hand.pause(0.3);
	hand.press("compendium:ptable");
	hand.pause(1.0);
	REQUIRE(hand.ui->compendium_view() == "periodic table");
	for (const Box &box : { TALL, SMALL }) {
		hand.tab(box);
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
	hand.tab(TALL);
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
	hand.tab(TALL); // (800..1330 the notebook's, 1500..1880 the tab's: side by side)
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
	hand.tab(TALL);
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
	CHECK_MESSAGE(y1 < y0 - 20.0f, "the row went from " << y0 << " to " << y1);
	CHECK(y0 - y1 < 3.0f * 44.0f * 380.0f / 530.0f + 1.0f);
	check_within(hand, TALL, "the list scrolled");
	// a page: the wheel scrolls it, its parts stay within the tab's rectangle as they pass its edges
	hand.press("compendium:open:" + rows[4]);
	hand.pause(0.5);
	REQUIRE_FALSE(hand.ui->compendium_page().empty());
	float bx = 0.0f, by0 = 0.0f;
	REQUIRE(hand.seen("page:back", bx, by0));
	hand.glide(TALL.x + 190.0f, TALL.y + 450.0f, 0.4);
	for (int k = 0; k < 4; ++k) {
		hand.ui->zoom(hand.x, hand.y, 1.0f / 1.1f);
		hand.pause(0.15);
	}
	hand.pause(0.8);
	check_within(hand, TALL, "a page scrolled");
}

TEST_CASE("reference body: a name in the tab opens its card beside the tab, on the screen, not over it (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.tab(TALL);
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
	hand.tab(TALL);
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
	hand.tab(TALL, false);
	hand.pause(0.3);
	CHECK_FALSE(hand.seen("compendium:search"));
	hand.open_compendium();
	hand.pause(0.5);
	float sx = 0.0f, sy = 0.0f;
	REQUIRE(hand.seen("compendium:search", sx, sy));
	CHECK_FALSE(TALL.has(sx, sy));
	hand.tab(TALL, true);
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
