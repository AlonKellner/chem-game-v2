// AU2 (GAME_SPEC §18, Stage 1820; the user, 2026-12-31: "I want an invariant of energy conservation to sounds. If sounds are
// produced without enough energy spent to make them, the invariant should fail"): the check's self-test, and the lab's
// own sounds played with their accounts kept
#include "lab/lab.hpp"
#include "lab/shock.hpp"
#include "lab/sound.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

using namespace lab::sound;

namespace {

constexpr int RATE = 48000;

struct Played {
	std::unique_ptr<lab::Ui> ui;
	std::vector<float> out = std::vector<float>(2 * 800);

	explicit Played(const std::string &items) : Played(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [)" + items + "]}", true) {}
	Played(const std::string &bench, bool) {
		std::string why;
		ui = lab::Ui::open(bench, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->audit_sound();
		ui->whole_view();
		frames(5);
	}
	void frames(int count) {
		for (int k = 0; k < count; ++k) {
			ui->frame(1.0 / 60.0);
			ui->sound(out.data(), 800, RATE);
		}
	}
	void tell(const std::string &command) {
		std::string why;
		REQUIRE_MESSAGE(ui->lab().command(command, why), why);
	}
	lab::ItemView item(const std::string &id) const {
		for (const lab::ItemView &v : ui->lab().view().items) {
			if (v.id == id) {
				return v;
			}
		}
		return {};
	}
	// carried by hand, set down by a click
	void carry(const std::string &from, const std::string &to, int mods = 0) {
		float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		REQUIRE(ui->locate(from, x0, y0));
		REQUIRE(ui->locate(to, x1, y1));
		ui->pointer(x0, y0, false);
		ui->pointer(x0, y0, true);
		ui->pointer(x0, y0, false);
		for (int k = 1; k <= 20; ++k) {
			ui->pointer(x0 + (x1 - x0) * static_cast<float>(k) / 20.0f, y0 + (y1 - y0) * static_cast<float>(k) / 20.0f, false);
			frames(1);
		}
		ui->pointer(x1, y1, true, mods);
		ui->pointer(x1, y1, false, mods);
	}
	// all that was heard by a cause, J (what was heard for nothing too: a share of what was lost does not see a knock that pays for itself)
	double heard(Cause cause) const {
		double j = 0.0;
		for (const Share &s : ui->sound_account()) {
			j += s.cause == cause ? s.heard_j : 0.0;
		}
		return j;
	}
	// its accounts hold, and the cause was heard; what share of what was lost is heard
	double holds(const std::string &what, Cause cause) const {
		const std::vector<Share> account = ui->sound_account();
		double spent = 0.0, heard = 0.0;
		for (const Share &s : account) {
			if (s.heard_j > 0.0 || s.spent_j > 0.0) {
				MESSAGE(what << ": " << s.id << ", " << std::string(name(s.cause)) << ": lost " << s.spent_j << " J, heard " << s.heard_j << " J");
			}
			spent += s.cause == cause ? s.spent_j : 0.0;
			heard += s.cause == cause ? s.heard_j : 0.0;
		}
		CHECK_MESSAGE(check_AU2(account) == "", what);
		CHECK_MESSAGE(heard > 0.0, what);
		return spent > 0.0 ? heard / spent : 0.0;
	}
};

const char *const BEAKER = R"({"id": "v", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [8, 7], "contents": {}})";

} // namespace

