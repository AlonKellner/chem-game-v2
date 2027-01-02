// Stage 1712, the seventh review's mends (GAME_SPEC §13.33): what is painted in front of the tables' panel takes its own press, and nothing else on
// the panel does; a press on the panel lets go of every field typed into; the panel covers the room with all of its rectangle, its head too.
#include "reference_hand.hpp"
#include "pupil.hpp"

#include <fstream>
#include <functional>
#include <map>
#include <regex>
#include <sstream>

using namespace refbody;
using nlohmann::json;

namespace {

constexpr float PANEL_X = 1340.0f; // (the panel's left edge, open)

json vessel(const std::string &id, int col, int row, double water_g) {
	return { { "id", id }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 100 }, { "at", { col, row } }, { "contents", { { "water", { { "g", water_g } } } } } };
}

void open_bench(Hand &hand, const json &items, float zoom = 1.0f, float at_x = 1000.0f, float at_y = 700.0f) {
	const json b = { { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } }, { "items", items } };
	std::string why;
	hand.ui = lab::Ui::open(b.dump(), why);
	REQUIRE_MESSAGE(hand.ui != nullptr, why);
	hand.ui->whole_view();
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	if (zoom != 1.0f) {
		hand.ui->zoom(at_x, at_y, zoom);
		hand.pause(0.5);
	}
}

void open_panel(Hand &hand) {
	hand.press("booknote:tables");
	hand.pause(0.8);
	hand.press("tables:compounds");
	hand.pause(0.8);
	REQUIRE(hand.seen("compendium:search"));
}

// to a HUD label or a chip of its ring, and a click (name_at tells the bench's square there, not the label)
void click_on(Hand &hand, const std::string &what) {
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(hand.seen(what, x, y), what << " not on the screen");
	hand.glide(x, y, 0.4);
	hand.pause(0.1);
	hand.click();
	hand.pause(0.5);
}

// what the panel shows, by name and place
std::string shown(Hand &hand) {
	std::string out;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (e.name.rfind("tables:", 0) == 0 || e.name.rfind("compendium:", 0) == 0 || e.name.rfind("page:", 0) == 0) {
			out += e.name + "@" + std::to_string(std::lround(e.y)) + ";";
		}
	}
	return out + hand.ui->compendium_page();
}

lab::ItemView item(Hand &hand, const std::string &id) {
	for (const lab::ItemView &v : hand.ui->lab().view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no " << id);
	return {};
}

bool taker(Hand &hand, const std::string &name) {
	for (const auto &t : hand.ui->escape_takers()) {
		if (t.first == name) {
			return t.second;
		}
	}
	FAIL("no " << name << " in the list");
	return false;
}

// the calls that paint, in the order they are made after the call FROM in the body of the function whose head is HEAD
std::vector<std::string> paints_after(const std::string &source, const std::string &head, const std::string &from) {
	std::vector<std::string> out;
	const size_t at = source.find(head);
	const size_t end = at == std::string::npos ? at : source.find("\n}", at), start = at == std::string::npos ? at : source.find(from, at);
	if (start == std::string::npos || start >= end) {
		return out;
	}
	std::istringstream lines(source.substr(start + from.size(), end - start - from.size()));
	static const std::regex call(R"((paint_[a-z_]+)\()");
	for (std::string line; std::getline(lines, line);) {
		line = line.substr(0, line.find("//"));
		for (std::sregex_iterator m(line.begin(), line.end(), call), none; m != none; ++m) {
			out.push_back((*m)[1]);
		}
	}
	return out;
}

} // namespace

TEST_CASE("tables front: a label's ring of chips and the field it opens lie in front of the open panel: a press there is theirs, the panel as it was, at 1x and zoomed (Stage 1712)") {
	for (const float zoom : { 1.0f, 2.0f }) {
		for (const std::string action : { "remove", "edit" }) {
			INFO("zoom ", zoom, " ", action);
			Hand hand;
			open_bench(hand, json::array({ vessel("cup", zoom == 1.0f ? 42 : 35, 16, 20) }), zoom);
			std::string why;
			REQUIRE_MESSAGE(hand.ui->lab().command(R"({"do": "relabel", "item": "cup", "text": "my acid"})", why), why);
			hand.pause(0.5);
			open_panel(hand);
			float x = 0.0f, y = 0.0f;
			REQUIRE_MESSAGE(hand.seen("label:cup:own", x, y), "the label stands beside the panel");
			click_on(hand, "label:cup:own");
			const std::string before = shown(hand);
			// a chip's part that lies over the panel
			float left = 0.0f, right = 0.0f;
			for (const lab::a11y::Element &e : hand.ui->elements()) {
				if (e.name == "label:cup:own:" + action) {
					left = e.x;
					right = e.x + e.w;
					y = e.y + 0.5f * e.h;
				}
			}
			REQUIRE(right > left);
			REQUIRE_MESSAGE((action == "edit" || right > PANEL_X + 8.0f), "the chip lies over the panel: " << left << " to " << right); // ("edit" stands on the label's other side: it is the field it opens that lies over the panel)
			hand.glide(action == "edit" ? 0.5f * (left + right) : std::max(left, PANEL_X) + 4.0f, y, 0.4);
			hand.pause(0.2);
			hand.click();
			hand.pause(0.5);
			CHECK(shown(hand) == before);
			if (action == "remove") {
				CHECK(item(hand, "cup").second_label.empty());
				continue;
			}
			REQUIRE(taker(hand, "relabel field"));
			REQUIRE(hand.seen("relabel:cup", x, y));
			hand.glide(PANEL_X + 10.0f, y, 0.4); // (its right part, over the panel)
			REQUIRE_MESSAGE(PANEL_X + 10.0f < x + 110.0f, "the field reaches over the panel: its middle at " << x);
			hand.click();
			CHECK_MESSAGE(taker(hand, "relabel field"), "a press in the field leaves it open");
			CHECK(shown(hand) == before);
			hand.type("!");
			hand.ui->key(lab::Ui::KeyEnter);
			hand.pause(0.2);
			CHECK(item(hand, "cup").second_label == "my acid!");
		}
	}
}

