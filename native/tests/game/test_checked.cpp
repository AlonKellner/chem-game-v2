// What a checked step costs (Stage 113): the screen checks every invariant on the first step of each frame (Stage 36)
// within the host's budget for the frame's steps (3 ms), so a check dearer than the budget holds the clock to a step a
// frame, slower than real time and deaf to its speed (the user's report, Le Chatelier's bench, 2026-11-29).
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <memory>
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

TEST_CASE("checked: a checked step of Le Chatelier's bench costs at most eight unchecked ones (twelve before: P1 making every cell's mixtures for every fast equilibrium) (Stage 113)") {
	std::string why;
	std::unique_ptr<lab::Lab> l = lab::Lab::open(read("data/benches/lechatelier.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE(l->advance(30, why));
	// the least of several tries of each, side by side: the machine's other work slows both alike
	const auto ms = [&](bool checked, int steps) {
		l->set_checking(checked);
		const auto t0 = std::chrono::steady_clock::now();
		REQUIRE(l->advance(steps, why));
		return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / steps;
	};
	double checked = 1e30, unchecked = 1e30;
	for (int k = 0; k < 5; ++k) {
		checked = std::min(checked, ms(true, 20));
		unchecked = std::min(unchecked, ms(false, 100));
	}
	l->set_checking(false);
	MESSAGE("a step of Le Chatelier's bench: " << checked << " ms checked, " << unchecked << " ms unchecked (" << checked / unchecked << " times)");
	const char *checks = std::getenv("LAB_CHECK");
	if (checks == nullptr || std::string(checks) != "0") { // (LAB_CHECK=0, the sanitizer build: no lab checks, Stage 68)
		CHECK(checked < 8.0 * unchecked);
	}
}

namespace {

double cpu_clock() {
	return static_cast<double>(std::clock()) / CLOCKS_PER_SEC;
}

double check_seconds(const lab::Lab &l) {
	for (const auto &[name, seconds] : l.costs()) {
		if (name == "check") {
			return seconds;
		}
	}
	return 0.0;
}

} // namespace

TEST_CASE("checked: a lab unchecked checks nothing whatever set_checking asks, steps to the same state as one checked (D1), and a copy of it checks again (Stage 1155)") {
	std::string why;
	std::unique_ptr<lab::Lab> checked = lab::Lab::open(read("data/benches/lechatelier.json"), why);
	REQUIRE_MESSAGE(checked != nullptr, why);
	std::unique_ptr<lab::Lab> unchecked = checked->copy();
	unchecked->set_unchecked(true);
	for (lab::Lab *l : { checked.get(), unchecked.get() }) {
		l->set_cost_clock(cpu_clock);
		l->set_checking(true);
		REQUIRE_MESSAGE(l->advance(40, why), why);
	}
	CHECK(unchecked->digest() == checked->digest());
	CHECK(unchecked->save() == checked->save());
	CHECK(check_seconds(*unchecked) == 0.0);
	const char *checks = std::getenv("LAB_CHECK");
	if (checks == nullptr || std::string(checks) != "0") {
		CHECK(check_seconds(*checked) > 0.0);
		// a copy of the unchecked lab checks, as any lab does
		std::unique_ptr<lab::Lab> again = unchecked->copy();
		again->set_cost_clock(cpu_clock);
		again->set_checking(true);
		REQUIRE_MESSAGE(again->advance(10, why), why);
		CHECK(check_seconds(*again) > 0.0);
	}
}
