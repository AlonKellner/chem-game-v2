// The cabinet's tabs and its parts (GAME_SPEC §13.1 Supplies, Stage 241): the parts' drawer merged into the supplies,
// as boxes after them; tabs over the boxes, each a theme's (lab/themes.hpp), the search within the tab; the drawer's
// corner given to Storage.
#include "lab/about.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/palette.hpp"
#include "lab/play.hpp"
#include "lab/tables.hpp"
#include "lab/themes.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <nlohmann/json.hpp>

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

std::unique_ptr<lab::Ui> screen(const std::string &bench = read("data/benches/lab.json")) {
	std::string why;
	auto ui = lab::Ui::open(bench, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	ui->frame(1.0 / 60.0);
	float x = 0, y = 0; // (Stage 679) Supplies pinned open, as this test reads the cabinet throughout
	REQUIRE(reach::locate(*ui, "booknote:supplies", x, y));
	ui->pointer(x, y, false);
	ui->pointer(x, y, true);
	ui->pointer(x, y, false);
	return ui;
}

bool shown(const lab::Ui &ui, const std::string &what) {
	float x = 0, y = 0;
	return ui.locate(what, x, y);
}

void click(lab::Ui &ui, const std::string &what) {
	float x = 0, y = 0;
	REQUIRE_MESSAGE(reach::locate(ui, what, x, y), "not on the screen: " << what);
	ui.pointer(x, y, false);
	ui.pointer(x, y, true);
	ui.pointer(x, y, false);
}

// the supplies the cabinet holds in its tab, by id: each one in sight as the wheel turns it from its first row to its last
std::set<std::string> in_cabinet(lab::Ui &ui) {
	float wx = 0, wy = 0;
	REQUIRE(reach::locate(ui, "cabinet:scroll", wx, wy));
	const std::vector<lab::ItemView> supplies = ui.lab().view().supplies;
	for (size_t k = 0; k < supplies.size(); ++k) {
		ui.zoom(wx, wy, 1.25f); // (up to its first row)
	}
	std::set<std::string> out;
	for (size_t k = 0; k <= supplies.size(); ++k) {
		for (const lab::ItemView &s : supplies) {
			if (shown(ui, "item:" + s.id)) {
				out.insert(s.id);
			}
		}
		ui.zoom(wx, wy, 0.8f);
	}
	for (size_t k = 0; k < supplies.size(); ++k) {
		ui.zoom(wx, wy, 1.25f);
	}
	return out;
}

// the themes of a supply of the bench, by id
unsigned themes_of(lab::Ui &ui, const std::string &id) {
	for (const lab::ItemView &s : ui.lab().view().supplies) {
		if (s.id == id) {
			return lab::themes::of(s);
		}
	}
	FAIL("no supply " << id);
	return 0;
}

// every kind the palette offers, and every species' jar, as supplies of one bench (the author's cabinet)
std::vector<lab::ItemView> palette_supplies() {
	std::vector<std::string> added;
	const nlohmann::json bench = lab::with_palette(lab::empty_bench(), lab::palette(lab::builtin_table()), added);
	std::string why;
	auto l = lab::Lab::open(bench.dump(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l->view().supplies;
}

const char *const ALONE = R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "flask", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "conical_flask", "wall_g": 100}]})";

} // namespace

