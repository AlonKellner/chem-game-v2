// A model's identity and the engine's version (GAME_SPEC §4.1 "A model", §13.7; Stage 1225,
// docs/TDD_1225_MODEL_IDENTITY.md; docs/roadmap/MODELS.md §3.2, §4-§6): the engine's MAJOR.MINOR and the rule a model's
// `engine` is read by; the check at load (the engine it declares, its data, its identity); the model named in a save,
// a journal and a level; another model warned of and opened, never refused; a replay compared under its own model alone.
#include <doctest/doctest.h>

#include "chem/version.hpp"
#include "chemdata/model.hpp"
#include "chemdata/tables.hpp"
#include "lab/journal.hpp"
#include "lab/lab.hpp"
#include "lab/level.hpp"
#include "lab/sha256.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"

#include "pupil.hpp"

#include <nlohmann/json.hpp>

#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

using pupil::Pupil;
using pupil::read;

namespace {

using json = nlohmann::json;

std::optional<std::string> data_file(const std::string &path) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/" + path, std::ios::binary);
	if (!in) {
		return std::nullopt;
	}
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

chemdata::Files data_dir() {
	return chemdata::directory(std::string(CHEM_REPO_ROOT) + "/data");
}

// the dev model's set, as the screen reads it (its identity its manifest's bytes)
std::shared_ptr<const chemdata::TableSet> dev_set() {
	static const std::shared_ptr<const chemdata::TableSet> set = [] {
		const std::string text = read("data/models/dev/model.json");
		chemdata::Model m;
		std::string why;
		REQUIRE_MESSAGE(chemdata::read_model(text, m, why), why);
		m.identity = lab::manifest_sha256(text);
		std::shared_ptr<const chemdata::TableSet> made = chemdata::load_model(data_dir(), m, why);
		REQUIRE_MESSAGE(made != nullptr, why);
		return made;
	}();
	return set;
}

// a click at a person's pace: read, reached, pressed (lab::Pupil::person)
void press(Pupil &p, const std::string &what) {
	lab::TutorialGesture g;
	g.what = what;
	p.person(g);
}

std::string swapped(std::string text, const std::string &from, const std::string &to) {
	const size_t at = text.find(from);
	REQUIRE_MESSAGE(at != std::string::npos, from);
	return text.replace(at, from.size(), to);
}

} // namespace

TEST_CASE("the engine's version: 1.0, written once (chem/version.hpp), moved only by a stage that says so; a model is read by an engine of its own MAJOR and of its own MINOR or more (Stage 1225)") {
	// (a stage that moves the engine changes these with it: MODELS.md §4, chem/version.hpp)
	CHECK(chem::ENGINE_MAJOR == 1);
	CHECK(chem::ENGINE_MINOR == 0);
	CHECK(std::string(chem::ENGINE_VERSION) == std::to_string(chem::ENGINE_MAJOR) + "." + std::to_string(chem::ENGINE_MINOR));
	std::string why;
	CHECK(chemdata::engine_reads("1.0", why));
	CHECK(!chemdata::engine_reads("1.1", why));
	CHECK_MESSAGE(why == "needs engine 1.1 or later; this is 1.0", why);
	CHECK(!chemdata::engine_reads("2.0", why));
	CHECK_MESSAGE(why == "needs engine 2.x; this is 1.0", why);
	CHECK(!chemdata::engine_reads("0.9", why));
	CHECK(!chemdata::engine_reads("1", why));
	CHECK(!chemdata::engine_reads("1.0.0", why));
	CHECK(!chemdata::engine_reads("v1.0", why));
	// both shipped models declare 1.0
	CHECK(chemdata::official_model().engine == "1.0");
	chemdata::Model dev;
	REQUIRE_MESSAGE(chemdata::read_model(read("data/models/dev/model.json"), dev, why), why);
	CHECK(dev.engine == "1.0");
	// a manifest with no engine, or none of the form, is no chem-model/1
	chemdata::Model x;
	CHECK(!chemdata::read_model(swapped(read("data/models/dev/model.json"), "\"engine\": \"1.0\",", ""), x, why));
	CHECK_MESSAGE(why.find("\"engine\" is a text") != std::string::npos, why);
	CHECK(!chemdata::read_model(swapped(read("data/models/dev/model.json"), "\"engine\": \"1.0\"", "\"engine\": \"one\""), x, why));
	CHECK_MESSAGE(why.find("MAJOR.MINOR") != std::string::npos, why);
	CHECK(!chemdata::read_model(swapped(read("data/models/dev/model.json"), "\"hash\": \"", "\"hash\": \"X"), x, why));
	CHECK_MESSAGE(why.find("64 lowercase hex digits") != std::string::npos, why);
}

