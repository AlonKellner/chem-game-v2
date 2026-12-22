// Side by side on the screen (GAME_SPEC §12, Stage 112): a split vessel is drawn as its two columns, each side's bands
// its own layers' colours, the side a ray crosses picked in the vessel's own frame; the pass's own colour the truth's
// on each side (O2), and the scene's rows in their ranges (O1).
#include "lab/colour.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <memory>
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

struct Picture {
	const lab::OpticsScene *scene = nullptr;
	int body = -1;
	float left = 0, width = 0, floor_y = 0, surface = 0;
	lab::CieLab at(double across, double up) const { // across from the middle (-0.5 to 0.5 of its width), up from the floor (0 to 1 of the liquid)
		double rgb[3];
		const int x = static_cast<int>(left + width * (0.5 + across)), y = static_cast<int>(floor_y - up * (floor_y - surface));
		lab::optics_truth(*scene, x, y, rgb);
		return lab::to_lab(chem::optics::Xyz{ 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2], 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2],
				0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2] });
	}
	std::string o2(double across, double up) const {
		return lab::check_O2(*scene, static_cast<int>(left + width * (0.5 + across)), static_cast<int>(floor_y - up * (floor_y - surface)));
	}
};

Picture picture(const lab::OpticsScene &scene, const std::string &id) {
	namespace L = lab::optics_layout;
	Picture p;
	p.scene = &scene;
	p.body = lab::optics_body(scene, id);
	REQUIRE(p.body >= 0);
	const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + p.body * L::BODY_VECS) * 4];
	const float *form = &scene.table[static_cast<size_t>(L::HEADER_VECS + p.body * L::BODY_VECS + L::FORM) * 4];
	p.left = rect[0];
	p.width = rect[2];
	p.floor_y = rect[1] + rect[3] - scene.table[static_cast<size_t>(L::HEADER_VECS + p.body * L::BODY_VECS + L::REFRACT) * 4 + 2] / form[1];
	p.surface = form[2];
	return p;
}

} // namespace

TEST_CASE("sides: on the screen a split vessel is its two columns, the blue on its left and the water on its right, the pass's own the truth's (Stage 112)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/sides.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(0.0);
	{
		const lab::OpticsScene &scene = ui->optics();
		REQUIRE(lab::check_O1(scene) == "");
		const Picture p = picture(scene, "split");
		namespace L = lab::optics_layout;
		const int set = static_cast<int>(scene.table[static_cast<size_t>(L::HEADER_VECS + p.body * L::BODY_VECS + L::SET) * 4]);
		CHECK(scene.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::BANDS_ROW) * L::ROW + L::ROW - 1)] > 0.0f); // its right's table
		const lab::CieLab blue = p.at(-0.2, 0.5), clear = p.at(0.2, 0.5);
		MESSAGE("set out: the left L* " << blue.l << " a* " << blue.a << " b* " << blue.b << "; the right L* " << clear.l << " a* " << clear.a << " b* " << clear.b);
		CHECK(blue.b < -10.0);
		CHECK(clear.b > blue.b + 10.0);
		CHECK(clear.l > blue.l + 5.0);
		CHECK(p.o2(-0.2, 0.5) == "");
		CHECK(p.o2(0.2, 0.5) == "");
	}
	// five seconds on: the blue under the water on both sides (and the screen on for the 0.3 s a layer it had not shown
	// takes to come in, Stage 666)
	REQUIRE_MESSAGE(ui->lab().advance(60 * 5, why), why);
	for (int k = 0; k < 20; ++k) {
		ui->frame(1.0 / 60.0);
	}
	{
		const lab::OpticsScene &scene = ui->optics();
		REQUIRE(lab::check_O1(scene) == "");
		const Picture p = picture(scene, "split");
		const lab::CieLab low = p.at(0.2, 0.15), high = p.at(0.2, 0.85);
		MESSAGE("five seconds on, the right: low L* " << low.l << " b* " << low.b << "; high L* " << high.l << " b* " << high.b);
		CHECK(low.b < high.b - 5.0);
		CHECK(p.o2(0.2, 0.15) == "");
		CHECK(p.o2(-0.2, 0.85) == "");
	}
}

TEST_CASE("sides: on the screen the divider bench shows both gradients at once: green over blue on the left, the water clear on the right, the pass's own the truth's (Stage 112)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/divider.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(0.0);
	const lab::OpticsScene &scene = ui->optics();
	REQUIRE(lab::check_O1(scene) == "");
	const Picture p = picture(scene, "beaker");
	const lab::CieLab green = p.at(-0.2, 0.8), blue = p.at(-0.2, 0.2), clear = p.at(0.2, 0.5);
	MESSAGE("the left high L* " << green.l << " a* " << green.a << " b* " << green.b << "; low L* " << blue.l << " a* " << blue.a << " b* " << blue.b << "; the right L* " << clear.l << " a* " << clear.a
								<< " b* " << clear.b);
	CHECK(green.a < -3.0); // green
	CHECK(blue.b < -10.0); // blue
	CHECK(green.b > blue.b + 5.0);
	CHECK(clear.l > std::max(green.l, blue.l) + 5.0); // the water, clear
	for (const auto [across, up] : { std::pair{ -0.2, 0.8 }, std::pair{ -0.2, 0.2 }, std::pair{ 0.2, 0.5 } }) {
		CHECK(p.o2(across, up) == "");
	}
}

TEST_CASE("sides: on the screen what diffuses through a divider tints the water beside it, fading away from it as its error-function profile; the pass's own the truth's (Stage 112)") {
	std::string why;
	// (the divider's bench at 28 x 15, drawn at the scale the profile was measured in pixels at: its 1.2 mm is 1.4 px
	// there, and under one at the default bench's half scale, where its tint is a pixel wide; Stage 134)
	std::string bench = read("data/benches/divider.json");
	for (const auto &[from, to] : { std::pair{ R"("grid": [56, 30])", R"("grid": [28, 15])" }, std::pair{ R"("at": [27, 22])", R"("at": [13, 7])" } }) {
		REQUIRE(bench.find(from) != std::string::npos);
		bench.replace(bench.find(from), std::string(from).size(), to);
	}
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().advance(60 * 600, why), why); // ten minutes
	ui->frame(0.0);
	const lab::OpticsScene &scene = ui->optics();
	REQUIRE(lab::check_O1(scene) == "");
	const lab::ItemView v = [&] {
		for (const lab::ItemView &x : ui->lab().view().items) {
			if (x.id == "beaker") {
				return x;
			}
		}
		FAIL("no beaker");
		return lab::ItemView{};
	}();
	MESSAGE("ten minutes on: the profile's scale " << v.across_mm << " mm, the share of the difference in each side's liquid " << v.across_left);
	REQUIRE(v.across_mm > 0.5);
	const Picture p = picture(scene, "beaker");
	const double px = 1.0 / p.width; // (a pixel, as a share of its width)
	// low, in the blue's height: just right of the divider the water is the bluer, a few pixels on clear
	const lab::CieLab near = p.at(1.5 * px, 0.2), far = p.at(0.25, 0.2), left = p.at(-1.5 * px, 0.2), deep = p.at(-0.25, 0.2);
	MESSAGE("by the divider, its right b* " << near.b << " against " << far.b << " further on; its left b* " << left.b << " against " << deep.b);
	CHECK(near.b < far.b - 0.5); // (its left's own paling, a twentieth, is less than its path's change across: not held to)
	CHECK(p.o2(1.5 * px, 0.2) == "");
	CHECK(p.o2(-1.5 * px, 0.2) == "");
}
