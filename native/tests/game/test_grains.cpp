// A heap's grains drawn (Stage 1492, docs/TDD_1492_GRAINS.md; GAME_SPEC §12 "A heap drawn as its grains", §9 Sizes):
// a heap or a sediment is drawn as a lattice of its grains, each its solid's own size and habit, its faces turned and lit
// as Stage 584's faces are; grains under half a pixel are read as their mean, today's flat colour. Written before the
// build (the stage's failing tests): the first and third fail on today's code, where every heap is one flat colour.
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

constexpr double PI = 3.14159265358979323846;
constexpr double SALT_G = 20.0; // a heap of table salt, 20 g, dry in a 250 mL beaker (some 2 cm high, 6 across)
constexpr double SALT_DENSITY = 2.165; // g/cm^3 (data/species.json's sodium_chloride)

std::string bench(const std::string &contents) {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "celsius": 20, "at": [12, 7], "contents": )" +
		contents + "}]}";
}

std::string salt(int64_t particles) {
	return R"({"sodium_chloride": {"g": )" + std::to_string(SALT_G) + R"(, "particles": )" + std::to_string(particles) + "}}";
}

// the grains of the salt's mean diameter `d_cm` (equal spheres, GAME_SPEC §9: its volume shared among them)
int64_t salt_particles(double d_cm) {
	return static_cast<int64_t>(std::llround(SALT_G / (SALT_DENSITY * PI / 6.0 * d_cm * d_cm * d_cm)));
}

// What the pass draws across the heap's face: a window of rows and columns inside it, each pixel's luminance (sRGB-encoded)
struct Face {
	double cm_per_px = 0.0;
	double height_px = 0.0, foot_px = 0.0; // its heap's top over its floor, its foot from its axis (FORM w, MORE z)
	int x0 = 0, y0 = 0, w = 0, h = 0;
	std::vector<double> lum; // h rows of w
	double at(int x, int y) const {
		return lum[static_cast<size_t>(y * w + x)];
	}
};

// the beaker's heap as the pass draws it: half its height over its base, within a third of its foot of its axis (all of
// it the heap's front face, clear of its floor's glass and of its rim)
Face face_of(const std::string &contents) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench(contents), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int k = 0; k < 30; ++k) {
		ui->frame(1.0 / 60.0); // (SM1: what was set out drawn as it comes, then settled)
	}
	const lab::OpticsScene scene = ui->optics();
	namespace L = lab::optics_layout;
	const int b = lab::optics_body(scene, "beaker");
	REQUIRE(b >= 0);
	const auto vec = [&](int k, int part) { return static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + k) * 4 + static_cast<size_t>(part)]); };
	Face f;
	f.cm_per_px = vec(L::FORM, 1);
	f.height_px = vec(L::FORM, 3);
	f.foot_px = vec(L::MORE, 2);
	REQUIRE(f.height_px > 20.0); // (a heap tall enough to read its face)
	REQUIRE(f.foot_px > 20.0);
	const double axis = vec(L::RECT, 0) + 0.5 * vec(L::RECT, 2), base = vec(L::RECT, 1) + vec(L::RECT, 3);
	f.w = static_cast<int>(2.0 * 0.3 * f.foot_px);
	f.h = 5;
	f.x0 = static_cast<int>(axis - 0.3 * f.foot_px);
	f.y0 = static_cast<int>(base - 0.5 * f.height_px) - f.h / 2;
	f.lum.resize(static_cast<size_t>(f.w * f.h));
	for (int y = 0; y < f.h; ++y) {
		for (int x = 0; x < f.w; ++x) {
			double rgba[4];
			lab::optics_pixel(scene, f.x0 + x, f.y0 + y, rgba);
			f.lum[static_cast<size_t>(y * f.w + x)] = 0.2126 * rgba[0] + 0.7152 * rgba[1] + 0.0722 * rgba[2];
		}
	}
	return f;
}

// its contrast at the grain's scale: the RMS of each pixel against the mean of its two neighbours `s` pixels either side
// along its row (a second difference: the heap's own smooth shading, a few per cent across its face, gives next to none)
double contrast(const Face &f, int s) {
	double sum = 0.0;
	int n = 0;
	for (int y = 0; y < f.h; ++y) {
		for (int x = s; x + s < f.w; ++x) {
			const double r = f.at(x, y) - 0.5 * (f.at(x - s, y) + f.at(x + s, y));
			sum += r * r;
			++n;
		}
	}
	return n > 0 ? std::sqrt(sum / n) : 0.0;
}

double mean(const Face &f) {
	double sum = 0.0;
	for (const double v : f.lum) {
		sum += v;
	}
	return f.lum.empty() ? 0.0 : sum / static_cast<double>(f.lum.size());
}

// the RMS of two faces' pixels' differences (the same window)
double moved(const Face &a, const Face &b) {
	REQUIRE(a.lum.size() == b.lum.size());
	double sum = 0.0;
	for (size_t i = 0; i < a.lum.size(); ++i) {
		sum += (a.lum[i] - b.lum[i]) * (a.lum[i] - b.lum[i]);
	}
	return a.lum.empty() ? 0.0 : std::sqrt(sum / static_cast<double>(a.lum.size()));
}

// (design, the look's to tune) the least contrast a heap of grains five pixels across shows on the eye's luminance, and
// the most a heap of powder far under a pixel may
constexpr double GRAINS_SEEN = 0.02, POWDER_FLAT = 0.002;
constexpr double GRAIN_PX = 5.0;

