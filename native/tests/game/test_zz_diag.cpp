#include "lab/lab.hpp"
#include <doctest/doctest.h>
#include <chrono>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
namespace chem { extern long long DIAG_SOLVES, DIAG_SPECKS; }
static void go(const char *name, const std::string &bench, std::initializer_list<const char *> cmds, const std::string &wait, int n) {
	std::string why;
	const std::unique_ptr<lab::Lab> l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	for (const char *c : cmds) REQUIRE_MESSAGE(l->command(c, why), why);
	const long long s0 = chem::DIAG_SOLVES, k0 = chem::DIAG_SPECKS;
	const auto t0 = std::chrono::steady_clock::now();
	int i = 0;
	for (; i < n; ++i) if (!l->command(R"({"do": "wait", "seconds": )" + wait + "}", why)) { MESSAGE("STOP " << name << " at wait " << i << ": " << why); CHECK(false); break; }
	MESSAGE("RESULT " << name << ": " << i << " waits of " << wait << " s, solves " << chem::DIAG_SOLVES - s0 << ", new rule " << chem::DIAG_SPECKS - k0 << ", wall " << std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() << " s");
}
static void oil(const char *name, const char *valve, const char *wait, int n) {
	const std::string v = std::string(R"({"do": "valve", "burner": "burner", "to": )") + valve + "}";
	go(name, R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [
		{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [29, 22], "label": "cup",
			"contents": {"water": {"g": 46}, "dodecane": {"g": 3}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25, "at": [33, 26]}]})", { R"({"do": "heat", "burner": "burner", "vessel": "cup"})", v.c_str() }, wait, n);
}
static std::string file(const char *n) { std::ifstream f(std::string("../../data/benches/") + n); if (!f) f.open(std::string("data/benches/") + n); std::stringstream s; s << f.rdbuf(); return s.str(); }
TEST_CASE("diag oil 1") { oil("oil 0.3/1", "0.3", "1", 1200); }
TEST_CASE("diag oil 2") { oil("oil 0.3/5", "0.3", "5", 240); }
TEST_CASE("diag oil 3") { oil("oil 1/5", "1", "5", 240); }
TEST_CASE("diag oil 4") { oil("oil 1/60", "1", "60", 20); }
TEST_CASE("diag oil 5") { oil("oil 0.1/1", "0.1", "1", 1200); }
TEST_CASE("diag oil 6") { oil("oil 0.1/5", "0.1", "5", 240); }
TEST_CASE("diag oil 7") { oil("oil 0.1/15", "0.1", "15", 80); }
TEST_CASE("diag oil 8") { oil("oil 0.1/60", "0.1", "60", 20); }
TEST_CASE("diag lesson boiling") { go("lesson boiling", file("boiling.json"), { R"({"do": "heat", "burner": "burner", "vessel": "beaker"})" }, "5", 180); }
TEST_CASE("diag lesson boiling_point") { go("lesson boiling_point", file("boiling_point.json"), { R"({"do": "heat", "burner": "burner_a", "vessel": "water"})", R"({"do": "heat", "burner": "burner_b", "vessel": "solution"})" }, "5", 180); }
