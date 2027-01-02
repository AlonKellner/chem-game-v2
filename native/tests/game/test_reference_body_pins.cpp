// Stage 1649 (GAME_SPEC §13.27, §13.28, §13.33; docs/TDD_1649_REFERENCE_BODY_IN_A_RECT.md): the notebook's compendium is what it
// was. The body (the list, a page, the periodic table) is drawn by one mechanism into any rectangle (Ui::set_reference_tab); the
// notebook's reference page is its identity case, and nothing of it moves. These pins were made on the base, before the
// mechanism: a hash of every command the notebook paints over its body (its type, colour, widths, places, texts: the bits of
// each), in five states at a person's pace, and the places the screen finds its search, its chips, its button, its rows
// and a slot of the table at, from the sums the base made them by. Compiles on the base: it uses nothing of the tab.
#include "reference_hand.hpp"

#include "lab/compendium.hpp"
#include "lab/periodic_table.hpp"

#include <cstdio>

using namespace refbody;

namespace {

struct Origin {
	float x = 0.0f, y = 0.0f;
};

// the notebook's top left corner on the screen, from where its "close" is found (its rectangle: x + 530 - 46, y + 12, 40 x 30)
Origin origin_of(Hand &hand) {
	float cx = 0.0f, cy = 0.0f;
	REQUIRE(hand.seen("notebook:close", cx, cy));
	return Origin{ cx - 504.0f, cy - 27.0f };
}

uint64_t mix(uint64_t h, uint64_t v) {
	return (h ^ v) * 1099511628211ull;
}

uint64_t bits(float f) {
	uint32_t u = 0;
	std::memcpy(&u, &f, sizeof u);
	return u;
}

// every command painted after the notebook's ground, within the notebook's body (below its strip's first row)
uint64_t body_hash(const lab::DrawList &list, const Origin &o, size_t &count) {
	uint64_t h = 1469598103934665603ull;
	count = 0;
	size_t from = list.commands.size();
	for (size_t k = 0; k < list.commands.size(); ++k) {
		const lab::DrawCommand &c = list.commands[k];
		if (c.type == lab::DrawCommand::Rect && c.x == o.x && c.y == o.y && c.w == 530.0f && c.h == 1010.0f) {
			from = k + 1;
		}
	}
	for (size_t k = from; k < list.commands.size(); ++k) {
		const lab::DrawCommand &c = list.commands[k];
		if (!(c.x >= o.x && c.x < o.x + 530.0f && c.y >= o.y + 100.0f && c.y < o.y + 1010.0f + 4.0f)) {
			continue;
		}
		++count;
		for (const uint64_t v : { static_cast<uint64_t>(c.type), static_cast<uint64_t>(c.color), bits(c.width), static_cast<uint64_t>(c.count), bits(c.x), bits(c.y), bits(c.w), bits(c.h) }) {
			h = mix(h, v);
		}
		if (c.type == lab::DrawCommand::Text) {
			for (const char *s = list.text.c_str() + c.first; *s != '\0'; ++s) {
				h = mix(h, static_cast<uint64_t>(static_cast<unsigned char>(*s)));
			}
		}
		if (c.type == lab::DrawCommand::Polygon) {
			for (int32_t p = 0; p < 2 * c.count; ++p) {
				h = mix(h, bits(list.points[static_cast<size_t>(2 * c.first + p)]));
			}
		}
	}
	return h;
}

std::string hex(uint64_t v) {
	char buf[32];
	std::snprintf(buf, sizeof buf, "0x%016llxull", static_cast<unsigned long long>(v));
	return buf;
}

// (Stage 1944: the table's pin made again, on the runners: its families' colours, its heads and its card; the other four are as they were)
// the pins, made on the base (main's 17e1aa5268, remote run 52112487439 on the runners, before the mechanism): the list, the list searched, a page, the table, an element's page
constexpr uint64_t PIN_LIST = 0x4cd914246566130full, PIN_SEARCH = 0x8d320722578c501eull, PIN_PAGE = 0xa004c72d7cd7f480ull, PIN_TABLE = 0x0678d4d103b86bd2ull, PIN_ELEMENT = 0xae0aa3be7843f348ull;

void pinned(Hand &hand, const char *what, uint64_t pin) {
	const Origin o = origin_of(hand);
	size_t n = 0;
	const uint64_t h = body_hash(hand.ui->draw(), o, n);
	CHECK_MESSAGE(n > 10, what << ": the notebook's body painted " << n << " commands");
	CHECK_MESSAGE(h == pin, what << ": the notebook's body is " << hex(h) << " over " << n << " commands, pinned " << hex(pin));
}

} // namespace