TEST_CASE("tables front: a standing vessel's fill bar lies in front of the open panel: a press on it fills the vessel, the panel as it was; a rest on the panel over a hidden vessel shows none (Stage 1712)") {
	const json tap = { { "id", "water_tap" }, { "kind", "water_tap" }, { "at", { 41, 12 } }, { "hangs", true } };
	{
		Hand hand;
		open_bench(hand, json::array({ tap, vessel("beaker", 42, 16, 0.0) }));
		open_panel(hand);
		const std::string before = shown(hand);
		float x = 0.0f, y = 0.0f;
		REQUIRE(hand.seen("item:beaker", x, y));
		REQUIRE(x < PANEL_X);
		hand.glide(x, y, 0.5);
		hand.pause(0.8);
		REQUIRE_MESSAGE(hand.seen("bar:tap", x, y), "the bar shown");
		REQUIRE_MESSAGE(x > PANEL_X, "it lies over the panel: " << x);
		hand.glide(x, y, 0.5);
		hand.click();
		CHECK(shown(hand) == before);
		hand.pause(3.0);
		CHECK_MESSAGE(item(hand, "beaker").liquid_ml > 1.0, "filling: " << item(hand, "beaker").liquid_ml);
	}
	{
		json far = tap;
		far["at"] = { 50, 12 };
		Hand hand;
		open_bench(hand, json::array({ far, vessel("beaker", 51, 16, 0.0) }));
		float x = 0.0f, y = 0.0f;
		REQUIRE(hand.seen("item:beaker", x, y));
		REQUIRE(x > PANEL_X);
		hand.glide(x, y, 0.5);
		hand.pause(0.8);
		REQUIRE_MESSAGE(hand.seen("bar:tap"), "with the panel shut a rest on it shows its bar");
		open_panel(hand);
		hand.glide(x, y, 0.5);
		hand.pause(0.8);
		CHECK_FALSE(hand.seen("bar:tap"));
	}
}

TEST_CASE("tables front: a vessel carried and rested on the open panel shows no chips of a vessel hidden under it (Stage 1712)") {
	for (const bool panel : { false, true }) {
		Hand hand;
		open_bench(hand, json::array({ vessel("mix", 10, 16, 20), vessel("hidden", 50, 16, 20) }));
		float hx = 0.0f, hy = 0.0f, x = 0.0f, y = 0.0f;
		REQUIRE(hand.seen("item:hidden", hx, hy));
		REQUIRE(hx > PANEL_X);
		if (panel) {
			open_panel(hand);
		}
		REQUIRE(hand.seen("item:mix", x, y));
		hand.glide(x, y, 0.5);
		hand.click();
		hand.glide(hx, hy, 0.8);
		hand.pause(0.8);
		INFO("panel open: ", panel);
		CHECK(taker(hand, "chips") == !panel);
	}
}

TEST_CASE("tables front: a goal's editor open beside the panel: a press on the editor is its own, a press on the panel the panel's (Stage 1712)") {
	Hand hand("data/benches/lab.json");
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	hand.press("booknote:storage");
	hand.press("goal:4");
	REQUIRE(taker(hand, "part or goal editor"));
	open_panel(hand);
	hand.press("tables:densities");
	hand.pause(0.6);
	bool row = false;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		row = row || e.name.rfind("reference:densities:", 0) == 0;
	}
	CHECK_MESSAGE(row, "the panel's button turned its page");
	CHECK(taker(hand, "part or goal editor"));
	const std::string before = shown(hand);
	hand.press("edit:cancel");
	CHECK_FALSE(taker(hand, "part or goal editor"));
	CHECK(shown(hand) == before);
}

TEST_CASE("tables front: with the debug view keeping the details open under the panel, a press where a lesson's word lies hidden opens nothing of the lesson's (Stage 1712)") {
	Hand hand("data/benches/lab.json");
	std::string why;
	hand.remember(progress_of(many(), {}));
	REQUIRE_MESSAGE(hand.ui->choose("fizz", why), why);
	hand.pause(0.5);
	hand.press("booknote:clock");
	hand.press("debug"); // (its details kept open: the lesson's card in them)
	hand.glide(900.0f, 700.0f, 0.4);
	hand.pause(0.5);
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(hand.seen("name:malachite", x, y), "the lesson's word, in the details");
	REQUIRE(x > PANEL_X);
	hand.press("booknote:tables");
	hand.pause(0.8);
	REQUIRE(hand.seen("tables:compounds"));
	REQUIRE(hand.ui->compendium_page().empty());
	CHECK(hand.ui->name_at(x, y) != "name:malachite");
	hand.glide(x, y, 0.4);
	hand.click();
	hand.pause(0.5);
	CHECK(hand.ui->compendium_page() != "malachite");
}