TEST_CASE("themes: every supply the palette offers is of a theme besides all; acids and bases by their solution's pH, water neither, an empty vessel glass (Stage 241)") {
	const std::vector<lab::ItemView> supplies = palette_supplies();
	REQUIRE(supplies.size() > 40);
	std::map<int, int> counted;
	for (const lab::ItemView &s : supplies) {
		const unsigned t = lab::themes::of(s);
		CHECK_MESSAGE((t & ~1u) != 0, s.id << " (" << s.kind << ") is of no theme but all");
		CHECK(lab::themes::in(t, lab::themes::All));
		for (int k = 0; k < lab::themes::COUNT; ++k) {
			counted[k] += lab::themes::in(t, k) ? 1 : 0;
		}
		// an acid or a base is a material, and never both
		if (lab::themes::in(t, lab::themes::Acids) || lab::themes::in(t, lab::themes::Bases)) {
			CHECK(lab::themes::in(t, lab::themes::Materials));
			CHECK_FALSE((lab::themes::in(t, lab::themes::Acids) && lab::themes::in(t, lab::themes::Bases)));
			// (Stage 246: a dry one's, of 1 g in 100 g of water; or past the pH's range, by its free ions)
			if (const std::optional<double> ph = s.ph ? s.ph : s.ph_in_water; ph) {
				CHECK((*ph <= lab::themes::ACID_PH || *ph >= lab::themes::BASE_PH));
			}
		}
		// glass and materials split the vessels: holding something or not
		if (s.kind == "vessel") {
			CHECK(lab::themes::in(t, lab::themes::Glass) != lab::themes::in(t, lab::themes::Materials));
		}
	}
	for (int k = 1; k < lab::themes::COUNT; ++k) {
		if (k != lab::themes::Parts) { // (the palette holds no signal part: they are the cabinet's own)
			CHECK_MESSAGE(counted[k] > 0, "nothing in " << lab::themes::KEYS[k]);
		}
	}
	for (const lab::ItemView &s : supplies) {
		MESSAGE(s.id << " pH " << (s.ph ? *s.ph : -1.0) << " in water " << (s.ph_in_water ? *s.ph_in_water : -1.0));
	}
}

TEST_CASE("themes: the parts and the glass tubing are the parts' theme; a stopper is glass; a lamp an instrument, a burner heat (Stage 241)") {
	using namespace lab::themes;
	for (const char *part : { "timer", "monitor", "alarm", "notice", "writer", "controller", "circuit" }) {
		CHECK(in(of_kind(part), Parts));
		CHECK_FALSE(in(of_kind(part), Glass));
	}
	CHECK(in(of_kind("tubing"), Parts));
	CHECK(in(of_kind("tubing"), Glass));
	CHECK(in(of_kind("stopper"), Glass));
	CHECK(in(of_kind("burner"), Heat));
	lab::ItemView lamp;
	lamp.kind = "burner";
	lamp.lamp = "H";
	CHECK(in(of(lamp), Instruments));
	CHECK_FALSE(in(of(lamp), Heat));
	for (int k = 0; k < COUNT; ++k) {
		CHECK(find(KEYS[k]) == k);
	}
	CHECK(find("drawer") == -1);
}