TEST_CASE("reference body: the notebook's compendium is what it was: its list, a search, a page, the table and an element's page paint the same commands, and the screen finds its parts where it did (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.open_compendium();
	hand.pause(1.0);
	const Origin o = origin_of(hand);
	// the places, from the base's sums (ui_compendium.cpp, ui_ptable.cpp: the notebook's x + 20, y + 132 ...)
	const auto at = [&](const std::string &what, float cx, float cy) {
		float px = 0.0f, py = 0.0f;
		REQUIRE_MESSAGE(hand.seen(what, px, py), what << " not on the screen");
		CHECK_MESSAGE(px == doctest::Approx(cx).epsilon(1e-6), what << " x " << px << " is not " << cx);
		CHECK_MESSAGE(py == doctest::Approx(cy).epsilon(1e-6), what << " y " << py << " is not " << cy);
	};
	at("compendium:search", o.x + 20.0f + 245.0f, o.y + 132.0f + 16.0f);
	const float pw = static_cast<float>(lab::typeset::width("periodic table", 13.0f)) + 14.0f;
	at("compendium:ptable", o.x + 530.0f - 20.0f - pw / 2.0f, o.y + 109.0f + 10.0f);
	const float aw = static_cast<float>(lab::typeset::width("all", 13.0f)) + 14.0f;
	at("compendium:filter:all", o.x + 20.0f + aw / 2.0f, o.y + 176.0f + 13.0f);
	pinned(hand, "the list", PIN_LIST);
	// a search typed
	hand.press("compendium:search");
	hand.type("wa");
	hand.pause(1.0);
	pinned(hand, "the list searched", PIN_SEARCH);
	// a page
	hand.press("compendium:open:water");
	hand.pause(1.0);
	REQUIRE(hand.ui->compendium_page() == "water");
	at("page:back", o.x + 20.0f + 42.0f, o.y + 110.0f + 14.0f);
	pinned(hand, "a page", PIN_PAGE);
	// the table, with a few elements found, and an element's page
	Hand other;
	other.remember(progress_of({ "malachite" }, { "Cu", "H", "C", "O", "Fe" }));
	other.open_compendium();
	other.press("notebook:ref:elements");
	other.pause(1.0);
	const Origin p = origin_of(other);
	{
		const lab::ptable::Place cu = lab::ptable::place_of(29);
		float px = 0.0f, py = 0.0f;
		REQUIRE(other.seen("ptable:29", px, py));
		CHECK(px == doctest::Approx(p.x + 23.0f + static_cast<float>(cu.column - 1) * 27.0f + 12.5f).epsilon(1e-6));
		CHECK(py == doctest::Approx(p.y + 304.0f + /* (Stage 1944: under its heads; 196 before) */ static_cast<float>(cu.row) * 43.0f + 20.0f).epsilon(1e-6));
	}
	pinned(other, "the table", PIN_TABLE);
	other.press("ptable:29");
	other.pause(1.0);
	REQUIRE(other.ui->compendium_page() == "element:Cu");
	pinned(other, "an element's page", PIN_ELEMENT);
}

namespace {

// the notebook's silver nitrate page, opened by the hand (the notebook's own, no tab)
void open_silver_in_notebook(Hand &hand) {
	hand.remember(progress_of({ "silver_nitrate_aq", "sodium_chloride_aq" }, {}));
	hand.open_compendium();
	hand.pause(0.5);
	hand.press("compendium:search");
	hand.type("agno");
	hand.pause(1.0);
	hand.press("compendium:open:silver_nitrate_aq");
	hand.pause(0.5);
	REQUIRE(hand.ui->compendium_page() == "silver_nitrate_aq");
}

// the page read down by the wheel, a notch at a time, as far as it goes (the button is as low in the notebook's view as it can be)
void read_down(Hand &hand) {
	const Origin o = origin_of(hand);
	hand.glide(o.x + 265.0f, o.y + 500.0f, 0.3);
	for (int notch = 0; notch < 40; ++notch) {
		hand.ui->zoom(hand.x, hand.y, 1.0f / 1.1f);
		hand.pause(0.45);
	}
}

// the pins of the search over the notebook's page, made on origin/main (the stage's sources replaced by main's, the notebook's test file alone): the button (a) as it stands as the page opens, (b) the page read down
constexpr uint64_t PIN_WITH_HIGH = 0x4b9e369161566ceaull, PIN_WITH_LOW = 0x328b7d13766a880cull; // (remote run 4547ede90 on origin/main's sources: 112 and 109 commands; the button at 265, 918 and at 265, 563 from the notebook's corner)

} // namespace

