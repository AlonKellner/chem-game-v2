// The trust page (Stage 223, GAME_SPEC §13.7 How far to trust it, §18 D16; docs/TDD_223_TRUST_PAGE.md): every
// experiment's page from the data, each of its sections filled, every simplification on it that touches it and no other
#include "lab/trust.hpp"

#include "lab/play.hpp"
#include "lab/ui.hpp"

#include "../support/pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <set>
#include <string>
#include <vector>

namespace {

using nlohmann::json;
using pupil::read;

lab::trust::Data data() {
	return { read("data/simplifications.json"), read("data/sources.json"), read("data/instruments.json"), {}, {} };
}

std::vector<lab::trust::Experiment> catalogue() {
	std::vector<lab::trust::Experiment> out;
	const json c = json::parse(read("data/experiments.json"));
	for (const json &x : c.at("experiments")) {
		lab::trust::Experiment e;
		e.id = x.at("id").get<std::string>();
		e.title = x.value("title", std::string());
		e.summary = x.value("summary", std::string());
		e.scene = x.value("scene", std::string());
		if (x.contains("bench") && x.at("bench").is_string()) {
			e.bench_path = x.at("bench").get<std::string>();
			e.bench = read("data/" + e.bench_path);
		}
		if (x.contains("tutorial") && x.at("tutorial").is_string()) {
			e.tutorial_path = x.at("tutorial").get<std::string>();
			e.tutorial = read("data/" + e.tutorial_path);
		}
		out.push_back(std::move(e));
	}
	return out;
}

// a page's blocks by its sections: what stands under each heading, in order
struct Sections {
	std::vector<std::string> headings;
	std::vector<int> blocks; // how many under each
	std::set<std::string> simplified; // the first cells of the simplifications' tables
};

Sections sections_of(const lab::doc::Document &d) {
	Sections out;
	for (const lab::doc::Block &b : d.blocks) {
		if (const auto *h = std::get_if<lab::doc::Heading>(&b)) {
			out.headings.push_back(h->text);
			out.blocks.push_back(0);
			continue;
		}
		if (!out.blocks.empty()) {
			++out.blocks.back();
		}
		if (const auto *t = std::get_if<lab::doc::Table>(&b); t != nullptr && !t->header.empty() && t->header[0] == "Simplification") {
			for (const auto &row : t->rows) {
				out.simplified.insert(row[0][0].text);
			}
		}
	}
	return out;
}

} // namespace

TEST_CASE("trust: every fact a simplification names is one the game knows; GAME_SPEC §20's rows are each about a model, a picture or an instrument (Stage 223: D16)") {
	std::vector<lab::trust::Simplification> all;
	std::string why;
	REQUIRE_MESSAGE(lab::trust::read_simplifications(read("data/simplifications.json"), all, why), why);
	CHECK(all.size() >= 120);
	const std::vector<std::string> unknown = lab::trust::unknown_facts(all, lab::builtin_tables());
	CHECK_MESSAGE(unknown.empty(), unknown.front());
	std::set<std::string> ids;
	for (const lab::trust::Simplification &s : all) {
		CHECK(ids.insert(s.id).second);
	}
	// its self-test: a fact of no name, a species pattern that matches none, a kind no bench has: each found
	all[0].touches = { { "species:unobtainium", "kind:vessel" }, { "kind:teapot" }, { "wet" } };
	CHECK(lab::trust::unknown_facts(all, lab::builtin_tables()).size() == 3);
}

