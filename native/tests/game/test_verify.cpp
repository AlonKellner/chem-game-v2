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

// a catalogue of one experiment: dilution's bench (or one given, inlined), and its tutorial as given (inlined)
std::string one(const nlohmann::json &tutorial, const nlohmann::json &bench = "benches/dilution.json") {
	nlohmann::json c = { { "format", "chem-experiments/1" },
		{ "experiments", nlohmann::json::array({ { { "id", "dilution" }, { "title", "Diluting an acid" }, { "summary", "made up" }, { "bench", bench }, { "tutorial", tutorial } } }) } };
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
		// (Stage 203: an item not on the bench is found before playing, by the lints)
		nlohmann::json t = tutorial;
		t.at("steps").at(0).at("play").at(0) = { { "click", "light:tenth" } };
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

namespace {

// dilution's tutorial with the third beaker's volume recorded at its end, and a report of it
nlohmann::json recorded(const nlohmann::json &item) {
	nlohmann::json t = nlohmann::json::parse(text("tutorials/dilution.json"));
	nlohmann::json &play = t.at("steps").back().at("play");
	play.push_back({ { "click", "item:thousandth" } });
	play.push_back({ { "click", "record:thousandth:liquid_ml" } });
	t["report"] = nlohmann::json::array({ item });
	return t;
}

lab::VerifyOptions strict_only() {
	lab::VerifyOptions o;
	o.modes = { lab::VerifyMode::Strict };
	o.wait_s = 120.0;
	return o;
}

} // namespace

TEST_CASE("verify: a report's answer from the notebook held to its truth; a single choice that one choice holds; the lints before playing (Stage 203)") {
	const nlohmann::json volume = { { "label", "the third beaker's volume" }, { "unit", "mL" }, { "truth", "thousandth.liquid_ml" }, { "tolerance", 1 } };
	{
		// worked out from the notebook, within its tolerance
		nlohmann::json item = volume;
		item["answer"] = "last(thousandth.liquid_ml)";
		const std::vector<lab::Verified> v = verified(one(recorded(item)), strict_only());
		CHECK_MESSAGE(v[0].ok, v[0].runs[0].why);
		CHECK(v[0].warnings.empty());
	}
	{
		// off its truth
		nlohmann::json item = volume;
		item["answer"] = "last(thousandth.liquid_ml) - 5";
		const std::vector<lab::Verified> v = verified(one(recorded(item)), strict_only());
		CHECK_FALSE(v[0].ok);
		CHECK_MESSAGE(v[0].runs[0].why.find("is off its truth") != std::string::npos, v[0].runs[0].why);
	}
	{
		// not worked out: nothing of it in the notebook
		nlohmann::json item = volume;
		item["answer"] = "last(tenth.liquid_ml)";
		const std::vector<lab::Verified> v = verified(one(recorded(item)), strict_only());
		CHECK_FALSE(v[0].ok);
		CHECK_MESSAGE(v[0].runs[0].why.find("is not worked out from the notebook") != std::string::npos, v[0].runs[0].why);
	}
	{
		// a single choice two of whose choices hold
		const nlohmann::json item = { { "label", "which" }, { "single", true },
			{ "choices", nlohmann::json::array({ { { "label", "a" }, { "truth", "1" } }, { { "label", "b" }, { "truth", "thousandth.liquid_ml" } } }) } };
		const std::vector<lab::Verified> v = verified(one(recorded(item)), strict_only());
		CHECK_FALSE(v[0].ok);
		CHECK_MESSAGE(v[0].runs[0].why.find("2 of its choices hold") != std::string::npos, v[0].runs[0].why);
	}
	const nlohmann::json tutorial = nlohmann::json::parse(text("tutorials/dilution.json"));
	{
		// a gesture at an item not on the bench: found before playing
		nlohmann::json t = tutorial;
		t.at("steps").at(0).at("play").at(0) = { { "click", "item:no_such" } };
		const std::vector<lab::Verified> v = verified(one(t), strict_only());
		CHECK_FALSE(v[0].ok);
		CHECK(v[0].runs.empty());
		REQUIRE(!v[0].problems.empty());
		CHECK_MESSAGE(v[0].problems.front().find("names \"no_such\", not on the bench") != std::string::npos, v[0].problems.front());
	}
	{
		// read by instruments, a vessel that holds something without a label
		nlohmann::json bench = nlohmann::json::parse(text("benches/dilution.json"));
		bench["readings"] = "instruments";
		for (nlohmann::json &i : bench.at("items")) {
			if (i.at("id") != "acid") {
				i["label"] = "a beaker";
			}
		}
		const std::vector<lab::Verified> v = verified(one(tutorial, bench), strict_only());
		CHECK_FALSE(v[0].ok);
		CHECK(v[0].runs.empty());
		REQUIRE(v[0].problems.size() == 1);
		CHECK_MESSAGE(v[0].problems.front().find("item \"acid\" holds something on a bench read by instruments, and has no label") != std::string::npos, v[0].problems.front());
	}
}

TEST_CASE("verify: a tolerance tighter than the readings support is warned (Stage 203)") {
	nlohmann::json bench = nlohmann::json::parse(text("benches/dilution.json"));
	bench["readings"] = "instruments";
	for (nlohmann::json &i : bench.at("items")) {
		i["label"] = "a vessel";
	}
	const nlohmann::json item = { { "label", "the third beaker's volume" }, { "unit", "mL" }, { "truth", "last(thousandth.liquid_ml)" }, { "answer", "last(thousandth.liquid_ml)" }, { "tolerance", 0.001 } };
	const std::vector<lab::Verified> v = verified(one(recorded(item), bench), strict_only());
	CHECK_MESSAGE(v[0].ok, (v[0].runs.empty() ? std::string() : v[0].runs[0].why));
	REQUIRE(v[0].warnings.size() == 1);
	CHECK_MESSAGE(v[0].warnings.front().find("is tighter than its readings support") != std::string::npos, v[0].warnings.front());
}

TEST_CASE("verify: the unknowns' sweep: each range at its ends and middle, each one_of entry, the others held, each played strict (Stage 203)") {
	nlohmann::json bench = nlohmann::json::parse(text("benches/dilution.json"));
	for (nlohmann::json &i : bench.at("items")) {
		if (i.at("id") == "acid") {
			i.at("contents").at("sulfuric_acid_aq").at("mol") = { 0.24, 0.26 };
		}
		if (i.at("id") == "hundredth") {
			i["one_of"] = nlohmann::json::array({ i.at("contents"), { { "water", { { "g", 46 } } } } });
			i.erase("contents");
		}
	}
	lab::VerifyOptions o = strict_only();
	o.modes.clear();
	o.unknowns = true;
	const std::vector<lab::Verified> v = verified(one(nlohmann::json::parse(text("tutorials/dilution.json")), bench), o);
	REQUIRE(v[0].runs.size() == 5);
	const std::vector<std::string> points = { "acid.sulfuric_acid_aq.mol at its low end 0.24", "acid.sulfuric_acid_aq.mol at its middle 0.25", "acid.sulfuric_acid_aq.mol at its high end 0.26",
		"hundredth as its entry 1 of 2", "hundredth as its entry 2 of 2" };
	for (size_t k = 0; k < points.size(); ++k) {
		CHECK(v[0].runs[k].point == points[k]);
		CHECK_MESSAGE(v[0].runs[k].ok, v[0].runs[k].point << ": " << v[0].runs[k].why);
		CHECK(v[0].runs[k].mode == lab::VerifyMode::Strict);
	}
	CHECK(v[0].ok);
	CHECK(nlohmann::json::parse(lab::verified_json(v)).at("experiments").at(0).at("runs").at(4).at("point") == points[4]);
}