TEST_CASE("cabinet: a tab shows its theme's supplies alone, the search within it; the parts are boxes after the supplies; a tab with nothing is not shown (Stage 241)") {
	auto ui = screen();
	CHECK(shown(*ui, "tab:all"));
	CHECK(shown(*ui, "tab:parts"));
	const std::set<std::string> all = in_cabinet(*ui);
	REQUIRE(all.size() > 20);
	// the parts' tab: every part and the glass tubing, and no supply
	click(*ui, "tab:parts");
	CHECK(in_cabinet(*ui).empty());
	for (const char *part : { "drawer:timer", "drawer:monitor", "drawer:alarm", "drawer:notice", "drawer:writer", "drawer:controller", "tubing:new" }) {
		CHECK_MESSAGE(shown(*ui, part), part);
	}
	// each other tab: a part of all of them, of its theme, and no part
	size_t heat = 0;
	for (const char *tab : { "glass", "materials", "acids", "bases", "heat", "instruments" }) {
		if (!shown(*ui, std::string("tab:") + tab)) {
			continue;
		}
		click(*ui, std::string("tab:") + tab);
		const std::set<std::string> now = in_cabinet(*ui);
		CHECK_MESSAGE(!now.empty(), tab);
		CHECK(now.size() < all.size());
		for (const std::string &id : now) {
			CHECK_MESSAGE(lab::themes::in(themes_of(*ui, id), lab::themes::find(tab)), id << " in " << tab);
		}
		CHECK(shown(*ui, "tubing:new") == (std::string(tab) == "glass"));
		CHECK_FALSE(shown(*ui, "drawer:timer"));
		heat = std::string(tab) == "heat" ? now.size() : heat;
	}
	CHECK(heat > 0);
	// the search, within the tab: "burner" among the heat's
	click(*ui, "tab:heat");
	click(*ui, "search:supplies");
	for (const char c : std::string("burner")) {
		ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
	}
	ui->key(lab::Ui::KeyEnter);
	const std::set<std::string> burners = in_cabinet(*ui);
	CHECK(!burners.empty());
	CHECK(burners.size() <= heat);
	// and a part found by the search, in all
	click(*ui, "tab:all");
	click(*ui, "search:supplies");
	for (int k = 0; k < 6; ++k) {
		ui->key(lab::Ui::KeyBackspace);
	}
	for (const char c : std::string("alarm")) {
		ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
	}
	ui->key(lab::Ui::KeyEnter);
	CHECK(shown(*ui, "drawer:alarm"));
	CHECK_FALSE(shown(*ui, "drawer:timer"));
	// a bench with a flask alone: no acids, no heat; its tabs not shown, and not chosen
	auto alone = screen(ALONE);
	CHECK(shown(*alone, "tab:glass"));
	CHECK_FALSE(shown(*alone, "tab:acids"));
	CHECK_FALSE(shown(*alone, "tab:heat"));
	CHECK(shown(*alone, "drawer:timer")); // (few supplies: the parts in sight in all)
}

TEST_CASE("cabinet: a part pressed in its box is made where it is put down; the tubing's box lays tubing; the drawer is gone, Storage across its corner (Stage 241)") {
	auto ui = screen();
	click(*ui, "pause");
	const auto parts = [&] {
		int n = 0;
		for (const lab::ItemView &v : ui->lab().view().items) {
			n += v.kind == "timer" ? 1 : 0;
		}
		return n;
	};
	click(*ui, "tab:parts");
	float dx = 0, dy = 0, sx = 0, sy = 0;
	REQUIRE(reach::locate(*ui, "drawer:timer", dx, dy));
	CHECK(dx < 240.0f); // (in the cabinet)
	REQUIRE(reach::locate(*ui, "square:16,17", sx, sy));
	ui->pointer(dx, dy, true);
	ui->pointer(dx, dy, false);
	CHECK(parts() == 0);
	ui->pointer(sx, sy, false);
	ui->pointer(sx, sy, true);
	ui->pointer(sx, sy, false);
	CHECK(parts() == 1);
	ui->key(lab::Ui::KeyEscape);
	// the tubing's box: pressed, a tubing is being laid (its bore shown in its box); pressed again, the wide bore
	click(*ui, "tubing:new");
	CHECK(ui->draw().text.find("mm") != std::string::npos);
	ui->key(lab::Ui::KeyEscape);
	// the drawer's words are nowhere; Storage reaches across the bench's width
	const lab::DrawList &d = ui->draw();
	CHECK(d.text.find("parts: press one") == std::string::npos);
	float ox = 0, oy = 0;
	click(*ui, "booknote:supplies"); // (Stage 679: Supplies let go; Storage open, over its booknote)
	REQUIRE(reach::locate(*ui, "booknote:storage", ox, oy));
	ui->pointer(ox, oy, false);
	REQUIRE(reach::locate(*ui, "outbox", ox, oy));
	REQUIRE(reach::locate(*ui, "search:storage", sx, sy));
	CHECK(sx > 124.0f + 0.75f * 1120.0f); // (at its right end: Storage is the bench's width)
}

