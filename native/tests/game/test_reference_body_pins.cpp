// Stage 1649 (GAME_SPEC §13.27, §13.28, §13.33; docs/TDD_1649_REFERENCE_BODY_IN_A_RECT.md): the notebook's compendium is what it
// was. The body (the list, a page, the periodic table) is drawn by one mechanism into any rectangle (Ui::set_reference_tab); the
// notebook's reference page is its identity case, and nothing of it moves. These pins were made on the base, before the
// mechanism: a hash of every command the notebook paints over its body (its type, colour, widths, places, texts: the bits of
// each), in five states at a person's pace, and the places the screen finds its search, its chips, its button, its rows
// and a slot of the table at, from the sums the base made them by. Compiles on the base: it uses nothing of the tab.
#define REFBODY_BASE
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

// the pins, made on the base (main's 17e1aa5268, remote run 52112487439 on the runners, before the mechanism): the list, the list searched, a page, the table, an element's page
constexpr uint64_t PIN_LIST = 0x4cd914246566130full, PIN_SEARCH = 0x8d320722578c501eull, PIN_PAGE = 0x570cf46f9d10aaa4ull, PIN_TABLE = 0x243c4625f6fa1efcull, PIN_ELEMENT = 0xb74d5e24d0442664ull;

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
		CHECK(py == doctest::Approx(p.y + 196.0f + static_cast<float>(cu.row) * 43.0f + 20.0f).epsilon(1e-6));
	}
	pinned(other, "the table", PIN_TABLE);
	other.press("ptable:29");
	other.pause(1.0);
	REQUIRE(other.ui->compendium_page() == "element:Cu");
	pinned(other, "an element's page", PIN_ELEMENT);
}
