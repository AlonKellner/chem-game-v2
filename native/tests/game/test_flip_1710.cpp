// (Stage 1710, GAME_SPEC §12.3, §18 SM1) a beaker's contents flipped between dark and clear blue in one frame: the dew on
// its glass was met at its axis' plane where it was held off its layer's (quota), and what a stirred liquid held up was
// drawn as the lab had it after a pour, its level still high (separate)
#include "lab/colour.hpp"
#include "lab/optics_scene.hpp"
#include "lab/smooth.hpp"
#include "lab/verify.hpp"
#include "pupil.hpp"
#include <doctest/doctest.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

namespace L = lab::optics_layout;

lab::OpticsRoom room() {
	lab::OpticsRoom r;
	r.w = 1920.0f;
	r.h = 1080.0f;
	return r;
}

// a beaker's numbers in a scene (the body its item's id names; none: it is not there)
struct Seen {
	float x = 0.0f, foot = 0.0f;
	float held = 0.0f; // what its liquid holds up, seen through its depth: the haze by the rows from its level to its foot
	double depth = 0.0;
};
std::optional<Seen> seen(const lab::OpticsScene &scene, float id) {
	const int count = static_cast<int>(scene.table[0]);
	for (int b = 0; b < count; ++b) {
		const float *t = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4];
		if (t[L::IDS * 4] == id) {
			return Seen{ t[0], t[1] + t[3], t[L::MORE * 4] * (t[1] + t[3] - t[L::FORM * 4 + 2]), scene.shapes_exact[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4 + L::DEPTH_LIE] };
		}
	}
	return std::nullopt;
}

} // namespace