TEST_CASE("cabinet: the tab is kept in the screen's work, and left out of it at all; a play presses the tab that holds what it takes (Stage 241)") {
	auto ui = screen();
	CHECK(ui->screen_work().find("cabinet_tab") == std::string::npos);
	click(*ui, "tab:instruments");
	const std::string work = ui->screen_work();
	CHECK(work.find("\"cabinet_tab\":\"instruments\"") != std::string::npos);
	auto again = screen();
	std::string why;
	REQUIRE_MESSAGE(again->set_screen_work(work, why), why);
	CHECK(in_cabinet(*again) == in_cabinet(*ui));
	CHECK_FALSE(shown(*again, "drawer:timer"));
	// a play's drag from a part's box in another tab: the parts' tab pressed, then the part taken
	std::string missed;
	CHECK(lab::drag(*again, "drawer:timer", "square:16,17", missed));
	CHECK(missed.empty());
	int timers = 0;
	for (const lab::ItemView &v : again->lab().view().items) {
		timers += v.kind == "timer" ? 1 : 0;
	}
	CHECK(timers == 1);
	// and a supply's, from the parts' tab: all pressed, and the supply taken
	again->key(lab::Ui::KeyEscape);
	CHECK(shown(*again, "tab:parts"));
	REQUIRE(lab::scroll_to(*again, "item:flask"));
	CHECK(shown(*again, "item:flask"));
}

TEST_CASE("themes: the free lab's jars: its acids' and bases' solutions in their tabs, a salt's solution and a dry powder in neither (Stage 241)") {
	auto ui = screen();
	// (a strong acid past the pH's range, 16 mol/kg: by its free ions; a metal's salt whose ion takes water's hydroxide,
	// as acid as its solution is)
	for (const char *acid : { "hydrochloric", "hydrochloric_strong", "acid", "vinegar", "copper_sulfate", "iron_iii_chloride" }) {
		CHECK_MESSAGE(lab::themes::in(themes_of(*ui, acid), lab::themes::Acids), std::string(acid));
		CHECK_FALSE(lab::themes::in(themes_of(*ui, acid), lab::themes::Bases));
	}
	for (const char *base : { "hydroxide", "hydroxide_strong", "ammonia", "ammonia_strong", "limewater" }) {
		CHECK_MESSAGE(lab::themes::in(themes_of(*ui, base), lab::themes::Bases), std::string(base));
		CHECK_FALSE(lab::themes::in(themes_of(*ui, base), lab::themes::Acids));
	}
	for (const char *neither : { "sodium_chloride", "magnesium_sulfate", "salt" }) {
		INFO(std::string(neither));
		CHECK(lab::themes::in(themes_of(*ui, neither), lab::themes::Materials));
		CHECK_FALSE(lab::themes::in(themes_of(*ui, neither), lab::themes::Acids));
		CHECK_FALSE(lab::themes::in(themes_of(*ui, neither), lab::themes::Bases));
	}
	CHECK(lab::themes::in(themes_of(*ui, "beaker"), lab::themes::Glass));
	CHECK(lab::themes::in(themes_of(*ui, "stopper"), lab::themes::Glass));
	CHECK(lab::themes::in(themes_of(*ui, "burner"), lab::themes::Heat));
	CHECK(lab::themes::in(themes_of(*ui, "scale"), lab::themes::Instruments));
	CHECK(lab::themes::in(themes_of(*ui, "camera"), lab::themes::Instruments));
}

