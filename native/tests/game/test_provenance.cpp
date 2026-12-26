// Where each value of the data comes from (GAME_SPEC §4.1 "Where a value comes from"; Stage 510,
// docs/TDD_510_PROVENANCE.md): every value has one entry, read in play by its path; and what the trust page and a
// supply's readout say of it.
#include "chemdata/provenance.hpp"
#include "lab/lab.hpp"
#include "lab/play.hpp"
#include "lab/provenance.hpp"
#include "lab/tables.hpp"
#include "lab/trust.hpp"
#include "lab/ui.hpp"

#include "../support/pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

using nlohmann::json;
using pupil::read;

std::shared_ptr<const chemdata::Sources> data_sources() {
	std::string why;
	std::shared_ptr<const chemdata::Sources> s = chemdata::read_sources(read("data/sources.json"), chemdata::OFFICIAL, why);
	REQUIRE_MESSAGE(s != nullptr, why);
	return s;
}

} // namespace

TEST_CASE("provenance: a path finds its entry by the pattern's rules: a name, a {list}, '*' one key, '**' anything below, an array's objects by their id (Stage 510)") {
	const char *text = R"j({"format": "chem-sources/1",
		"licences": {"facts": {"status": "open", "terms": "cited"}, "shut": {"status": "restricted", "terms": "all rights reserved"}},
		"methods": {"stand_in": "the nearest one's"},
		"entries": [
			{"data": ["a.json/list/{x,y}/cp"], "measured": "read", "licence": "facts", "doc": ["d"], "tests": ["t"]},
			{"data": ["a.json/list/x/one/*", "a.json/list/x/all/**"], "estimated": "from y", "method": "stand_in", "error": "a tenth", "licence": "facts"},
			{"data": ["b.csv"], "calibrated": "fitted", "licence": "shut", "kept": "till decided"},
			{"data": ["a.json/list/y/#/n"], "design": "chosen"}]})j";
	std::string why;
	const auto s = chemdata::read_sources(text, "mine", why);
	REQUIRE_MESSAGE(s != nullptr, why);
	const auto at = [&](const char *path) {
		const chemdata::SourceEntry *e = s->of(path);
		return e == nullptr ? -1 : static_cast<int>(e - s->entries().data());
	};
	CHECK(at("a.json/list/x/cp") == 0);
	CHECK(at("a.json/list/y/cp") == 0);
	CHECK(at("a.json/list/z/cp") == -1);
	CHECK(at("a.json/list/x/cp/deeper") == -1);
	CHECK(at("a.json/list/x/one/k") == 1);
	CHECK(at("a.json/list/x/one") == -1);
	CHECK(at("a.json/list/x/one/k/deeper") == -1);
	CHECK(at("a.json/list/x/all/k/deeper") == 1);
	CHECK(at("a.json/list/x/all") == -1);
	CHECK(at("b.csv") == 2);
	CHECK(at("a.json/list/y/#/n") == 3);
	const chemdata::SourceEntry &estimate = s->entries()[1];
	CHECK(estimate.kind == chemdata::ValueClass::Estimated);
	CHECK(estimate.error == "a tenth");
	CHECK(s->method(estimate.method) == "the nearest one's");
	CHECK(estimate.pack == "mine");
	REQUIRE(s->licence("shut") != nullptr);
	CHECK(s->licence("shut")->status == "restricted");
	CHECK(s->entries()[2].kept == "till decided");
	CHECK(s->licence("none") == nullptr);
	// what is at or under a path
	CHECK(s->under("a.json/list/x").size() == 2);
	CHECK(s->under("a.json/list/x/all/k/deeper").size() == 1);
	CHECK(s->under("a.json").size() == 3);
	CHECK(s->under("c.json").empty());
	// a file's values: its numbers and decimal strings, each object of an array by its id
	std::vector<std::string> values;
	REQUIRE(chemdata::values_of("a.json", R"j({"list": [{"id": "x", "cp": 1.5, "on": true, "n": "-2.5e3", "word": "1.5 g"}, [3, 4]], "name": "7a"})j", values, why));
	CHECK(values == std::vector<std::string>{ "a.json/list/#/#", "a.json/list/x/cp", "a.json/list/x/n" });
	REQUIRE(chemdata::values_of("optics/b.csv", "1,2", values, why));
	CHECK(values == std::vector<std::string>{ "optics/b.csv" });
	CHECK(!chemdata::values_of("a.json", "{", values, why));
	// refused: another format, and an entry of no class
	CHECK(chemdata::read_sources("{}", "mine", why) == nullptr);
	CHECK(chemdata::read_sources(R"j({"format": "chem-sources/1", "entries": [{"data": ["a"], "guessed": "?"}]})j", "mine", why) == nullptr);
	CHECK(why.find("entry 0 is of no class") != std::string::npos);
}

