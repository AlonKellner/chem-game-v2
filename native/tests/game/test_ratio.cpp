// A colour's change by a lattice of ratios (Stage 590; GAME_SPEC §12.3, §18: O51). A liquid whose colour moves at each step
// of the lab had every pixel of its vessel coloured again from its kept beam: fizz seen six times closer, 400,000 pixels a
// step, the lean pass 12 to 33 ms in that frame. Held here, on the CPU's frames stepping as the GPU's passes do, over a
// vessel's pixels side by side: where only colours change, one pixel in sixteen is coloured from its beam and the rest take
// its change a frame later; what they show stays near what the pixels coloured from their beams show; each is coloured
// from its beam within sixteen of its changes (O51); and O51 fires on frames whose own turns never come.
#include "lab/colour.hpp"
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <fstream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

namespace L = lab::optics_layout;

const float *body(const lab::OpticsScene &scene, int b) {
	return &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4];
}

// (as test_work.cpp's) every body's colour changed as the scene's composing changes it: its rows of light, and its content's
// tag; not the floor's
lab::OpticsScene dyed(const lab::OpticsScene &scene, float by) {
	lab::OpticsScene out = scene;
	const size_t row = static_cast<size_t>(L::ROW), set_rows = static_cast<size_t>(L::ROWS_PER_SET) * row;
	const int count = static_cast<int>(out.table[0]);
	for (int b = 0; b < count; ++b) {
		const float *at = body(scene, b);
		if (at[L::FORM * 4] == 3.0f && at[L::RECT * 4 + 2] > 1000.0f) {
			continue;
		}
		const size_t set = static_cast<size_t>(out.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::SET) * 4]);
		if ((set + 1) * set_rows <= out.rows.size()) {
			for (size_t i = 0; i < row; ++i) {
				out.rows[set * set_rows + i] *= by;
			}
		}
		out.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::IDS) * 4 + 1] += 1.0f;
	}
	return out;
}

// the largest body that bends the view: its rectangle (x, y, w, h)
void vessel(const lab::OpticsScene &scene, int out[4]) {
	double best = 0.0;
	const int count = static_cast<int>(scene.table[0]);
	for (int b = 0; b < count; ++b) {
		const float *at = body(scene, b);
		const double area = static_cast<double>(at[L::RECT * 4 + 2]) * at[L::RECT * 4 + 3];
		if (at[L::REFRACT * 4 + 3] > 0.5f && area > best) {
			best = area;
			for (int k = 0; k < 4; ++k) {
				out[k] = static_cast<int>(at[L::RECT * 4 + k]);
			}
		}
	}
}

// how far apart two linear sRGB colours look (the eye's metric on CIELAB, the room's white 1)
double looks_apart(const double a[3], const double b[3]) {
	const auto lab_of = [](const double c[3]) {
		chem::optics::Xyz xyz;
		xyz.x = 0.4124 * c[0] + 0.3576 * c[1] + 0.1805 * c[2];
		xyz.y = 0.2126 * c[0] + 0.7152 * c[1] + 0.0722 * c[2];
		xyz.z = 0.0193 * c[0] + 0.1192 * c[1] + 0.9505 * c[2];
		return lab::to_lab(xyz);
	};
	return lab::eye_difference(lab_of(a), lab_of(b));
}

struct Pair {
	int x, y, w, h;
	std::unique_ptr<lab::OpticsFrames> beam, ratio;
	Pair(const lab::OpticsScene &scene, bool blind) {
		int r[4] = { 0, 0, 0, 0 };
		vessel(scene, r);
		REQUIRE(r[2] > 16);
		// a window of 129 by 128 in the vessel's middle, from a strip of the lattice to one (RATIO_PITCH, 16), pixels side by side
		w = 129;
		h = 128;
		x = std::clamp((r[0] + r[2] / 2 - 64) / 16 * 16, 0, 1904 - 128);
		y = std::clamp(r[1] + r[3] / 2 - 64, 0, 1080 - h);
		beam = std::make_unique<lab::OpticsFrames>(x, y, w, h, 16.0, 1);
		ratio = std::make_unique<lab::OpticsFrames>(x, y, w, h, 16.0, 1);
		for (lab::OpticsFrames *f : { beam.get(), ratio.get() }) {
			f->split(true);
			f->turns(true);
		}
		ratio->ratio(true, blind);
	}
	void frame(const lab::OpticsScene &scene) {
		beam->frame(scene);
		ratio->frame(scene);
	}
	// the most and the mean of how far apart the two frames' pixels look (their estimates and histories)
	void apart(double &most, double &mean, double &fixed_most, double &fixed_mean, int &far, int &seen_far) const {
		most = mean = fixed_most = fixed_mean = 0.0;
		far = seen_far = 0;
		for (int j = 0; j < h; ++j) {
			for (int i = 0; i < w; ++i) {
				double h0[4], p0[4], a0[4], h1[4], p1[4], a1[4];
				beam->state(x + i, y + j, h0, p0, a0);
				ratio->state(x + i, y + j, h1, p1, a1);
				const double s0[3] = { p0[0] + h0[0], p0[1] + h0[1], p0[2] + h0[2] }, s1[3] = { p1[0] + h1[0], p1[1] + h1[1], p1[2] + h1[2] };
				const double d = looks_apart(s0, s1), e = looks_apart(p0, p1);
				most = std::max(most, d);
				mean += d;
				fixed_most = std::max(fixed_most, e);
				fixed_mean += e;
				far += e > 1.0 ? 1 : 0;
				seen_far += d > 1.0 ? 1 : 0;
			}
		}
		mean /= static_cast<double>(w) * h;
		fixed_mean /= static_cast<double>(w) * h;
	}
};