TEST_CASE("a model's identity is its files' bytes: the official's the files its tables are read from, as embedded at build; the dev model's its manifest's, as it records; a known answer for each form (Stage 1225)") {
	// the forms, by known answers (Python's hashlib gives the same: docs/TDD_1225_MODEL_IDENTITY.md)
	CHECK(lab::files_sha256({ { "b.json", "{}" }, { "a.json", "[1]" } }) == "ea5bce468a35834f9e9247ce2de6570789d03663302b44dbf4a02011dc1f5d87");
	CHECK(lab::manifest_sha256("{\"hash\": \"" + std::string(64, 'f') + "\"}") == "ba228e9c122bff996f7312f2ac4d1117d179c286f0d6edf0d7c43815fe947b90");
	CHECK(lab::manifest_sha256("{\"hash\": \"" + std::string(64, '0') + "\"}") == lab::manifest_sha256("{\"hash\": \"" + std::string(64, 'a') + "\"}"));
	CHECK(lab::manifest_sha256("{\"note\": \"a \\\"hash\\\": \\\"ff\\\"\"}") != lab::manifest_sha256("{\"note\": \"a \\\"hash\\\": \\\"00\\\"\"}")); // (in a text: not its own)
	// the official model: the files load_tables reads from data/, by their bytes, are what chem_datagen embedded
	std::vector<std::pair<std::string, std::string>> read_files;
	chemdata::Files recorded = data_dir();
	const chemdata::Reader plain = recorded.read;
	recorded.read = [&](std::string_view name, std::string &text) {
		const bool there = plain(name, text);
		if (there) {
			read_files.emplace_back(std::string(name), text);
		}
		return there;
	};
	std::string why;
	REQUIRE_MESSAGE(chemdata::load_tables(recorded, why) != nullptr, why);
	CHECK(read_files.size() > 8);
	MESSAGE("the official model's files: " << read_files.size() << "; its identity " << std::string(chem::builtin_model_sha256()));
	CHECK(lab::files_sha256(read_files) == chem::builtin_model_sha256());
	CHECK(chemdata::official_name().hash == chem::builtin_model_sha256());
	CHECK(lab::model_of(lab::builtin_tables()).id == "official");
	// the dev model as shipped: the hash its manifest records is its identity (a change to it, its hash not made again,
	// is warned of as modified: make it again by lab::manifest_sha256)
	chemdata::Model dev;
	const std::string text = read("data/models/dev/model.json");
	REQUIRE_MESSAGE(chemdata::read_model(text, dev, why), why);
	CHECK_MESSAGE(dev.hash == lab::manifest_sha256(text), "data/models/dev/model.json's hash, made again: " << lab::manifest_sha256(text));
	CHECK(lab::model_of(lab::tables_of(*dev_set())).id == "dev");
	CHECK(lab::model_of(lab::tables_of(*dev_set())).hash == dev.hash);
	CHECK(lab::model_of(lab::tables_of(*dev_set())).engine == "1.0");
}

TEST_CASE("the screen's models at a person's pace: a model needing engine 2.0 listed with the reason and not chosen; one modified since it was made listed so, chosen and opened, said (Stage 1225)") {
	Pupil p("data/benches/specific_heat.json", "data/tutorials/specific_heat.json");
	json catalogue = json::parse(read("data/experiments.json"));
	catalogue["models"] = json::array({ "models/dev/model.json", "models/future/model.json" });
	const std::string dev = read("data/models/dev/model.json");
	const std::string future = swapped(swapped(swapped(dev, "\"id\": \"dev\"", "\"id\": \"future\""), "\"engine\": \"1.0\"", "\"engine\": \"2.0\""), "\"title\": \"dev\"", "\"title\": \"future\"");
	const std::string modified = swapped(dev, "\"to\": 29.04", "\"to\": 30.0"); // (its hash as it was)
	const auto reader = [&](const std::string &path) -> std::optional<std::string> {
		if (path == "models/future/model.json") {
			return future;
		}
		if (path == "models/dev/model.json") {
			return modified;
		}
		return data_file(path);
	};
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(catalogue.dump(), why, reader), why);
	press(p, "menu:experiments");
	press(p, "menu:models");
	CHECK(p.drawn("[current] official 2026.12.24.1"));
	CHECK(p.drawn("future 2026.12.24.1"));
	CHECK(p.drawn("cannot be chosen: needs engine 2.x; this is 1.0"));
	CHECK(p.drawn("official 2026.12.24.1 with aluminium's heat capacity +20 % (modified since it was made)"));
	// the one this engine does not read: pressed, not chosen, and why
	press(p, "models:future");
	CHECK(p.ui->model() == "official");
	CHECK_MESSAGE(p.ui->message().find("cannot be chosen: needs engine 2.x; this is 1.0") != std::string::npos, p.ui->message());
	// the modified one: chosen, opened on its files as they are, and said
	press(p, "models:dev");
	CHECK(p.ui->model() == "dev");
	CHECK(p.drawn("The bench opened again, fresh, on the dev model"));
	CHECK(p.drawn("It is modified since it was made."));
	const chemdata::ModelName on = lab::model_of(p.ui->lab().tables());
	CHECK(on.id == "dev");
	CHECK(on.hash == lab::manifest_sha256(modified)); // (its identity its files' as they are, not the one recorded)
	CHECK(p.ui->lab().tables().species->species(p.ui->lab().tables().species->find("aluminium")).cp == 30.0);
}