TEST_CASE("provenance: every number of the data has its entry in play, with the terms it is used under, an estimate with its method and the error expected (Stage 510)") {
	const auto s = data_sources();
	int values = 0, estimated = 0;
	const std::filesystem::path root = std::string(CHEM_REPO_ROOT) + "/data";
	// (Stage 1207) a model's folder, data/models/<id>/, is held to the sources.json beside it, its paths its folder's
	// (tools/check_sources.py's models()): each of its numbers still to an entry
	std::map<std::string, std::shared_ptr<const chemdata::Sources>> models;
	const auto registry = [&](const std::string &name, std::string &local) -> std::shared_ptr<const chemdata::Sources> {
		local = name;
		if (!name.starts_with("models/")) {
			return s;
		}
		const size_t slash = name.find('/', 7);
		REQUIRE(slash != std::string::npos);
		const std::string id = name.substr(7, slash - 7);
		local = name.substr(slash + 1);
		auto &held = models[id];
		if (held == nullptr) {
			std::string why;
			held = chemdata::read_sources(read("data/models/" + id + "/sources.json"), id, why);
			REQUIRE_MESSAGE(held != nullptr, "data/models/" << id << "/sources.json: " << why);
		}
		return held;
	};
	for (const auto &f : std::filesystem::recursive_directory_iterator(root)) {
		const std::string name = std::filesystem::relative(f.path(), root).generic_string();
		if (!f.is_regular_file() || name == "sources.json" || name.ends_with("/sources.json") || !(name.ends_with(".json") || name.ends_with(".csv"))) {
			continue;
		}
		std::string local;
		const std::shared_ptr<const chemdata::Sources> held_by = registry(name, local);
		std::vector<std::string> held;
		std::string why;
		REQUIRE_MESSAGE(chemdata::values_of(local, read("data/" + name), held, why), why);
		for (const std::string &path : held) {
			++values;
			const chemdata::SourceEntry *e = held_by->of(path);
			if (e == nullptr) {
				FAIL_CHECK("no entry says where " << path << " comes from");
				continue;
			}
			estimated += e->kind == chemdata::ValueClass::Estimated;
		}
	}
	CHECK(values > 8000);
	CHECK(estimated > 0);
	for (const chemdata::SourceEntry &e : s->entries()) {
		INFO(e.data.front());
		CHECK((e.kind == chemdata::ValueClass::Design || s->licence(e.licence) != nullptr));
		if (e.kind == chemdata::ValueClass::Estimated) {
			CHECK(!s->method(e.method).empty());
			CHECK(!e.error.empty());
		}
		if (const chemdata::Licence *l = s->licence(e.licence); l != nullptr && l->status == "restricted") {
			CHECK(!e.kept.empty());
		}
	}
}

