// A level that moves (Stage 553; GAME_SPEC §12.3, §18: O48), and what is drawn as it was until it moves visibly (O43). Seen
// close, a level creeps by more than a 16th of a pixel at every step of the lab, and every pixel through its vessel was
// coloured again, though only the rays that cross the rows it moved over can show anything else. Held here: through
// experiments seen 2.4 and 6 times closer every pixel that goes on shows what it would were it read again (O48), and far
// fewer are read; the check fires where the rows are not asked; a vessel's own light, its steam's end, its column's runs and
// what lies off its floor are drawn never further than O43 allows from what is there, and O43 fires past it.
#include "lab/coat.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>

namespace {

namespace L = lab::optics_layout;
constexpr int STEP = 24;

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// an experiment opened, played and seen close as the census has it (data/plays/census_close.json), its frames read with the
// rule and without
struct Close {
	int64_t with = 0, without = 0, held = 0, dry = 0; // (Stage 636: frames with a vessel that holds no liquid, O52 checked)
	std::string why;
};

// (the train's gate, 2026-12-23, inbox q472 A) PERSON_S: the person's seconds, where a layout's travel to its panels takes
// longer than the play's minute (the census's play as it is written, by default)
Close close_up(const std::string &experiment, int how, int person_s = 60) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	std::string steps = read("data/plays/census_close.json");
	const std::string written = "experiment:capillary";
	const size_t at = steps.find(written);
	REQUIRE(at != std::string::npos);
	steps.replace(at, written.size(), "experiment:" + experiment);
	const std::string minute = "\"person\": 60";
	const size_t person_at = steps.find(minute);
	REQUIRE(person_at != std::string::npos);
	steps.replace(person_at, minute.size(), "\"person\": " + std::to_string(person_s));
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(steps, play, why), why);
	constexpr int W = (1920 - STEP / 2 + STEP - 1) / STEP, H = (1080 - STEP / 2 + STEP - 1) / STEP;
	lab::OpticsFrames with(STEP / 2, STEP / 2, W, H, 16.0, STEP, true), without(STEP / 2, STEP / 2, W, H, 16.0, STEP, true);
	for (lab::OpticsFrames *f : { &with, &without }) {
		f->split(true);
		f->apart(true);
		f->idle(true);
	}
	with.lay(how);
	without.lay(0);
	Close out;
	for (int i = 0; i < 60000 && out.why.empty() && play.next(*ui, 1.0 / 120.0); ++i) {
		ui->frame(1.0 / 120.0);
		if (play.mark().find("2.4x") == std::string::npos && play.mark().find("6x") == std::string::npos) {
			continue;
		}
		const lab::OpticsScene &scene = ui->optics();
		with.frame(scene);
		without.frame(scene);
		int64_t held = 0;
		const std::string why_not = lab::check_O48(with, scene, STEP / 2, STEP / 2, 1920, 1080, STEP, &held);
		out.why = why_not.empty() ? "" : "frame " + std::to_string(i) + " (" + play.mark() + "): " + why_not;
		const std::string why_o52 = lab::check_O52(scene); // (Stage 636)
		out.why = out.why.empty() && !why_o52.empty() ? "frame " + std::to_string(i) + " (" + play.mark() + "): " + why_o52 : out.why;
		const size_t block = static_cast<size_t>(L::SHAPE_BLOCK) * 4;
		bool dry = false;
		for (size_t b = 0; (b + 1) * block <= scene.lies.size(); ++b) {
			dry = dry || (scene.lies[b * block + 2] > 0.5 && scene.lies[b * block + 1] < 1.5 && scene.lies[b * block + 14] < 0.5 && scene.lies[b * block + 19] > 0.5);
		}
		out.dry += dry ? 1 : 0;
		out.held += held;
		if (play.mark().find("held") != std::string::npos) {
			out.with += with.read();
			out.without += without.read();
		}
	}
	return out;
}