TEST_CASE("cabinet: played at a person's pace (data/plays/cabinet.json): the parts' tab and a timer from it, the acids' and a jar from it, the materials' searched, all again (Stage 241)") {
	auto ui = screen();
	std::string why;
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cabinet.json"), play, why), why);
	std::map<std::string, std::map<std::string, bool>> seen; // at each mark's last frame: what is on the screen
	const std::vector<std::string> names = { "drawer:timer", "tubing:new", "item:hydrochloric", "item:hydroxide", "item:salt", "item:beaker", "item:burner" };
	int timers = 0, acids_out = 0;
	for (int i = 0; i < 4000 && play.next(*ui); ++i) {
		ui->frame(1.0 / 60.0);
		if (!play.mark().empty()) {
			for (const std::string &n : names) {
				seen[play.mark()][n] = shown(*ui, n);
			}
		}
	}
	for (const lab::ItemView &v : ui->lab().view().items) {
		timers += v.kind == "timer" && v.place == "bench" ? 1 : 0;
		acids_out += v.id.rfind("hydrochloric", 0) == 0 && v.place == "bench" ? 1 : 0;
	}
	CHECK(play.over());
	CHECK_MESSAGE(play.missed().empty(), "not on the screen when its step came: " << play.missed());
	CHECK_MESSAGE(play.refused().empty(), play.refused());
	CHECK(timers == 1);
	CHECK(acids_out == 1);
	// the parts' tab: the parts, no supply
	CHECK(seen["parts"]["drawer:timer"]);
	CHECK(seen["parts"]["tubing:new"]);
	CHECK_FALSE(seen["parts"]["item:beaker"]);
	// the acids': the acid, not the base nor a part
	CHECK(seen["acids"]["item:hydrochloric"]);
	CHECK_FALSE(seen["acids"]["item:hydroxide"]);
	CHECK_FALSE(seen["acids"]["drawer:timer"]);
	// the materials' searched for salt: the salt, not the acid
	CHECK(seen["salt"]["item:salt"]);
	CHECK_FALSE(seen["salt"]["item:burner"]);
	// all again (the search kept): the salt still
	CHECK(seen["all"]["item:salt"]);
}

TEST_CASE("themes: a dry supply is an acid or a base by 1 g of it in 100 g of water: KHP an acid, washing soda and chalk bases; salt, bicarbonate, acetate, ammonium chloride and malachite neither (Stage 246)") {
	auto ui = screen();
	std::map<std::string, double> ph;
	for (const lab::ItemView &s : ui->lab().view().supplies) {
		CHECK_FALSE((s.ph && s.ph_in_water)); // (a liquid's own pH, or a dry one's in water: never both)
		if (s.ph_in_water) {
			ph[s.id] = *s.ph_in_water;
		}
	}
	// each near a supplier's sheet at 10 g/L as commonly quoted (docs/TDD_246_DRY_ACIDS.md §3: typical, not verified): KHP 4.0, sodium carbonate 11.3-11.6,
	// calcium carbonate 9.5-10.2, sodium bicarbonate 8.3, sodium acetate 7.5-9.0, ammonium chloride 4.5-5.5, salt 7
	const std::map<std::string, std::pair<double, double>> sheet = { { "khp", { 3.8, 4.2 } }, { "soda", { 11.0, 11.6 } }, { "chalk", { 9.5, 10.2 } },
		{ "bicarbonate", { 7.9, 8.5 } }, { "acetate", { 7.5, 9.0 } }, { "ammonium", { 4.5, 5.5 } }, { "salt", { 6.8, 7.2 } }, { "jar", { 6.8, 7.2 } } };
	for (const auto &[id, range] : sheet) {
		INFO(id);
		REQUIRE(ph.count(id) == 1);
		CHECK(ph[id] >= range.first);
		CHECK(ph[id] <= range.second);
	}
	CHECK(lab::themes::in(themes_of(*ui, "khp"), lab::themes::Acids));
	for (const char *base : { "soda", "chalk" }) {
		CHECK_MESSAGE(lab::themes::in(themes_of(*ui, base), lab::themes::Bases), std::string(base));
	}
	for (const char *neither : { "salt", "bicarbonate", "acetate", "ammonium", "jar" }) {
		INFO(std::string(neither));
		CHECK(lab::themes::in(themes_of(*ui, neither), lab::themes::Materials));
		CHECK_FALSE(lab::themes::in(themes_of(*ui, neither), lab::themes::Acids));
		CHECK_FALSE(lab::themes::in(themes_of(*ui, neither), lab::themes::Bases));
	}
	// an empty jar, a liquid's: none (its own pH, or nothing to dissolve)
	CHECK_FALSE(ph.count("beaker"));
	CHECK_FALSE(ph.count("hydrochloric"));
}

