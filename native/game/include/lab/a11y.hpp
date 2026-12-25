// Accessibility: the element tree (Stage 262, GAME_SPEC §13.18; §18 D28; docs/TDD_262_ACCESSIBILITY.md; the roadmap's
// T-COM-A11Y): every element on the screen, as a screen reader and the keyboard see it, made from the screen's own names
// (Ui::locate's), the rectangles they are found at and what is painted in them. Engine-free.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace lab::a11y {

// what an element is to a screen reader (each the platform's role of the same name)
enum class Role : int32_t { Button = 0, Tab, TextField, Slider, Row, Item, Grid, Cell, Region, Label };
std::string_view role_name(Role r); // "button", "tab", "text field", "slider", "row", "item", "grid", "cell", "region", "label"

enum State : uint32_t { None = 0, On = 1, Focused = 2, Held = 4 };

struct Element {
	std::string name; // Ui::locate's (a grid's: its family, "square:"; its cells "square:c,r")
	Role role = Role::Button;
	std::string label; // what is drawn in it, or its name in words
	std::string value; // a field's text, a slider's setting, an item's reading ("" none)
	uint32_t state = None;
	std::vector<std::string> actions; // "press" (a click at its centre), "menu" (a right-click there)
	float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f; // on the screen
	std::string group; // "top", "list", "cabinet", "bench", "storage", "readout", "notebook", "panel", ...
	int cols = 0, rows = 0; // a grid's
};

// what is said of an element as the focus comes to it: its label, its role, its value and its state
std::string spoken(const Element &e);

// the tree as JSON (the C API's): [{name, role, label, value, state: [..], actions: [..], rect: [x, y, w, h], group}]
std::string to_json(const std::vector<Element> &tree);

// a name in words, where nothing is drawn in its element: "notebook:calc:prev" -> "notebook calc prev"
std::string words_of(std::string_view name);

} // namespace lab::a11y
