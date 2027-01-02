// The tiles of Supplies say what is in them (Stage 1917, GAME_SPEC §13.1 Supplies; docs/TDD_1917_SUPPLY_NAMES.md): each its everyday
// name, whole, in two lines (a long one three) in the middle of its tile; never an id, never a word cut, nothing outside its tile.
#include "lab/a11y.hpp"
#include "lab/limits.hpp"
#include "lab/names.hpp"
#include "lab/text_spans.hpp"
#include "pupil.hpp"
#include "reference_hand.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace {

constexpr float TILE = 104.0f, PITCH = 114.0f, LEFT = 76.0f, TOP = 192.0f; // the tiles as they are laid out (GAME_SPEC §13.1)
constexpr int COLUMNS = 4, ROWS = 6;

struct Tile {
	std::vector<std::string> lines;
	std::vector<double> middles;
};

// every text that starts in Supplies' grid, by the tile it starts in; WRONG gains each that leaves its tile, or starts between two
std::map<int, Tile> tiles_read(lab::Ui &ui, std::string &wrong) {
	std::map<int, Tile> out;
	const lab::DrawList &d = ui.draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type != lab::DrawCommand::Text || c.x < LEFT - 8.0f || c.x >= LEFT + COLUMNS * PITCH || c.y < TOP || c.y >= TOP + ROWS * PITCH) {
			continue;
		}
		const std::string said = d.text.c_str() + c.first;
		lab::typeset::Run run;
		run.text = said;
		run.face = lab::typeset::Face::Bold;
		const double w = lab::typeset::width_of(run, c.h);
		const int col = static_cast<int>(std::floor((c.x - LEFT) / PITCH)), row = static_cast<int>(std::floor((c.y - TOP) / PITCH));
		const double x = LEFT + static_cast<double>(col) * PITCH, y = TOP + static_cast<double>(row) * PITCH;
		if (c.x < x || c.x + w > x + TILE || c.y - 0.75 * c.h < y || c.y + 0.25 * c.h > y + TILE) {
			wrong += "\"" + said + "\" leaves its tile; ";
		}
		Tile &t = out[row * COLUMNS + col];
		t.lines.push_back(said);
		t.middles.push_back(c.x + w / 2 - x);
	}
	return out;
}

// what every tile says, by its supply's id (a part's "drawer:<part>"), each row of the cabinet come to by its wheel
std::map<std::string, std::string> all_tiles(lab::Ui &ui, size_t things) {
	std::map<std::string, std::string> out;
	std::string wrong;
	float wx = 0, wy = 0;
	REQUIRE(ui.locate("cabinet:scroll", wx, wy));
	for (size_t turn = 0; turn <= things; ++turn) {
		const std::map<int, Tile> tiles = tiles_read(ui, wrong);
		for (const lab::a11y::Element &e : ui.elements()) {
			if (e.group != "cabinet" || (e.name.rfind("item:", 0) != 0 && e.name.rfind("drawer:", 0) != 0 && e.name != "tubing:new")) {
				continue;
			}
			const int at = static_cast<int>((e.y + e.h / 2 - TOP) / PITCH) * COLUMNS + static_cast<int>((e.x + e.w / 2 - LEFT) / PITCH);
			const auto t = tiles.find(at);
			if (t == tiles.end()) {
				wrong += e.name + " has no name; ";
				continue;
			}
			std::string said;
			for (size_t k = 0; k < t->second.lines.size(); ++k) {
				said += (k == 0 ? "" : " ") + t->second.lines[k];
				if (std::fabs(t->second.middles[k] - TILE / 2) > 1.5) {
					wrong += "\"" + t->second.lines[k] + "\" is not in the middle; ";
				}
			}
			if (t->second.lines.size() > (said.size() > 24 ? 3u : 2u)) {
				wrong += "\"" + said + "\" takes too many lines; ";
			}
			for (const std::string &line : t->second.lines) {
				wrong += line == "M" || line == "mL" ? "\"" + said + "\" parts a number from its unit; " : "";
			}
			if (said.find('_') != std::string::npos || said.back() == '.') {
				wrong += "\"" + said + "\" is an id, or cut; ";
			}
			out[e.name.rfind("item:", 0) == 0 ? e.name.substr(5) : e.name] = said;
		}
		ui.zoom(wx, wy, 0.8f); // (a row down)
		ui.frame(1.0 / 60.0);
	}
	CHECK_MESSAGE(wrong.empty(), wrong.substr(0, 1500));
	return out;
}

lab::ItemView vessel(const std::string &id, const std::string &label) {
	lab::ItemView v;
	v.id = id;
	v.kind = "vessel";
	v.label = label;
	return v;
}

} // namespace