void holds(const std::string &experiment, double most) {
	const Close c = close_up(experiment, 1);
	REQUIRE_MESSAGE(c.why == "", experiment, " ", c.why);
	MESSAGE(experiment, ": ", c.held, " went on as they were; while held close, ", c.with, " pixels read where every one's colours were ", c.without);
	CHECK(c.held > 1000);
	CHECK(static_cast<double>(c.with) < most * static_cast<double>(c.without));
}

lab::OpticsRoom screen_room(bool held) {
	lab::OpticsRoom room;
	room.w = 1920.0f;
	room.h = 1080.0f;
	room.held = held;
	return room;
}

constexpr size_t BODY = static_cast<size_t>(L::HEADER_VECS) * 4;
constexpr size_t STEAM = BODY + static_cast<size_t>(L::STEAM_VEC) * 4, KELVIN = BODY + static_cast<size_t>(L::KELVIN_VEC) * 4 + L::KELVIN_PART;

// a vessel of a bench as a lab shows it
lab::ItemView shown(const std::string &item) {
	std::string why;
	const std::unique_ptr<lab::Lab> l = lab::Lab::open(R"({"format": "chem-bench/2", "room": {"celsius": 25, "air_mol": 1000}, "items": [)" + item + "]}", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE(!l->view().items.empty());
	return l->view().items.front();
}

// `steps` views of a body, each composed on the scene before with its drawing held, and afresh: O43 at every one; how
// often the numbers `of` reads changed, held and as they are
template <typename View, typename Of>
std::pair<int, int> drifts(int steps, View view, Of of) {
	lab::OpticsScene drawn, exact;
	int held = 0, as_is = 0;
	for (int step = 0; step <= steps; ++step) {
		const lab::ItemView v = view(step);
		const lab::OpticsBody body{ &v, 700.0f, 100.0f, 520.0f, 800.0f };
		const auto drawn_was = step > 0 ? of(drawn) : of(lab::OpticsScene()), exact_was = step > 0 ? of(exact) : of(lab::OpticsScene());
		lab::optics_compose(drawn, screen_room(true), { body });
		lab::optics_compose(exact, screen_room(false), { body });
		lab::OpticsScene there;
		lab::optics_compose(there, screen_room(false), { body });
		const std::string why = lab::check_O43(drawn, there);
		REQUIRE_MESSAGE(why.empty(), "step " << step << ": " << why);
		if (step > 0) {
			held += of(drawn) != drawn_was ? 1 : 0;
			as_is += of(exact) != exact_was ? 1 : 0;
		}
	}
	return { held, as_is };
}

} // namespace

TEST_CASE("lay: a tablet fizzing, seen close: every pixel that goes on as it was while the level creeps shows what it would read again (O48), and a half of those read before are read (Stage 553)") {
	holds("fizz", 0.5);
}

TEST_CASE("lay: a flask at the boil, seen close: every pixel that goes on as it was while the level falls shows what it would read again (O48), and a half of those read before are read (Stage 553)") {
	holds("mountain", 0.5);
}

// (Stage 924, known wrong: the user, 2026-12-23, inbox request 693, its row Screen's, T-REN-LAY-1) with round floors the
// census's minute leaves mixtures' vessel hotter and its liquid moving where it is seen close: 35334 pixels go on as they were
// (46288 on main), 77153 read of 109111 (0.71; main 0.56). Its limit is not raised: a stage reading a moving liquid for less
// takes should_fail off
TEST_CASE("lay: mixtures, seen close: every pixel that goes on as it was while a level creeps shows what it would read again (O48), and fewer than 0.6 of those read before are read (Stage 553)" * doctest::should_fail()) {
	// (Stage 591, the user 2026-12-20: 0.55, from 0.5; then 0.6, after Stage 589's merge (inbox question 71: 0.562, main 0.49).
	// Its vessels' dew is drawn knot by knot, and a knot's mist in its cold band by the floor thickens to where it can be told
	// apart twice as often as a ring's mean did: a real change. Its neighbours are not re-read whole (measured at the sign-off:
	// docs/TDD_591_WALL_PROFILES.md §10.7); most likely its vessel's own pixels whose rays cross a changed knot's band, wide
	// seen close (an inference). Back toward 0.5 after a census of what reads: the TDD's Open)
	holds("mixtures", 0.6);
}