// What lies on a vessel's glass is met where the line of sight meets that glass, at whatever depth the vessel is held: a
// band drawn over a beaker's opaque crystals is the same band at rest and five pixels in front of or behind its layer's
// plane. On the base every ray that ended in the crystals before the axis' plane passed the band by.
TEST_CASE("a print on a beaker's glass over its crystals is drawn alike on its layer's plane and a little off it, by the pass and by the truth (Stage 1710)") {
	std::string why;
	const std::unique_ptr<lab::Lab> l = lab::Lab::open(R"({"format": "chem-bench/2", "room": {"celsius": 25, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [20, 10], "contents": {"copper_sulfate_pentahydrate": {"g": 150, "particles": 100000}, "water": {"g": 5}}}]})", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	const lab::ItemView beaker = l->view().items.front();
	lab::OpticsPrint band;
	band.strokes = { { 720.0f, 850.0f, 980.0f, 850.0f, 8.0f, 0.0f, 0.0f, 0.0f } };
	band.hash = 1;
	const auto scene = [&](float depth, bool printed) {
		lab::OpticsBody b{ &beaker, 700.0f, 500.0f, 300.0f, 380.0f };
		b.depth = depth;
		lab::OpticsBody p;
		p.shape = lab::OpticsBody::Print;
		p.print = &band;
		p.surface = "burner_metal";
		p.x = 712.0f;
		p.y = 842.0f;
		p.w = 276.0f;
		p.h = 16.0f;
		p.id = 7;
		p.depth = depth;
		lab::OpticsScene out;
		lab::optics_compose(out, room(), printed ? std::vector<lab::OpticsBody>{ b, p } : std::vector<lab::OpticsBody>{ b });
		return out;
	};
	const auto apart = [&](const lab::OpticsScene &a, const lab::OpticsScene &b, bool truth) {
		int n = 0;
		for (int x = 780; x < 920; x += 10) {
			double p[3], q[3];
			truth ? lab::optics_truth(a, x, 850, p) : lab::smooth_first(a, x, 850, p);
			truth ? lab::optics_truth(b, x, 850, q) : lab::smooth_first(b, x, 850, q);
			n += std::fabs(p[1] - q[1]) > 0.02 ? 1 : 0;
		}
		return n;
	};
	const lab::OpticsScene rest = scene(0.0f, true), bare = scene(0.0f, false);
	for (const bool truth : { false, true }) {
		CAPTURE(truth);
		CHECK(apart(rest, bare, truth) >= 12); // (the band is seen over the crystals: else nothing is held here)
		CHECK(apart(rest, scene(5.0f, true), truth) == 0);
		CHECK(apart(rest, scene(-5.0f, true), truth) == 0);
	}
}

// quota's own frames, steps 12 and 13: the beaker of crystals, dew on its glass, lifted, let go over the funnel and set
// down. Its foot, wherever it stands, looks the same on either side of each frame it leaves its layer's plane or comes to
// it (the mean of its lowest rows; the frame moves it by up to three pixels). On the base it is dark, then clear blue.
TEST_CASE("quota's beaker looks alike as it leaves the hand's plane and as it comes to the bench's (Stage 1710)") {
	pupil::Pupil p("data/benches/quota.json", "data/tutorials/quota.json");
	std::optional<Seen> before;
	lab::OpticsScene was;
	float id = 0.0f;
	double most = 0.0;
	int switches = 0;
	const auto foot = [](const lab::OpticsScene &scene, const Seen &at) {
		std::array<double, 3> sum{};
		int n = 0;
		for (int y = 4; y <= 16; y += 3) {
			for (int x = 25; x <= 90; x += 5) {
				double rgb[3];
				lab::smooth_first(scene, static_cast<int>(std::lround(at.x)) + x, static_cast<int>(std::lround(at.foot)) - y, rgb);
				for (size_t c = 0; c < 3; ++c) {
					sum[c] += rgb[c];
				}
				++n;
			}
		}
		const double r = sum[0] / n, g = sum[1] / n, b = sum[2] / n;
		return lab::shown(chem::optics::Xyz{ 0.4124564 * r + 0.3575761 * g + 0.1804375 * b, 0.2126729 * r + 0.7151522 * g + 0.0721750 * b, 0.0193339 * r + 0.1191920 * g + 0.9503041 * b });
	};
	p.on_frame = [&](double s) {
		p.ui->frame(s);
		if (p.tutorial().step + 1 < 12) {
			return;
		}
		const lab::OpticsScene &scene = p.ui->optics();
		if (id == 0.0f) { // (its body: the vessel where it stands)
			float cx = 0.0f, cy = 0.0f;
			REQUIRE(p.ui->locate("item:beaker", cx, cy));
			for (int b = 0; b < static_cast<int>(scene.table[0]); ++b) {
				const float *t = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4];
				if (t[L::FORM * 4] < 0.5f && t[0] < cx && cx < t[0] + t[2] && t[1] < cy && cy < t[1] + t[3]) {
					id = t[L::IDS * 4];
				}
			}
			REQUIRE(id != 0.0f);
		}
		const std::optional<Seen> is = seen(scene, id);
		REQUIRE(is);
		if (before && (std::fabs(before->depth) > 1.0e-3) != (std::fabs(is->depth) > 1.0e-3) && std::hypot(is->x - before->x, is->foot - before->foot) < 3.0f) {
			++switches;
			const lab::CieLab a = foot(was, *before), b = foot(scene, *is);
			const double d = std::hypot(b.l - a.l, b.a - a.a, b.b - a.b);
			MESSAGE("at " << p.screen_s << " s, depth " << before->depth << " to " << is->depth << ": its foot differs by " << d);
			most = std::max(most, d);
		}
		before = is;
		was = scene;
	};
	std::string why;
	p.last_step = 12;
	CHECK_MESSAGE(lab::play_as_person(p, 3600, why), why);
	CHECK(switches >= 3);
	CHECK(most < 4.0); // (half of what is seen side by side: lab::EYE_VISIBLE)
}

// separate's own frames, step 5: the stirred oxide's water poured off in one command. What the liquid holds up goes down
// with its level: no frame takes more than a sixth of what is seen of it (over 0.3 s, eighteen frames; its steepest a tenth).
TEST_CASE("smooth: separate's stirred powder goes down as its liquid is poured off, not in one frame (Stage 1710)") {
	pupil::Pupil p("data/benches/separate.json", "data/tutorials/separate.json");
	std::vector<float> held;
	float id = 0.0f;
	double level = 0.0;
	p.on_frame = [&](double s) {
		p.ui->frame(s);
		if (p.tutorial().step + 1 < 5) {
			return;
		}
		const lab::OpticsScene &scene = p.ui->optics();
		if (id == 0.0f) { // (the one vessel with powder up in it)
			for (int b = 0; b < static_cast<int>(scene.table[0]); ++b) {
				const float *t = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4];
				id = t[L::FORM * 4] < 0.5f && t[L::MORE * 4] > 0.5f ? t[L::IDS * 4] : id;
			}
			REQUIRE(id != 0.0f);
		}
		for (const lab::ItemView &v : p.ui->lab().view().items) {
			if (v.id == "mix") {
				level = v.liquid_ml;
				if (const std::optional<Seen> is = seen(scene, id)) {
					held.push_back(is->held);
				}
			}
		}
	};
	std::string why;
	p.last_step = 5;
	CHECK_MESSAGE(lab::play_as_person(p, 3600, why), why);
	CHECK(level < 1.0); // (poured)
	REQUIRE(held.size() > 30);
	const float most = *std::max_element(held.begin(), held.end());
	CHECK(held.back() == 0.0f);
	float step = 0.0f;
	for (size_t k = 1; k < held.size(); ++k) {
		step = std::max(step, std::fabs(held[k] - held[k - 1]));
	}
	MESSAGE("what is held up at its most " << most << ", its largest step in a frame " << step);
	CHECK(step <= most / 6.0f);
}