TEST_CASE("themes: a dry supply's pH in water is worked out once, as its bench is first viewed: views again read it kept (Stage 246)") {
	auto ui = screen();
	const lab::LabView first = ui->lab().view();
	const uint64_t solves = lab::dry_ph_solves();
	for (int k = 0; k < 20; ++k) {
		ui->frame(1.0 / 60.0);
		const lab::LabView again = ui->lab().view();
		REQUIRE(again.supplies.size() == first.supplies.size());
		for (size_t s = 0; s < again.supplies.size(); ++s) {
			CHECK(again.supplies[s].ph_in_water == first.supplies[s].ph_in_water);
		}
	}
	CHECK(lab::dry_ph_solves() == solves);
	// a second lab of the same bench shares the supplies' templates (Stage 188), and with them what was worked out
	auto other = screen();
	(void)other->lab().view();
	CHECK(lab::dry_ph_solves() == solves);
}

TEST_CASE("cabinet: where the open file withholds pH, no supply is an acid or a base: those tabs are not shown, which would tell it (Stage 246)") {
	nlohmann::json bench = nlohmann::json::parse(read("data/benches/lab.json"));
	{
		auto ui = screen(bench.dump());
		CHECK(shown(*ui, "tab:acids"));
		CHECK(shown(*ui, "tab:bases"));
	}
	bench["limits"] = { { "instruments", { { "ph", false } } } };
	auto ui = screen(bench.dump());
	CHECK_FALSE(shown(*ui, "tab:acids"));
	CHECK_FALSE(shown(*ui, "tab:bases"));
	CHECK(shown(*ui, "tab:materials"));
	for (const lab::ItemView &s : ui->lab().view().supplies) {
		CHECK_FALSE(lab::themes::in(lab::themes::of(s, false), lab::themes::Acids));
		CHECK_FALSE(lab::themes::in(lab::themes::of(s, false), lab::themes::Bases));
	}
}

namespace {

// every string the screen paints this frame, one after another
std::string painted(lab::Ui &ui) {
	ui.frame(1.0 / 60.0);
	const lab::DrawList &list = ui.draw();
	std::string out;
	for (const lab::DrawCommand &c : list.commands) {
		if (c.type == lab::DrawCommand::Text) {
			out += std::string(&list.text[static_cast<size_t>(c.first)]) + "\n";
		}
	}
	return out;
}

void right_click(lab::Ui &ui, const std::string &what) {
	float x = 0, y = 0;
	REQUIRE_MESSAGE(reach::locate(ui, what, x, y), "not on the screen: " << what);
	ui.pointer(x, y, false);
	ui.pointer(x, y, true, lab::Ui::ModRight);
	ui.pointer(x, y, false, lab::Ui::ModRight);
}

} // namespace

