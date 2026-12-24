// An experiment verified by playing it (Stage 199, GAME_SPEC §13.7, Verified by playing; the redesign's T-ED-2): the
// catalogue's files checked and opened, a tutorial played to its end in three modes, and what makes a run fail found
// (its self-test: a gesture at nothing, a step that never passes, a report's truth not worked out at the end).
#include "lab/record.hpp"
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

TEST_CASE("verify: a scene of the optics alone, given by its id, is opened on another entry's bench; an entry with a bench reads no other's (Stage 865)") {
	lab::VerifyOptions none;
	none.modes.clear();
	for (const char *id : { "prism", "tubes" }) { // (no bench of their own: refused since Stage 772)
		const std::vector<lab::Verified> v = verified(text("experiments.json"), none, { id });
		REQUIRE(v.size() == 1);
		CHECK(v[0].id == id);
		CHECK_MESSAGE(v[0].ok, id << ": " << (v[0].problems.empty() ? std::string() : v[0].problems.front()));
	}
	std::vector<std::string> benches;
	const auto noted = [&benches](const std::string &path) {
		if (path.rfind("benches/", 0) == 0 && path != "benches/dilution.json") {
			benches.push_back(path);
		}
		return data(path);
	};
	std::vector<lab::Verified> out;
	std::string why;
	REQUIRE_MESSAGE(lab::verify(text("experiments.json"), noted, { "dilution" }, none, out, why), why);
	CHECK_MESSAGE(benches.empty(), "dilution alone read " << (benches.empty() ? std::string() : benches.front()));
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
	// (Stage 1047) recorded in a step of its own, as the experiments do: once the last step is done the report is drawn in
	// the readout's place, and no record button is there to press
	t.at("steps").push_back({ { "title", "Its volume" }, { "text", "Record the third beaker's volume." },
			{ "checks", nlohmann::json::array({ { { "text", "its volume recorded" }, { "when", { { "item", "thousandth" }, { "recorded", "liquid_ml" } } } } }) },
			{ "play", nlohmann::json::array({ { { "click", "item:thousandth" } }, { { "click", "record:thousandth:liquid_ml" } } }) } });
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

TEST_CASE("verify: the golden record: a step a line, the report's last; held to itself, a digest moved with its readings within resolution, a reading moved beyond, a step more (Stage 204)") {
	lab::VerifyOptions o;
	o.modes = { lab::VerifyMode::Strict };
	o.record = true;
	const std::vector<lab::Verified> v = verified(text("experiments.json"), o, { "dilution" });
	REQUIRE(v[0].runs.size() == 1);
	const lab::VerifyRun &run = v[0].runs[0];
	REQUIRE(run.ok);
	// a line a step (dilution's five), then the report's
	REQUIRE(run.digests.size() == 6);
	REQUIRE(run.readings.size() == 6);
	CHECK(nlohmann::json::parse(run.digests[0]).at("do") == "step 1: 5 mL of acid into 45 mL of water");
	CHECK(nlohmann::json::parse(run.digests[5]).at("do") == "the report");
	CHECK(nlohmann::json::parse(run.readings[2]).at("readings").size() > 5);
	const std::string digests = lab::golden_text(run.digests), readings = lab::golden_text(run.readings);
	std::string report;
	// the same run: the same, digest for digest
	CHECK(lab::golden_compare(run, digests, readings, report) == 0);
	// a digest the record holds otherwise, every reading the same: the outcome as it was
	std::vector<std::string> other = run.digests;
	nlohmann::json line = nlohmann::json::parse(other[3]);
	line["digest"] = std::string(64, '0');
	other[3] = line.dump();
	CHECK(lab::golden_compare(run, lab::golden_text(other), readings, report) == 3);
	CHECK_MESSAGE(report.find("every reading within its resolution") != std::string::npos, report);
	// a reading the record holds two resolutions away: moved
	std::vector<std::string> read = run.readings;
	nlohmann::json r = nlohmann::json::parse(read[3]);
	nlohmann::json &first = r.at("readings").begin().value();
	first[0] = first[0].get<double>() + 2.0 * first[1].get<double>();
	read[3] = r.dump();
	CHECK(lab::golden_compare(run, lab::golden_text(other), lab::golden_text(read), report) == 1);
	CHECK_MESSAGE(report.find("A READING MOVED BEYOND ITS RESOLUTION") != std::string::npos, report);
	// (Stage 912) the digests the run's own and the readings another build's (a merge that took a file from each side): told
	CHECK(lab::golden_compare(run, digests, lab::golden_text(read), report) == 1);
	CHECK_MESSAGE(report.find("its readings another build's") != std::string::npos, report);
	nlohmann::json within = nlohmann::json::parse(run.readings[3]);
	nlohmann::json &slight = within.at("readings").begin().value();
	slight[0] = slight[0].get<double>() + 0.5 * slight[1].get<double>();
	std::vector<std::string> near = run.readings;
	near[3] = within.dump();
	CHECK(lab::golden_compare(run, digests, lab::golden_text(near), report) == 3);
	// a record of a step more: not to be compared
	std::vector<std::string> longer = run.readings;
	longer.push_back(lab::record_line(6, "step 6: more", "{}"));
	CHECK(lab::golden_compare(run, lab::golden_text(other), lab::golden_text(longer), report) == 1);
	CHECK_MESSAGE(report.find("not to be compared") != std::string::npos, report);
	// the person's and the free runs record nothing
	o.modes = { lab::VerifyMode::Person, lab::VerifyMode::Free };
	const std::vector<lab::Verified> others = verified(text("experiments.json"), o, { "dilution" });
	REQUIRE(others[0].runs.size() == 2);
	for (const lab::VerifyRun &r2 : others[0].runs) {
		CHECK(r2.digests.empty());
	}
}

TEST_CASE("verify: a strict run in parts: each part from the point its step passed at goes on digest for digest, its lines the record's own; the last part's report and end checks the whole run's (Stage 299)") {
	for (const std::string id : { "dilution", "kc" }) {
		CAPTURE(id);
		lab::VerifyOptions o;
		o.modes = { lab::VerifyMode::Strict };
		o.record = true;
		std::vector<std::string> points; // after each step, where the play stood
		o.on_point = [&](const std::string &, int step, int lines, const std::string &point) {
			CHECK(lines == step + 1);
			CHECK(static_cast<int>(points.size()) == step);
			points.push_back(nlohmann::json{ { "step", step }, { "lines", lines }, { "point", nlohmann::json::parse(point) } }.dump());
		};
		const std::vector<lab::Verified> whole = verified(text("experiments.json"), o, { id });
		REQUIRE(whole[0].runs.size() == 1);
		const lab::VerifyRun &all = whole[0].runs[0];
		REQUIRE(all.ok);
		const int steps = static_cast<int>(points.size());
		REQUIRE(steps >= 3);
		REQUIRE(static_cast<int>(all.digests.size()) == steps + 1); // a line a step, the report's last
		const std::string digests = lab::golden_text(all.digests), readings = lab::golden_text(all.readings);
		// three parts: the first from the start, the middle from a point, the last from a point to the end
		const int a = steps / 3, b = 2 * steps / 3;
		const std::vector<std::pair<int, int>> parts = { { -1, a }, { a, b }, { b, -1 } };
		std::vector<std::string> joined;
		for (const auto &[from, last] : parts) {
			CAPTURE(from);
			lab::VerifyOptions p;
			p.modes = { lab::VerifyMode::Strict };
			p.record = true;
			p.from = from < 0 ? std::string() : points[static_cast<size_t>(from)];
			p.last_step = last;
			const std::vector<lab::Verified> v = verified(text("experiments.json"), p, { id });
			REQUIRE(v[0].runs.size() == 1);
			const lab::VerifyRun &run = v[0].runs[0];
			CHECK_MESSAGE(run.ok, run.why);
			CHECK(run.part);
			CHECK(run.first_line == from + 1);
			std::string report;
			CHECK_MESSAGE(lab::golden_compare(run, digests, readings, report) == 0, report);
			joined.insert(joined.end(), run.digests.begin(), run.digests.end());
		}
		CHECK(joined == all.digests); // the parts together: the whole run's record, line for line
		// a part from a point the record does not hold: a digest moved
		lab::VerifyOptions q;
		q.modes = { lab::VerifyMode::Strict };
		q.record = true;
		q.from = points[static_cast<size_t>(b)];
		nlohmann::json shifted = nlohmann::json::parse(q.from);
		shifted["lines"] = a + 1; // its lines read against the record's middle
		q.from = shifted.dump();
		q.last_step = steps - 2;
		const std::vector<lab::Verified> wrong = verified(text("experiments.json"), q, { id });
		std::string report;
		CHECK(lab::golden_compare(wrong[0].runs[0], digests, readings, report) != 0);
	}
}

TEST_CASE("verify: a strict run's points in a step's wait: taken where the run first stands there (a second run, the same), each part from one ending at the next goes on digest for digest, its gestures not made again (Stage 299)") {
	const std::string id = "rates";
	lab::VerifyOptions o;
	o.modes = { lab::VerifyMode::Strict };
	o.record = true;
	std::vector<lab::VerifyOptions::At> stood;
	o.on_at = [&](const std::string &, const lab::VerifyOptions::At &at) {
		if (stood.empty() || !(stood.back() == at)) {
			stood.push_back(at);
		}
	};
	const std::vector<lab::Verified> whole = verified(text("experiments.json"), o, { id });
	REQUIRE(whole[0].runs.size() == 1);
	const lab::VerifyRun &all = whole[0].runs[0];
	REQUIRE(all.ok);
	const std::string digests = lab::golden_text(all.digests), readings = lab::golden_text(all.readings);
	// two places in waits, a third and two thirds of the way through
	std::vector<size_t> mids;
	for (size_t k = 0; k < stood.size(); ++k) {
		if (stood[k].mid) {
			mids.push_back(k);
		}
	}
	REQUIRE(mids.size() > 10);
	const lab::VerifyOptions::At a = stood[mids[mids.size() / 3]], b = stood[mids[2 * mids.size() / 3]];
	REQUIRE(a.step < b.step);
	lab::VerifyOptions take;
	take.modes = { lab::VerifyMode::Strict };
	take.take_at = { a, b };
	std::vector<std::string> points;
	take.on_point = [&](const std::string &, int step, int lines, const std::string &point) {
		// (in a wait: the steps before it passed, a line each but a step passed with the one before it: rates' "Stirred up",
		// its grains held up as the oxide went in, Stage 316)
		CHECK(lines <= step);
		CHECK(lines >= step - 4);
		points.push_back(nlohmann::json{ { "lines", lines }, { "point", nlohmann::json::parse(point) } }.dump());
	};
	REQUIRE(verified(text("experiments.json"), take, { id })[0].ok);
	REQUIRE(points.size() == 2);
	CHECK(nlohmann::json::parse(points[0]).at("point").at("mid") == true);
	std::vector<std::string> joined;
	const std::vector<std::pair<std::string, lab::VerifyOptions::At>> parts = { { "", a }, { points[0], b }, { points[1], lab::VerifyOptions::At{} } };
	for (size_t k = 0; k < parts.size(); ++k) {
		const auto &[from, end] = parts[k];
		lab::VerifyOptions p;
		p.modes = { lab::VerifyMode::Strict };
		p.record = true;
		p.from = from;
		p.end_at = end;
		const std::vector<lab::Verified> v = verified(text("experiments.json"), p, { id });
		REQUIRE(v[0].runs.size() == 1);
		const lab::VerifyRun &run = v[0].runs[0];
		CHECK_MESSAGE(run.ok, run.why);
		std::string report;
		CHECK_MESSAGE(lab::golden_compare(run, digests, readings, report) == 0, report);
		joined.insert(joined.end(), run.digests.begin(), run.digests.end());
		if (k < points.size()) { // it ends where the next begins: the lab there the point's
			CHECK(!run.end_digest.empty());
			CHECK(run.end_digest == nlohmann::json::parse(points[k]).at("point").at("digest").get<std::string>());
		}
	}
	CHECK(joined == all.digests); // a step split between two parts: its line the second's
}

TEST_CASE("verify: a record's points taken in its own run (an experiment's own take_at_of, told after its place) are the second run's, point for point; another's places take none (Stage 462)") {
	const std::string id = "rates";
	// the record's run: its places told, its points taken where the experiment's own list names them
	lab::VerifyOptions o;
	o.modes = { lab::VerifyMode::Strict };
	o.record = true;
	std::vector<lab::VerifyOptions::At> stood;
	o.on_at = [&](const std::string &, const lab::VerifyOptions::At &at) {
		if (stood.empty() || !(stood.back() == at)) {
			stood.push_back(at);
		}
	};
	const std::vector<lab::Verified> whole = verified(text("experiments.json"), o, { id });
	REQUIRE(whole[0].runs.size() == 1);
	REQUIRE(whole[0].runs[0].ok);
	std::vector<size_t> mids;
	for (size_t k = 0; k < stood.size(); ++k) {
		if (stood[k].mid) {
			mids.push_back(k);
		}
	}
	REQUIRE(mids.size() > 10);
	const lab::VerifyOptions::At a = stood[mids[mids.size() / 3]], b = stood[mids[2 * mids.size() / 3]];
	std::vector<std::pair<lab::VerifyOptions::At, std::string>> first;
	stood.clear();
	o.take_at_of[id] = { a, b };
	o.take_at_of["another"] = { a }; // (another experiment's: not this one's)
	o.on_point = [&](const std::string &, int, int lines, const std::string &point) {
		REQUIRE(!stood.empty());
		first.emplace_back(stood.back(), std::to_string(lines) + " " + point);
	};
	const std::vector<lab::Verified> recorded = verified(text("experiments.json"), o, { id });
	REQUIRE(recorded[0].runs[0].ok);
	CHECK(recorded[0].runs[0].digests == whole[0].runs[0].digests); // (taking them changes nothing of the run)
	REQUIRE(first.size() == 2);
	CHECK(first[0].first == a);
	CHECK(first[1].first == b);
	// the second run's (Stage 299's way), point for point
	lab::VerifyOptions again;
	again.modes = { lab::VerifyMode::Strict };
	again.take_at = { a, b };
	std::vector<std::string> second;
	again.on_point = [&](const std::string &, int, int lines, const std::string &point) {
		second.push_back(std::to_string(lines) + " " + point);
	};
	REQUIRE(verified(text("experiments.json"), again, { id })[0].ok);
	REQUIRE(second.size() == 2);
	CHECK(first[0].second == second[0]);
	CHECK(first[1].second == second[1]);
	// an experiment's own list empty: none taken, the others' lists not read as its
	lab::VerifyOptions none;
	none.modes = { lab::VerifyMode::Strict };
	none.take_at_of["another"] = { a, b };
	int told = 0;
	none.on_at = [](const std::string &, const lab::VerifyOptions::At &) {}; // (without: on_point is told every step)
	none.on_point = [&](const std::string &, int, int, const std::string &) { ++told; };
	none.take_at_of[id] = {};
	REQUIRE(verified(text("experiments.json"), none, { id })[0].ok);
	CHECK(told == 0);
}

TEST_CASE("verify: a bench with no tutorial watched left to itself: the clock sped up by a person's gesture, then its time waited (Stage 695)") {
	const std::string tutorial = lab::Pupil::watching_tutorial("Iodine on a cold finger", 120.0);
	const nlohmann::json t = nlohmann::json::parse(tutorial);
	CHECK(t.at("title") == "Iodine on a cold finger");
	REQUIRE(t.at("steps").size() == 1);
	CHECK(t.at("steps")[0].at("title") == "Left to itself");
	std::string why;
	std::unique_ptr<lab::Pupil> p = lab::Pupil::open(text("benches/cold_finger.json"), tutorial, true, why);
	REQUIRE_MESSAGE(p != nullptr, why);
	int gestures = 0;
	REQUIRE_MESSAGE(lab::play_as_person(*p, 86400.0, why, &gestures, {}), why);
	CHECK(gestures == 1);
	CHECK(p->ui->speed() >= 60.0);
	CHECK(p->tutorial().state == lab::TutorialView::Complete);
	CHECK(p->ui->lab().ticks() >= static_cast<int64_t>(120.0 * lab::TICKS_PER_SECOND));
	CHECK(p->screen_s < 10.0); // (a person's gesture and two of the lab's minutes at 60x, not two minutes of the screen)
}