TEST_CASE("lay: Charles's flask in its bath of two temperatures, its ice afloat, seen close: every pixel that goes on as it was while the ice settles shows what it would read again (O48), and fewer are read (Stage 564)") {
	holds("charles", 0.95); // (what else of it changes is coloured on every row)
}

TEST_CASE("lay: O48 fires where the rows a level moved over are not asked (Stage 553)") {
	// (Stage 441: the mountain's, whose level a boil moves; fizz's creep shows on a sampled pixel in some builds and not in others)
	CHECK(close_up("mountain", 2).why.find("O48") != std::string::npos);
}

TEST_CASE("lay: a vessel's own light is drawn as it was until it has moved visibly, never further than that from what is there however long it warms (O43), and O43 fires past that (Stage 553)") {
	lab::ItemView v = shown(R"({"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [20, 10], "contents": {"water": {"g": 100}}})");
	// its wall's lowest ring warms from 560 K, whose light nobody sees, to 1100 K, a cherry red
	REQUIRE(!v.wall_c.empty());
	const double from = 560.0 - 273.15;
	const size_t table = static_cast<size_t>(L::TEMPS_ROW) * L::ROW;
	const auto hottest = [&](const lab::OpticsScene &s) { return s.rows.empty() ? 0.0f : s.rows[table + L::TEMPS_HOTTEST]; };
	const auto warmed = [&](double by) {
		lab::ItemView w = v;
		w.wall_c.front() = from + by;
		return w;
	};
	const auto [dim, dim_is] = drifts(400, [&](int step) { return warmed(0.1 * step); }, hottest);
	const auto [red, red_is] = drifts(400, [&](int step) { return warmed(440.0 + 0.25 * step); }, hottest);
	MESSAGE("over 400 steps its hottest part drawn anew " << dim << " times under 600 K and " << red << " from 1000 K to 1100 K; as it is, " << dim_is << " and " << red_is);
	CHECK(dim_is == 400);
	CHECK(dim == 0);
	CHECK(red_is == 400);
	CHECK(red > 20); // (it shows: drawn anew as it brightens)
	lab::OpticsScene there;
	const lab::ItemView w = warmed(540.0);
	lab::optics_compose(there, screen_room(false), { lab::OpticsBody{ &w, 700.0f, 100.0f, 520.0f, 800.0f } });
	CHECK(lab::check_O43(there, there) == "");
	lab::OpticsScene off = there;
	off.rows[table + 2] += 10.0f; // (its lowest ring's)
	CHECK(lab::check_O43(off, there).find("own light") != std::string::npos);
	off = there;
	off.table[KELVIN] += 1000.0f;
	CHECK(lab::check_O43(off, there).find("own light") != std::string::npos);
}

TEST_CASE("lay: how far up a boiling liquid's bubbles last is drawn as it was until its haze has moved visibly, never further than that from what is there (O43), and O43 fires past that (Stage 553)") {
	lab::ItemView v = shown(R"({"id": "flask", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [20, 10], "contents": {"water": {"g": 150}}})");
	v.bubble_extinction = 1.5;
	v.bubble_exponent = 0.8;
	const auto ends = [&](double by) {
		lab::ItemView w = v;
		w.bubbles_end_cm = 4.0 - by;
		return w;
	};
	const auto [held, as_is] = drifts(400, [&](int step) { return ends(0.002 * step); }, [](const lab::OpticsScene &s) { return s.table.empty() ? 0.0f : s.table[STEAM + 1]; });
	MESSAGE("over 400 steps its steam's end drawn anew " << held << " times, as it is " << as_is);
	CHECK(as_is == 400);
	CHECK(held > 2);
	CHECK(held * 2 < as_is);
	lab::OpticsScene there;
	const lab::ItemView w = ends(0.0);
	lab::optics_compose(there, screen_room(false), { lab::OpticsBody{ &w, 700.0f, 100.0f, 520.0f, 800.0f } });
	REQUIRE(there.table[STEAM] > 0.0f);
	lab::OpticsScene off = there;
	off.table[STEAM + 1] -= 0.5f;
	CHECK(lab::check_O43(there, there) == "");
	CHECK(lab::check_O43(off, there).find("steam") != std::string::npos);
}