TEST_CASE("sound: AU2, every sound is paid by a body that lost the energy; its check fires on a beaker knocked where it stands, on a stream that carries nothing, and on a sound past what it was given (Stage 1820)") {
	const auto render = [](Mixer &m, double seconds) {
		std::vector<float> out(2 * static_cast<size_t>(seconds * RATE));
		m.render(out.data(), static_cast<int>(out.size() / 2), RATE);
	};
	const auto standing = [](const std::string &id) {
		Source s;
		s.id = id;
		s.wall_hz = { 900.0, 2100.0, 3900.0, 0.0, 0.0, 0.0 };
		return s;
	};
	// a beaker set into another: the one set in pays for both rings; and the fault before Stage 1810, the still one knocked too
	const auto set_into = [&](bool still_knocks, double joules) {
		Mixer m;
		m.audit();
		Scene scene;
		scene.sources = { standing("small"), standing("big") };
		for (const char *id : { "small", "big" }) {
			Strike k;
			k.id = id;
			k.by = "small";
			k.pa_s = 0.02;
			k.contact_s = 1e-4;
			k.weight = { 1.0, 0.5, 0.2, 0.0, 0.0, 0.0 };
			if (id == std::string("small") || still_knocks) {
				k.knock_pa = knock_pa(50e-6, 0.1, 1e-4, &k.knock_s);
			}
			scene.strikes.push_back(k);
		}
		scene.spent = { { "small", Cause::Motion, joules } };
		m.set_scene(scene);
		render(m, 1.0);
		return check_AU2(m.account());
	};
	CHECK(set_into(false, 2e-4) == "");
	const std::string still = set_into(true, 2e-4);
	CHECK(still.find("big is heard by its motion") != std::string::npos);
	CHECK(set_into(false, 1e-12).find("small is heard by its motion") != std::string::npos);
	// a stream that lands 5 mL/s, paid; then (the fault before Stage 1794) one that the sound still hears and no vessel
	// gains by: what the real one left over does not pay for it long
	Mixer m;
	m.audit();
	Source s = standing("cup");
	s.jet_ml_s = 5.0;
	s.jet_m_s = 1.4;
	s.jet_fall_m = 0.1;
	for (int k = 0; k < 120; ++k) {
		m.set_scene(Scene{ { s }, {}, {}, {}, {}, { { "cup", Cause::Landing, 5e-3 * 0.5 * 1.4 * 1.4 / 60.0 } } });
		render(m, 1.0 / 60.0);
	}
	CHECK(check_AU2(m.account()) == "");
	s.jet_ml_s = 0.009;
	m.set_scene(Scene{ { s }, {}, {}, {}, {}, {} });
	render(m, 20.0);
	const std::string phantom = check_AU2(m.account());
	MESSAGE(still << "; " << phantom);
	CHECK(phantom.find("cup is heard by its landing") != std::string::npos);
}

TEST_CASE("sound: an audited bench sounds the same, sample for sample (Stage 1820)") {
	std::vector<std::vector<float>> heard(2);
	for (const bool audited : { false, true }) {
		Mixer m;
		if (audited) {
			m.audit();
		}
		Source s;
		s.id = "pot";
		s.gas_per_s = 300.0;
		s.gas_radius_m = 1e-3;
		s.steam_per_s = 200.0;
		s.steam_radius_m = 1.2e-3;
		s.subcooled_pa = 2e4;
		s.subcooled_k = 20.0;
		s.steam_rise_m = s.depth_m = 0.04;
		s.column_m = 0.05;
		s.mouth_m = 0.03;
		s.jet_ml_s = 10.0;
		s.jet_m_s = 1.4;
		s.jet_fall_m = 0.1;
		s.flame_w = 900.0;
		s.roar_hz = 300.0;
		s.gas_mol_s = 1e-3;
		s.wall_hz = { 900.0, 2100.0, 0.0, 0.0, 0.0, 0.0 };
		m.set_scene(Scene{ { s }, {}, { Pop{ "pot", 0.1, 0.0 } }, {} });
		std::vector<float> &out = heard[audited ? 1 : 0];
		out.resize(2 * RATE);
		m.render(out.data(), RATE, RATE);
	}
	CHECK(heard[0] == heard[1]);
}