TEST_CASE("tables front: each field typed into is let go by a press on the panel, and the letters after go to the panel's search only (Stage 1712)") {
	struct Field {
		std::string taker;
		std::function<void(Hand &)> open;
	};
	const auto notebook = [](Hand &hand, const std::string &tab, const std::string &field) {
		hand.press("booknote:clock");
		hand.press("notebook");
		if (!tab.empty()) {
			hand.press("notebook:tab:" + tab);
		}
		hand.press("notebook:" + field);
	};
	const auto authored = [](Hand &hand) {
		std::string why;
		REQUIRE_MESSAGE(hand.ui->author("fizz", why), why);
		hand.pause(0.5);
	};
	const std::vector<Field> fields = {
		{ "", [](Hand &) {} }, // (none: what the search alone gives)
		{ "supplies or storage search", [](Hand &hand) {
			 hand.press("booknote:supplies");
			 hand.press("search:supplies");
			 hand.type("s");
		 } },
		{ "supplies or storage search", [](Hand &hand) {
			 hand.press("booknote:storage");
			 hand.press("search:storage");
			 hand.type("s");
		 } },
		{ "relabel field", [](Hand &hand) {
			 open_bench(hand, json::array({ vessel("cup", 20, 16, 20) }));
			 std::string why;
			 REQUIRE_MESSAGE(hand.ui->lab().command(R"({"do": "relabel", "item": "cup", "text": "acid"})", why), why);
			 hand.pause(0.5);
			 click_on(hand, "label:cup:own");
			 click_on(hand, "label:cup:own:edit");
			 hand.type("s");
		 } },
		{ "author's name", [&](Hand &hand) {
			 authored(hand);
			 click_on(hand, "author:name");
			 hand.type("s");
		 } },
		{ "inspector field", [&](Hand &hand) {
			 authored(hand);
			 hand.press("item:flask");
			 hand.press("booknote:details");
			 click_on(hand, "inspect:label");
			 hand.type("s");
		 } },
		{ "tutorial author's field", [&](Hand &hand) {
			 authored(hand);
			 click_on(hand, "author:tutorial");
			 hand.press("booknote:details");
			 click_on(hand, "tutor:title");
			 hand.type("s");
		 } },
		{ "note field", [&](Hand &hand) { notebook(hand, "", "write:label"); } },
		{ "calculator field", [&](Hand &hand) { notebook(hand, "calculator", "calc:field:0"); } },
		{ "planner field", [&](Hand &hand) { notebook(hand, "planner", "plan:target"); } },
	};
	std::vector<std::string> alone;
	for (const Field &f : fields) {
		INFO("field: ", f.taker);
		Hand hand;
		hand.remember(progress_of(many(), {}));
		hand.pause(0.5);
		f.open(hand);
		if (!f.taker.empty()) {
			REQUIRE(taker(hand, f.taker));
		}
		hand.press("booknote:tables");
		hand.pause(0.8);
		hand.press("tables:compounds");
		hand.pause(0.5);
		if (!f.taker.empty()) {
			CHECK_MESSAGE(!taker(hand, f.taker), "let go by the press on the panel");
		}
		const size_t all = hand.ui->compendium_rows().size();
		hand.press("compendium:search");
		hand.type("copper");
		hand.pause(0.5);
		const std::vector<std::string> rows = hand.ui->compendium_rows();
		if (f.taker.empty()) {
			alone = rows;
			REQUIRE(!rows.empty());
			REQUIRE(rows.size() < all);
		}
		CHECK_MESSAGE(rows == alone, "the letters went to the panel's search: " << rows.size() << " rows of " << all);
	}
}

TEST_CASE("tables front: the open panel covers the room under its head as under its body (Stage 1712)") {
	Hand hand;
	open_bench(hand, json::array({ vessel("cup", 42, 2, 20) }), 2.5f, 1100.0f, 851.0f);
	float x = 0.0f, y = 0.0f;
	REQUIRE(hand.seen("item:cup", x, y));
	REQUIRE_MESSAGE((x > PANEL_X && x < 1860.0f && y > 92.0f && y < 220.0f), "a vessel where the panel's head will be: " << x << ", " << y);
	const auto told = [&] {
		for (const lab::a11y::Element &e : hand.ui->elements()) {
			if (e.name == "item:cup") {
				return true;
			}
		}
		return false;
	};
	REQUIRE(told());
	open_panel(hand);
	CHECK_FALSE(told());
}

TEST_CASE("tables front: every paint call after the panel's own is in the table of what lies in front of it, and one added is found (Stage 1712)") {
	// (docs/TDD_1712_TABLES_TAB.md item 12 says of each where its press is taken: over_tables, before press(), or nothing in it is pressed)
	const std::vector<std::string> own = { "paint_reference_tab", "paint_debug", "paint_panel", "paint_label_ring", "paint_editor", "paint_help", "paint_next", "paint_menu", "paint_guide", "paint_replay", "paint_keep" };
	const std::vector<std::string> over = { "paint_pour_bar" };
	const std::vector<std::string> last = { "paint_flat", "paint_flat", "paint_spoilt", "paint_shown_text", "paint_name_cards", "paint_preview", "paint_minimised", "paint_preparing", "paint_frame_log", "paint_focus" };
	const std::string src = std::string(CHEM_REPO_ROOT) + "/native/game/src/";
	const auto read = [&](const std::string &file) {
		std::ifstream in(src + file);
		std::ostringstream all;
		all << in.rdbuf();
		return all.str();
	};
	const std::string paint = read("ui_paint.cpp"), ui = read("ui.cpp");
	const auto after_panel = [](const std::string &s) { return paints_after(s, "auto Ui::Impl::paint_screen_own() -> void {", "paint_tables_panel();"); };
	const char *const why = "a paint call in front of the tables' panel was added or taken away: say where its press is taken (Impl::over_tables, or before press()) in the TDD's table, then here";
	CHECK_MESSAGE(after_panel(paint) == own, why);
	CHECK_MESSAGE(paints_after(paint, "auto Ui::Impl::paint() -> void {", "paint_screen_own();") == over, why);
	CHECK_MESSAGE(paints_after(ui, "void Ui::Impl::draw_lab() {", "m.paint();") == last, why);
	// the check itself: one more call in the source is found
	std::string more = paint;
	const size_t at = more.find("	paint_keep(); // and the closing question");
	REQUIRE(at != std::string::npos);
	more.insert(at, "	paint_something_new();\n");
	CHECK(after_panel(more) != own);
}