TEST_CASE("lay: a column whose colour spreads by a hair a step is drawn with the runs it had until they have moved visibly, never further than that from what is there (O43), and O43 fires past that (Stage 553)") {
	const lab::ItemView v = shown(R"({"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [20, 10], "layers": [
		{"water": {"g": 40}}, {"water": {"g": 40}, "copper_sulfate_aq": {"mol": 0.0004}}, {"water": {"g": 40}, "copper_sulfate_aq": {"mol": 0.0012}}, {"water": {"g": 40}, "copper_sulfate_aq": {"mol": 0.0014}}]})");
	REQUIRE(v.layers.size() == 4);
	const auto spread = [&](double by) {
		lab::ItemView w = v;
		for (lab::SubstanceView &s : w.layers[1].contents) {
			if (s.species.find("copper") != std::string::npos) {
				s.mol *= 1.0 + by;
				s.g *= 1.0 + by;
			}
		}
		return w;
	};
	const size_t bands = static_cast<size_t>(L::BANDS_ROW) * L::ROW;
	const auto row = [&](const lab::OpticsScene &s) { return s.rows.empty() ? std::vector<float>() : std::vector<float>(s.rows.begin() + static_cast<std::ptrdiff_t>(bands), s.rows.begin() + static_cast<std::ptrdiff_t>(bands) + L::ROW); };
	const auto [held, as_is] = drifts(300, [&](int step) { return spread(0.001 * step); }, row);
	MESSAGE("over 300 steps its column's bands drawn anew " << held << " times, as they are " << as_is);
	CHECK(as_is > 60);
	CHECK(held > 0);
	CHECK(held * 3 < as_is * 2); // (Stage 564: its colours' runs and its index's each drawn anew on their own)
	lab::OpticsScene there;
	const lab::ItemView w = spread(0.0);
	lab::optics_compose(there, screen_room(false), { lab::OpticsBody{ &w, 700.0f, 100.0f, 520.0f, 800.0f } });
	REQUIRE(there.rows[bands] >= 3.0f);
	CHECK(lab::check_O43(there, there) == "");
	lab::OpticsScene off = there;
	off.rows[bands + 1 + L::BAND_STRIDE + 5] += 0.3f;
	CHECK(lab::check_O43(off, there).find("colours") != std::string::npos);
	off = there;
	off.rows[bands + 1 + L::BAND_STRIDE + 2] += 0.01f; // (an edge: none may move)
	CHECK(lab::check_O43(off, there).find("colours") != std::string::npos);
	off = there; // (and what lies off a floor, an edge of it a tenth of a pixel away)
	off.lies[static_cast<size_t>(L::SLABS_LIE)] += 0.1 * static_cast<double>(there.table[BODY + static_cast<size_t>(L::FORM) * 4 + 1]);
	CHECK(lab::check_O43(off, there).find("off its floor") != std::string::npos);
}

