// Compiles CHEM_ASSERT in its release (non-aborting) form regardless of the build
// configuration, so the sink path is covered by Debug and ASan runs as well.
#undef CHEM_ASSERT_ABORTS
#define CHEM_ASSERT_ABORTS 0
#include "chem/error.hpp"
#include "chem/world.hpp"

#include "chem/builtin_ids.hpp"
#include "chem/species.hpp"

#include <doctest/doctest.h>

#include <optional>
#include <string>
#include <vector>

TEST_CASE("error: release-mode CHEM_ASSERT reports through the sink and continues (Stage 0)") {
	std::vector<std::string> got;
	chem::set_error_sink([&got](const char *message) { got.emplace_back(message); });

	CHEM_ASSERT(1 + 1 == 2, "never fires");
	CHECK(got.empty());

	CHEM_ASSERT(1 + 1 == 3, "arithmetic broke");
	REQUIRE(got.size() == 1);
	CHECK(got[0].find("test_error_sink.cpp") != std::string::npos);
	CHECK(got[0].find("1 + 1 == 3") != std::string::npos);
	CHECK(got[0].find("arithmetic broke") != std::string::npos);

	chem::set_error_sink(nullptr);
}

TEST_CASE("error: report_error uses the installed sink; an empty sink is allowed (Stage 0)") {
	std::string last;
	chem::set_error_sink([&last](const char *message) { last = message; });
	chem::report_error("hello sink");
	CHECK(last == "hello sink");

	chem::set_error_sink(nullptr);
	chem::report_error("(expected on stderr) the default sink does not crash");
}

// (Stage 1280) q1429 asked for this with the vent: the kernel's own check that a cell it has not got is a fault in
// the caller. Watch found the crash behind it -- a save from before the vent left its outdoors at CellId's own -1,
// Lab::view() handed that to snapshot_cell, and the vector was indexed with no check at all, reading off the front of
// the array: harmless rubbish on a Mac and SIGSEGV on a Linux runner, from the same source on the same commit.
// This file forces the reporting form of CHEM_ASSERT (see its head), so the fault can be caught and read here; a build
// that aborts cannot be tested in-process, and the abort is the same condition by the same macro.
TEST_CASE("error: a cell the world has not got is reported, not read out of bounds (Stage 1280)") {
	chem::World::Builder b(chem::builtin_species());
	const chem::CellId one = b.add_cell("one");
	b.set_amount(one, chem::builtin::nitrogen, chem::Amount{ 1000 });
	b.set_energy(one, chem::Energy{ 0 });
	std::string why;
	std::optional<chem::World> world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);

	std::vector<std::string> got;
	chem::set_error_sink([&got](const char *message) { got.emplace_back(message); });

	world->snapshot_cell(one); // the cell it has: nothing to report
	CHECK(got.empty());

	world->snapshot_cell(chem::CellId{ -1 }); // an id never set: what an old save's outdoors was
	REQUIRE(got.size() == 1);
	CHECK(got[0].find("a cell the world has not got") != std::string::npos);

	world->snapshot_cell(chem::CellId{ 7 }); // and past the end, the same fault the other way
	CHECK(got.size() == 2);

	chem::set_error_sink(nullptr);
}