namespace {

// the card of a thing on the screen's cards, where one is shown: its left and right edges
bool card_of(Hand &hand, const std::string &id, float &left, float &right) {
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (e.name == "card:" + id) {
			left = e.x;
			right = e.x + e.w;
			return true;
		}
	}
	return false;
}

bool focus_shown(Hand &hand) {
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if ((e.state & lab::a11y::Focused) != 0u) {
			return true;
		}
	}
	return false;
}

} // namespace

TEST_CASE("tables front: a rest on the open panel over a vessel hidden under it opens no card of the vessel's, and with the panel shut it does (Stage 1714)") {
	Hand hand;
	open_bench(hand, json::array({ vessel("underneath", 50, 16, 20) }));
	float x = 0.0f, y = 0.0f, left = 0.0f, right = 0.0f;
	REQUIRE(hand.seen("item:underneath", x, y));
	REQUIRE(x > PANEL_X);
	open_panel(hand);
	hand.glide(900.0f, 300.0f, 0.4);
	hand.pause(0.8);
	REQUIRE_FALSE(card_of(hand, "underneath", left, right));
	hand.glide(x, y, 0.5);
	for (int k = 0; k < 90; ++k) {
		hand.frame();
		REQUIRE_MESSAGE(!card_of(hand, "underneath", left, right), "the hidden vessel's card, frame " << k << " of the rest, at " << left);
	}
	hand.press("booknote:tables"); // (shut)
	hand.pause(0.8);
	hand.glide(x, y, 0.5);
	hand.pause(1.0);
	CHECK_MESSAGE(card_of(hand, "underneath", left, right), "with the panel shut a rest on it opens its card");
}

TEST_CASE("tables front: a chosen vessel hidden under the open panel shows no card out from behind it, and one beside it has its card clear of the panel (Stage 1714)") {
	for (const int col : { 50, 36 }) {
		INFO("column ", col);
		Hand hand;
		open_bench(hand, json::array({ vessel("chosen", col, 16, 20) }));
		float x = 0.0f, y = 0.0f, left = 0.0f, right = 0.0f;
		REQUIRE(hand.seen("item:chosen", x, y));
		REQUIRE((x > PANEL_X) == (col == 50));
		hand.glide(x, y, 0.4);
		hand.ui->pointer(hand.x, hand.y, true); // (a click chooses it; Escape puts it back, chosen)
		hand.ui->frame(1.0 / 60.0);
		hand.ui->pointer(hand.x, hand.y, false);
		hand.pause(0.3);
		hand.ui->key(lab::Ui::KeyEscape);
		hand.glide(x, y, 0.5); // (a card is the hovered vessel's: the pointer rests on it, Stage 1749)
		hand.pause(1.0);
		REQUIRE_MESSAGE(card_of(hand, "chosen", left, right), "chosen, its card is shown with the panel shut");
		if (col == 36) {
			REQUIRE_MESSAGE(right > PANEL_X, "its card would lie under the panel: to " << right);
		}
		hand.press("booknote:tables");
		hand.glide(x, y, 0.5); // (a card is the hovered vessel's: the pointer rests on it, Stage 1749)
		hand.pause(1.0);
		if (col == 50) {
			CHECK_MESSAGE(!card_of(hand, "chosen", left, right), "hidden, it shows none: at " << left);
			// (Stage 1749, review) chosen and not hovered: the pointer away from it shows none, as on main; and the keys on it, which count as hovered, show none from behind the panel either
			hand.glide(700.0f, 200.0f, 0.5);
			hand.pause(1.0);
			CHECK_MESSAGE(!card_of(hand, "chosen", left, right), "chosen, the pointer away: no card");
			hand.ui->focus("item:chosen");
			hand.pause(1.0);
			CHECK_MESSAGE(!card_of(hand, "chosen", left, right), "the keys on it, under the panel: no card out from behind it, at " << left);
		} else {
			REQUIRE_MESSAGE(card_of(hand, "chosen", left, right), "in sight, its card is shown");
			CHECK_MESSAGE((left > 0.0f && right < PANEL_X), "clear of the panel: " << left << " to " << right);
		}
	}
}