TEST_CASE("sound: AU2 holds as glass is set down by hand: on the bench, in another (the one set in pays for both), full and empty, from a test tube to a litre (Stage 1820)") {
	double most = 0.0;
	for (const char *v : { BEAKER,
				 R"({"id": "v", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [8, 7], "contents": {"water": {"g": 30}}})",
				 R"({"id": "v", "kind": "vessel", "glassware": "test_tube", "volume_ml": 18, "wall": "glass", "wall_g": 15, "at": [8, 7], "contents": {}})",
				 R"({"id": "v", "kind": "vessel", "glassware": "beaker", "volume_ml": 1000, "wall": "glass", "wall_g": 350, "at": [8, 7], "contents": {"water": {"g": 600}}})" }) {
		Played p(v);
		p.carry("item:v", "square:34,15");
		p.frames(90);
		most = std::max(most, p.holds("set down on the bench", Cause::Motion));
	}
	Played p(std::string(R"({"id": "v", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [8, 7], "contents": {}}, )") +
			R"({"id": "big", "kind": "vessel", "glassware": "beaker", "volume_ml": 1000, "wall": "glass", "wall_g": 350, "at": [34, 15], "contents": {}})");
	p.carry("item:v", "item:big", lab::Ui::ModRight);
	p.frames(5);
	float x = 0, y = 0;
	REQUIRE(p.ui->locate("panel:stand", x, y));
	p.ui->pointer(x, y, true);
	p.ui->pointer(x, y, false);
	p.frames(90);
	REQUIRE(p.item("v").stands_in == "big");
	most = std::max(most, p.holds("set into a beaker", Cause::Motion));
	MESSAGE("a set-down is heard at most by " << 100.0 * most << " % of its motion");
}

TEST_CASE("sound: AU2 by the screen: a set-down heard of a beaker that never moved, or heard again once it stands, has nothing to pay for it, and the check says so (Stage 1893)") {
	for (const bool moved : { false, true }) {
		CAPTURE(moved);
		Played p(BEAKER);
		if (moved) {
			p.carry("item:v", "square:34,15");
			p.frames(360); // (what it lost falls away by e each ACCOUNT_S: 5e-4 J is under the 1e-6 J heard after 3.1 s; 6 s)
			p.holds("set down once", Cause::Motion);
		}
		p.ui->sound_false_set_down("v");
		p.frames(60);
		const std::string said = check_AU2(p.ui->sound_account());
		MESSAGE(said);
		CHECK(said.find("v is heard by its motion") != std::string::npos);
	}
}

TEST_CASE("sound: AU2 holds as a beaker is set down where it stood, taken out of another, and carried again before it is down: each way down it ends is heard once and paid once (Stage 1893)") {
	{
		Played p(BEAKER);
		for (int k = 0; k < 3; ++k) {
			p.carry("item:v", k % 2 == 0 ? "square:34,15" : "square:10,15");
			p.frames(8); // (it is still on its way down, or just there)
		}
		p.frames(90);
		p.holds("carried three times in a row", Cause::Motion);
		Played once(BEAKER); // taken up twice before it was down: it came down once, and is heard as one that did
		once.carry("item:v", "square:34,15");
		once.frames(90);
		once.holds("carried once", Cause::Motion);
		CHECK(p.heard(Cause::Motion) == doctest::Approx(once.heard(Cause::Motion)).epsilon(0.05));
	}
	Played p(std::string(BEAKER) + R"(, {"id": "big", "kind": "vessel", "glassware": "beaker", "volume_ml": 1000, "wall": "glass", "wall_g": 350, "at": [34, 15], "contents": {"water": {"g": 300}}})");
	p.tell(R"({"do": "stand", "item": "v", "in": "big"})");
	p.frames(60);
	REQUIRE(p.item("v").stands_in == "big");
	p.carry("item:v", "square:10,15");
	p.frames(90);
	CHECK(p.item("v").stands_in.empty());
	p.holds("taken out of a beaker and set down", Cause::Motion);
}

