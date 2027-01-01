// (Stage 1631, GAME_SPEC §13 A dropper) A dropper's press: `drop` lets one drop go off its tip, the drop of the tip's law (Stage 1625), no
// warning; all it holds when that is less; an empty press warns and does nothing (warn, don't refuse); a vessel with no outlet has no tip.
#include <doctest/doctest.h>

#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

#include <nlohmann/json.hpp>

#include "lab/drops.hpp"
#include "lab/glassware.hpp"
#include "lab/hand_player.hpp"
#include "lab/lab.hpp"
#include "lab/procedure.hpp"
#include "lab/ui.hpp"

#ifndef CHEM_REPO_ROOT
#error "CHEM_REPO_ROOT must name the repository"
#endif

namespace {

using nlohmann::json;

constexpr double TIP_GLASS_CM = 0.1; // (the glass about a tip's bore, lab_impl.hpp's TIP_GLASS)

// 27a's bench with its pipette made a dropper of `g` grams of water, over tube t1 (and the bench's salt jar as a vessel with no outlet)
std::unique_ptr<lab::Lab> bench(double g, const std::string &kind = "dropper", double nominal = 1.0) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/puzzles/full_or_not.json");
	std::ostringstream text;
	text << in.rdbuf();
	json b = json::parse(text.str());
	json kept = json::array();
	for (json &i : b.at("items")) {
		if (i.at("id") == "pipette") {
			i["glassware"] = kind;
			i["volume_ml"] = nominal;
			if (g > 0.0) {
				i["contents"] = json{ { "water", json{ { "g", g } } } };
			} else {
				i.erase("contents");
			}
			i["at"] = json::array({ 30, kind == "dropper" ? 20 : 14 });
			kept.push_back(i);
		} else if (i.at("id") == "t1") {
			kept.push_back(i);
		}
	}
	b["items"] = kept;
	b.erase("goals");
	std::string why;
	auto l = lab::Lab::open(b.dump(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
double grams_of(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			double g = 0.0;
			for (const lab::SubstanceView &s : v.contents) {
				g += s.wall || s.phase == 'g' ? 0.0 : s.g; // (the glass and the air are no part of what it holds)
			}
			return g;
		}
	}
	FAIL("no item " << id);
	return 0.0;
}
bool told(const lab::Lab &l, const std::string &item, const std::string &part) {
	for (const lab::Notice &x : l.view().notices) {
		if (x.item == item && x.says.find(part) != std::string::npos) {
			return true;
		}
	}
	return false;
}
double law_g(const lab::glass::Vessel &g) { // (a drop of water, g)
	const lab::drops::Liquid of{ 0.0728, 998.2, 1.0e-3 };
	return lab::drops::drop_cm3(of, lab::drops::rim_cm(of, 0.5 * g.tip_bore + TIP_GLASS_CM)) * 0.9982;
}

} // namespace

TEST_CASE("dropper: each press lets one drop of the tip's law go, told nothing (Stage 1631)") {
	const lab::glass::Vessel *g = lab::glass::find("dropper", 1.0);
	REQUIRE(g != nullptr);
	CHECK(g->outlet);
	auto l = bench(0.5);
	const double one = law_g(*g);
	MESSAGE("dropper tip bore " << g->tip_bore * 10.0 << " mm, a drop of water by the law " << one * 1000.0 << " mg");
	CHECK(one * 1000.0 == doctest::Approx(46.0).epsilon(0.03)); // (the spec's about 46 mg)
	std::string why;
	double there = grams_of(*l, "pipette");
	const double tube0 = grams_of(*l, "t1"), start = there;
	for (int press = 1; press <= 5; ++press) {
		CAPTURE(press);
		REQUIRE_MESSAGE(l->command(json{ { "do", "drop" }, { "from", "pipette" }, { "to", "t1" } }.dump(), why), why);
		const double now = grams_of(*l, "pipette");
		CHECK(there - now == doctest::Approx(one).epsilon(0.03));
		CHECK(grams_of(*l, "t1") - tube0 == doctest::Approx(start - now).epsilon(0.03)); // (what the dropper lost is what the tube has)
		CHECK_FALSE(told(*l, "pipette", "one drop"));
		CHECK_FALSE(told(*l, "pipette", "empty"));
		there = now;
	}
}