TEST_CASE("a save names the model it was made on: one on the dev model opened on the official warned and opened, on the dev model with no word; one on the official the same bytes as before, warned on the dev model (Stage 1225)") {
	const std::string bench = read("data/benches/specific_heat.json");
	std::string why;
	const std::unique_ptr<lab::Lab> on_dev = lab::Lab::open(bench, why, lab::tables_of(*dev_set()));
	REQUIRE_MESSAGE(on_dev != nullptr, why);
	REQUIRE_MESSAGE(on_dev->advance(120, why), why);
	const std::string save = on_dev->save();
	const json saved = json::parse(save);
	REQUIRE(saved.contains("model"));
	CHECK(saved["model"]["id"] == "dev");
	CHECK(saved["model"]["version"] == "2026.12.24.1");
	CHECK(saved["model"]["engine"] == "1.0");
	CHECK(saved["model"]["hash"] == lab::model_of(lab::tables_of(*dev_set())).hash);
	// on the official: warned, and opened
	std::string told;
	const std::unique_ptr<lab::Lab> on_official = lab::Lab::load(save, why, lab::builtin_tables(), &told);
	REQUIRE_MESSAGE(on_official != nullptr, why);
	CHECK_MESSAGE(told == "The save was made on dev 2026.12.24.1 (engine 1.0); it opened on official 2026.12.24.1: readings may differ.", told);
	CHECK(on_official->digest() == on_dev->digest()); // (the same conserved integers: what is derived of them is the model's)
	// on the dev model: no word
	const std::unique_ptr<lab::Lab> again = lab::Lab::load(save, why, lab::tables_of(*dev_set()), &told);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK_MESSAGE(told.empty(), told);
	CHECK(again->save() == save);
	// the screen opens it as it opens any save, the word on its message line
	const std::unique_ptr<lab::Ui> screen = lab::Ui::open(save, why);
	REQUIRE_MESSAGE(screen != nullptr, why);
	CHECK_MESSAGE(screen->message().find("The save was made on dev 2026.12.24.1") != std::string::npos, screen->message());
	// a save on the official names no model (its bytes as before this stage), and is warned of on the dev model
	const std::unique_ptr<lab::Lab> official = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(official != nullptr, why);
	CHECK(!json::parse(official->save()).contains("model"));
	REQUIRE(lab::Lab::load(official->save(), why, lab::builtin_tables(), &told) != nullptr);
	CHECK(told.empty());
	REQUIRE(lab::Lab::load(official->save(), why, lab::tables_of(*dev_set()), &told) != nullptr);
	CHECK_MESSAGE(told.find("The save was made on official 2026.12.24.1 (engine 1.0); it opened on dev 2026.12.24.1") == 0, told);
	// a model this engine does not read: its saves open on the official, warned (the model in the save, as written)
	json future = saved;
	future["model"]["id"] = "future";
	future["model"]["engine"] = "2.0";
	REQUIRE(lab::Lab::load(future.dump(), why, lab::builtin_tables(), &told) != nullptr);
	CHECK_MESSAGE(told.find("made on future 2026.12.24.1 (engine 2.0); it opened on official 2026.12.24.1 (engine 1.0)") != std::string::npos, told);
}