// Two pours of a stirred mixture, the second begun while the first's ease still runs: what is held up and the vortex go on
// from as they are drawn (no jump at the second), and ARRIVE_S (0.3 s) after the last they are the lab's own, to the bit.
TEST_CASE("a second pour before the first's ease ends goes on from what is drawn, and both end at the lab's own value (Stage 1710)") {
	for (const int between : { 0, 6, 12, 40 }) { // (frames from the first to the second: none, 0: one pour alone; 40: past its ease)
		CAPTURE(between);
		std::string why;
		const std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "seed": 1, "room": {"celsius": 20, "air_mol": 1000}, "items": [
			{"id": "mix", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [20, 9], "contents": {"water": {"g": 100}, "copper_oxide": {"g": 1, "particles": 700000}}},
			{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [32, 9]}]})", why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		const auto mix = [&]() -> lab::ItemView {
			for (const lab::ItemView &v : ui->lab().view().items) {
				if (v.id == "mix") {
					return v;
				}
			}
			FAIL("no mix");
			return {};
		};
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "stir", "vessel": "mix", "on": true})", why), why);
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "wait", "seconds": 30})", why), why);
		for (int k = 0; k < 60; ++k) {
			ui->frame(1.0 / 60.0);
		}
		float id = 0.0f;
		struct Drawn {
			double held, deep, tall;
		};
		const auto drawn = [&] {
			const lab::OpticsScene &scene = ui->optics();
			for (int b = 0; b < static_cast<int>(scene.table[0]); ++b) {
				const float *t = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4];
				if (id == 0.0f && t[L::FORM * 4] < 0.5f && t[L::MORE * 4] > 0.5f) {
					id = t[L::IDS * 4];
				}
				if (id != 0.0f && t[L::IDS * 4] == id) {
					const double *lie = &scene.shapes_exact[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4];
					return Drawn{ seen(scene, id)->held, lie[18], lie[16] };
				}
			}
			FAIL("not drawn");
			return Drawn{};
		};
		Drawn was = drawn();
		const Drawn first = was;
		REQUIRE(first.held > 0.0);
		REQUIRE(first.deep > 0.0);
		const auto pour = [&](const char *command) { REQUIRE_MESSAGE(ui->lab().command(command, why), why); };
		pour(between == 0 ? R"({"do": "pour", "from": "mix", "to": "cup", "all": true})" : R"({"do": "pour", "from": "mix", "to": "cup", "ml": 95})");
		double step = 0.0, turned = 0.0;
		const auto frames = [&](int n) {
			for (int k = 0; k < n; ++k) {
				ui->frame(1.0 / 60.0);
				const Drawn is = drawn();
				step = std::max(step, std::fabs(is.held - was.held));
				turned = std::max(turned, std::fabs(is.deep - was.deep));
				was = is;
			}
		};
		if (between > 0) {
			frames(between);
			if (between < 18) { // (the first's ease is running: the vortex is gone in the lab and still drawn)
				CHECK(mix().vortex == 0.0);
				CHECK(was.deep > 0.0);
			}
			MESSAGE("at the second: held " << was.held << " of " << first.held << ", vortex " << was.deep << " of " << first.deep << ", the lab's suspended " << mix().suspended << " vortex " << mix().vortex);
			pour(R"({"do": "pour", "from": "mix", "to": "cup", "all": true})");
		}
		frames(19); // (0.3 s and the frame it ends in)
		MESSAGE("after: held " << was.held << ", vortex " << was.deep << ", the lab's " << mix().suspended << ", " << mix().vortex << "; the largest steps " << step / first.held << ", " << turned / first.deep);
		CHECK(mix().liquid_ml < 1.0);
		CHECK(step <= first.held / 6.0);
		CHECK(turned <= first.deep / 6.0);
		const Drawn at_end = was;
		CHECK(mix().liquid_ml < 1.0);
		CHECK(mix().suspended == 0.0);
		CHECK(mix().vortex == 0.0);
		CHECK(at_end.held == 0.0);
		CHECK(at_end.deep == 0.0);
	}
}
