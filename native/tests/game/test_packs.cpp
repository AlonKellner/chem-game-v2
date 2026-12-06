// Level packs (Stage 245, GAME_SPEC §13.14; §18 D24; the roadmap's T-ED-5): a pack made of levels reads back as those
// levels, the same bytes made again; a pack that is not one is refused whole, saying why; on the screen a pack's
// levels are a group of the list, named by it, each with its identity.
#include "lab/pack.hpp"
#include "lab/zip.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <functional>
#include <string>
#include <vector>

namespace {

using nlohmann::json;

// a level of the game's catalogue as it would go into a pack: its entry, its files' texts
lab::PackLevel level_of(const json &e) {
	lab::PackLevel l;
	l.entry = e;
	const auto text = [](const json &v) { return v.is_string() ? pupil::read("data/" + v.get<std::string>()) : v.is_object() ? v.dump() : std::string(); };
	l.bench = text(e.value("bench", json()));
	l.tutorial = text(e.value("tutorial", json()));
	return l;
}

std::vector<lab::PackLevel> game_levels() {
	std::vector<lab::PackLevel> out;
	const json catalogue = json::parse(pupil::read("data/experiments.json"));
	for (const json &e : catalogue.at("experiments")) {
		if (e.contains("bench")) {
			out.push_back(level_of(e));
		}
	}
	return out;
}

// a pack's bytes with an entry's method changed: a compressed entry, as a zip tool makes one
std::string compressed(std::string bytes) {
	for (size_t at = 0; at + 4 <= bytes.size(); ++at) {
		if (bytes.compare(at, 4, std::string("PK\x01\x02", 4)) == 0) {
			bytes[at + 10] = 8; // (the central directory's: deflate)
		} else if (bytes.compare(at, 4, std::string("PK\x03\x04", 4)) == 0) {
			bytes[at + 8] = 8;
		}
	}
	return bytes;
}

} // namespace

TEST_CASE("packs: every level of the game made into one pack reads back as those levels, each entry and file as it was; made again, the same bytes (D24) (Stage 245)") {
	const std::vector<lab::PackLevel> levels = game_levels();
	REQUIRE(levels.size() > 50);
	std::string bytes, why;
	REQUIRE_MESSAGE(lab::make_pack(levels, bytes, why), why);
	lab::Pack p;
	REQUIRE_MESSAGE(lab::read_pack("all", bytes, p, why), why);
	CHECK(p.name == "all");
	const json &entries = p.catalogue.at("experiments");
	REQUIRE(entries.size() == levels.size());
	for (size_t k = 0; k < levels.size(); ++k) {
		const json &e = entries.at(k);
		const std::string id = levels[k].entry.at("id");
		CHECK(e.at("id") == id);
		CHECK(e.at("title") == levels[k].entry.at("title"));
		CHECK(e.at("bench") == id + "/bench.json");
		CHECK(p.files.at(id + "/bench.json") == levels[k].bench);
		if (levels[k].tutorial.empty()) {
			CHECK_FALSE(e.contains("tutorial"));
		} else {
			CHECK(p.files.at(e.at("tutorial").get<std::string>()) == levels[k].tutorial);
		}
		for (const char *key : { "summary", "keywords", "limits", "from" }) {
			CHECK_MESSAGE(e.value(key, json()) == levels[k].entry.value(key, json()), id << ": " << key);
		}
	}
	std::string again;
	REQUIRE(lab::make_pack(levels, again, why));
	CHECK(again == bytes);
	CHECK(lab::pack_id("all", "demo") == "all/demo");
}

TEST_CASE("packs: a pack that is not one is refused whole, saying why: compressed, a path outside it or twice, no catalogue, a file it names missing, a bad name; replays found under replays/ (D24) (Stage 245)") {
	std::vector<lab::PackLevel> levels = game_levels();
	levels.resize(2);
	levels[0].replays = { "{\"format\":\"chem-journal/1\"}\n" };
	std::string bytes, why;
	REQUIRE(lab::make_pack(levels, bytes, why));
	lab::Pack p;
	REQUIRE_MESSAGE(lab::read_pack("two", bytes, p, why), why);
	CHECK(p.replays == std::vector<std::string>{ "replays/" + levels[0].entry.at("id").get<std::string>() + "-1.jsonl" });

	const auto refused = [&](const std::string &name, const std::string &b, const std::string &said) {
		lab::Pack q;
		std::string no;
		CHECK_FALSE(lab::read_pack(name, b, q, no));
		CHECK_MESSAGE(no.find(said) != std::string::npos, no);
	};
	refused("two", compressed(bytes), "zipped stored (zip -0)");
	refused("two packs", bytes, "not a pack's name");
	refused("two", "not a zip", "two.zip");
	std::vector<lab::zip::Entry> entries;
	REQUIRE(lab::zip::read(bytes, entries, why));
	const auto with = [&](const std::function<void(std::vector<lab::zip::Entry> &)> &change) {
		std::vector<lab::zip::Entry> e = entries;
		change(e);
		return lab::zip::stored(e);
	};
	refused("two", with([](auto &e) { e.push_back(lab::zip::Entry{ "../outside.json", "{}" }); }), "not a path inside it");
	refused("two", with([](auto &e) { e.push_back(lab::zip::Entry{ "/etc/x", "{}" }); }), "not a path inside it");
	refused("two", with([](auto &e) { e.push_back(e.back()); }), "in it twice");
	refused("two", with([](auto &e) { e.erase(e.begin()); }), "no experiments.json");
	refused("two", with([](auto &e) { e.front().data = "{\"format\": \"chem-experiments/1\"}"; }), "experiments.json");
	const std::string tutorial = levels[0].entry.at("id").get<std::string>() + "/tutorial.json";
	refused("two", with([&](auto &e) { std::erase_if(e, [&](const lab::zip::Entry &x) { return x.name == tutorial; }); }), "is not in it");
	CHECK_FALSE(lab::make_pack({}, bytes, why));
	levels[1].entry["id"] = levels[0].entry.at("id");
	CHECK_FALSE(lab::make_pack(levels, bytes, why));
	CHECK(why.find("two levels") != std::string::npos);
}
