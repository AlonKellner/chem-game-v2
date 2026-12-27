// Formats, declared once (Stage 143, GAME_SPEC §13.8): the check refuses an unknown key, a key of the wrong type, a
// value out of range or not of its words, a missing required key, and names where; JSON Schema printed from the same
// description
#include "lab/lab.hpp"
#include "lab/schema.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

using namespace lab::schema;

// A small format: a thing with a size, a colour, a place and parts of two kinds
const Object &part() {
	static const Object wheel{ .name = "a wheel", .keys = { Key{ .name = "spokes", .types = UNSIGNED, .required = true } } };
	static const Object light{ .name = "a light", .keys = { Key{ .name = "watts", .types = NUMBER, .lo = 0.0 } } };
	static const Object o{ .name = "a part",
		.keys = { Key{ .name = "id", .types = STRING, .required = true } },
		.variant = "kind",
		.variants = { { "wheel", &wheel }, { "light", &light } } };
	return o;
}

const Object &thing() {
	static const Object amounts{ .name = "amounts", .free = NUMBER };
	static const Object o{ .name = "a thing",
		.keys = {
			Key{ .name = "size_ml", .types = NUMBER, .required = true, .unit = "mL", .lo = 0.0, .hi = 1000.0 },
			Key{ .name = "colour", .types = STRING, .one_of = { "red", "blue" } },
			Key{ .name = "at", .types = ARRAY, .items = INTEGER, .length = 2 },
			Key{ .name = "parts", .types = ARRAY, .of = &part(), .items = OBJECT },
			Key{ .name = "level", .types = NUMBER | STRING, .one_of = { "room" } },
			Key{ .name = "holds", .types = OBJECT, .of = &amounts },
		} };
	return o;
}

std::string refused(const std::string &text) {
	std::string why;
	CHECK_FALSE(check(text, thing(), why));
	return why;
}

bool taken(const std::string &text) {
	std::string why;
	const bool ok = check(text, thing(), why);
	INFO(why);
	return ok;
}

} // namespace

TEST_CASE("a format's check takes what it declares and refuses the rest, naming where (Stage 143)") {
	CHECK(taken(R"({"size_ml": 5})"));
	CHECK(taken(R"({"size_ml": 5, "colour": "red", "at": [1, 2], "level": 3.5, "holds": {"water": 1, "salt": 0.5}})"));
	CHECK(taken(R"({"size_ml": 5, "level": "room", "parts": [{"kind": "wheel", "id": "w", "spokes": 6}, {"kind": "light", "id": "l"}]})"));
	CHECK(taken(R"({"size_ml": 5, "at": [1.0, 2]})")); // a whole number written 1.0 is one

	CHECK(refused(R"({"size_ml": 5, "volum_ml": 1})") == "volum_ml: not a key of a thing");
	CHECK(refused(R"({"size_m": 5})") == "size_ml: required in a thing");
	CHECK(refused(R"({"size_ml": 5, "colour_": "red"})") == "colour_: not a key of a thing (did you mean \"colour\"?)");
	CHECK(refused(R"({"size_ml": "5"})") == "size_ml: a string, where a number is asked");
	CHECK(refused(R"({"size_ml": 5000})") == "size_ml: 5000 is outside 0 to 1000 mL");
	CHECK(refused(R"({"size_ml": 5, "colour": "green"})") == "colour: \"green\" is not one of \"red\", \"blue\"");
	CHECK(refused(R"({"size_ml": 5, "at": [1]})") == "at: a list of 2, not of 1");
	CHECK(refused(R"({"size_ml": 5, "at": [1, 2.5]})") == "at[1]: a number, where a whole number is asked");
	CHECK(refused(R"({"size_ml": 5, "level": "hot"})") == "level: \"hot\" is not one of \"room\"");
	CHECK(refused(R"({"size_ml": 5, "holds": {"water": "lots"}})") == "holds.water: a string, where a number is asked");
	CHECK(refused(R"({"size_ml": 5, "parts": [{"kind": "wheel", "id": "w", "spokes": -1}]})") ==
		"parts[0].spokes: a whole number, where a whole number, 0 or more is asked");
	CHECK(refused(R"({"size_ml": 5, "parts": [{"kind": "wheel", "id": "w"}]})") == "parts[0].spokes: required in a wheel");
	CHECK(refused(R"({"size_ml": 5, "parts": [{"kind": "light", "id": "l", "spokes": 2}]})") == "parts[0].spokes: not a key of a light");
	CHECK(refused(R"({"size_ml": 5, "parts": [{"kind": "wheels", "id": "w"}]})") ==
		"parts[0].kind: \"wheels\" is not one of a part's (did you mean \"wheel\"?)");
	CHECK(refused(R"({"size_ml": 5, "parts": [{"kin": "wheel", "id": "w"}]})") == "parts[0].kin: not a key of a part (did you mean \"kind\"?)");
	CHECK(refused(R"({"size_ml": 5, "parts": [{"id": "w", "spokes": 6}]})") == "parts[0].kind: required in a part"); // (a variant's own key is no typo of it)
	CHECK(refused(R"({"size_ml": 5, "parts": [{"kind": 3, "id": "w"}]})") == "parts[0].kind: a whole number, where a string is asked");
	CHECK(refused(R"([1])") == "the document: a list, where a thing (an object) is asked");
}

TEST_CASE("a format's JSON Schema is printed from the same description (Stage 143)") {
	// every format the game reads has one, a JSON Schema 2020-12 document closed to unknown keys
	REQUIRE_FALSE(formats().empty());
	for (const std::string &name : formats()) {
		INFO(name);
		const std::string s = json_schema(name);
		CHECK(s.find("\"$schema\": \"https://json-schema.org/draft/2020-12/schema\"") != std::string::npos);
		CHECK(s.find("\"title\": \"" + name + "\"") != std::string::npos);
		CHECK(s.find("\"additionalProperties\": false") != std::string::npos);
	}
	CHECK(json_schema("no-such-format").empty());
}