TEST_CASE("reference body: the notebook's \"with\" search is where main put it: the list's commands, with the button as the page opens and with the page read down (Stage 1649)") {
	for (const bool low : { false, true }) {
		CAPTURE(low);
		Hand hand;
		open_silver_in_notebook(hand);
		if (low) {
			read_down(hand);
		}
		float bx = 0.0f, by = 0.0f;
		REQUIRE(hand.seen("page:predict:with", bx, by));
		hand.press("page:predict:with");
		hand.type("nacl");
		hand.pause(1.0);
		float sx = 0.0f, sy = 0.0f, px = 0.0f, py = 0.0f;
		REQUIRE(hand.seen("page:predict:search", sx, sy));
		REQUIRE(hand.seen("page:predict:pick:sodium_chloride_aq", px, py));
		const Origin o = origin_of(hand);
		MESSAGE((low ? "read down" : "as opened") << ": the button at " << bx - o.x << ", " << by - o.y << "; the search at " << sx - o.x << ", " << sy - o.y << "; the choice at " << px - o.x << ", " << py - o.y);
		// the list hangs under its button, as main's sums put it: the field 4 px under the button's foot, the first row under the field
		CHECK(sy > by);
		CHECK(py > sy);
		pinned(hand, low ? "the search, the page read down" : "the search, the page as opened", low ? PIN_WITH_LOW : PIN_WITH_HIGH);
	}
}

namespace {

constexpr uint64_t PIN_CITE_OPEN = 0xb36d42ee76773f4full, PIN_CITE_AWAY = 0x55b60cea4d675b30ull, PIN_CITE_FAR = 0x5879e52f98172c11ull; // (Stage 1649, on main: 100, 128 and 84 commands; made again in Stage 1730: the words beside "back" alone, "Compendium: " and the element's name, where back goes)

} // namespace

TEST_CASE("reference body: the notebook's source box is where main put it: open on copper's page, and as the page is read down it goes with its marker (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), { "Cu" }));
	hand.open_compendium();
	hand.press("compendium:ptable");
	hand.pause(1.0);
	hand.press("ptable:29");
	hand.pause(0.5);
	REQUIRE(hand.ui->compendium_page() == "element:Cu");
	{
		const Origin o0 = origin_of(hand);
		hand.glide(o0.x + 265.0f, o0.y + 500.0f, 0.3);
		for (int notch = 0; notch < 60 && !hand.seen("page:goto:copper"); ++notch) {
			hand.ui->zoom(hand.x, hand.y, 1.0f / 1.1f);
			hand.pause(0.45);
		}
	}
	hand.press("page:goto:copper");
	hand.pause(0.6);
	REQUIRE(hand.ui->compendium_page() == "copper");
	std::string source;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (source.empty() && e.name.rfind("page:source:", 0) == 0) {
			source = e.name;
		}
	}
	REQUIRE_MESSAGE(source != "", "no source marker on copper's page in view");
	hand.press(source);
	hand.pause(1.0);
	pinned(hand, "a source open, its marker in view", PIN_CITE_OPEN);
	const Origin o = origin_of(hand);
	hand.glide(o.x + 265.0f, o.y + 500.0f, 0.3);
	for (int notch = 0; notch < 8; ++notch) {
		hand.ui->zoom(hand.x, hand.y, 1.0f / 1.1f);
		hand.pause(0.45);
	}
	pinned(hand, "the page read down a little", PIN_CITE_AWAY);
	for (int notch = 0; notch < 40; ++notch) {
		hand.ui->zoom(hand.x, hand.y, 1.0f / 1.1f);
		hand.pause(0.45);
	}
	CHECK_MESSAGE(!hand.seen(source), "the first source marker is still in the notebook's view at the page's end: the page does not scroll that far");
	pinned(hand, "the page read to its end", PIN_CITE_FAR);
}