namespace {

// a row of vessels on the bench seen at ZOOM, each that shows chosen in turn and the panel opened: its card whole on the screen and clear of the panel. How many
// stood with no room for the card on either side
int cards_whole(float zoom, bool facts = false) {
	int no_room = 0;
	json row = json::array();
	for (int col = 2; col < 54; col += 3) { // (side by side, clear of each other)
		row.push_back(vessel("v" + std::to_string(col), col, 16, 20));
	}
	int cards = 0;
	Hand hand;
	open_bench(hand, row, zoom, 960.0f, 851.0f); // (about the vessels' own height)
	hand.ui->set_card_facts(facts);
	// (places are held here, not the motion: a tenth of a second a frame)
	const auto rest_at = [&](float x, float y, bool down, int frames) {
		hand.ui->pointer(x, y, down);
		for (int k = 0; k < frames; ++k) {
			hand.ui->frame(0.1);
			hand.ui->draw();
		}
	};
	const auto click_at = [&](float x, float y) {
		rest_at(x, y, false, 2);
		rest_at(x, y, true, 1);
		rest_at(x, y, false, 2);
	};
	float hx = 0.0f, hy = 0.0f;
	REQUIRE(hand.seen("booknote:tables", hx, hy));
	for (const json &one : row) {
		const std::string id = one["id"].get<std::string>();
		INFO("zoom ", zoom, ", ", id);
		click_at(960.0f, 300.0f); // (the bare bench: none chosen, no card over the next)
		rest_at(960.0f, 300.0f, false, 8);
		float x = 0.0f, y = 0.0f, left = 0.0f, right = 0.0f, vx = 0.0f, vw = 0.0f;
		if (!hand.seen("item:" + id, x, y) || x < 60.0f || x > 1860.0f || hand.ui->name_at(x, y) != "item:" + id) {
			continue; // (out of this view, or under a handle)
		}
		click_at(x, y);
		hand.ui->key(lab::Ui::KeyEscape); // (put back, chosen)
		rest_at(x, y, false, 2);
		click_at(hx, hy);
		rest_at(x, y, false, 20); // (a card is the hovered vessel's: the pointer rests on it, Stage 1749)
		REQUIRE(hand.seen("tables:compounds"));
		for (const lab::a11y::Element &e : hand.ui->elements()) {
			if (e.name == "item:" + id) {
				vx = e.x;
				vw = e.w;
			}
		}
		const bool shown = card_of(hand, id, left, right);
		INFO("the vessel ", vx, " to ", vx + vw, ", its card ", left, " to ", right);
		if (vw > 0.0f && vx + 0.5f * vw < PANEL_X) {
			CHECK(shown);
		}
		if (shown) {
			++cards;
			no_room += vx - 48.0f - (right - left) < 0.0f && vx + vw + 48.0f + (right - left) > PANEL_X ? 1 : 0;
			CHECK(left >= 40.0f); // (whole on the screen, clear of the left handles)
			CHECK(right < PANEL_X);
		}
		click_at(hx, hy); // (shut)
		rest_at(960.0f, 300.0f, false, 8);
		REQUIRE_FALSE(hand.seen("tables:compounds"));
	}
	CHECK_MESSAGE(cards >= 4, "zoom " << zoom << ": " << cards << " cards seen");
	return no_room;
}

} // namespace

TEST_CASE("tables front: at whole view, a chosen vessel's card is whole on the screen and clear of the open panel at every column that shows (Stage 1714)") {
	cards_whole(1.0f);
}

TEST_CASE("tables front: at 2x, a chosen vessel's card is whole on the screen and clear of the open panel at every column that shows (Stage 1714)") {
	cards_whole(2.0f);
}

TEST_CASE("tables front: at 4x, a chosen vessel's card is whole on the screen and clear of the open panel at every column that shows (Stage 1714)") {
	CHECK_MESSAGE(cards_whole(4.0f, true) >= 1, "no vessel left its card without room on both sides: the case shows nothing");
}

TEST_CASE("tables front: at 4x, a chosen vessel's compact card (the layers bar alone, the player's) is whole on the screen and clear of the open panel at every column that shows (Stage 1773)") {
	cards_whole(4.0f); // (it may leave no vessel without room: it fits beside the panel where the older card did not; the claims in it are the case's)
}

TEST_CASE("tables front: at a person's pace, a rest on the part of a large vessel that stands in sight beside the open panel opens its card, though its middle is under the panel (Stage 1714)") {
	bool tried = false;
	for (int col = 30; col < 50 && !tried; ++col) {
		INFO("column ", col);
		Hand hand;
		open_bench(hand, json::array({ vessel("wide", col, 16, 20) }), 4.0f, 960.0f, 851.0f);
		float x = 0.0f, y = 0.0f, left = 0.0f, right = 0.0f;
		if (!hand.seen("item:wide", x, y) || x < PANEL_X + 10.0f) {
			continue;
		}
		const float seen_x = PANEL_X - 12.0f; // (beside the panel's edge)
		if (hand.ui->name_at(seen_x, y) != "item:wide") {
			continue;
		}
		tried = true;
		open_panel(hand);
		hand.glide(700.0f, 90.0f, 0.4);
		hand.pause(0.8);
		REQUIRE_FALSE(card_of(hand, "wide", left, right));
		hand.glide(seen_x, y, 0.5);
		hand.pause(1.0);
		REQUIRE(card_of(hand, "wide", left, right));
		CHECK(left >= 0.0f);
		CHECK(right < PANEL_X);
	}
	CHECK_MESSAGE(tried, "no column put the vessel's middle under the panel and its side beside it");
}

