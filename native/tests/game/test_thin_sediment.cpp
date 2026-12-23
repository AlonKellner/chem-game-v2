// A thin sediment covers by its depth (Stage 891, GAME_SPEC §11, docs/TDD_891_THIN_SEDIMENT.md): an opaque sediment
// lying level over its floor covers the share of it its grains' shadows do, not all of it from its first grain.
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <fstream>
#include <sstream>
#include <memory>
#include <string>
#include <vector>

namespace {

std::string read_bench(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	std::stringstream s;
	s << in.rdbuf();
	return s.str();
}

std::string bench(const std::string &contents) {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "celsius": 20, "at": [12, 7], "contents": )" +
		contents + "}]}";
}

struct Floor {
	double flag = 0.0; // the beaker's lie 19
	std::vector<double> shade; // the truth's brightness over its lower part, place by place
};

// the beaker's lower part (its lowest 15 %, its middle half across) as the truth has it; with `as`, its sediment's flag
// set to that first (1: covering all)
Floor floor_of(const std::string &contents, double as = -1.0) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench(contents), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	lab::OpticsScene scene = ui->optics();
	const int body = lab::optics_body(scene, "beaker");
	REQUIRE(body >= 0);
	namespace L = lab::optics_layout;
	const size_t at = static_cast<size_t>(body) * L::SHAPE_BLOCK * 4 + 19;
	if (as >= 0.0) {
		scene.lies[at] = as;
		scene.shapes[at] = static_cast<float>(as);
		scene.shapes_exact[at] = as; // (what the truth and the CPU's frames read)
	}
	Floor out;
	out.flag = scene.lies[at];
	const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS) * 4];
	for (int y = static_cast<int>(rect[1] + rect[3] * 0.85f); y <= static_cast<int>(rect[1] + rect[3]); ++y) {
		for (double across = 0.25; across <= 0.75; across += 0.05) {
			double rgb[3];
			lab::optics_truth(scene, static_cast<int>(rect[0] + rect[2] * across), y, rgb);
			out.shade.push_back(0.2126 * rgb[0] + 0.7152 * rgb[1] + 0.0722 * rgb[2]);
		}
	}
	return out;
}

} // namespace

TEST_CASE("thin sediment: a precipitate's first grains cover a share of its floor by their depth, a thick one all of it as before (Stage 891)") {
	// barium sulfate of 1 um grains (430 billion a gram) in 100 g of water: 1 g lies some 30 um deep over the beaker's floor,
	// thirty grains and more, its floor covered whole (e^-16 and past); a hundredth of that, a third of a grain's depth
	const std::string thick = R"({"barium_sulfate": {"g": 1, "particles": 430000000000}, "water": {"g": 100}})";
	const std::string thin = R"({"barium_sulfate": {"g": 0.01, "particles": 4300000000}, "water": {"g": 100}})";
	const Floor full = floor_of(thick), film = floor_of(thin), clear = floor_of(R"({"water": {"g": 100}})");
	const Floor film_whole = floor_of(thin, 1.0); // (the same film covering all of its floor: before this stage)
	// where the floor is seen (covering it whole changes the place), the film's mean between the clear floor's and the
	// whole film's
	REQUIRE(clear.shade.size() == film.shade.size());
	REQUIRE(clear.shade.size() == film_whole.shade.size());
	double c = 0.0, f = 0.0, w = 0.0;
	int seen = 0;
	for (size_t k = 0; k < clear.shade.size(); ++k) {
		if (std::fabs(clear.shade[k] - film_whole.shade[k]) > 0.02) {
			c += clear.shade[k];
			f += film.shade[k];
			w += film_whole.shade[k];
			++seen;
		}
	}
	MESSAGE("flags: thick " << full.flag << ", thin " << film.flag << "; at the " << seen << " places the floor is seen, its mean shade: clear " << c / std::max(seen, 1) << ", thin "
			<< f / std::max(seen, 1) << ", thin covering all " << w / std::max(seen, 1));
	CHECK(full.flag == 1.0); // (as before, bit for bit)
	CHECK(film.flag > 1.0);
	CHECK(film.flag < 1.49); // (some of it covered)
	CHECK(clear.flag == 0.0);
	REQUIRE(seen >= 10);
	CHECK(f > std::min(c, w));
	CHECK(f < std::max(c, w));
	CHECK(f != w);
}