TEST_CASE("provenance: an estimate's source, its method and its error are on an experiment's trust page, and a bench many experiments share an entry with is on its own page alone (Stage 510)") {
	lab::trust::Data files{ read("data/simplifications.json"), read("data/sources.json"), read("data/instruments.json"), {}, {} };
	const auto page = [&](const char *id) {
		const json catalogue = json::parse(read("data/experiments.json"));
		for (const json &x : catalogue.at("experiments")) {
			if (x.at("id") != id) {
				continue;
			}
			lab::trust::Experiment e;
			e.id = id;
			e.bench_path = x.at("bench").get<std::string>();
			e.bench = read("data/" + e.bench_path);
			e.tutorial_path = x.value("tutorial", std::string());
			e.tutorial = e.tutorial_path.empty() ? std::string() : read("data/" + e.tutorial_path);
			lab::doc::Document d;
			std::string why;
			REQUIRE_MESSAGE(lab::trust::page(e, files, lab::builtin_tables(), d, why), why);
			return lab::doc::written(d, "md");
		}
		FAIL("no experiment " << id);
		return std::string();
	};
	// hydrogen peroxide's heat capacity in water: none is measured, the liquid's stands in
	const std::string peroxide = page("peroxide");
	CHECK(peroxide.find("estimated") != std::string::npos);
	CHECK(peroxide.find("Method: the value of the nearest substance that has one") != std::string::npos);
	CHECK(peroxide.find("Error expected: under one per cent") != std::string::npos);
	// its own bench, of the list it stands in, and no other of the list
	CHECK(peroxide.find("benches/peroxide.json") != std::string::npos);
	CHECK(peroxide.find("vacuum.json") == std::string::npos);
	// what every experiment reads, by file, says where a source's terms are restricted: with every licence open none is, and
	// with sodium's and its fellows' lines under such terms one is (Stage 674: whatever the data's own terms are today)
	json shut = json::parse(files.sources);
	for (auto &[name, licence] : shut.at("licences").items()) {
		licence["status"] = "open";
	}
	files.sources = shut.dump();
	CHECK(page("flames").find("under restricted terms") == std::string::npos);
	shut.at("licences")["shut"] = { { "status", "restricted" }, { "terms", "all rights reserved" } };
	for (json &e : shut.at("entries")) {
		if (e.at("data").front() == "flame.json/lines/{Na,K,Li,Ca}/#/#") {
			e["licence"] = "shut";
			e["kept"] = "a test's";
		}
	}
	files.sources = shut.dump();
	CHECK(page("flames").find("1 under restricted terms") != std::string::npos);
}

TEST_CASE("provenance: a supply's readout says where the numbers of what it holds come from, under what it is; with no sources it says nothing of them (Stage 510)") {
	const auto s = data_sources();
	const std::vector<std::string> malachite = lab::provenance::lines_of(*s, "malachite");
	REQUIRE(!malachite.empty());
	CHECK(malachite.front().starts_with("measured: "));
	bool conduction = false;
	for (const std::string &line : malachite) {
		conduction = conduction || (line.starts_with("estimated: ") && line.find("heat conduction") != std::string::npos);
	}
	CHECK(conduction); // (calcite's stands in)
	CHECK(lab::provenance::lines_of(*s, "unobtainium").empty());

	for (const bool with_sources : { true, false }) {
		std::string why;
		auto ui = lab::Ui::open(read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [&](const std::string &path) -> std::optional<std::string> {
			if (path == "sources.json" && !with_sources) {
				return std::nullopt;
			}
			return read("data/" + path);
		}),
				why);
		ui->frame(1.0 / 60.0);
		REQUIRE(lab::scroll_to(*ui, "item:bicarbonate"));
		float x = 0, y = 0;
		REQUIRE(reach::locate(*ui, "item:bicarbonate", x, y));
		ui->pointer(x, y, true, lab::Ui::ModRight);
		ui->pointer(x, y, false, lab::Ui::ModRight);
		ui->frame(1.0 / 60.0);
		float nx = 0, ny = 0; // (Stage 679) what it is, in the details: their booknote hovered, as a hand opens them
		REQUIRE(ui->locate("booknote:details", nx, ny));
		ui->pointer(nx, ny, false);
		for (int k = 0; k < 12; ++k) { // (Stage 1326: rested on, as a hand rests, it opens)
			ui->frame(1.0 / 60.0);
		}
		const lab::DrawList &list = ui->draw();
		std::string seen;
		for (const lab::DrawCommand &c : list.commands) {
			if (c.type == lab::DrawCommand::Text) {
				seen += std::string(&list.text[static_cast<size_t>(c.first)]) + "\n";
			}
		}
		CHECK(seen.find("A beaker is an open glass cup") != std::string::npos);
		CHECK((seen.find("where its numbers come from") != std::string::npos) == with_sources);
		CHECK((seen.find("measured: heat of formation") != std::string::npos) == with_sources);
	}
}