TEST_CASE("supply names: on the lab's bench every tile says its everyday name, whole, in the middle of its tile, by a hand at a person's pace (Stage 1917)") {
	refbody::Hand h("data/benches/lab.json");
	h.press("booknote:supplies");
	h.pause(0.8);
	const std::vector<lab::ItemView> supplies = h.ui->lab().view().supplies;
	const std::map<std::string, std::string> said = all_tiles(*h.ui, supplies.size() / COLUMNS + 4);
	for (const lab::ItemView &s : supplies) {
		CHECK_MESSAGE(said.count(s.id) == 1, s.id << " was never in sight");
	}
	CHECK(said.count("drawer:timer") == 1);
	CHECK(said.count("tubing:new") == 1);
	const std::map<std::string, std::string> asked = { { "methyl_red", "methyl red" }, { "silver_nitrate", "silver nitrate" }, { "barium_chloride", "barium chloride" },
		{ "phenolphthalein", "phenolphthalein" }, { "jar", "malachite" }, { "acid", "sulfuric acid" }, { "soda", "washing soda" }, { "bicarbonate", "baking soda" },
		{ "chalk", "chalk" }, { "khp", "potassium hydrogen phthalate" }, { "hydroxide", "caustic soda, 0.1 M" }, { "hydroxide_strong", "caustic soda, 2 M" },
		{ "salt", "table salt" }, { "sodium_chloride", "table salt, 0.1 M" }, { "water_bottle", "water" }, { "wash", "wash water" }, { "flask", "flask" } };
	for (const auto &[id, name] : asked) {
		const auto it = said.find(id);
		CHECK_MESSAGE((it != said.end() && it->second == name), id << ": \"" << (it == said.end() ? "" : it->second) << "\", not \"" << name << "\"");
	}
	std::map<std::string, std::string> by_name; // no two tiles say the same
	for (const auto &[id, name] : said) {
		const auto [at, fresh] = by_name.emplace(name, id);
		CHECK_MESSAGE(fresh, id << " and " << at->second << " both say \"" << name << "\"");
	}
}

TEST_CASE("supply names: the author's cabinet, every kind and every species' jar: no tile an id, cut, or out of its place (Stage 1917)") {
	refbody::Hand h;
	h.ui->press("menu:experiments");
	h.pause(0.2);
	h.ui->press("menu:author:new");
	h.pause(0.2);
	float x = 0, y = 0;
	if (!h.ui->locate("cabinet:scroll", x, y) || x < 0.0f || x > 560.0f) {
		h.press("booknote:supplies");
		h.pause(0.8);
	}
	const std::vector<lab::ItemView> supplies = h.ui->lab().view().supplies;
	REQUIRE(supplies.size() > 200);
	const std::map<std::string, std::string> said = all_tiles(*h.ui, supplies.size() / COLUMNS + 4);
	CHECK(said.size() > 200);
	const std::map<std::string, std::string> asked = { { "beaker_250ml", "beaker 250 mL" }, { "lamp_hg", "mercury lamp" }, { "electrode_zinc", "zinc electrode" },
		{ "led", "LED" }, { "spectrophotometer", "spectrophotometer" } };
	for (const auto &[id, name] : asked) {
		const auto it = said.find(id);
		CHECK_MESSAGE((it != said.end() && it->second == name), id << ": \"" << (it == said.end() ? "" : it->second) << "\", not \"" << name << "\"");
	}
}

TEST_CASE("supply names: what may not be told is not: a vessel with no label is its id in words; a label's own words stand (Stage 1917)") {
	lab::ItemView cup = vessel("clear_cup", "");
	lab::SubstanceView salt;
	salt.species = "sodium_chloride";
	salt.formula = "NaCl";
	salt.phase = 's';
	salt.g = 2.0;
	salt.mol = 2.0 / 58.44;
	cup.contents.push_back(salt);
	const auto names = [](const std::vector<lab::ItemView> &all, bool told) { return lab::tile_names(all, [told](const lab::ItemView &) { return told; }); };
	CHECK(names({ cup }, true) == std::vector<std::string>{ "table salt" });
	CHECK(names({ cup }, false) == std::vector<std::string>{ "clear cup" });
	CHECK(names({ vessel("a", "tube A"), vessel("b", "iron(III) chloride, 0.1 M"), vessel("c", "limewater (saturated calcium hydroxide)") }, false) ==
			std::vector<std::string>{ "tube A", "iron(III) chloride", "limewater" });
	// two of one name are told apart by their labels' strengths, where they tell one
	CHECK(names({ vessel("a", "hydrochloric acid, 0.1 M"), vessel("b", "hydrochloric acid, concentrated (about 12 M)"), vessel("c", "vinegar, 5 % acetic acid") }, true) ==
			std::vector<std::string>{ "hydrochloric acid, 0.1 M", "hydrochloric acid, 12 M", "vinegar" });
}