TEST_CASE("lay: a haze that thickens at one height while its level creeps is drawn anew only there, never further than a colour's limit from what is there (O43), and O43 fires past that (Stage 568)") {
	lab::ItemView v = shown(R"({"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [20, 10], "contents": {"water": {"g": 150}, "calcium_carbonate": {"g": 0.02}}})");
	v.suspended = 1.0;
	v.flocs_per_ml = 0.0;
	for (lab::SubstanceView &s : v.contents) {
		if (s.phase == 's') { // (fine: grains of 20 um)
			s.size_um = 20.0;
			s.particles = static_cast<int64_t>(s.ml / (3.14159265 / 6.0 * 8.0e-9));
		}
	}
	constexpr int FROM = 40, TO = 44;
	const auto hazed = [&](double by, double risen) {
		lab::ItemView w = v;
		w.held_by_height.assign(static_cast<size_t>(L::HELD_SAMPLES), 1.0f);
		for (int k = FROM; k < TO; ++k) {
			w.held_by_height[static_cast<size_t>(k)] = static_cast<float>(1.0 + by);
		}
		w.liquid_ml += risen;
		w.condensed_ml += risen; // (what its level is read from)
		return w;
	};
	const size_t bands = static_cast<size_t>(L::BANDS_ROW) * L::ROW, floor_at = bands + static_cast<size_t>(L::HELD_FLOOR);
	const size_t per_row_at = BODY + static_cast<size_t>(L::FLOCS_DRAWN) * 4 + 3, level_at = BODY + static_cast<size_t>(L::FORM) * 4 + 2;
	const auto composed = [&](lab::OpticsScene &scene, const lab::ItemView &w, bool held) { lab::optics_compose(scene, screen_room(held), { lab::OpticsBody{ &w, 700.0f, 100.0f, 520.0f, 800.0f } }); };
	const auto profile = [&](const lab::OpticsScene &s) { return std::vector<float>(s.rows.begin() + static_cast<std::ptrdiff_t>(floor_at), s.rows.begin() + static_cast<std::ptrdiff_t>(floor_at) + 1 + L::HELD_SAMPLES); };
	lab::OpticsScene drawn, there;
	int anew = 0, crept = 0, cells = 0;
	constexpr int STEPS = 400;
	for (int step = 0; step <= STEPS; ++step) {
		const lab::ItemView w = hazed(0.005 * step, 0.01 * step);
		const std::vector<float> was = step > 0 ? profile(drawn) : std::vector<float>();
		const float level = step > 0 ? drawn.table[level_at] : 0.0f;
		composed(drawn, w, true);
		lab::OpticsScene fresh;
		composed(fresh, w, false);
		there = fresh;
		REQUIRE_MESSAGE(there.rows[floor_at] == 0.0f, "what is there is as it was before Stage 568");
		REQUIRE(drawn.rows[floor_at] > 0.0f);
		const std::string why = lab::check_O43(drawn, there);
		REQUIRE_MESSAGE(why.empty(), "step " << step << ": " << why);
		if (step == 0) {
			continue;
		}
		const std::vector<float> now = profile(drawn);
		anew += now != was ? 1 : 0;
		crept += drawn.table[level_at] != level ? 1 : 0;
		// (the cells of rows it is drawn anew on: the samples' that thickened, a sample's reach and a cell beside them)
		const double foot = static_cast<double>(now[0]), per_row = static_cast<double>(drawn.table[per_row_at]);
		const double depth = foot - static_cast<double>(there.table[level_at]), top = foot - depth * (TO + 2.5) / L::HELD_SAMPLES - L::TINT_CELL, bottom = foot - depth * (FROM - 2.5) / L::HELD_SAMPLES + L::TINT_CELL;
		CHECK(per_row * depth <= L::HELD_SAMPLES);
		for (int c = 0; now != was && c < 96; ++c) {
			if (((static_cast<uint32_t>(drawn.lies[static_cast<size_t>(L::TINTS_LIE + c / 24)]) >> (c % 24)) & 1u) == 0u) {
				continue;
			}
			const double row = (c + 0.5) * L::TINT_CELL - L::TINT_FROM;
			REQUIRE_MESSAGE((row > top && row < bottom), "step " << step << ": drawn anew at the row " << row << ", the haze thicker from " << top << " to " << bottom);
			++cells;
		}
	}
	MESSAGE("over " << STEPS << " steps what it holds up is drawn anew " << anew << " times; its level moved at " << crept);
	CHECK(crept > 20);
	CHECK(anew > 5);
	CHECK(anew * 3 < STEPS);
	CHECK(cells > 0);
	lab::OpticsScene off = drawn;
	off.rows[floor_at + 1 + 30] *= 1.5f;
	CHECK(lab::check_O43(off, there).find("holds up") != std::string::npos);
}

