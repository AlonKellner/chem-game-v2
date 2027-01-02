// A supply's stock (GAME_SPEC §13.10, Stage 1206; puzzle system 6, the limited bench): the cabinet gives a supply at
// most so many times; with the limits' "supplies", exact stocks, cup counts and "no more water"
#include "lab/look_b.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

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

// the labels drawn now with the cabinet open (the hand at its booknote, as a person's), each with its colour: what is seen,
// not what the frame's text holds (a shut panel's strings are not drawn)
std::vector<std::pair<std::string, uint32_t>> shown(lab::Pupil &p) {
	float x = 0, y = 0;
	REQUIRE(reach::locate(*p.ui, "supply:cup", x, y));
	p.frames(5);
	const lab::DrawList &d = p.ui->draw();
	std::vector<std::pair<std::string, uint32_t>> out;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text) {
			out.emplace_back(std::string(d.text.c_str() + c.first), c.color);
		}
	}
	return out;
}

int seen(const std::vector<std::pair<std::string, uint32_t>> &labels, const std::string &text, uint32_t colour = 0) {
	int n = 0;
	for (const auto &[t, c] : labels) {
		n += t == text && (colour == 0 || c == colour) ? 1 : 0;
	}
	return n;
}

constexpr uint32_t GREY = lab::look_b::INK_QUIET; // the quiet text (Stage 1878: look B's, on a white panel)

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

// (the inbox's 1137: what a person does at the cabinet, played at a person's pace, frame by frame through Ui::locate)
TEST_CASE("stock: at a person's pace, the pointer takes the stock-2 cup twice onto the bench, the third press is refused with its reason and nothing in hand; 2 left, 1 left, none left in grey (Stage 1206)") {
	std::string why;
	lab::Pupil p;
	p.ui = lab::Ui::open(stock_bench().dump(), why);
	REQUIRE_MESSAGE(p.ui != nullptr, why);
	p.frames(2);
	{
		const auto labels = shown(p);
		CHECK(seen(labels, "2 left") == 1);
		CHECK(seen(labels, "none left", GREY) == 1); // the spare, given none
	}
	const int cols[] = { 10, 16 };
	for (int k = 0; k < 2; ++k) {
		// the hand to the cabinet through its booknote, the cup taken and carried onto a square (as a person's, Stage 679)
		lab::TutorialGesture take;
		take.drag = true; // pressed in the cabinet, its copy carried onto a square
		take.what = "supply:cup"; // (the first copy bears the supply's id: item:cup is it, on the bench)
		take.to = "square:" + std::to_string(cols[k]) + ",10";
		REQUIRE_MESSAGE(p.person(take, why), take.to << ": " << why);
		p.frames(90); // it lands (Stage 547)
		CHECK_FALSE(p.ui->hand_busy());
		p.frames(30);
		CHECK(left(p.ui->lab(), "cup") == 1 - k);
		const auto labels = shown(p);
		CHECK(seen(labels, "2 left") == 0);
		CHECK(seen(labels, "1 left") == (k == 0 ? 1 : 0));
		CHECK(seen(labels, "none left", GREY) == (k == 0 ? 1 : 2));
	}
	int on_bench = 0;
	for (const lab::ItemView &v : p.ui->lab().view().items) {
		on_bench += v.place == "bench" && v.id.rfind("cup", 0) == 0 ? 1 : 0;
	}
	CHECK(on_bench == 2);
	// the third press: refused, said, nothing in hand, the lab as it was
	const size_t items_before = p.ui->lab().view().items.size();
	lab::TutorialGesture third;
	third.what = "supply:cup";
	p.person(third, why); // pressed in the cabinet: refused, said (the gesture may say so too)
	p.frames(10);
	CHECK_FALSE(p.ui->hand_busy());
	CHECK_MESSAGE(p.ui->message().find("none of \"cup\" is left: the bench gives 2") != std::string::npos, p.ui->message());
	CHECK(p.drawn("none of \"cup\" is left"));
	CHECK(p.ui->lab().view().items.size() == items_before); // nothing taken (the clock ran on: the digest moves)
	CHECK(left(p.ui->lab(), "cup") == 0);
}
