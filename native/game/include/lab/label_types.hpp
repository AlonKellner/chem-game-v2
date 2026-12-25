#pragma once
// The label types a vessel wears (GAME_SPEC §13.10, R-LESSON-2) (Stage 1245): one table, one entry a type.
#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace lab::labels {

// its HUD label's outline, what fills it and what stands at its head; each drawn in ui_labels.cpp
enum class Shape { Card, Pill, ArrowTag, Disc, Folded };
enum class Texture { Solid, Hatched, Dotted, Ruled };
enum class Sign { Flask, Question, Target, Letter, Pencil };

struct Type {
	std::string_view name; // in the data and in its element's name
	std::string_view word; // its first words as heard
	Shape shape;
	Texture texture;
	Sign sign;
	uint32_t fill, edge, ink; // 0xRRGGBBAA
	bool declared; // an item's "labels" may name it (a goal's and the player's own are not declared)
	bool asks; // takes "right"; its text is told and shown with a "?" after it
	bool ticked; // told met or not met, with a box ticked once met
	// (Stage 1246) its ring's chips when focused, in the ring's order; "answer" is shown and takes no press. A "card"
	// action (a substance's page of the compendium) is Year1's to add here, to a given's and a mystery's.
	std::array<std::string_view, 2> actions{};
};

// To add a type: one entry here, at its place in a vessel's stack (the first nearest the vessel). The bench's schema,
// its reading, the element tree and the placing all read this table; only a shape, texture or sign not yet listed above
// needs its drawing in ui_labels.cpp.
inline constexpr std::array TYPES{
	Type{ "goal", "goal", Shape::ArrowTag, Texture::Dotted, Sign::Target, 0xe4eef9ffu, 0x1f6699ffu, 0x1f4f7dffu, false, false, true, { "counts", "progress" } },
	Type{ "given", "given label", Shape::Card, Texture::Solid, Sign::Flask, 0xffffffffu, 0x333333ffu, 0x1c1c1cffu, true, false, false },
	Type{ "mystery", "guess, to check", Shape::Pill, Texture::Hatched, Sign::Question, 0xefe0c8ffu, 0x7a5230ffu, 0x3a2614ffu, true, true, false, { "answer" } },
	Type{ "marker", "marker", Shape::Disc, Texture::Solid, Sign::Letter, 0xf2c200ffu, 0x333333ffu, 0x1c1c1cffu, true, false, false },
	Type{ "own", "your label", Shape::Folded, Texture::Ruled, Sign::Pencil, 0xfdf6d8ffu, 0x9a8440ffu, 0x333333ffu, false, false, false, { "edit", "remove" } },
};

constexpr size_t TEXT_MOST = 40; // a declared label's characters, at most

// its place in the table, -1 for a name that is none
constexpr int index_of(std::string_view name) {
	for (size_t k = 0; k < TYPES.size(); ++k) {
		if (TYPES[k].name == name) {
			return static_cast<int>(k);
		}
	}
	return -1;
}

// what its element says: the type's words, met or not, then its text
inline std::string spoken(const Type &t, std::string_view text, bool met) {
	std::string s(t.word);
	if (t.ticked) {
		s += met ? ", met" : ", not met";
	}
	s += ": \"";
	s += text;
	s += t.asks ? "?\"" : "\"";
	return s;
}

} // namespace lab::labels