namespace {

int lines_across(const lab::DrawList &list) {
	return static_cast<int>(std::count_if(list.commands.begin(), list.commands.end(), [](const lab::DrawCommand &c) { return c.type == lab::DrawCommand::Line && std::fabs(c.x - c.w) >= 700.0f; }));
}

// a frame of the panel's slide, as LIST draws it: no line across the bench, the panel's words in the panel, and (SUPPLIES open) theirs in their own; how
// many of the panel's words stood past where they rest is added to SLID; no line as long as the bench's grid's but the LONG_LINES it had
void slide_frame(const lab::DrawList &list, bool supplies, int long_lines, const std::string &where, int &slid) {
	bool title = false, trash = false;
	int longs = 0;
	for (const lab::DrawCommand &c : list.commands) {
		if (c.type == lab::DrawCommand::Line) {
			CHECK_MESSAGE((std::fabs(c.x - c.w) < 700.0f || c.y == c.h || c.x == c.w), where << ": a line from " << c.x << ", " << c.y << " to " << c.w << ", " << c.h);
			longs += std::fabs(c.x - c.w) >= 700.0f ? 1 : 0;
		} else if (c.type == lab::DrawCommand::Text) {
			const std::string text = list.text.c_str() + c.first;
			title = title || (text == "supplies" && c.x > 20.0f && c.x < 560.0f);
			trash = trash || (text == "trash" && c.x > 20.0f && c.x < 560.0f);
			if (text == "reference tables" || text == "solubility" || text.rfind("Compounds you have met", 0) == 0) {
				slid += c.x > 1400.0f ? 1 : 0;
				CHECK_MESSAGE(c.x > PANEL_X, where << ": \"" << text << "\" at " << c.x);
			}
		}
	}
	CHECK_MESSAGE(longs <= long_lines, where << ": " << longs << " lines over 700 px long, " << long_lines << " before the slide");
	CHECK_MESSAGE((!supplies || (title && trash)), where << ": the supplies' words are gone");
}

} // namespace

TEST_CASE("tables front: every frame of the panel's slide has its lists' lines and words in the panel alone, the supplies open or shut, the room drawn by the pass or flat (Stage 1714)") {
	for (const bool flat : { false, true }) {
		for (const bool supplies : { false, true }) {
			Hand hand;
			json row = json::array({ vessel("chosen", 20, 16, 20) });
			for (int k = 0; k < 6; ++k) { // (drawn flat, each is commands spliced in before the panel's)
				row.push_back(vessel("v" + std::to_string(k), 2 + 6 * k + (k > 2 ? 6 : 0), 16, 50));
			}
			open_bench(hand, row);
			hand.ui->set_flat(flat);
			if (supplies) {
				hand.press("booknote:supplies");
				hand.pause(0.8);
			}
			int slid = 0;
			const int across = lines_across(hand.ui->draw());
			for (const bool in : { true, false }) {
				float x = 0.0f, y = 0.0f;
				REQUIRE(hand.seen("booknote:tables", x, y));
				hand.glide(x, y, 0.5);
				hand.click();
				for (int k = 0; k < 40; ++k) {
					slide_frame(hand.ui->draw(), supplies, across, "flat " + std::to_string(flat) + ", in " + std::to_string(in) + ", frame " + std::to_string(k), slid);
					hand.frame();
				}
			}
			CHECK_MESSAGE(slid > 10, "the slide was not seen: " << slid);
		}
	}
}

TEST_CASE("tables front: a pair's two halves side by side: every frame of the panel's slide has its lines and words in the panel alone, in either half (Stage 1714)") {
	for (const bool flat : { false, true }) {
		Hand hand;
		const json b = { { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } }, { "shadow", { { "preset", "no_losses" }, { "show", "both" } } },
			{ "items", json::array({ vessel("chosen", 20, 16, 20), vessel("other", 30, 16, 50) }) } };
		std::string why;
		hand.ui = lab::Ui::open(b.dump(), why);
		REQUIRE_MESSAGE(hand.ui != nullptr, why);
		hand.remember(progress_of(many(), {}));
		hand.ui->frame(1.0 / 60.0);
		REQUIRE(hand.ui->side_screen(0) != nullptr);
		REQUIRE(hand.ui->side_screen(1) != nullptr);
		int slid[2] = { 0, 0 }, across[2] = { 0, 0 };
		for (const int half : { 0, 1 }) {
			hand.ui->side_screen(half)->set_flat(flat);
			across[half] = lines_across(hand.ui->side_screen(half)->draw());
		}
		for (const bool in : { true, false }) {
			hand.ui->focus("booknote:tables");
			hand.ui->key(lab::Ui::KeyEnter);
			for (int k = 0; k < 40; ++k) {
				hand.ui->frame(1.0 / 60.0);
				for (const int half : { 0, 1 }) {
					slide_frame(hand.ui->side_screen(half)->draw(), false, across[half], "half " + std::to_string(half) + ", flat " + std::to_string(flat) + ", in " + std::to_string(in) + ", frame " + std::to_string(k), slid[half]);
				}
			}
		}
		CHECK_MESSAGE(slid[0] > 10, "the slide was not seen: " << slid[0]);
		CHECK_MESSAGE(slid[1] > 10, "the slide was not seen: " << slid[1]);
	}
}

namespace {

// (Stage 1730) frames until one is kept short, more than `had`: a wait for the case's precondition, that the thread's step outlasts a frame, and no limit on
// the game: how many frames that takes is the machine's pace, so the wait is long; whoever calls it checks that one was kept
constexpr int KEPT_WAIT_FRAMES = 4000;

void until_kept(Hand &hand, int64_t had) {
	for (int f = 0; f < KEPT_WAIT_FRAMES && hand.ui->frames_kept() <= had; ++f) {
		hand.ui->frame(1.0 / 120.0);
		hand.ui->draw();
	}
}

} // namespace

