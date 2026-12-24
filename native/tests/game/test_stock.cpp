// A supply's stock (GAME_SPEC §13.10, Stage 1206; puzzle system 6, the limited bench): the cabinet gives a supply at
// most so many times; with the limits' "supplies", exact stocks, cup counts and "no more water"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <string>

using nlohmann::json;

namespace {

// a cup of water on the bench; two cups more in the cabinet, one spare cup the bench gives none of, and water without end
json stock_bench() {
	return json::parse(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "water_cup", "at": [0, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 30, "contents": {"water": {"g": 20}}},
		{"id": "cup", "stock": 2, "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 30},
		{"id": "spare", "stock": 0, "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100},
		{"id": "jug", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 30, "contents": {"water": {"g": 40}}}]})");
}

std::unique_ptr<lab::Lab> open_bench(const json &b) {
	std::string why;
	auto made = lab::Lab::open(b.dump(), why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

void must(lab::Lab &l, const json &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command.dump(), why), command.dump() << ": " << why);
}

std::string refused(lab::Lab &l, const json &command) {
	std::string why;
	const std::string before = l.digest();
	CHECK_FALSE_MESSAGE(l.command(command.dump(), why), command.dump());
	CHECK(l.digest() == before);
	return why;
}

int left(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &s : l.view().supplies) {
		if (s.id == id) {
			return s.left;
		}
	}
	FAIL("no supply " << id);
	return -2;
}

} // namespace

TEST_CASE("stock: the cabinet gives a supply at most its stock, then none, said; a supply without one gives without end; kept by a save (Stage 1206)") {
	auto l = open_bench(stock_bench());
	CHECK(left(*l, "cup") == 2);
	CHECK(left(*l, "spare") == 0);
	CHECK(left(*l, "jug") == -1);

	must(*l, json{ { "do", "take" }, { "supply", "cup" }, { "at", { 6, 0 } } });
	CHECK(left(*l, "cup") == 1);
	must(*l, json{ { "do", "take" }, { "supply", "cup" } }); // into Storage, as ever
	CHECK(left(*l, "cup") == 0);
	const std::string why = refused(*l, json{ { "do", "take" }, { "supply", "cup" }, { "at", { 12, 0 } } });
	CHECK_MESSAGE(why.find("none of \"cup\" is left: the bench gives 2") != std::string::npos, why);
	CHECK(refused(*l, json{ { "do", "take" }, { "supply", "spare" } }).find("none of \"spare\" is left") != std::string::npos);
	for (int i = 0; i < 3; ++i) {
		must(*l, json{ { "do", "take" }, { "supply", "jug" } });
	}
	CHECK(left(*l, "jug") == -1);

	// a copy trashed does not give one back: the stock counts what the bench gave
	std::string no;
	REQUIRE(l->command(json{ { "do", "trash" }, { "item", "cup" } }.dump(), no));
	CHECK(left(*l, "cup") == 0);

	// kept by a save
	std::string w;
	auto again = lab::Lab::load(l->save(), w);
	REQUIRE_MESSAGE(again != nullptr, w);
	CHECK(left(*again, "cup") == 0);
	CHECK(left(*again, "spare") == 0);
	CHECK(left(*again, "jug") == -1);
	CHECK(refused(*again, json{ { "do", "take" }, { "supply", "cup" } }).find("none of \"cup\" is left") != std::string::npos);

	// a bench with a stock that is not a whole number of copies, or on a thing on a square, is refused
	for (const json &bad_stock : { json(-1), json(1.5), json("two") }) {
		json bad = stock_bench();
		bad["items"][1]["stock"] = bad_stock;
		CHECK_MESSAGE(lab::Lab::open(bad.dump(), w) == nullptr, bad_stock.dump());
	}
	json on_square = stock_bench();
	on_square["items"][0]["stock"] = 1;
	CHECK(lab::Lab::open(on_square.dump(), w) == nullptr);

	// "no more water": the limits' supplies give the cabinet only what is listed (Stage 214), with a stock the rest
	json limited = stock_bench();
	limited["limits"] = json{ { "supplies", json::array({ "cup" }) } };
	auto dry = open_bench(limited);
	CHECK(dry->view().supplies.size() == 1);
	CHECK(refused(*dry, json{ { "do", "take" }, { "supply", "jug" } }).find("no such supply") != std::string::npos);
}

TEST_CASE("stock: the cabinet says what is left of a stock, and none left in grey (Stage 1206)") {
	std::string why;
	lab::Pupil p;
	p.ui = lab::Ui::open(stock_bench().dump(), why);
	REQUIRE_MESSAGE(p.ui != nullptr, why);
	p.frames(2);
	CHECK(p.drawn("2 left"));
	CHECK(p.drawn("none left"));
}
