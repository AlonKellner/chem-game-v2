// Accessibility: the element tree's words and its JSON (Stage 262, GAME_SPEC §13.18; lab/a11y.hpp).
#include "lab/a11y.hpp"

#include <nlohmann/json.hpp>

namespace lab::a11y {

std::string_view role_name(Role r) {
	switch (r) {
	case Role::Button:
		return "button";
	case Role::Tab:
		return "tab";
	case Role::TextField:
		return "text field";
	case Role::Slider:
		return "slider";
	case Role::Row:
		return "row";
	case Role::Item:
		return "item";
	case Role::Grid:
		return "grid";
	case Role::Cell:
		return "cell";
	case Role::Region:
		return "region";
	case Role::Label: // (Stage 1245) a vessel's HUD label
		return "label";
	}
	return "button";
}

std::string spoken(const Element &e) {
	std::string s = e.label;
	s += ", ";
	s += role_name(e.role);
	if (!e.value.empty()) {
		s += ", " + e.value;
	}
	if ((e.state & On) != 0) {
		s += e.role == Role::Tab ? ", selected" : ", on";
	}
	if ((e.state & Held) != 0) {
		s += ", in hand";
	}
	return s;
}

std::string to_json(const std::vector<Element> &tree) {
	nlohmann::json out = nlohmann::json::array();
	for (const Element &e : tree) {
		nlohmann::json state = nlohmann::json::array();
		if ((e.state & On) != 0) {
			state.push_back("on");
		}
		if ((e.state & Focused) != 0) {
			state.push_back("focused");
		}
		if ((e.state & Held) != 0) {
			state.push_back("held");
		}
		nlohmann::json j{ { "name", e.name }, { "role", role_name(e.role) }, { "label", e.label }, { "value", e.value }, { "state", state }, { "actions", e.actions },
			{ "rect", { e.x, e.y, e.w, e.h } }, { "group", e.group } };
		if (e.role == Role::Grid) {
			j["cols"] = e.cols;
			j["rows"] = e.rows;
		}
		out.push_back(std::move(j));
	}
	return out.dump();
}

std::string words_of(std::string_view name) {
	std::string s;
	for (const char c : name) {
		s += c == ':' || c == '_' || c == '-' || c == '.' ? ' ' : c;
	}
	return s;
}

} // namespace lab::a11y