TEST_CASE("tables front: on a busy bench whose step outlasts a frame, its steps on a thread and unwaited, a card that changes its side slides there all the same, no frame's jump (SM1) (Stage 1714)") {
	json b = json::parse(pupil::read("data/benches/demo.json"));
	b["items"].push_back(vessel("chosen", 36, 16, 20));
	Hand hand;
	std::string why;
	hand.ui = lab::Ui::open(b.dump(), why);
	REQUIRE_MESSAGE(hand.ui != nullptr, why);
	hand.ui->set_card_facts(true); // (Stage 1773: the older card's rows, which this reads; the player's default is the bar alone)
	hand.remember(progress_of(many(), {}));
	hand.ui->whole_view();
	hand.pause(0.5);
	float x = 0.0f, y = 0.0f, left = 0.0f, right = 0.0f;
	REQUIRE(hand.seen("item:chosen", x, y));
	hand.glide(x, y, 0.4);
	hand.click();
	hand.ui->key(lab::Ui::KeyEscape); // (put back, chosen)
	hand.pause(1.0); // (the pointer stays on it: a card is the hovered vessel's, Stage 1749)
	for (const char *c : { R"({"do": "heat", "burner": "burner", "vessel": "flask"})", R"({"do": "tip", "species": "malachite", "from": "jar", "to": "flask", "all": true})", R"({"do": "valve", "burner": "burner", "to": 1})" }) {
		REQUIRE_MESSAGE(hand.ui->lab().command(c, why), why);
	}
	hand.ui->set_threaded(true);
	hand.ui->set_unwaited(true);
	hand.ui->hold_steps(true); // (Stage 1861: busy on any machine)
	for (int f = 0; f < 30; ++f) {
		hand.ui->frame(1.0 / 120.0);
	}
	until_kept(hand, 0);
	REQUIRE_MESSAGE(hand.ui->frames_kept() > 0, "the bench is not busy: no frame was kept short");
	// (Stage 1730) with nothing else on its way: the lab puts the vessel where its card has no room at its right, and the card slides over; none of
	// its frames is kept short (it would stand still, then jump), and some are again once it is there
	for (const int col : { 50, 36 }) {
		INFO("to column ", col);
		REQUIRE(card_of(hand, "chosen", left, right));
		float ix = 0.0f, iy = 0.0f;
		REQUIRE(hand.ui->locate("item:chosen", ix, iy));
		const float before = left - ix;
		REQUIRE_MESSAGE(hand.ui->lab().command(json{ { "do", "place" }, { "item", "chosen" }, { "at", { col, 16 } } }.dump(), why), why);
		hand.ui->focus("item:chosen"); // (the vessel moved from under the pointer: the keys are on it, which counts as hovered, Stage 1749)
		hand.ui->frame(1.0 / 120.0);
		hand.ui->draw(); // (the slide begins as it is drawn)
		const int64_t kept = hand.ui->frames_kept();
		for (int f = 0; f < 20; ++f) { // (of the slide's 24)
			hand.ui->frame(1.0 / 120.0);
			hand.ui->draw();
		}
		CHECK_MESSAGE(hand.ui->frames_kept() == kept, (hand.ui->frames_kept() - kept) << " of the slide's frames were kept short");
		until_kept(hand, kept);
		CHECK_MESSAGE(hand.ui->frames_kept() > kept, "no frame was kept once it was there");
		REQUIRE(card_of(hand, "chosen", left, right));
		REQUIRE(hand.ui->locate("item:chosen", ix, iy));
		CHECK_MESSAGE(std::fabs(left - ix - before) > 400.0f, "it changed its side: from " << before << " to " << (left - ix));
	}
	REQUIRE(card_of(hand, "chosen", left, right));
	const float began = left;
	hand.ui->focus("booknote:tables");
	hand.ui->key(lab::Ui::KeyEnter);
	hand.ui->focus("item:chosen"); // (and the keys back on the vessel: hovered, Stage 1749)
	float was = left, most = 0.0f;
	int ended = -1;
	for (int f = 1; f <= 200; ++f) {
		hand.ui->frame(1.0 / 120.0);
		REQUIRE_MESSAGE(card_of(hand, "chosen", left, right), "frame " << f);
		most = std::max(most, std::fabs(left - was));
		ended = left != was ? f : ended;
		was = left;
	}
	CHECK_MESSAGE(std::fabs(left - began) > 400.0f, "it changed its side: from " << began << " to " << left);
	CHECK_MESSAGE(most < 0.15f * std::fabs(left - began), most << " px in one frame of 1/120 s, of " << std::fabs(left - began));
	CHECK_MESSAGE(ended <= 90, "still moving at frame " << ended);
}

TEST_CASE("tables front: a chosen vessel's card that changes its side as the panel opens and shuts slides there, no frame's jump (SM1) (Stage 1714)") {
	Hand hand;
	open_bench(hand, json::array({ vessel("chosen", 36, 16, 20) }));
	hand.ui->set_card_facts(true); // (Stage 1773: the older card, wide enough to change its side; the player's compact card fits beside the panel)
	float x = 0.0f, y = 0.0f, left = 0.0f, right = 0.0f;
	REQUIRE(hand.seen("item:chosen", x, y));
	hand.glide(x, y, 0.4);
	hand.click();
	hand.ui->key(lab::Ui::KeyEscape); // (put back, chosen)
	hand.pause(1.0); // (the pointer stays on it: a card is the hovered vessel's, Stage 1749)
	for (const bool in : { true, false }) {
		REQUIRE(hand.seen("booknote:tables", x, y));
		REQUIRE(card_of(hand, "chosen", left, right));
		const float began = left;
		float was = left, most = 0.0f;
		hand.ui->focus("booknote:tables"); // (opened by the keys, the pointer on the vessel)
		hand.ui->key(lab::Ui::KeyEnter);
		hand.ui->focus("item:chosen"); // (the keys back on the vessel: hovered, Stage 1749)
		int between = 0;
		for (int k = 0; k < 60; ++k) {
			hand.frame();
			REQUIRE_MESSAGE(card_of(hand, "chosen", left, right), "frame " << k);
			most = std::max(most, std::fabs(left - was));
			between += left != was ? 1 : 0;
			was = left;
		}
		CHECK_MESSAGE(std::fabs(left - began) > 400.0f, "it changed its side: from " << began << " to " << left);
		CHECK_MESSAGE(most < 0.3f * std::fabs(left - began), "in " << in << ": " << most << " px in one frame, of " << std::fabs(left - began));
		CHECK(between >= 8);
	}
}

