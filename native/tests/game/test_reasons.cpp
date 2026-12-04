// (Stage 180, GAME_SPEC §13; docs/TDD_180_COMMANDS.md) A refusal is a reason: an id, its values, its English
#include "lab/lab.hpp"
#include "lab/reasons.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <sstream>
#include <string>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

} // namespace

TEST_CASE("reasons: a reason's words with its values, a doubled brace a brace (Stage 180)") {
	CHECK(lab::say("there is no item \"{id}\"", { { "id", "flask" } }) == "there is no item \"flask\"");
	CHECK(lab::say("a move is {{\"items\": [...]}}", {}) == "a move is {\"items\": [...]}");
	CHECK(lab::say("{a} and {b}", { { "b", "2" }, { "a", "1" } }) == "1 and 2");
	CHECK(lab::refuse("made_up", "\"{id}\" is {what}", { { "id", "x" }, { "what", "y" } }) == "\"x\" is y");
	CHECK(lab::last_reason().id == "made_up");
	CHECK(lab::say_of(lab::last_reason()) == "\"x\" is y");
}

TEST_CASE("reasons: a refused command keeps the reason it was refused for, named, its words its text; one that runs keeps none (Stage 180)") {
	std::string why;
	auto lab = lab::Lab::open(read("data/benches/demo.json"), why);
	REQUIRE_MESSAGE(lab != nullptr, why);
	for (const char *command : {
			 R"({"do": "dance"})", // the format's (Stage 143)
			 R"({"do": "valve", "burner": "nothing", "to": 1})", // an item there is not
			 R"({"do": "valve", "burner": "flask", "to": 1})", // an item of another kind
			 R"({"do": "pour", "item": "acid", "into": "acid", "ml": 5})", // into itself
		 }) {
		CAPTURE(command);
		CHECK_FALSE(lab->command(command, why));
		const std::optional<lab::Reason> r = lab->refusal();
		REQUIRE(r.has_value());
		CHECK(r->id != "unnamed");
		CHECK(lab::say_of(*r) == why);
	}
	CHECK(lab->command(R"({"do": "wait", "seconds": 1})", why));
	CHECK_FALSE(lab->refusal().has_value());
}
