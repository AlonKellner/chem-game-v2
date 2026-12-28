// Stage 1712 (GAME_SPEC §13.1 the tables' tab; S5 of the screen-information redesign, q1792): a handle on the right edge under the
// details', its panel the compendium, the periodic table and the reference tables, each a button with its words on it. Played at a
// person's pace (reference_hand.hpp): the pointer goes where a hand goes, a frame at a time, and finds a thing only where the screen
// shows it. TABLES_SVG=<dir> writes what the screen draws at each look as an SVG (the screen's own commands: the optical pass's bodies,
// the vessels, are the pass's and are not in it).
#include "reference_hand.hpp"

#include <cstdlib>
#include <fstream>
#include <sstream>

using namespace refbody;

namespace {

std::string svg_of(const lab::DrawList &list) {
	std::ostringstream o;
	const auto fill = [](uint32_t c) {
		char b[64];
		std::snprintf(b, sizeof b, "fill=\"#%06x\" fill-opacity=\"%.3f\"", c >> 8, static_cast<double>(c & 0xffu) / 255.0);
		return std::string(b);
	};
	const auto stroke = [](uint32_t c, float w) {
		char b[96];
		std::snprintf(b, sizeof b, "fill=\"none\" stroke=\"#%06x\" stroke-opacity=\"%.3f\" stroke-width=\"%.2f\"", c >> 8, static_cast<double>(c & 0xffu) / 255.0, static_cast<double>(w));
		return std::string(b);
	};
	o << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"1920\" height=\"1080\" viewBox=\"0 0 1920 1080\"><rect width=\"1920\" height=\"1080\" fill=\"#1c2024\"/>\n";
	for (const lab::DrawCommand &c : list.commands) {
		switch (c.type) {
		case lab::DrawCommand::Rect:
			o << "<rect x=\"" << c.x << "\" y=\"" << c.y << "\" width=\"" << c.w << "\" height=\"" << c.h << "\" rx=\"" << (c.width >= 2.0f ? c.width : 0.0f) << "\" " << fill(c.color) << "/>\n";
			break;
		case lab::DrawCommand::Outline:
			o << "<rect x=\"" << c.x << "\" y=\"" << c.y << "\" width=\"" << c.w << "\" height=\"" << c.h << "\" rx=\"" << c.count << "\" " << stroke(c.color, c.width) << "/>\n";
			break;
		case lab::DrawCommand::Line:
			o << "<line x1=\"" << c.x << "\" y1=\"" << c.y << "\" x2=\"" << c.w << "\" y2=\"" << c.h << "\" " << stroke(c.color, c.width) << "/>\n";
			break;
		case lab::DrawCommand::Circle:
			o << "<circle cx=\"" << c.x << "\" cy=\"" << c.y << "\" r=\"" << c.w << "\" " << fill(c.color) << "/>\n";
			break;
		case lab::DrawCommand::Polygon: {
			o << "<polygon points=\"";
			for (int32_t k = 0; k < c.count; ++k) {
				o << list.points[static_cast<size_t>(2 * (c.first + k))] << "," << list.points[static_cast<size_t>(2 * (c.first + k) + 1)] << " ";
			}
			o << "\" " << fill(c.color) << "/>\n";
			break;
		}
		case lab::DrawCommand::Text: {
			std::string s = list.text.c_str() + c.first, e;
			for (const char ch : s) {
				e += ch == '<' ? "&lt;" : ch == '&' ? "&amp;" : std::string(1, ch);
			}
			const bool bold = c.width == 2.0f || c.width == 4.0f, turned = c.width >= 3.0f;
			o << "<text x=\"" << c.x << "\" y=\"" << c.y << "\" font-size=\"" << c.h << "\" font-family=\"Helvetica, Arial, sans-serif\" " << (bold ? "font-weight=\"bold\" " : "") << fill(c.color)
			  << (turned ? " transform=\"rotate(-90 " + std::to_string(c.x) + " " + std::to_string(c.y) + ")\"" : std::string()) << ">" << e << "</text>\n";
			break;
		}
		default:
			break;
		}
	}
	o << "</svg>\n";
	return o.str();
}

void look(Hand &hand, const std::string &name) {
	if (const char *dir = std::getenv("TABLES_SVG"); dir != nullptr) {
		std::ofstream(std::string(dir) + "/" + name + ".svg") << svg_of(hand.ui->draw());
	}
}

} // namespace

TEST_CASE("tables tab: from a fresh bench a person finds the elements page and a compound's page by the words written on the screen (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {})); // (a bench where some substances have been met)
	hand.pause(0.5);
	look(hand, "a-closed");
	float x = 0.0f, y = 0.0f;
	REQUIRE(hand.seen("booknote:tables", x, y));
	CHECK(hand.count_text("tables") >= 1);
	CHECK(hand.count_text("details") >= 1);
	hand.glide(x, y, 0.5);
	hand.pause(0.6); // (rested on the handle: its panel opens, eased)
	hand.pause(0.4);
	look(hand, "b-open");
	CHECK(hand.count_text("compendium") >= 1);
	CHECK(hand.count_text("periodic table") == 0); // (two rows: the elements are a button of the compendium's; no door button repeats it)
	CHECK(hand.count_text("reference tables") >= 1);
	hand.press("tables:elements");
	hand.pause(0.5);
	look(hand, "c-elements");
	CHECK(hand.seen("ptable:1"));
	hand.press("tables:compounds");
	hand.pause(0.5);
	look(hand, "d-compounds");
	CHECK(hand.seen("compendium:search"));
	CHECK_FALSE(hand.seen("compendium:ptable"));
	const std::vector<std::string> rows = hand.ui->compendium_rows();
	REQUIRE(!rows.empty());
	hand.press("tables:densities");
	hand.pause(0.6);
	look(hand, "f-densities");
	hand.press("tables:reactions");
	hand.pause(0.6);
	look(hand, "g-reactions");
	hand.press("tables:compounds");
	hand.pause(0.6);
	hand.press("compendium:open:" + rows.front()); // (a row's "open the page")
	hand.pause(0.5);
	look(hand, "e-compound-page");
	bool page = false;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		page = page || (e.name.rfind("page:", 0) == 0 && e.name.rfind("page:open:", 0) != 0);
	}
	CHECK(page);
}