TEST_CASE("lay: two tubes freezing in a bath of ice and salt, seen close: every pixel that goes on as it was while their fine ice forms shows what it would read again (O48), and a fifth of them or more do (Stage 568)") {
	// (Stage 679, inbox q472 A) 72 s: its 22 gestures take a person 58 s with the panels shut behind their booknotes (the
	// hand's way through the Details booknote to stir and record), 48 s before; the 10 s over is the travel, given back so
	// the tubes are seen where they had frozen through. (Stage 1568) 82 s: Stage 1326's rest on each booknote and the panels'
	// slide add 10 s more (freezing_point's person screen time 71.1 to 81.6 s); measured on the runners (run 51946412852):
	// at 72 s no frame has a tube frozen through, at 78 s 432 do, and from 82 s the reading no longer changes
	const Close c = close_up("freezing_point", 1, 82);
	REQUIRE_MESSAGE(c.why == "", c.why);
	MESSAGE("freezing_point: ", c.held, " went on as they were; while held close, ", c.with, " pixels read where every one's colours were ", c.without, "; ", c.dry, " frames with a tube frozen through (O52)");
	CHECK(c.held * 5 > c.without);
	CHECK(c.dry > 0); // (Stage 636: a minute in, its tubes are blocks that hold no liquid: O52 held over them at every frame) // (none did: its ice changed every one's colour at every step; its frost still does, every 17 frames or so. Those still settling are read either way)
}

TEST_CASE("lay: a stirred liquid whose level creeps is drawn as it was until a part of its surface has moved a quarter of a pixel, all of it then (O43), and O43 fires past that (Stage 568)") {
	lab::ItemView v = shown(R"({"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [20, 10], "contents": {"water": {"g": 150}}})");
	const auto sunk = [&](double ml) {
		lab::ItemView w = v;
		w.liquid_ml -= ml;
		w.condensed_ml -= ml;
		return w;
	};
	const auto composed = [&](lab::OpticsScene &scene, const lab::ItemView &w, bool held) {
		lab::OpticsBody body{ &w, 700.0f, 100.0f, 520.0f, 800.0f };
		body.vortex = 0.8; // (of the largest that fits)
		lab::optics_compose(scene, screen_room(held), { body });
	};
	lab::OpticsScene drawn, there;
	int anew = 0;
	double level = 0.0, there_least = 0.0, there_most = 0.0;
	constexpr int STEPS = 600;
	for (int step = 0; step <= STEPS; ++step) {
		const lab::ItemView w = sunk(0.006 * step);
		composed(drawn, w, true);
		there = lab::OpticsScene();
		composed(there, w, false);
		const std::string why = lab::check_O43(drawn, there);
		REQUIRE_MESSAGE(why.empty(), "step " << step << ": " << why);
		REQUIRE(drawn.lies[16] > 1.0); // (a vortex centimetres deep)
		anew += step > 0 && drawn.lies[15] != level ? 1 : 0;
		level = drawn.lies[15];
		there_most = step == 0 ? there.lies[15] : std::max(there_most, there.lies[15]);
		there_least = step == 0 ? there.lies[15] : std::min(there_least, there.lies[15]);
	}
	const double gone = (there_most - there_least) / static_cast<double>(there.table[BODY + static_cast<size_t>(L::FORM) * 4 + 1]);
	MESSAGE("its level went ", gone, " px in ", STEPS, " steps, and it was drawn anew ", anew, " times");
	CHECK(gone > 2.0);
	CHECK(anew >= 2);
	CHECK(anew <= 4.0 * gone + 1.0);
	lab::OpticsScene off = drawn;
	off.lies[15] = there.lies[15] + 0.3 * static_cast<double>(there.table[BODY + static_cast<size_t>(L::FORM) * 4 + 1]);
	CHECK(lab::check_O43(off, there).find("liquid's surface") != std::string::npos);
}

