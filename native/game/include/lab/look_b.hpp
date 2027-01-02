// (Stage 1842, GAME_SPEC §13.1; the user, 2027-01-01 21:43Z to 22:13Z, user_words.md: "look B") The one place where look B's numbers stand: the one
// corner radius, the property icons' square, section and colours, the reactions' heads. Every look-B painter reads these and none has a number of its
// own; another choice of the user's is a change here. Colours are 0xRRGGBBAA like the draw list's; lengths are pixels of the 1920 x 1080 screen.
#pragma once

#include <cstdint>
#include <string_view>

namespace lab::look_b {

// the one corner radius of every box (the user 22:12Z: 2 px everywhere; where it is more than a quarter of the height, a quarter)
inline constexpr float CORNER = 2.0f;
constexpr float corner_of(float height) { return height * 0.25f < CORNER ? height * 0.25f : CORNER; }

// a property icon: a rounded square of one colour, the white shape on it, the figure and unit black; its lower or upper section holds the trend
inline constexpr float ICON_SQUARE = 46.0f, ICON_MARGIN = 3.5f, ICON_CIRCLE = 30.0f, ICON_GAP = 4.0f;
inline constexpr float TREND_SECTION_H = 13.0f; // the section under an icon and a reaction's tab: one height
inline constexpr float TREND_TRIANGLE_W = 10.0f, TREND_TRIANGLE_H = 9.0f, TREND_PAD = 2.0f;
inline constexpr float ICON_TO_TITLE = 3.0f;
inline constexpr uint32_t ICON_INK = 0x15181cffu;

enum class Property { Volume, Mass, Temperature, Ph };
inline constexpr uint32_t ICON_COLOUR[4] = { 0x2f9bf2ffu, 0x8b949effu, 0xf7b500ffu, 0x56b62affu }; // option A, upper row
inline constexpr uint32_t ICON_TINT[4] = { 0xe6f3feffu, 0xeef0f2ffu, 0xfff4d6ffu, 0xe7f6dfffu }; // the section's pale tint
constexpr uint32_t icon_colour(Property p) { return ICON_COLOUR[static_cast<int>(p)]; }
constexpr uint32_t icon_tint(Property p) { return ICON_TINT[static_cast<int>(p)]; }

// a reaction's rectangle: its name alone on one colour by its heat (OKLCH lightness 0.89, the three alike)
inline constexpr uint32_t REACTION_EXO = 0xffc9dfffu, REACTION_ENDO = 0xb4e2feffu, REACTION_NEUTRAL = 0xd8dbdfffu;
inline constexpr uint32_t REACTION_INK = 0x1a1420ffu;

// (Stage 1865; the drawing menus_x1.png, question 2302) the menus and their tabs: white cards, blue headings
inline constexpr uint32_t CARD = 0xffffffffu, INK = ICON_INK, INK_QUIET = 0x4a5560ffu, LINE = 0xe3e8edffu;
inline constexpr uint32_t HEADING = 0x2a7fc0ffu, HEADING_INK = 0xffffffffu; // the tab that is open
inline constexpr uint32_t TAB_REST = 0xe6f0f8ffu, LINK = 0x1f6ba5ffu; // a tab at rest and a button; its words, and a link's
inline constexpr uint32_t SECTION = 0xa9cfebffu, SECTION_INK = 0x0f3a5affu; // a section's heading, a step lighter than the open tab
inline constexpr uint32_t ROW_POINTED = icon_tint(Property::Volume), ROW_NEXT = 0xe8832affu;
inline constexpr uint32_t GOOD_INK = 0x1a7f35ffu, NEXT_INK = 0x9a4d00ffu, BAD_INK = 0xb3261effu; // words on white


// (Stage 1948) an element's letters in a structure: on a dark ground (Stage 1423), and on white, each 4.5 to 1 or more there; any other element's are ink
struct AtomInk {
	std::string_view symbol;
	uint32_t on_dark, on_white;
};
inline constexpr AtomInk ATOM_INKS[] = { { "O", 0xff8070ffu, 0xc62828ffu }, { "N", 0x80a8ffffu, 0x2456c4ffu }, { "S", 0xe8c850ffu, 0x806000ffu }, { "P", 0xf0a050ffu, 0xa8500affu },
	{ "F", 0xa0e0a0ffu, 0x2f7d32ffu }, { "Cl", 0x80d080ffu, 0x1b7a3dffu }, { "Br", 0xd09070ffu, 0x8a4a2affu }, { "I", 0xc090e0ffu, 0x7a3fa8ffu } };

} // namespace lab::look_b