TEST_CASE("sound: AU2 holds as things fall into glass: a pour, a burette dripping and running dry, grains on glass and into water, at 1x, 2x and half speed (Stage 1820)") {
	const std::string into = R"({"id": "into", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [20, 7], "contents": )";
	double most = 0.0;
	for (const char key : { ' ', ']', '[' }) {
		Played p(std::string(R"({"id": "from", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [8, 7], "contents": {"water": {"g": 150}}}, )") + into + R"({"water": {"g": 60}}})");
		if (key != ' ') {
			p.ui->key(lab::Ui::KeyText, key);
		}
		p.tell(R"({"do": "hold", "item": "from", "over": "into"})");
		p.tell(R"({"do": "pour", "from": "from", "rate": 0.95})");
		p.frames(240);
		most = std::max(most, p.holds(std::string("a pour, the clock's key ") + key, Cause::Landing));
	}
	{
		Played p(std::string(R"({"id": "burette", "kind": "vessel", "glassware": "burette", "volume_ml": 50, "wall": "glass", "wall_g": 120, "at": [8, 2], "contents": {"water": {"g": 2}}}, )") + into + R"({"water": {"g": 60}}})");
		p.tell(R"({"do": "attach", "item": "burette", "to": "into"})");
		p.tell(R"({"do": "cap", "item": "burette", "to": 1})");
		p.frames(1200);
		most = std::max(most, p.holds("a burette run dry", Cause::Landing));
	}
	for (const char *grains : { "6600", "1000000" }) {
		for (const char *in : { "{}", R"({"water": {"g": 100}})" }) {
			Played p(std::string(R"({"id": "jar", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [8, 9], "contents": {"malachite": {"g": 2, "particles": )") + grains + "}}}, " + into + in + "}");
			p.tell(R"({"do": "tip", "from": "jar", "to": "into", "all": true})");
			p.frames(240);
			most = std::max(most, p.holds(std::string("2 g of ") + grains + " grains into " + in, Cause::Landing));
		}
	}
	MESSAGE("what falls is heard at most by " << 100.0 * most << " % of its fall");
}

TEST_CASE("sound: AU2 holds as a pipette runs dry over a beaker: once empty it is not heard (Stage 1820)") {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/puzzles/hold_salt.json");
	std::ostringstream text;
	text << in.rdbuf();
	Played p(text.str(), true);
	p.tell(R"({"do": "fill", "item": "pipette", "from": "cup_1"})");
	p.tell(R"({"do": "attach", "item": "pipette", "to": "cup_2"})");
	p.frames(900);
	REQUIRE(p.item("pipette").condensed_ml < 0.01);
	MESSAGE("a pipette's drops: " << p.holds("a pipette run dry", Cause::Landing));
}

TEST_CASE("sound: AU2 holds as a bench fizzes and as a burner is lit, burns, strikes back and goes out, and water heats to its boil over it (Stage 1820)") {
	{
		Played p(R"({"id": "acid", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [8, 7], "contents": {"water": {"g": 48.1}, "sulfuric_acid_aq": {"mol": 0.05}}},
			{"id": "into", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [20, 7], "contents": {"malachite": {"g": 2, "particles": 1000000}}})");
		p.tell(R"({"do": "pour", "from": "acid", "to": "into", "all": true})");
		p.frames(300);
		MESSAGE("a fizz: " << p.holds("acid on malachite", Cause::Gas));
	}
	Played p(std::string(BEAKER).replace(std::string(BEAKER).find("{}}"), 3, R"({"water": {"g": 60}}})") + R"(, {"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25, "at": [20, 7]})");
	p.tell(R"({"do": "heat", "burner": "burner", "vessel": "v"})");
	p.tell(R"({"do": "valve", "burner": "burner", "to": 1})");
	for (int k = 0; k < 60 && !p.item("v").boiling; ++k) {
		p.frames(20);
		std::string why;
		REQUIRE_MESSAGE(p.ui->lab().advance(600, why), why);
	}
	p.frames(120);
	REQUIRE(p.item("v").boiling);
	MESSAGE("a boil: " << p.holds("water to its boil", Cause::Steam) << "; its gas's hiss: " << p.holds("the burner", Cause::Flow));
	p.tell(R"({"do": "valve", "burner": "burner", "to": 0.15})");
	p.tell(R"({"do": "collar", "burner": "burner", "to": 1})");
	p.tell(R"({"do": "valve", "burner": "burner", "to": 0.05})");
	p.frames(60);
	CHECK(p.item("burner").struck_back);
	p.tell(R"({"do": "valve", "burner": "burner", "to": 0})");
	p.frames(240);
	MESSAGE("a flame: " << p.holds("struck back, then out", Cause::Flame));
}

