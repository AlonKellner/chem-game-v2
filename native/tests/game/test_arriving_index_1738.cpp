// (Stage 1738, GAME_SPEC §12.3) A liquid drawn while it comes in, goes out or turns another has what it takes beyond its
// liquids' own volumes scaled with them. Ethanol and water take less, mixed: that was drawn whole over a liquid just begun,
// the index's root was of a number under nought, and a ray through it landed nowhere (the walk of ammine crashed on it).
#include "lab/optics_scene.hpp"
#include "lab/glassware.hpp"
#include "lab/ui.hpp"
#include "lab/tables.hpp"
#include "chem/species.hpp"
#include "chem/optics.hpp"
#include <doctest/doctest.h>
#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace {

namespace L = lab::optics_layout;

using Curve = std::vector<double>; // an index a nanometre from 380 to 780

// each vessel's liquid's index as the scene has it, a curve a vessel; `numbers`: whether every number of the scene is one
std::vector<Curve> curves(const lab::OpticsScene &scene, bool &numbers) {
	const auto held = [&](const auto &of) {
		for (const auto x : of) {
			numbers = numbers && std::isfinite(static_cast<double>(x));
		}
	};
	held(scene.table);
	held(scene.rows);
	held(scene.shapes_exact);
	std::vector<Curve> out;
	for (int b = 0; b < static_cast<int>(scene.table[0]); ++b) {
		const float *t = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4];
		const size_t row = (static_cast<size_t>(t[L::SET * 4]) * L::ROWS_PER_SET + 3) * L::ROW;
		if (t[L::FORM * 4] < 0.5f && scene.rows[row] != 1.0f) { // (a vessel's; 1: nothing that bends)
			out.emplace_back(scene.rows.begin() + static_cast<std::ptrdiff_t>(row), scene.rows.begin() + static_cast<std::ptrdiff_t>(row) + L::ROW);
		}
	}
	return out;
}

// The law. A liquid drawn is nothing but what it is made of: at every wavelength its index lies between the least and the
// greatest of its pure liquids' and, where it holds a solute, of the solution's own at rest. A mixture that takes a share s
// less than its parts is denser by it: by Lorentz and Lorenz its L = (n^2 - 1) / (n^2 + 2) is up to 1 / (1 - s) times theirs,
// so its n up to s L (n^2 + 2)^2 / 6n over them (to first order; twice s, for the mixtures on the way, which shrink more than
// the two they lie between). As much under them where it takes more. Set before any number was read
struct Law {
	Curve least, most;
	void with(const Curve &n) {
		for (size_t i = 0; i < L::ROW; ++i) {
			least[i] = std::min(least[i], n[i]);
			most[i] = std::max(most[i], n[i]);
		}
	}
	double over(const Curve &n, double s) const { // how far outside it a curve goes (under nought: within)
		double worst = -1.0;
		for (size_t i = 0; i < L::ROW; ++i) {
			const double m = most[i], room = 2.0 * s * (m * m - 1.0) * (m * m + 2.0) / (6.0 * m);
			worst = std::max({ worst, n[i] - m - room, least[i] - n[i] - room, std::isfinite(n[i]) ? -1.0 : 1.0e9 });
		}
		return worst;
	}
};

// (Stage 1962, GAME_SPEC §12.3 "A thin film seen") in a vessel that was empty the liquid is a film at first, under ten wavelengths
// deep: it bends by k 64ths of its refraction. Its index is then such a share, one and the same at every wavelength, of one within
// the law, for as long as FILM_S: taken whole again here, by the share that brings it nearest to the law
constexpr double FILM_S = 0.010;
double film_over(const Law &law, const Curve &n, double s) {
	double least = law.over(n, s);
	for (int k = 1; k < 64; ++k) {
		Curve whole = n;
		for (double &x : whole) {
			x = 1.0 + (x - 1.0) * 64.0 / k;
		}
		least = std::min(least, law.over(whole, s));
	}
	return least;
}

struct Play {
	std::string called, mix, holds, command;
	std::vector<const char *> liquids;
};

} // namespace

