#pragma once

// (Stage 180, GAME_SPEC §13; docs/TDD_180_COMMANDS.md) A refusal as a reason: an id, its values by name, and the
// English its text is made from. The text is what a refusal said before reasons; the id is what the analytics group
// refusals by (EXPORTS_AND_REPLAY.md §4) and what a table of another language will be keyed on (T-TEACH-5).
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace lab {

struct Reason {
	std::string id; // "no_item" ("unnamed": a refusal still made as text, its text its one value)
	std::vector<std::pair<std::string, std::string>> values; // by name, as they were put in its words
	std::string words; // its English template ({name} a value), as its site gave it
	bool operator==(const Reason &) const = default;
};

// A template's text: each {name} its value, {{ and }} a brace
std::string say(std::string_view words, const std::vector<std::pair<std::string, std::string>> &values);

// A refusal's text, from its id, its English and its values; the reason is kept, this thread's last (Lab::command
// keeps a refused command's: Lab::refusal)
std::string refuse(std::string_view id, std::string_view words, std::initializer_list<std::pair<std::string_view, std::string>> values = {});

// a reason's text: its id's English with its values (each refusal's words are at its site: the reason keeps them)
std::string say_of(const Reason &r);

// this thread's last reason made, and forgetting it (a command begins)
const Reason &last_reason();
void forget_reason();

} // namespace lab