TEST_CASE("sound: AU2 holds as a stopper is pulled and pushed home, and as one pops (Stage 1820)") {
	Played p(R"({"id": "flask", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "conical_flask", "wall_g": 100, "at": [10, 7], "contents": {"water": {"g": 100}}},
		{"id": "stopper", "kind": "stopper", "wall": "latex", "wall_g": 8, "hold_n": 30, "loss": 0.1, "at": [20, 7]},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25, "at": [34, 7]})");
	p.tell(R"({"do": "attach", "item": "stopper", "to": "flask"})");
	p.frames(90);
	MESSAGE("pushed home: " << p.holds("pushed home", Cause::Push));
	p.carry("item:stopper", "square:26,7");
	p.frames(90);
	REQUIRE_FALSE(p.item("flask").shut);
	MESSAGE("pulled: " << p.holds("pulled", Cause::Release));
	p.tell(R"({"do": "attach", "item": "stopper", "to": "flask"})");
	p.tell(R"({"do": "heat", "burner": "burner", "vessel": "flask"})");
	p.tell(R"({"do": "valve", "burner": "burner", "to": 1})");
	const double gives = p.item("flask").gives_way_kpa;
	for (int k = 0; k < 900 && p.item("flask").pressure_kpa < gives - 4.0; ++k) {
		std::string why;
		REQUIRE_MESSAGE(p.ui->lab().advance(60, why), why);
	}
	for (int k = 0; k < 1800 && p.item("flask").shut; ++k) {
		p.frames(1);
	}
	REQUIRE_FALSE(p.item("flask").shut);
	p.frames(60);
	MESSAGE("popped: " << p.holds("popped", Cause::Release));
}

TEST_CASE("sound: AU2 holds as glass cracks, heard by no more than the strain its crack lets go (Griffith), and as a sealed bottle bursts (Stage 1820)") {
	// pi sigma^2 a^2 t / E: a crack of 2 cm in 1 mm of glass at 13.5 MPa
	CHECK(lab::shock::crack_released_j(63e9, 13.5e6, 1e-3, 0.02) == doctest::Approx(9.09e-4).epsilon(0.01));
	Played p(R"({"id": "hot", "at": [8, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "celsius": 250},
		{"id": "water", "at": [20, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "contents": {"water": {"g": 60}}})");
	p.tell(R"({"do": "pour", "from": "water", "to": "hot", "all": true})");
	p.frames(120);
	REQUIRE(p.item("hot").cracked);
	MESSAGE("cracked: " << p.holds("cracked", Cause::Break));
	Played b(R"({"id": "bottle", "kind": "vessel", "glassware": "bottle", "volume_ml": 500, "wall": "glass", "wall_g": 250, "at": [8, 7], "contents": {"water": {"g": 200}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25, "at": [20, 7]})");
	b.tell(R"({"do": "cap", "item": "bottle", "to": 0})");
	b.tell(R"({"do": "heat", "burner": "burner", "vessel": "bottle"})");
	b.tell(R"({"do": "valve", "burner": "burner", "to": 1})");
	for (int k = 0; k < 1800 && b.item("bottle").pressure_kpa < b.item("bottle").gives_way_kpa - 6.0; ++k) {
		std::string why;
		REQUIRE_MESSAGE(b.ui->lab().advance(60, why), why);
	}
	for (int k = 0; k < 1800 && !b.item("bottle").burst; ++k) {
		b.frames(1);
	}
	REQUIRE(b.item("bottle").burst);
	b.frames(60);
	MESSAGE("burst: " << b.holds("burst", Cause::Break));
}
