#pragma once

#include <cstdint>
#include <limits>
#include <string>
#include <string_view>
#include <vector>

// Formats, declared once (Stage 143, GAME_SPEC §13.8, R-ED-4): every key of every format an author writes (a bench, a
// tutorial, the experiments' catalogue, a play, a session) and of every lab command, with its type, whether it is
// required, its range, its unit and a line of what it is. The one description three consumers read:
//   - the loaders: a document is checked against its format's description before it is read, so an unknown key or a
//     key of the wrong type is refused, named, where it was silently ignored or defaulted before;
//   - `chem_tool schema`: the description as JSON Schema 2020-12 (data/schema/*.json, checked in: a change is a
//     format change);
//   - the editor (T-ED-4): a field's label, unit and range.
namespace lab::schema {

// A value's types, a set (a key may take a number or a string, say)
enum Type : uint16_t {
	NUMBER = 1 << 0, // any number
	INTEGER = 1 << 1, // a whole number (5 or 5.0)
	UNSIGNED = 1 << 2, // a whole number, 0 or more
	STRING = 1 << 3,
	BOOL = 1 << 4,
	ARRAY = 1 << 5,
	OBJECT = 1 << 6,
	NUL = 1 << 7,
	ANY = 0xff,
};

struct Object;

struct Key {
	const char *name = "";
	uint16_t types = ANY;
	bool required = false;
	const char *doc = "";
	const char *unit = "";
	double lo = -std::numeric_limits<double>::infinity(); // a number's range, its ends included
	double hi = std::numeric_limits<double>::infinity();
	std::vector<std::string> one_of; // a string's values (none: any string)
	const Object *of = nullptr; // an object's keys (or an array's objects')
	uint16_t items = ANY; // an array's elements' types
	int length = -1; // an array's length (-1: any)
};

// An object's keys. With a `variant` key (an item's "kind", a command's "do"), the object is one of `variants`, by that
// key's value: its keys are its variant's and `keys` (those every variant shares). With `free`, its keys are names (a
// species', a slot's) and each value is of `free` (an object of `free_of`'s keys if one is given).
struct Object {
	std::string name; // what it is, in a refusal ("a vessel", "the bench's room")
	std::vector<Key> keys;
	const char *variant = nullptr;
	std::vector<std::pair<std::string, const Object *>> variants;
	uint16_t free = 0;
	const Object *free_of = nullptr;
	const char *doc = "";
};

// The formats: "chem-bench/2" (and "chem-bench/1"), "chem-tutorial/1", "chem-experiments/1", "chem-play/1",
// "chem-session/1", and "command" (a lab command, by its "do")
std::vector<std::string> formats();
const Object *format(std::string_view name);

// A document checked against its format: false, with `why` naming the first key refused and where it is
// ("items[3].volum_ml: not a key of a vessel (did you mean \"volume_ml\"?)")
bool check(std::string_view json_text, std::string_view format_name, std::string &why);
bool check(std::string_view json_text, const Object &object, std::string &why);

// The format as JSON Schema 2020-12, printed with an indent of 2 and keys in order (what data/schema/ holds)
std::string json_schema(std::string_view format_name);

} // namespace lab::schema