TEST_CASE("about: every thing a cabinet can hold has a description, in data/about.json, and every description is of something (Stage 246)") {
	std::set<std::string> keys;
	const auto need = [&](const std::string &key, const std::string &where) {
		keys.insert(key);
		CHECK_MESSAGE(!lab::about::of_key(key).empty(), key << " (" << where << ") has no description in data/about.json");
	};
	for (const lab::ItemView &s : palette_supplies()) {
		need(lab::about::key_of(s), "the palette's " + s.id);
	}
	// every bench's items, as their views would name them (a lamp's kind is a burner's with a gas; a condenser a vessel
	// with a coolant)
	for (const auto &entry : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/benches")) {
		const nlohmann::json bench = nlohmann::json::parse(read("data/benches/" + entry.path().filename().string()));
		for (const nlohmann::json &item : bench.value("items", nlohmann::json::array())) {
			lab::ItemView v;
			v.kind = item.value("kind", std::string("vessel"));
			v.glassware = item.value("glassware", std::string());
			v.condenser = item.contains("coolant");
			if (v.kind == "lamp") {
				v.kind = "burner";
				v.lamp = item.value("gas", std::string("h"));
			}
			need(lab::about::key_of(v), entry.path().filename().string() + "'s " + item.value("id", std::string()));
		}
	}
	for (const char *part : { "timer", "monitor", "alarm", "notice", "writer", "controller", "circuit", "tubing" }) {
		need(std::string("kind:") + part, "the cabinet's parts");
	}
	need("kind:vessel", "a vessel of no glassware, as a bench may give one");
	// none in the file that nothing is of
	const nlohmann::json file = nlohmann::json::parse(read("data/about.json"));
	for (const nlohmann::json &e : file.at("about")) {
		CHECK_MESSAGE(keys.count(e.at("of").get<std::string>()) == 1, e.at("of").get<std::string>() << " is of nothing a cabinet holds");
	}
}

TEST_CASE("about: the right button on a cabinet's part, its tubing or a supply shows what it is and how it is used, and takes nothing out; any other press lets it go (Stage 246)") {
	auto ui = screen();
	click(*ui, "booknote:details"); // (Stage 679: the details pinned open, where what it is is said)
	const size_t items = ui->lab().view().items.size();
	const std::string none = painted(*ui);
	CHECK(none.find("the right button on a supply: what it is") != std::string::npos);
	click(*ui, "tab:parts");
	right_click(*ui, "drawer:monitor");
	std::string seen = painted(*ui);
	CHECK(seen.find("monitor: a signal part") != std::string::npos);
	CHECK(seen.find("what it is") != std::string::npos);
	CHECK(seen.find("A monitor watches one quantity") != std::string::npos);
	// nothing was taken: a press on the bench after it makes no part
	click(*ui, "square:20,10");
	CHECK(ui->lab().view().items.size() == items);
	CHECK(painted(*ui).find("A monitor watches") == std::string::npos);
	right_click(*ui, "tubing:new");
	seen = painted(*ui);
	CHECK(seen.find("glass tubing: bore") != std::string::npos);
	CHECK(seen.find("Glass tubing joins vessels") != std::string::npos);
	click(*ui, "tab:all");
	CHECK(painted(*ui).find("Glass tubing joins") == std::string::npos);
	// a supply: what it holds, then what it is (its glassware's)
	REQUIRE(lab::scroll_to(*ui, "item:bicarbonate"));
	right_click(*ui, "item:bicarbonate");
	seen = painted(*ui);
	CHECK(seen.find("NaHCO3") != std::string::npos);
	CHECK(seen.find("A beaker is an open glass cup") != std::string::npos);
	CHECK(ui->lab().view().items.size() == items);
}

namespace {

// the pass's bodies whose middles lie within `half` of a point, each its size (w, h) rounded to a pixel, in order
std::vector<std::pair<int, int>> bodies_near(lab::Ui &ui, float x, float y, float half) {
	namespace L = lab::optics_layout;
	ui.frame(1.0 / 60.0);
	const lab::OpticsScene &scene = ui.optics();
	std::vector<std::pair<int, int>> out;
	const int count = scene.table.empty() ? 0 : static_cast<int>(scene.table[0]);
	for (int b = 0; b < count; ++b) {
		const float *r = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4];
		if (std::fabs(r[0] + r[2] / 2 - x) <= half && std::fabs(r[1] + r[3] / 2 - y) <= half) {
			out.emplace_back(static_cast<int>(std::lround(r[2])), static_cast<int>(std::lround(r[3])));
		}
	}
	std::sort(out.begin(), out.end());
	return out;
}

} // namespace

