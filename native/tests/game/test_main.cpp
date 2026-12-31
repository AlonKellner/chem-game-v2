#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include "lab/drawable.hpp"

// (Stage 1778, GAME_SPEC §18 DL1) a polygon its host could not draw, in any frame any test case draws, fails that case
namespace {
[[maybe_unused]] const bool drawable_faults_fail = [] {
	lab::set_drawable_fault([](const std::string &fault) { FAIL_CHECK(fault); });
	return true;
}();
} // namespace