TEST_CASE("thin sediment: fizz's flask with its first malachite shows its floor through the film (Stage 891)") {
	// a pinch of malachite tipped into the acid: its film's flag, and the flask's lower part as the truth has it, against
	// the same film covering its floor whole and the flask before
	namespace L = lab::optics_layout;
	const auto look = [&](double g, double as) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(read_bench("data/benches/fizz.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		for (int k = 0; k < 5; ++k) {
			ui->frame(1.0 / 60.0);
		}
		if (g > 0.0) {
			REQUIRE_MESSAGE(ui->lab().command(R"({"do": "tip", "from": "jar", "to": "flask", "g": )" + std::to_string(g) + "}", why), why);
			ui->frame(1.0 / 60.0);
		}
		lab::OpticsScene scene = ui->optics();
		const int body = lab::optics_body(scene, "flask");
		REQUIRE(body >= 0);
		const size_t at = static_cast<size_t>(body) * L::SHAPE_BLOCK * 4 + 19;
		if (as >= 0.0) {
			scene.lies[at] = as;
			scene.shapes[at] = static_cast<float>(as);
		scene.shapes_exact[at] = as; // (what the truth and the CPU's frames read)
		}
		Floor out;
		out.flag = scene.lies[at];
		const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS) * 4];
		// (the pass's own frames over its lower part, settled: the floor is seen where its rays end in it)
		const int x0 = static_cast<int>(rect[0]), y0 = static_cast<int>(rect[1] + rect[3] * 0.7f), w = static_cast<int>(rect[2]) + 1, h = static_cast<int>(rect[3] * 0.3f) + 1;
		lab::OpticsFrames frames(x0, y0, w, h);
		for (int k = 0; k < 24; ++k) {
			frames.frame(scene);
		}
		for (int y = y0; y < y0 + h; ++y) {
			for (int x = x0; x < x0 + w; ++x) {
				double rgba[4];
				frames.shown(scene, x, y, rgba);
				out.shade.push_back(0.2126 * rgba[0] + 0.7152 * rgba[1] + 0.0722 * rgba[2]);
			}
		}
		return out;
	};
	const Floor film = look(0.02, -1.0), whole = look(0.02, 1.0);
	MESSAGE("fizz's film: flag " << film.flag);
	REQUIRE(film.flag > 1.0);
	REQUIRE(film.shade.size() == whole.shade.size());
	double f = 0.0, w = 0.0;
	int seen = 0;
	for (size_t k = 0; k < film.shade.size(); ++k) {
		if (std::fabs(film.shade[k] - whole.shade[k]) > 1e-4) {
			f += film.shade[k];
			w += whole.shade[k];
			++seen;
		}
	}
	MESSAGE("fizz's floor: " << seen << " of " << film.shade.size() << " places differ; the film's mean " << f / std::max(seen, 1) << ", covering all " << w / std::max(seen, 1));
	CHECK(seen > 0);
	const Floor none = look(0.02, 0.0), before = look(0.0, -1.0);
	int differ_none = 0, differ_before = 0;
	for (size_t k = 0; k < film.shade.size(); ++k) {
		differ_none += std::fabs(none.shade[k] - whole.shade[k]) > 1e-4 ? 1 : 0;
		differ_before += k < before.shade.size() && std::fabs(before.shade[k] - film.shade[k]) > 1e-4 ? 1 : 0;
	}
	MESSAGE("fizz's floor: no sediment against covered whole: " << differ_none << " places differ; before the tip against the film: " << differ_before << " (of " << before.shade.size() << ")");
}

