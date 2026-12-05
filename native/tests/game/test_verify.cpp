// An experiment verified by playing it (Stage 199, GAME_SPEC §13.7, Verified by playing; the redesign's T-ED-2): the
// catalogue's files checked and opened, a tutorial played to its end in three modes, and what makes a run fail found
// (its self-test: a gesture at nothing, a step that never passes, a report's truth not worked out at the end).
#include "lab/verify.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::optional<std::string> data(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/" + relative);
	if (!in) {
		return std::nullopt;
	}
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

std::string text(const std::string &relative) {
	const std::optional<std::string> t = data(relative);
	REQUIRE_MESSAGE(t.has_value(), relative);
	return *t;
}

// a catalogue of one experiment: dilution's bench, and its tutorial as given (inlined)
std::string one(const nlohmann::json &tutorial) {
	nlohmann::json c = { { "format", "chem-experiments/1" },
		{ "experiments", nlohmann::json::array({ { { "id", "dilution" }, { "title", "Diluting an acid" }, { "summary", "made up" }, { "bench", "benches/dilution.json" }, { "tutorial", tutorial } } }) } };
	return c.dump();
}

std::vector<lab::Verified> verified(const std::string &catalogue, const lab::VerifyOptions &options, const std::vector<std::string> &ids = {}) {
	std::vector<lab::Verified> out;
	std::string why;
	REQUIRE_MESSAGE(lab::verify(catalogue, data, ids, options, out, why), why);
	return out;
}

} // namespace

TEST_CASE("verify: every experiment of the catalogue checked and opened, without playing (Stage 199)") {
	lab::VerifyOptions none;
	none.modes.clear();
	const std::vector<lab::Verified> all = verified(text("experiments.json"), none);
	CHECK(all.size() > 70);
	for (const lab::Verified &v : all) {
		CHECK_MESSAGE(v.ok, v.id << ": " << (v.problems.empty() ? std::string() : v.problems.front()));
		CHECK(v.runs.empty());
	}
	// no such experiment, and a catalogue that is not one, refused
	std::vector<lab::Verified> out;
	std::string why;
	CHECK_FALSE(lab::verify(text("experiments.json"), data, { "no_such" }, none, out, why));
	CHECK(why.find("no experiment \"no_such\"") != std::string::npos);
	CHECK_FALSE(lab::verify("{}", data, {}, none, out, why));
}

TEST_CASE("verify: an experiment played to its end strict, at a person's pace and free (Stage 199)") {
	const std::vector<lab::Verified> v = verified(text("experiments.json"), lab::VerifyOptions{}, { "dilution" });
	REQUIRE(v.size() == 1);
	REQUIRE(v[0].runs.size() == 3);
	for (const lab::VerifyRun &r : v[0].runs) {
		CHECK_MESSAGE(r.ok, lab::verify_mode_name(r.mode) << ": " << r.why);
		CHECK(r.seconds > 0.0);
	}
	CHECK(v[0].runs[0].gestures > 0);
	CHECK(v[0].ok);
	const nlohmann::json j = nlohmann::json::parse(lab::verified_json(v));
	CHECK(j.at("ok") == true);
	CHECK(j.at("experiments").at(0).at("runs").size() == 3);
}

TEST_CASE("verify: its self-test: a gesture at nothing on the screen, a step that never passes, a truth not worked out at the end, each fails the run (Stage 199)") {
	const nlohmann::json tutorial = nlohmann::json::parse(text("tutorials/dilution.json"));
	lab::VerifyOptions strict;
	strict.modes = { lab::VerifyMode::Strict };
	strict.wait_s = 120.0;
	{
		nlohmann::json t = tutorial;
		t.at("steps").at(0).at("play").at(0) = { { "click", "item:no_such" } };
		const std::vector<lab::Verified> v = verified(one(t), strict);
		REQUIRE(v.size() == 1);
		REQUIRE(v[0].runs.size() == 1);
		CHECK_FALSE(v[0].ok);
		CHECK_MESSAGE(v[0].runs[0].why.find("not on the screen") != std::string::npos, v[0].runs[0].why);
	}
	{
		nlohmann::json t = tutorial;
		t.at("steps").push_back({ { "title", "Never" }, { "text", "Wait for what never comes." }, { "checks", nlohmann::json::array({ { { "text", "a litre in the first beaker" }, { "when", { { "item", "tenth" }, { "liquid_above_ml", 1000 } } } } }) } });
		const std::vector<lab::Verified> v = verified(one(t), strict);
		CHECK_FALSE(v[0].ok);
		CHECK_MESSAGE(v[0].runs[0].why.find("waited too long on step 6") != std::string::npos, v[0].runs[0].why);
	}
	{
		nlohmann::json t = tutorial;
		t["report"] = nlohmann::json::array({ { { "label", "nothing" }, { "unit", "" }, { "truth", "1 / 0" }, { "tolerance", 1 }, { "why", "made up" } } });
		const std::vector<lab::Verified> v = verified(one(t), strict);
		CHECK_FALSE(v[0].ok);
		CHECK_MESSAGE(v[0].runs[0].why.find("is not worked out at the end") != std::string::npos, v[0].runs[0].why);
	}
	// the tutorial as it is passes the same way
	CHECK(verified(one(tutorial), strict)[0].ok);
}