TEST_CASE("dropper: the last drop is all it holds; an empty press warns and does nothing (Stage 1631)") {
	auto l = bench(0.01); // less than one drop
	std::string why;
	const double tube0 = grams_of(*l, "t1");
	REQUIRE_MESSAGE(l->command(json{ { "do", "drop" }, { "from", "pipette" }, { "to", "t1" } }.dump(), why), why);
	MESSAGE("after the last drop: the dropper holds " << grams_of(*l, "pipette") << " g, the tube gained " << grams_of(*l, "t1") - tube0 << " g");
	CHECK(grams_of(*l, "pipette") < 1e-6);
	CHECK(grams_of(*l, "t1") - tube0 == doctest::Approx(0.01).epsilon(0.05));
	const double tube = grams_of(*l, "t1");
	REQUIRE_MESSAGE(l->command(json{ { "do", "drop" }, { "from", "pipette" }, { "to", "t1" } }.dump(), why), why); // warned, not refused
	CHECK(told(*l, "pipette", "empty"));
	CHECK(grams_of(*l, "t1") == doctest::Approx(tube));
}

TEST_CASE("dropper: a vessel with no outlet has no tip to drop from (Stage 1631)") {
	auto l = bench(0.5);
	std::string why;
	CHECK_FALSE(l->command(json{ { "do", "drop" }, { "from", "t1" }, { "to", "pipette" } }.dump(), why));
	CHECK(why.find("no tip") != std::string::npos);
}

TEST_CASE("dropper: a press names where the drop falls, whether it holds anything or not (Stage 1631)") {
	std::string why;
	auto full = bench(0.5);
	CHECK_FALSE(full->command(json{ { "do", "drop" }, { "from", "pipette" } }.dump(), why)); // (over no vessel, none named)
	CHECK(why.find("name one") != std::string::npos);
	auto empty = bench(0.0);
	CHECK_FALSE(empty->command(json{ { "do", "drop" }, { "from", "pipette" } }.dump(), why)); // (an empty press answers as a full one)
	CHECK_FALSE(empty->command(json{ { "do", "drop" }, { "from", "pipette" }, { "to", "nowhere" } }.dump(), why));
}

TEST_CASE("dropper: one law for every outlet: a pipette's and a burette's press lets the drop of their own tip go (Stage 1631)") {
	struct One {
		const char *kind;
		double nominal;
	};
	for (const One &o : { One{ "pipette", 0.2 }, One{ "pipette", 10.0 }, One{ "burette", 50.0 } }) {
		CAPTURE(o.kind);
		CAPTURE(o.nominal);
		const lab::glass::Vessel *g = lab::glass::find(o.kind, o.nominal);
		REQUIRE(g != nullptr);
		auto l = bench(0.15, o.kind, o.nominal);
		const double before = grams_of(*l, "pipette");
		std::string why;
		REQUIRE_MESSAGE(l->command(json{ { "do", "drop" }, { "from", "pipette" }, { "to", "t1" } }.dump(), why), why);
		CHECK(before - grams_of(*l, "pipette") == doctest::Approx(law_g(*g)).epsilon(0.03));
	}
}

TEST_CASE("dropper: the written procedure says how many presses, and what they moved (Stage 1631)") {
	lab::ProcedureEntry e;
	e.command = R"({"do":"drop","from":"pipette","to":"t1"})";
	e.count = 20;
	e.held = { lab::ProcedureEntry::Held{ "pipette", 0.9, 0.0, 0.9, 0.0, "water" } };
	std::string text;
	for (const lab::ProcedureLine &line : lab::procedure_lines({ e })) {
		for (const lab::doc::Run &r : line.runs) {
			text += r.kind == lab::doc::Run::Value ? lab::doc::quantity_text(r.q) : r.text;
		}
	}
	MESSAGE("the line: " << text);
	CHECK(text.find("pipette 20 times over t1") != std::string::npos);
	CHECK(text.find("0.900 mL of water") != std::string::npos); // (what they moved follows)
	e.count = 1;
	text.clear();
	for (const lab::ProcedureLine &line : lab::procedure_lines({ e })) {
		for (const lab::doc::Run &r : line.runs) {
			text += r.kind == lab::doc::Run::Value ? lab::doc::quantity_text(r.q) : r.text;
		}
	}
	CHECK(text.find("pipette over t1") != std::string::npos);
}