TEST_CASE("lay: a frost that grows is drawn as it was until the light through it or its crystals' reach can be told from that, never further; its rings anew together (Stage 568)") {
	constexpr double PX_CM = 94.0; // (a beaker seen six times closer)
	constexpr int RINGS = 6;
	lab::coat::Texture t;
	t.kind = lab::coat::Kind::Crystals;
	// each ring's frost grows at a pace of its own, by a few per cent
	const auto grown = [&](double minutes) {
		t.rings.clear();
		for (int k = 0; k < RINGS; ++k) {
			const double g_m2 = 3.4 * minutes * (1.0 + 0.02 * k);
			lab::coat::Ring r;
			r.from = k;
			r.to = k + 1.0;
			r.r_from = r.r_to = 3.5;
			r.size = lab::coat::frost_layer_cm(g_m2);
			r.covered = lab::coat::frost_tau(g_m2);
			r.mean_stop = lab::coat::frost_stop(r.size, r.covered);
			t.rings.push_back(r);
		}
		return lab::coat::block(t, lab::coat::Placed{});
	};
	const auto at = [](const std::vector<float> &b, int ring, int k) { return static_cast<double>(b[static_cast<size_t>(lab::coat::HEAD_VECS + ring * lab::coat::RING_VECS) * 4 + static_cast<size_t>(k)]); };
	std::vector<float> drawn = grown(2.0);
	int anew = 0, apart = 0;
	constexpr int STEPS = 2000;
	for (int step = 1; step <= STEPS; ++step) {
		const std::vector<float> there = grown(2.0 + 0.002 * step), was = drawn;
		drawn = lab::coat::held(was, there, PX_CM);
		int rings = 0;
		for (int k = 0; k < RINGS; ++k) {
			rings += at(drawn, k, 4) != at(was, k, 4) ? 1 : 0;
			REQUIRE(std::abs(std::cbrt(1.0 - at(drawn, k, 7)) - std::cbrt(1.0 - at(there, k, 7))) <= 1.001 * lab::coat::HELD_LIGHT);
			REQUIRE(lab::coat::FROST_ARM_SHARE * std::abs(at(drawn, k, 4) - at(there, k, 4)) <= 1.001 * std::max(lab::coat::HELD_PX / PX_CM, lab::coat::FROST_ARM_SHARE * lab::coat::HELD_SIZE * at(drawn, k, 4)));
		}
		anew += rings > 0 ? 1 : 0;
		apart += rings > 0 && rings < RINGS ? 1 : 0;
	}
	MESSAGE("over ", STEPS, " steps its frost is drawn anew ", anew, " times, ", apart, " of them some of its rings alone");
	CHECK(anew > 5);
	CHECK(anew * 20 < STEPS);
	CHECK(apart * 4 <= anew);
}

TEST_CASE("lay: a vessel that holds no liquid lays no liquid's level nor vortex (O52), and O52 fires on one that does (Stage 636)") {
	const lab::ItemView v = shown(R"({"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [20, 10], "contents": {}})");
	lab::OpticsScene scene;
	lab::OpticsBody body{ &v, 700.0f, 100.0f, 520.0f, 800.0f };
	lab::optics_compose(scene, screen_room(false), { body });
	CHECK(lab::check_O52(scene) == "");
	const size_t block = static_cast<size_t>(L::SHAPE_BLOCK) * 4;
	size_t dry = scene.lies.size();
	for (size_t b = 0; (b + 1) * block <= scene.lies.size() && dry == scene.lies.size(); ++b) {
		dry = scene.lies[b * block + 2] > 0.5 && scene.lies[b * block + 14] < 0.5 ? b * block : dry;
	}
	REQUIRE(dry < scene.lies.size());
	for (const int k : { 15, 16, 20 }) {
		lab::OpticsScene bad = scene;
		bad.lies[dry + static_cast<size_t>(k)] = 9.25748; // (a level a block's ice and brine left it, Stage 636)
		CHECK(lab::check_O52(bad).find("O52") == 0);
	}
}