TEST_CASE("a journal names its model and engine: one recorded on the dev model replayed on it, every digest held; on the official warned, played to its end, not failed, though the lab ends elsewhere (Stage 1225)") {
	const std::string bench = read("data/benches/specific_heat.json");
	std::string why;
	const std::unique_ptr<lab::Lab> lab = lab::Lab::open(bench, why, lab::tables_of(*dev_set()));
	REQUIRE_MESSAGE(lab != nullptr, why);
	lab::Journal journal("test", *lab);
	journal.opened(*lab, "open");
	lab->set_journal(&journal);
	REQUIRE_MESSAGE(lab->advance(600, why), why);
	journal.checkpoint(*lab);
	REQUIRE_MESSAGE(lab->advance(600, why), why);
	journal.mark(*lab);
	lab->set_journal(nullptr);
	const std::string text = journal.text();
	const json head = json::parse(text.substr(0, text.find('\n')));
	CHECK(head["engine"] == "1.0");
	CHECK(head["model"]["id"] == "dev");
	CHECK(head["model"]["version"] == "2026.12.24.1");
	CHECK(head["model"]["hash"] == lab::model_of(lab::tables_of(*dev_set())).hash);
	// on its own model: held to every digest and save it recorded
	const std::unique_ptr<lab::Replay> own = lab::Replay::open(text, why, lab::tables_of(*dev_set()));
	REQUIRE_MESSAGE(own != nullptr, why);
	CHECK(own->compares());
	CHECK(own->warning().empty());
	CHECK_MESSAGE(own->verify(), own->difference());
	REQUIRE(own->lab() != nullptr);
	CHECK(own->lab()->digest() == lab->digest());
	// on the official: warned, played to its end, nothing compared; its lab is elsewhere (aluminium holds less heat)
	const std::unique_ptr<lab::Replay> other = lab::Replay::open(text, why);
	REQUIRE_MESSAGE(other != nullptr, why);
	CHECK(!other->compares());
	CHECK_MESSAGE(other->warning() == "Made on dev 2026.12.24.1 (engine 1.0), played on official 2026.12.24.1 (engine 1.0): readings may differ, and none is compared.", other->warning());
	CHECK_MESSAGE(other->verify(), other->difference());
	CHECK(other->at() == other->size());
	REQUIRE(other->lab() != nullptr);
	CHECK(other->lab()->digest() != lab->digest());
	// an official journal (one of an older build too: no model named) on the official: compared, as ever
	const std::unique_ptr<lab::Lab> official = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(official != nullptr, why);
	lab::Journal plain("test", *official);
	plain.opened(*official, "open");
	official->set_journal(&plain);
	REQUIRE_MESSAGE(official->advance(300, why), why);
	plain.mark(*official);
	official->set_journal(nullptr);
	std::string older = plain.text();
	json older_head = json::parse(older.substr(0, older.find('\n')));
	CHECK(older_head["model"]["id"] == "official");
	older_head.erase("model");
	older_head.erase("engine");
	older = older_head.dump() + older.substr(older.find('\n'));
	for (const std::string &t : { plain.text(), older }) {
		const std::unique_ptr<lab::Replay> r = lab::Replay::open(t, why);
		REQUIRE_MESSAGE(r != nullptr, why);
		CHECK(r->compares());
		CHECK_MESSAGE(r->verify(), r->difference());
	}
	// the official model's files changed since (any stage that changes data/ changes them): still compared, the files said,
	// so a moved digest fails and never passes uncompared
	json moved_head = json::parse(plain.text().substr(0, plain.text().find('\n')));
	moved_head["model"]["hash"] = std::string(64, '0');
	const std::string moved = moved_head.dump() + plain.text().substr(plain.text().find('\n'));
	const std::unique_ptr<lab::Replay> files = lab::Replay::open(moved, why);
	REQUIRE_MESSAGE(files != nullptr, why);
	CHECK(files->compares());
	CHECK_MESSAGE(files->warning().find("its readings are compared") != std::string::npos, files->warning());
	CHECK_MESSAGE(files->verify(), files->difference());
	// and on the dev model: warned, not compared
	const std::unique_ptr<lab::Replay> on_dev = lab::Replay::open(plain.text(), why, lab::tables_of(*dev_set()));
	REQUIRE_MESSAGE(on_dev != nullptr, why);
	CHECK(!on_dev->compares());
	CHECK_MESSAGE(on_dev->warning().find("Made on official 2026.12.24.1") == 0, on_dev->warning());
	CHECK_MESSAGE(on_dev->verify(), on_dev->difference());
}

TEST_CASE("a level names the model it was made with in its bench: none, the official's, any version; on another warned, never refused (Stage 1225)") {
	const chemdata::ModelName official = chemdata::official_name(), dev = lab::model_of(lab::tables_of(*dev_set()));
	const std::string none = read("data/benches/specific_heat.json");
	CHECK(lab::level_model_warning(none, official).empty());
	CHECK(lab::level_model_warning(none, dev) == "The level was made on official (any version); it opened on dev 2026.12.24.1: readings may differ.");
	json bench = json::parse(none);
	bench["model"] = { { "id", "dev" }, { "version", "2026.12.24.1" } };
	const std::string on_dev = bench.dump();
	CHECK(lab::level_model_warning(on_dev, dev).empty());
	CHECK(lab::level_model_warning(on_dev, official) == "The level was made on dev 2026.12.24.1; it opened on official 2026.12.24.1: readings may differ.");
	// its identity, where it records one: the files decide
	bench["model"]["hash"] = std::string(64, 'a');
	CHECK(!lab::level_model_warning(bench.dump(), dev).empty());
	// a bench naming its model opens, as any bench (chem-bench/2's "model")
	std::string why;
	CHECK_MESSAGE(lab::Lab::open(on_dev, why) != nullptr, why);
}