TEST_CASE("a liquid drawn as it is poured keeps, at every moment, an index between those of what it is made of (Stage 1738)") {
	const std::string pour = R"({"do": "pour", "from": "mix", "to": "cup", "ml": 20})", all = R"({"do": "pour", "from": "mix", "to": "cup", "all": true})";
	const std::string spirit = R"({"water": {"g": 20}, "ethanol": {"g": 16}})", acetone = R"({"water": {"g": 20}, "acetone": {"g": 16}})", brine = R"({"water": {"g": 40}, "sodium_chloride": {"g": 12}})";
	const std::vector<Play> plays = {
		{ "ethanol and water into an empty beaker", spirit, "{}", pour, { "water", "ethanol" } },
		{ "all of it", spirit, "{}", all, { "water", "ethanol" } },
		{ "ethanol and water onto a little water", spirit, R"({"water": {"g": 1}})", pour, { "water", "ethanol" } },
		{ "acetone and water into an empty beaker", acetone, "{}", pour, { "water", "acetone" } },
		{ "strong brine, which takes more than its parts, into an empty beaker", brine, "{}", pour, { "water" } },
		{ "strong brine onto a little water", brine, R"({"water": {"g": 1}})", pour, { "water" } },
	};
	const chem::SpeciesTable &table = lab::builtin_table();
	for (const Play &play : plays) {
		CAPTURE(play.called);
		std::string why;
		const std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "seed": 1, "room": {"celsius": 20, "air_mol": 1000}, "items": [
			{"id": "mix", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [20, 9], "contents": )" + play.mix + R"(},
			{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [32, 9], "contents": )" + play.holds + "}]}", why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "stir", "vessel": "mix", "on": true})", why), why);
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "wait", "seconds": 120})", why), why); // (the salt dissolved)
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "stir", "vessel": "mix", "on": false})", why), why);
		for (int k = 0; k < 60; ++k) {
			ui->frame(1.0 / 60.0);
		}
		bool numbers = true;
		Law law{ Curve(L::ROW, 1.0e9), Curve(L::ROW, -1.0e9) };
		for (const char *liquid : play.liquids) {
			const chem::optics::Spectrum &n = table.media().refractive_index(table.find(liquid));
			law.with(Curve(n.begin(), n.end()));
		}
		double s = 0.0;
		for (const lab::ItemView &v : ui->lab().view().items) {
			s = v.liquid_ml > 0.0 ? std::max(s, std::fabs(v.solutes_mixing_ml + v.liquids_mixing_ml) / v.liquid_ml) : s;
		}
		REQUIRE(s > 1.0e-4); // (it does take more or less than its parts: else nothing is held here)
		if (play.liquids.size() == 1) {
			for (const Curve &n : curves(ui->optics(), numbers)) {
				law.with(n);
			}
		}
		REQUIRE_MESSAGE(ui->lab().command(play.command, why), why);
		double worst = -1.0, worst_at = 0.0;
		for (int k = 1; k <= 400; ++k) { // (0.4 s by the millisecond: on the base the index was no number for some four)
			ui->frame(0.001);
			for (const Curve &n : curves(ui->optics(), numbers)) {
				const bool film = play.holds == "{}" && k * 0.001 <= FILM_S && std::any_of(n.begin(), n.end(), [](double x) { return x != 1.0; });
				if (const double over = film ? film_over(law, n, s) : law.over(n, s); over > worst) {
					worst = over;
					worst_at = k * 0.001;
				}
			}
		}
		MESSAGE(play.called << ": it takes " << 100.0 * s << " % more or less than its parts; at its worst, at " << worst_at << " s, its index is " << worst << " past the law");
		CHECK(numbers);
		CHECK(worst <= 1.0e-4); // (the shares' rounding, to a ten-thousandth: add_solutes)
	}
}

// A liquid comes in from nothing with all it has dissolved, and goes so (GAME_SPEC §12.8, SM1). What it has dissolved takes room
// of its own: left whole over a liquid just begun it stood on the floor at once as deep as that (50 mL of 1 M ammonia: a
// millilitre, over crystals seen until then), and an emptied vessel's level fell by it at once. At
// that first moment neither surface has moved by a pixel (water alone, which has nothing dissolved, by half of one).
TEST_CASE("a liquid that comes in at once rises from the floor with all it has dissolved, and one that goes at once goes from where it stood (Stage 1738)") {
	const std::string water = R"({"water": {"g": 50}})", brine = R"({"water": {"g": 40}, "sodium_chloride": {"g": 12}})", ammonia = R"({"water": {"g": 50}, "ammonia_aq": {"mol": 0.2}})";
	for (const std::string &mix : { water, brine, ammonia }) {
		CAPTURE(mix);
		std::string why;
		const std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "seed": 1, "room": {"celsius": 20, "air_mol": 1000}, "items": [
			{"id": "mix", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [20, 9], "contents": )" + mix + R"(},
			{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [32, 9], "contents": {}}]})", why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "stir", "vessel": "mix", "on": true})", why), why);
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "wait", "seconds": 120})", why), why); // (the salt dissolved)
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "stir", "vessel": "mix", "on": false})", why), why);
		for (int k = 0; k < 120; ++k) {
			ui->frame(1.0 / 60.0);
		}
		// (a body's liquid's level, cm in its own frame; none: -1)
		double px_cm = 0.0;
		const auto level = [&](const char *who) {
			const lab::OpticsScene &scene = ui->optics();
			const int body = lab::optics_body(scene, who);
			REQUIRE(body >= 0);
			px_cm = static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::FORM) * 4 + 1]);
			const double *lie = &scene.lies[static_cast<size_t>(body) * L::SHAPE_BLOCK * 4];
			return lie[14] > 0.5 ? lie[15] : -1.0;
		};
		const double stood = level("mix"), floor = lab::glass::find("beaker", 250.0)->floor;
		REQUIRE(stood > floor);
		REQUIRE(level("cup") < 0.0);
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "pour", "from": "mix", "to": "cup", "all": true})", why), why);
		ui->frame(0.0003); // (a thousandth of the time it takes to come: 3e-6 of it is in)
		const double risen = std::max(level("cup") - floor, 0.0), gone = stood - level("mix");
		MESSAGE("a pixel is " << px_cm << " cm; at its first moment the cup's stands " << risen << " cm deep, and " << gone << " cm of its own " << stood - floor << " are gone");
		REQUIRE(px_cm > 0.0);
		CHECK(risen < px_cm);
		CHECK(std::fabs(gone) < px_cm);
	}
}
