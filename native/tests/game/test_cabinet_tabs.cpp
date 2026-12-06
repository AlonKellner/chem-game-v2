// The cabinet's tabs and its parts (GAME_SPEC §13.1 Supplies, Stage 241): the parts' drawer merged into the supplies,
// as boxes after them; tabs over the boxes, each a theme's (lab/themes.hpp), the search within the tab; the drawer's
// corner given to Storage.
#include "lab/lab.hpp"
#include "lab/palette.hpp"
#include "lab/play.hpp"
#include "lab/tables.hpp"
#include "lab/themes.hpp"
#include "lab/ui.hpp"

#include <nlohmann/json.hpp>

#include <doctest/doctest.h>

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
	ui->frame(1.0 / 60.0);
	return ui;
}

bool shown(const lab::Ui &ui, const std::string &what) {
	float x = 0, y = 0;
	return ui.locate(what, x, y);
}

void click(lab::Ui &ui, const std::string &what) {
	float x = 0, y = 0;
	REQUIRE_MESSAGE(ui.locate(what, x, y), "not on the screen: " << what);
	ui.pointer(x, y, false);
	ui.pointer(x, y, true);
	ui.pointer(x, y, false);
}

// the supplies the cabinet holds in its tab, by id: each one in sight as the wheel turns it from its first row to its last
std::set<std::string> in_cabinet(lab::Ui &ui) {
	float wx = 0, wy = 0;
	REQUIRE(ui.locate("cabinet:scroll", wx, wy));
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
	REQUIRE(ui->locate("drawer:timer", dx, dy));
	CHECK(dx < 240.0f); // (in the cabinet)
	REQUIRE(ui->locate("square:16,17", sx, sy));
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
	REQUIRE(ui->locate("outbox", ox, oy));
	REQUIRE(ui->locate("search:storage", sx, sy));
	CHECK(sx > 1200.0f);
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
