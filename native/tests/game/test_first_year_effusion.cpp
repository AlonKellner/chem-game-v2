#include "first_year.hpp"
using namespace first_year;

TEST_CASE("measure effusion (Stage 843)") {
	std::string why;
	std::string bench = pupil::read("data/benches/effusion.json");
	for (size_t at; (at = bench.find("\"capped\": true")) != std::string::npos;) bench.replace(at, 14, "\"capped\": false");
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	auto cmd = [&](const std::string &c) { REQUIRE_MESSAGE(l->command(c, why), c << why); };
	const std::string ids[] = { "air", "co2", "h2", "he", "x" };
	for (const auto &id : ids) cmd(R"({"do":"log","item":")" + id + R"(","what":"plunger_ml","every":1})");
	cmd(R"({"do":"wait","seconds":240})");
	for (const auto &id : ids) {
		double t = 0;
		const std::string n = id + ".plunger_ml";
		const bool ok = lab::evaluate("x_below(time, " + n + ", 30) - x_below(time, " + n + ", 80)", l->view(), t, why);
		MESSAGE(id, " ", ok ? t : -1.0, " ", why);
	}
	// (the palette's way: a copy of a supply, its pinhole syringe taken out)
	auto s = lab::Lab::open(R"({"format":"chem-bench/2","room":{"celsius":20,"air_mol":1000},"items":[{"id":"sy","kind":"vessel","glassware":"gas_syringe","volume_ml":100,"wall":"glass","wall_g":60,"plunger_ml":100,"pinhole":"pinhole_28","weight_g":1000,"fill":{"carbon_dioxide":1}}]})", why);
	REQUIRE_MESSAGE(s != nullptr, why);
	REQUIRE_MESSAGE(s->command(R"({"do":"take","supply":"sy","at":[10,10]})", why), why);
	REQUIRE_MESSAGE(s->command(R"({"do":"wait","seconds":10})", why), why);
	for (const auto &v : s->view().items) if (v.id == "sy") MESSAGE("a taken copy after 10 s: ", v.plunger_ml, " mL");
}