// a beaker of acid seen 2.4 times closer (data/plays/zoom_beaker.json), as test_grid.cpp plays it
lab::OpticsScene settled() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/zoom_beaker.json"), play, why), why);
	int n = 0;
	for (int i = 0; i < 20000 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
		if (play.mark() == "hold 2.4x" && ++n == 30) {
			return ui->optics();
		}
	}
	FAIL("the play has no hold at 2.4x");
	return {};
}

} // namespace

TEST_CASE("ratio: in a beaker seen close, where only colours change, a pixel in sixteen is coloured from its beam and the rest take their corners' change a frame later, near what their beams show, each coloured from its beam within sixteen changes (O51) (Stage 590)") {
	lab::OpticsScene scene = settled();
	Pair pair(scene, false);
	for (int f = 0; f < 12; ++f) {
		pair.frame(scene);
	}
	int64_t coloured_beam = 0, coloured_ratio = 0, ratioed = 0, waited = 0;
	double worst = 0.0, mean_sum = 0.0, fixed_worst = 0.0, fixed_sum = 0.0;
	int far_most = 0, seen_far_most = 0;
	int changes = 0;
	// a change of colour every fourth frame (a lab stepping slower than the screen), forty of them
	for (int f = 0; f < 160; ++f) {
		if (f % 4 == 0) {
			scene = dyed(scene, f % 8 == 0 ? 1.03f : 0.985f);
			++changes;
		}
		pair.frame(scene);
		REQUIRE(lab::check_O51(*pair.ratio) == "");
		coloured_beam += pair.beam->changed() - pair.beam->waiting();
		coloured_ratio += pair.ratio->changed() - pair.ratio->waiting();
		ratioed += pair.ratio->ratioed();
		waited += pair.ratio->ratio_waiting();
		if (f % 4 == 3) {
			double most = 0.0, mean = 0.0, fixed_most = 0.0, fixed_mean = 0.0;
			int far = 0, seen_far = 0;
			pair.apart(most, mean, fixed_most, fixed_mean, far, seen_far);
			seen_far_most = std::max(seen_far_most, seen_far);
			worst = std::max(worst, most);
			mean_sum += mean;
			fixed_worst = std::max(fixed_worst, fixed_most);
			fixed_sum += fixed_mean;
			far_most = std::max(far_most, far);
		}
	}
	const double pixels = static_cast<double>(pair.w) * pair.h;
	MESSAGE(pair.w, "x", pair.h, " pixels at (", pair.x, ", ", pair.y, "), ", changes, " changes: ", coloured_beam, " coloured from their beams with no lattice, ", coloured_ratio, " with it; ", ratioed, " took their corners' ratios, ", waited,
			" waited a frame for them; the most a pixel's change by ratios on end ", pair.ratio->most_streak(), "; apart from the beams' frames, the most ", worst, ", the mean ", mean_sum / changes, "; their estimates alone the most ", fixed_worst, ", the mean ", fixed_sum / changes, ", at most ", far_most, " pixels over 1; what they show, at most ", seen_far_most, " pixels over 1");
	REQUIRE(coloured_beam > static_cast<int64_t>(pixels) * changes / 4); // (the vessel changes: most of its pixels are coloured each time)
	// (a sixteenth at the corners, a sixteenth at their own turns, and the cells at the tube's walls and outline, where corners
	// differ: a narrow tube is much of them)
	CHECK(coloured_ratio * 2 < coloured_beam);
	CHECK(ratioed * 2 > coloured_beam);
	// what the ratios give an estimate is what its beam gives it, as near as the eye can tell (under 1 is the same picture);
	// what the pixels show besides holds what their points found at other frames than the beams' frames did, which in a
	// noisy pixel (a rim's, its points' noise a thousand times a settled one's) is another draw of what it converges to
	CHECK(fixed_worst < 0.5);
	CHECK(fixed_sum / changes < 0.01);
	CHECK(far_most == 0);
	CHECK(mean_sum / changes < 0.25);
	CHECK(seen_far_most * 50 < pair.w * pair.h);
	// at rest: every pixel coloured from its beam again within RATIO_EVERY changes, so after them as near as ever
	for (int k = 0; k < lab::optics_ratio_every(); ++k) {
		scene = dyed(scene, 1.0f);
		for (int f = 0; f < 4; ++f) {
			pair.frame(scene);
			REQUIRE(lab::check_O51(*pair.ratio) == "");
		}
	}
}

TEST_CASE("ratio: O51 fires on frames whose pixels' own turns never come (Stage 590)") {
	lab::OpticsScene scene = settled();
	Pair pair(scene, true);
	for (int f = 0; f < 12; ++f) {
		pair.frame(scene);
	}
	std::string found;
	for (int f = 0; f < 4 * (lab::optics_ratio_every() + 4) && found.empty(); ++f) {
		if (f % 4 == 0) {
			scene = dyed(scene, f % 8 == 0 ? 1.03f : 0.985f);
		}
		pair.frame(scene);
		found = lab::check_O51(*pair.ratio);
	}
	MESSAGE(found);
	CHECK(found.find("O51") != std::string::npos);
}