namespace {

std::string text_of(const std::filesystem::path &file) {
	std::ifstream in(file);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

} // namespace

TEST_CASE("every authored file under data/ is of its format (Stage 143)") {
	// the benches, tutorials, plays, sessions and the catalogue the game ships, each against its description: a key
	// no loader reads, or of the wrong type, would be refused when the game opened it
	const std::filesystem::path data = std::filesystem::path(CHEM_REPO_ROOT) / "data";
	const std::vector<std::pair<std::string, std::string>> folders = {
		{ "benches", "chem-bench/2" },
		{ "tutorials", "chem-tutorial/1" },
		{ "plays", "chem-play/1" },
		{ "sessions", "chem-session/1" },
		{ "converge", "chem-session/1" },
	};
	int files = 0;
	for (const auto &[folder, format] : folders) {
		for (const auto &entry : std::filesystem::directory_iterator(data / folder)) {
			if (entry.path().extension() != ".json") {
				continue;
			}
			std::string why;
			INFO(entry.path().string());
			CHECK_MESSAGE(check(text_of(entry.path()), format, why), why);
			++files;
		}
	}
	std::string why;
	CHECK_MESSAGE(check(text_of(data / "experiments.json"), "chem-experiments/1", why), why);
	CHECK_MESSAGE(check(text_of(data / "simplifications.json"), "chem-simplifications/1", why), why); // (Stage 223)
	CHECK_MESSAGE(check(text_of(data / "times.json"), "chem-times/1", why), why); // (Stage 229)
	CHECK_MESSAGE(check(text_of(data / "shares.json"), "chem-shares/1", why), why); // (Stage 332)
	CHECK_MESSAGE(check(text_of(data / "about.json"), "chem-about/1", why), why); // (Stage 246)
	CHECK_MESSAGE(check(text_of(data / "colour_names.json"), "chem-colour-names/1", why), why); // (Stage 273)
	CHECK_MESSAGE(check(text_of(data / "knobs.json"), "chem-knobs/1", why), why); // (Stage 269)
	CHECK_MESSAGE(check(text_of(data / "smooth.json"), "chem-smooth/1", why), why); // (Stage 526)
	CHECK_MESSAGE(check(text_of(data / "mixtures.json"), "chem-mixtures/1", why), why); // (Stage 1622)
	CHECK(files > 150);
}

namespace {

std::string file_of(const std::string &format) {
	std::string out = format;
	for (char &c : out) {
		c = c == '/' ? '-' : c;
	}
	return out + ".json";
}

// Every object a format holds, once
void objects(const Object &o, std::vector<const Object *> &seen) {
	if (std::find(seen.begin(), seen.end(), &o) != seen.end()) {
		return;
	}
	seen.push_back(&o);
	for (const Key &k : o.keys) {
		if (k.of != nullptr) {
			objects(*k.of, seen);
		}
	}
	for (const auto &[name, v] : o.variants) {
		objects(*v, seen);
	}
	if (o.free_of != nullptr) {
		objects(*o.free_of, seen);
	}
}

} // namespace

TEST_CASE("the checked-in JSON Schemas are the formats' own: a change of format is seen (Stage 143)") {
	// data/schema/ holds what chem_tool schema --write prints; a format changed in lab/schema.hpp's tables and not
	// there fails here, so a change of format is reviewed as a golden is (make schema writes them)
	const std::filesystem::path dir = std::filesystem::path(CHEM_REPO_ROOT) / "data" / "schema";
	for (const std::string &name : formats()) {
		INFO(name);
		CHECK(text_of(dir / file_of(name)) == json_schema(name));
	}
}

TEST_CASE("a key declared is a key a loader reads: the description cannot run ahead of the code (Stage 143)") {
	// each declared name stands as a string literal in the game's sources (or a session's reader, or the host's), outside
	// the tables
	std::string sources;
	const std::filesystem::path root(CHEM_REPO_ROOT);
	for (const auto &entry : std::filesystem::directory_iterator(root / "native" / "game" / "src")) {
		const std::string name = entry.path().filename().string();
		if (name.rfind("schema", 0) != 0) {
			sources += text_of(entry.path());
		}
	}
	sources += text_of(root / "native" / "hosts" / "headless" / "run.cpp");
	sources += text_of(root / "native" / "hosts" / "godot" / "chem_lab.cpp"); // (Stage 238: the settings' folder, the host's)
	std::vector<const Object *> seen;
	for (const std::string &name : formats()) {
		objects(*format(name), seen);
	}
	int keys = 0;
	for (const Object *o : seen) {
		for (const Key &k : o->keys) {
			const std::string key = k.name;
			if (key == "note" || (o->name == "a tutorial" && key == "bench")) {
				continue; // for the file's reader alone
			}
			INFO(o->name << ": " << key);
			CHECK(sources.find("\"" + key + "\"") != std::string::npos);
			++keys;
		}
	}
	CHECK(keys > 300);
}

TEST_CASE("schema: the commands a lab takes are the command format's variants, each once and in its order: a command without a declared shape, or a shape no command has, is found (Stage 180)") {
	// (TDD 143's Open: a command added to the chain and not the table was caught only when first given)
	const lab::schema::Object *format = lab::schema::format("command");
	REQUIRE(format != nullptr);
	std::vector<std::string> variants;
	for (const auto &[name, shape] : format->variants) {
		variants.push_back(name);
	}
	CHECK(lab::command_names() == variants);
	CHECK(variants.size() >= 70);
}