TEST_CASE("cabinet: each part's box holds the part as the bench shows a fresh one, drawn by the pass in the bench's proportions at the box's size; the glass tubing's a stretch of tubing (Stage 246)") {
	auto ui = screen();
	click(*ui, "pause"); // (a timer's strip as it was placed)
	click(*ui, "tab:parts");
	int column = 16;
	for (const char *part : { "timer", "monitor", "alarm", "controller" }) {
		INFO(std::string(part));
		float bx = 0, by = 0;
		REQUIRE(reach::locate(*ui, std::string("drawer:") + part, bx, by));
		const std::vector<std::pair<int, int>> boxed = bodies_near(*ui, bx, by, 60.0f); // (the part stands on the box's floor)
		click(*ui, std::string("drawer:") + part);
		click(*ui, "square:" + std::to_string(column) + ",17");
		column += 4;
		ui->key(lab::Ui::KeyEscape); // (its settings, opened as it is placed)
		const lab::LabView view = ui->lab().view();
		std::string made;
		for (const lab::ItemView &v : view.items) {
			made = v.kind == part ? v.id : made;
		}
		REQUIRE(!made.empty());
		float px = 0, py = 0;
		REQUIRE(reach::locate(*ui, "item:" + made, px, py));
		const std::vector<std::pair<int, int>> placed = bodies_near(*ui, px, py, 24.0f); // (Stage 1905: a part is two squares by two)
		CHECK(placed.size() >= 2); // its face and its lamp; its port(s) where it has them; a timer's strip and its time
		// the same bodies, each the placed one's times one scale (the box's part is larger than a square of the bench)
		REQUIRE(boxed.size() == placed.size());
		const double k = static_cast<double>(boxed.back().first) / placed.back().first;
		CHECK(boxed.back().first > 2 * 14); // (Stage 1905: as large in its box as was asked when its face on the bench was 14 px, one square's)
		CHECK(k > 1.0);
		for (size_t i = 0; i < boxed.size(); ++i) {
			CHECK(std::fabs(boxed[i].first - k * placed[i].first) <= 0.6 * k + 1.0);
			CHECK(std::fabs(boxed[i].second - k * placed[i].second) <= 0.6 * k + 1.0);
		}
		click(*ui, "tab:parts");
	}
	// the tubing's box: a body of the pass across it, no flat line
	float tx = 0, ty = 0;
	REQUIRE(reach::locate(*ui, "tubing:new", tx, ty));
	CHECK_FALSE(bodies_near(*ui, tx, ty, 48.0f).empty());
	// as a supply's box: its picture captured once (a build's tool lists each part's box by its entry's name), then shown
	// as that picture, no body of the pass
	const nlohmann::json keys = nlohmann::json::parse(ui->picture_keys());
	std::set<std::string> listed;
	for (const nlohmann::json &k : keys.at("supplies")) {
		listed.insert(k.at("id").get<std::string>());
	}
	for (const char *entry : { "part:timer", "part:monitor", "part:alarm", "part:notice", "part:writer", "part:controller", "part:tubing" }) {
		CHECK_MESSAGE(listed.count(entry) == 1, entry);
	}
	ui->capture_pictures();
	float bx = 0, by = 0;
	REQUIRE(reach::locate(*ui, "drawer:timer", bx, by));
	CHECK(bodies_near(*ui, bx, by, 48.0f).empty());
	CHECK(bodies_near(*ui, tx, ty, 48.0f).empty());
	int images = 0;
	for (const lab::DrawCommand &c : ui->draw().commands) {
		images += c.type == lab::DrawCommand::Image && std::fabs(c.x + c.w / 2 - bx) < 2.0f && std::fabs(c.y + c.h / 2 - by) < 60.0f ? 1 : 0;
	}
	CHECK(images == 1);
}