TEST_CASE("tables front: Escape shuts the panel for a hand on the mouse with no focus shown, and the Enter after it opens nothing; for the keys the focus goes to the handle (Stage 1714)") {
	const auto open = [](Hand &hand) { return hand.ui->booknotes_state().open[2] == 6 || hand.ui->booknotes_state().open[3] == 6; };
	{
		Hand hand;
		hand.remember(progress_of(many(), {}));
		hand.pause(0.5);
		open_panel(hand);
		hand.glide(900.0f, 700.0f, 0.4);
		REQUIRE_FALSE(focus_shown(hand));
		hand.ui->key(lab::Ui::KeyEscape);
		hand.pause(0.8);
		REQUIRE_FALSE(open(hand));
		CHECK_FALSE(focus_shown(hand));
		hand.ui->key(lab::Ui::KeyEnter);
		hand.pause(0.8);
		CHECK_FALSE(open(hand));
		hand.ui->key(lab::Ui::KeyText, ' ');
		hand.pause(0.8);
		CHECK_FALSE(open(hand));
	}
	{
		Hand hand;
		hand.remember(progress_of(many(), {}));
		hand.pause(0.5);
		hand.ui->focus("booknote:tables");
		hand.ui->key(lab::Ui::KeyEnter);
		hand.pause(0.8);
		REQUIRE(open(hand));
		hand.ui->key(lab::Ui::KeyEscape);
		hand.pause(0.8);
		REQUIRE_FALSE(open(hand));
		CHECK(hand.ui->focused() == "booknote:tables");
		CHECK(focus_shown(hand));
		hand.ui->key(lab::Ui::KeyEnter);
		hand.pause(0.8);
		CHECK(open(hand));
	}
}

TEST_CASE("tables front: a prediction made is no longer typed into: Escape is the panel's at once, though another prediction is still to make (Stage 1714)") {
	Hand hand;
	const auto guess = [](const std::string &label) { return json{ { "label", label }, { "unit", "mL" }, { "truth", "flask.liquid_ml" }, { "tolerance", 1.0 }, { "why", "as it is" }, { "predict", true } }; };
	const json t = { { "format", "chem-tutorial/1" }, { "title", "one step" },
		{ "steps", json::array({ { { "title", "a step" }, { "text", "a step" }, { "why", "a step" }, { "checks", json::array({ { { "text", "the jar empty" }, { "when", { { "item", "jar" }, { "species", "malachite" }, { "below_g", 0.01 } } } } }) } } }) },
		{ "report", json::array({ guess("the first"), guess("the second") }) } };
	std::string why;
	REQUIRE_MESSAGE(hand.ui->tutor(t.dump(), why), why);
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	hand.press("booknote:details");
	hand.pause(0.5);
	hand.press("predict:0");
	hand.type("5");
	REQUIRE(taker(hand, "prediction field"));
	hand.ui->key(lab::Ui::KeyEnter);
	hand.pause(0.3);
	REQUIRE_MESSAGE(hand.seen("predict:1"), "the second is still to make");
	CHECK_FALSE(taker(hand, "prediction field"));
	hand.press("booknote:tables");
	hand.pause(0.8);
	REQUIRE(hand.seen("tables:compounds"));
	hand.ui->key(lab::Ui::KeyEscape);
	hand.pause(0.8);
	CHECK_FALSE(hand.seen("tables:compounds"));
}

TEST_CASE("tables front: the reactions scrolled to their end, the last one stands whole, out of the fade at the panel's foot (Stage 1714)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	hand.press("booknote:tables");
	hand.pause(0.8);
	hand.press("tables:reactions");
	hand.pause(0.6);
	const auto last = [&](float &y, int &alpha, int &most) { // (the lowest equation in the panel, its strength, and the strongest of all)
		const lab::DrawList &list = hand.ui->draw();
		std::string out;
		y = 0.0f;
		alpha = most = 0;
		for (const lab::DrawCommand &c : list.commands) {
			const std::string text = c.type == lab::DrawCommand::Text ? list.text.c_str() + c.first : "";
			if (c.x < PANEL_X || text.find(" -> ") == std::string::npos) {
				continue;
			}
			const int a = static_cast<int>(c.color & 0xffu);
			most = std::max(most, a);
			if (c.y > y) {
				y = c.y;
				alpha = a;
				out = text;
			}
		}
		return out;
	};
	hand.glide(1600.0f, 700.0f, 0.4);
	float y = 0.0f;
	int alpha = 0, most = 0, still = 0;
	const std::string first = last(y, alpha, most);
	std::string was = first;
	for (int notch = 0; notch < 600 && still < 12; ++notch) { // (a person's wheel, until nothing moves any more)
		const float at = y;
		hand.ui->zoom(1600.0f, 700.0f, 1.0f / 1.1f);
		hand.pause(0.1);
		const std::string now = last(y, alpha, most);
		still = now == was && std::fabs(at - y) < 0.01f ? still + 1 : 0;
		was = now;
	}
	REQUIRE(still >= 12);
	REQUIRE(was != first);
	REQUIRE(most > 0);
	CHECK_MESSAGE(alpha == most, was << " at " << y << ": its strength " << alpha << " of " << most);
}