nlohmann::json read_json(const std::string &path) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + path);
	REQUIRE_MESSAGE(in.good(), path);
	std::stringstream text;
	text << in.rdbuf();
	return nlohmann::json::parse(text.str());
}

// every solid species a bench in data/benches sets out by its grams (a heap or a sediment it may be drawn as)
void solids_set_out(const nlohmann::json &j, const std::set<std::string> &solids, std::set<std::string> &out) {
	if (j.is_object()) {
		for (auto it = j.begin(); it != j.end(); ++it) {
			if (solids.count(it.key()) > 0 && it.value().is_object() && it.value().contains("g")) {
				out.insert(it.key());
			}
			solids_set_out(it.value(), solids, out);
		}
	} else if (j.is_array()) {
		for (const nlohmann::json &e : j) {
			solids_set_out(e, solids, out);
		}
	}
}

} // namespace

TEST_CASE("grains: a heap of salt grains five pixels across shows them: its face varies at the grain's scale; the same salt as a powder far under a pixel is as flat as before, its mean the same (Stage 1492)") {
	// the view as the bench opens it (fitted to its beaker): read once, so the coarse heap's grains are GRAIN_PX across
	const Face powder = face_of(salt(10000000000)); // (12 um grains: under a quarter of a pixel even at 16x)
	const double d_cm = GRAIN_PX * powder.cm_per_px;
	const Face coarse = face_of(salt(salt_particles(d_cm)));
	const int s = static_cast<int>(std::lround(GRAIN_PX));
	MESSAGE("view " << 1.0 / powder.cm_per_px << " px/cm; the heap " << coarse.height_px << " px high, its foot " << coarse.foot_px << " px; grains " << 1e4 * d_cm << " um (" << salt_particles(d_cm)
					<< "); contrast at " << s << " px: coarse " << contrast(coarse, s) << ", powder " << contrast(powder, s) << "; means " << mean(coarse) << ", " << mean(powder));
	CHECK(coarse.height_px == doctest::Approx(powder.height_px).epsilon(1e-6)); // (the same heap: its bulk is its grams')
	CHECK(contrast(powder, s) < POWDER_FLAT); // (powder: flat, as today)
	CHECK(contrast(coarse, s) > GRAINS_SEEN); // (fails today: every heap one flat colour)
	CHECK(contrast(coarse, s) > 10.0 * contrast(powder, s));
	// O54: the grains keep the solid's colour on the mean (a texture moves light about the face, it makes none): within 3 %
	CHECK(mean(coarse) == doctest::Approx(mean(powder)).epsilon(0.03));
}

TEST_CASE("grains: grains grown by 3 % move the heap's face by little against their own contrast: no grain is placed anew as they grow (SM1) (Stage 1492)") {
	const Face powder = face_of(salt(10000000000));
	const double d_cm = GRAIN_PX * powder.cm_per_px;
	const Face before = face_of(salt(salt_particles(d_cm)));
	const Face after = face_of(salt(salt_particles(1.03 * d_cm)));
	const int s = static_cast<int>(std::lround(GRAIN_PX));
	MESSAGE("contrast " << contrast(before, s) << ", moved by 3 % growth " << moved(before, after));
	REQUIRE(contrast(before, s) > GRAINS_SEEN); // (fails today: nothing to move)
	CHECK(moved(before, after) < 0.35 * contrast(before, s));
}

TEST_CASE("grains: every solid a bench sets out has its crystal habit in data/grains.json, or is told there as drawn no grains, with why (Stage 1492)") {
	std::set<std::string> solids;
	for (const nlohmann::json &s : read_json("data/species.json")["species"]) {
		if (s.value("phase", "") == "s") {
			solids.insert(s["id"].get<std::string>());
		}
	}
	std::set<std::string> set_out;
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/benches")) {
		if (f.path().extension() == ".json") {
			std::ifstream in(f.path());
			std::stringstream text;
			text << in.rdbuf();
			solids_set_out(nlohmann::json::parse(text.str()), solids, set_out);
		}
	}
	REQUIRE(set_out.count("sodium_chloride") == 1);
	const nlohmann::json grains = read_json("data/grains.json");
	const nlohmann::json habits = grains.value("habit", nlohmann::json::object()), none = grains.value("habit_none", nlohmann::json::object());
	const std::set<std::string> shapes = { "cube", "prism", "plate", "needle", "rhomb", "round" };
	std::string missing;
	for (const std::string &sp : set_out) {
		if (habits.contains(sp)) {
			const nlohmann::json &h = habits[sp];
			CHECK_MESSAGE(shapes.count(h.value("shape", "")) == 1, sp);
			CHECK_MESSAGE(h.value("aspect", 0.0) > 0.0, sp); // (its length over its width: a needle's over 1, a plate's under)
			CHECK_MESSAGE(h.value("faceted", -1.0) >= 0.0, sp); // (0 a rounded grain, 1 a crystal's flat faces)
			CHECK_MESSAGE(h.value("faceted", 2.0) <= 1.0, sp);
		} else if (!(none.contains(sp) && none[sp].is_string() && !none[sp].get<std::string>().empty())) {
			missing += " " + sp;
		}
	}
	MESSAGE(set_out.size() << " solids set out; with no habit and no reason:" << missing);
	CHECK(missing.empty()); // (fails today: data/grains.json has no habit table)
}