TEST_CASE("trust: an experiment's facts are its files': the species it holds with their ions and what its reactions make of them, its equipment, tubing, a divided vessel, a scene (Stage 223)") {
	const lab::Tables tables = lab::builtin_tables();
	lab::trust::Facts f;
	std::string why;
	REQUIRE_MESSAGE(lab::trust::facts_of(read("data/benches/beer.json"), read("data/tutorials/beer.json"), tables, f, why), why);
	CHECK(f.kinds.count("spectrophotometer") == 1);
	CHECK(f.glassware.count("cuvette") == 1);
	CHECK(f.species.count("copper_sulfate_aq") == 1);
	CHECK(f.species.count("copper_ion") == 1); // (the unit's ions)
	CHECK(f.species.count("sulfate_ion") == 1);
	CHECK(f.species.count("oxygen") == 1); // (the room's air)
	CHECK(f.reactions.count("water_vaporization") == 1);
	CHECK(f.reactions.count("malachite_decomposition") == 0);
	CHECK(f.phases.count("aqueous") == 1);
	CHECK_FALSE(f.tube);
	CHECK_FALSE(f.sides);
	CHECK(lab::trust::holds("reaction:*_crystallization", f));
	CHECK_FALSE(lab::trust::holds("species:mercury", f));
	CHECK(lab::trust::holds("all", f));
	REQUIRE(lab::trust::facts_of(read("data/benches/siphon.json"), read("data/tutorials/siphon.json"), tables, f, why));
	CHECK(f.tube); // (its tutorial lays tubing)
	REQUIRE(lab::trust::facts_of(read("data/benches/sides.json"), "", tables, f, why));
	CHECK(f.sides);
	REQUIRE(lab::trust::facts_of(read("data/benches/lab.json"), read("data/tutorials/demo.json"), tables, f, why));
	CHECK(f.reactions.count("malachite_decomposition") == 1);
	CHECK(f.species.count("carbon_dioxide") == 1); // (malachite's)
}

TEST_CASE("trust: every experiment has its page, its six sections each filled, every simplification touching it on it and no other; its self-test: a row's touch taken away takes it off the pages it was on (Stage 223: D16)") {
	const lab::trust::Data files = data();
	const lab::Tables tables = lab::builtin_tables();
	std::vector<lab::trust::Simplification> all;
	std::string why;
	REQUIRE(lab::trust::read_simplifications(files.simplifications, all, why));
	const std::vector<lab::trust::Experiment> experiments = catalogue();
	REQUIRE(experiments.size() >= 80);
	std::string mercury_on; // an experiment the mercury columns' row is on
	for (const lab::trust::Experiment &e : experiments) {
		CAPTURE(e.id);
		lab::doc::Document d;
		REQUIRE_MESSAGE(lab::trust::page(e, files, tables, d, why), why);
		const Sections s = sections_of(d);
		REQUIRE(s.headings.size() == 6);
		for (int k = 0; k < 6; ++k) {
			CHECK(s.headings[static_cast<size_t>(k)] == lab::trust::SECTIONS[k]);
			CHECK(s.blocks[static_cast<size_t>(k)] > 0);
		}
		lab::trust::Facts f;
		if (!e.bench.empty()) {
			REQUIRE(lab::trust::facts_of(e.bench, e.tutorial, tables, f, why));
		}
		f.scene = e.scene;
		for (const lab::trust::Simplification &one : all) {
			CAPTURE(one.id);
			CHECK(s.simplified.count(one.text) == (lab::trust::touches(one, f) ? 1u : 0u));
			if (one.id == "columns_mercury_column" && s.simplified.count(one.text) > 0) {
				mercury_on = e.id;
			}
		}
		for (const char *format : { "md", "html", "tex" }) {
			CHECK(!lab::doc::written(d, format).empty());
		}
	}
	// the self-test: the mercury columns' row made to touch only a scene, off the page it was on
	REQUIRE(!mercury_on.empty());
	json j = json::parse(files.simplifications);
	for (json &r : j.at("simplifications")) {
		if (r.at("id") == "columns_mercury_column") {
			r["touches"] = json::array({ "scene:prism" });
		}
	}
	lab::trust::Data changed = files;
	changed.simplifications = j.dump();
	for (const lab::trust::Experiment &e : experiments) {
		if (e.id == mercury_on) {
			lab::doc::Document d;
			REQUIRE(lab::trust::page(e, changed, tables, d, why));
			bool found = false;
			for (const lab::trust::Simplification &one : all) {
				found = found || (one.id == "columns_mercury_column" && sections_of(d).simplified.count(one.text) > 0);
			}
			CHECK_FALSE(found);
		}
	}
}