namespace {
// the dropper holding `g` grams of water, carried by the hand onto a cup of water: what it holds after, and what the cup does
struct Carried {
	double held_ml = 0.0, cup_before_ml = 0.0, cup_after_ml = 0.0;
	bool stands = false; // (its tip in the cup: it drains into it)
};
Carried carried(double g, const char *species = "water") {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/puzzles/full_or_not.json");
	std::ostringstream text;
	text << in.rdbuf();
	json b = json::parse(text.str());
	json kept = json::array();
	for (json &i : b.at("items")) {
		if (i.at("id") == "pipette") {
			i["glassware"] = "dropper";
			i["volume_ml"] = 1.0;
			if (g > 0.0) {
				i["contents"] = json{ { species, json{ { "g", g } } } };
			} else {
				i.erase("contents");
			}
			i["at"] = json::array({ 30, 20 });
			kept.push_back(i);
		} else if (i.at("id") == "cup_1") {
			kept.push_back(i);
		}
	}
	b["items"] = kept;
	b.erase("goals");
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(b.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::HandPlayer hand(std::move(ui), lab::TextLimits{}, "test");
	const auto middle = [&](const char *name) {
		for (const lab::a11y::Element &e : hand.ui().elements()) {
			if (e.name == name) {
				return std::to_string(static_cast<int>(e.x + e.w / 2)) + "," + std::to_string(static_cast<int>(e.y + e.h / 2));
			}
		}
		FAIL("not on the screen: " << name);
		return std::string();
	};
	Carried out;
	for (const lab::ItemView &v : hand.ui().lab().view().items) {
		if (v.id == "cup_1") {
			out.cup_before_ml = v.condensed_ml;
		}
	}
	hand.act("move " + middle("item:pipette"));
	hand.act("click"); // taken up
	hand.act("move " + middle("item:cup_1"));
	hand.act("click"); // let go over the cup
	for (const lab::ItemView &v : hand.ui().lab().view().items) {
		if (v.id == "pipette") {
			out.held_ml = v.condensed_ml;
			out.stands = v.drains_to >= 0;
		} else if (v.id == "cup_1") {
			out.cup_after_ml = v.condensed_ml;
		}
	}
	return out;
}
} // namespace

TEST_CASE("dropper: on the screen, an empty dropper carried onto a cup is drawn up from it, as a pipette is (Stage 1631)") {
	const Carried c = carried(0.0);
	MESSAGE("the dropper holds " << c.held_ml << " mL after being carried onto the cup");
	CHECK(c.held_ml > 0.5); // (drawn to its mark, 1 mL: not stood on the cup's mouth, drawing nothing)
}

TEST_CASE("dropper: on the screen, a dropper holding its last two drops, or one of ethanol's, is no empty one: carried onto a cup it is stood to drain, not filled over (Stage 1631)") {
	const Carried two = carried(0.09); // (two drops of water, 46 mg each)
	MESSAGE("two drops: the dropper holds " << two.held_ml << " mL, the cup " << two.cup_before_ml << " to " << two.cup_after_ml << " mL");
	CHECK(two.stands);
	CHECK(two.held_ml < 0.2);
	CHECK(two.cup_after_ml >= two.cup_before_ml - 1e-3); // (nothing drawn out of the cup: a fill over would take 0.9 mL; a thousandth is the evaporation of the seconds it stood)
}

TEST_CASE("dropper: on the screen, its last drop of ethanol (0.017 mL, under any threshold made for water) is no empty dropper either: it is stood to drain (Stage 1631)") {
	const Carried one = carried(0.012, "ethanol"); // (a drop's 0.015 mL: 0.012 g)
	MESSAGE("one drop of ethanol: the dropper holds " << one.held_ml << " mL, stands " << one.stands);
	CHECK(one.stands);
	CHECK(one.held_ml < 0.05);
	CHECK(one.cup_after_ml >= one.cup_before_ml - 1e-3);
}

namespace {
// the hand player over 27a's bench with the dropper, `g` grams of water in it, in hand over cup_1
struct Held {
	std::unique_ptr<lab::HandPlayer> hand;
	std::string told; // what the last act said
	double held_g() const {
		for (const lab::ItemView &v : hand->ui().lab().view().items) {
			if (v.id == "pipette") {
				double g = 0.0;
				for (const lab::SubstanceView &s : v.contents) {
					g += s.wall || s.phase == 'g' ? 0.0 : s.g;
				}
				return g;
			}
		}
		return -1.0;
	}
	std::string middle(const char *name) const {
		for (const lab::a11y::Element &e : hand->ui().elements()) {
			if (e.name == name) {
				return std::to_string(static_cast<int>(e.x + e.w / 2)) + "," + std::to_string(static_cast<int>(e.y + e.h / 2));
			}
		}
		FAIL("not on the screen: " << name);
		return std::string();
	}
	bool on_screen(const char *name) const {
		for (const lab::a11y::Element &e : hand->ui().elements()) {
			if (e.name == name) {
				return true;
			}
		}
		return false;
	}
};
Held held_over_cup(double g, bool lift = true) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/puzzles/full_or_not.json");
	std::ostringstream text;
	text << in.rdbuf();
	json b = json::parse(text.str());
	json kept = json::array();
	for (json &i : b.at("items")) {
		if (i.at("id") == "pipette") {
			i["glassware"] = "dropper";
			i["volume_ml"] = 1.0;
			i["contents"] = json{ { "water", json{ { "g", g } } } };
			i["at"] = json::array({ 30, 20 });
			kept.push_back(i);
		} else if (i.at("id") == "cup_1") {
			kept.push_back(i);
		}
	}
	b["items"] = kept;
	b.erase("goals");
	if (!lift) {
		b["readings"] = "instruments"; // (the readout by instruments: a mark's spread, not its exact volume)
	}
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(b.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->set_card_facts(true); // (Stage 1773: the older card's rows, which this reads; the player's default is the bar alone)
	Held h;
	h.hand = std::make_unique<lab::HandPlayer>(std::move(ui), lab::TextLimits{}, "test");
	if (lift) {
		h.told = h.hand->act("move " + h.middle("item:pipette"));
		h.told = h.hand->act("click"); // taken up
		h.told = h.hand->act("move " + h.middle("item:cup_1"));
	}
	return h;
}
} // namespace

TEST_CASE("dropper: at a person's pace: a dropper in hand over a cup, the right button pins a chip \"let a drop go\", and each press of it lets one drop of 46 mg go, the chips staying for the next (Stage 1664)") {
	Held h = held_over_cup(0.5);
	h.told = h.hand->act("click right"); // the chips pinned
	INFO("after the right button: " << h.told);
	REQUIRE(h.on_screen("panel:drop"));
	double before = h.held_g();
	for (int press = 1; press <= 3; ++press) {
		CAPTURE(press);
		h.told = h.hand->act("move " + h.middle("panel:drop"));
		h.told = h.hand->act("click");
		const double now = h.held_g();
		MESSAGE("press " << press << ": the dropper holds " << now << " g; told: " << h.told);
		CHECK(before - now == doctest::Approx(0.046).epsilon(0.05)); // (one drop of water off its tip: 46 mg)
		CHECK(h.on_screen("panel:drop")); // (the chips stay for the next press)
		before = now;
	}
}

TEST_CASE("dropper: at a person's pace: standing at its mark by instruments, its readout gives its spread \"(+-0.10)\" and no class (Stage 1664)") {
	Held h = held_over_cup(0.992, false); // (1.000 mL of water: at its mark within an eye's 0.002), standing
	h.hand->act("move " + h.middle("item:pipette"));
	const std::string told = h.hand->act("wait 0.6"); // (the card comes after the half second's rest, Stage 1764)
	MESSAGE("told over the dropper: " << told);
	CHECK(told.find("at its mark") != std::string::npos);
	CHECK(told.find("(+-0.10)") != std::string::npos);
	CHECK(told.find("class A") == std::string::npos);
}

TEST_CASE("dropper: at a person's pace: the last drop closes the chips, and with them goes any slider or amount to type (Stage 1664)") {
	Held h = held_over_cup(0.07); // (one drop and some: two presses)
	h.hand->act("click right");
	CHECK(h.on_screen("panel:drop"));
	CHECK_FALSE(h.on_screen("panel:slider@0.5")); // (one rule: no amount for a dropper's drops, drawn, located, pressed or typed)
	CHECK_FALSE(h.on_screen("panel:amount"));
	for (int press = 0; press < 3 && h.on_screen("panel:drop"); ++press) {
		h.hand->act("move " + h.middle("panel:drop"));
		h.hand->act("click");
	}
	CHECK_FALSE(h.on_screen("panel:drop"));
	CHECK_FALSE(h.on_screen("panel:cancel")); // (not a panel left asking with "cancel" alone)
}