TEST_CASE("trust: a page says what it is from: Beer and Lambert's its report's whys, its spectrophotometer's stated errors, its sources with their tests, its picture's simplifications; a scene its own (Stage 223)") {
	const lab::trust::Data files = data();
	std::string why;
	int seen = 0;
	for (const lab::trust::Experiment &e : catalogue()) {
		if (e.id != "beer" && e.id != "prism") {
			continue;
		}
		lab::doc::Document d;
		REQUIRE_MESSAGE(lab::trust::page(e, files, lab::builtin_tables(), d, why), why);
		const std::string md = lab::doc::written(d, "md");
		++seen;
		if (e.id == "beer") {
			CHECK(md.find("How far to trust it: Beer and Lambert") != std::string::npos);
			CHECK(md.find("NBS measured 10.23 at 750 nm") != std::string::npos); // (its report's why)
			CHECK(md.find("spectrophotometer") != std::string::npos);
			CHECK(md.find("Grains held up in a cuvette") != std::string::npos);
			CHECK(md.find("glassware.json/kinds/cuvette") != std::string::npos);
			CHECK(md.find("yes (") != std::string::npos);
			CHECK(md.find("Every optical spectrum is calibrated") != std::string::npos);
			CHECK(md.find("hand") != std::string::npos);
			CHECK(md.find("liquids that do not mix") == std::string::npos);
		} else {
			CHECK(md.find("An optics scene alone") != std::string::npos);
			CHECK(md.find("turned back inside a prism") != std::string::npos);
			CHECK(md.find("A scene reads nothing") != std::string::npos);
		}
	}
	CHECK(seen == 2);
}

TEST_CASE("trust: the experiments' list's \"how far to trust it\": a row's page queued for the host as an export in the panel's document formats, the lab untouched (Stage 223)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	std::string missed;
	REQUIRE_MESSAGE(lab::tap(*ui, "menu:experiments", missed), missed);
	ui->frame(1.0 / 60.0);
	CHECK(ui->draw().text.find("how far to trust it") != std::string::npos);
	const std::string digest = ui->lab().digest();
	ui->set_export_formats({ "md", "csv" }); // (one document format chosen: its page in it alone)
	REQUIRE_MESSAGE(lab::tap(*ui, "trust:demo", missed), missed); // (queued at the press, as an export is)
	std::vector<lab::exports::File> files = ui->take_exports();
	REQUIRE(files.size() == 1);
	CHECK(files[0].name == "trust_demo.md");
	CHECK(files[0].text.find("# How far to trust it: Copper from malachite") == 0);
	std::optional<lab::doc::Document> page = ui->trust_page("demo", why);
	REQUIRE_MESSAGE(page.has_value(), why);
	CHECK(lab::doc::written(*page, "md") == files[0].text);
	CHECK(ui->take_exports().empty());
	CHECK(ui->lab().digest() == digest); // (a page, not a command)
	ui->set_export_formats({ "csv" }); // (no document format: HTML)
	REQUIRE_MESSAGE(lab::tap(*ui, "trust:demo", missed), missed);
	files = ui->take_exports();
	REQUIRE(files.size() == 1);
	CHECK(files[0].name == "trust_demo.html");
	CHECK_FALSE(ui->trust_page("no_such", why).has_value());
	// a catalogue given without the data beside it: no button, and the page says why not
	std::unique_ptr<lab::Ui> bare = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE(bare->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> {
		return path == "simplifications.json" ? std::nullopt : std::optional<std::string>(read("data/" + path));
	}));
	REQUIRE(lab::tap(*bare, "menu:experiments", missed));
	bare->frame(1.0 / 60.0);
	CHECK_FALSE(bare->locate("trust:demo", x, y));
	CHECK_FALSE(bare->trust_page("demo", why).has_value());
}

TEST_CASE("trust: every page says what the game's code and its data are given under, and where its sources are credited; a data file that does not say leaves it out (Stage 674: R-LIC-1)") {
	lab::trust::Data files = data();
	const lab::Tables tables = lab::builtin_tables();
	const std::vector<lab::trust::Experiment> experiments = catalogue();
	REQUIRE(!experiments.empty());
	const auto page = [&](const lab::trust::Experiment &e) {
		lab::doc::Document d;
		std::string why;
		REQUIRE_MESSAGE(lab::trust::page(e, files, tables, d, why), why);
		return lab::doc::written(d, "md");
	};
	for (const lab::trust::Experiment &e : experiments) {
		CAPTURE(e.id);
		const std::string said = page(e);
		CHECK(said.find("MIT licence") != std::string::npos);
		CHECK(said.find("CC BY 4.0") != std::string::npos);
		CHECK(said.find("CREDITS.md") != std::string::npos);
	}
	json j = json::parse(files.sources);
	j.erase("given");
	files.sources = j.dump();
	CHECK(page(experiments.front()).find("MIT licence") == std::string::npos);
}
