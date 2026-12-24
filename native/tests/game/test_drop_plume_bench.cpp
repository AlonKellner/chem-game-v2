// The bench for trying the drop plumes (Stage 1080, GAME_SPEC §13.4 What it brings, where it lands): every miscible pair
// on it draws a plume once its tap is opened by hand, a light one's too (Stage 1146), and the immiscible one left for
// work to come draws none.
#include "lab/drop_plume.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"
#include "reach.hpp"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <vector>

namespace {

struct Station {
	const char *burette, *vessel;
	bool plume;
};
const Station STATIONS[] = {
	{ "burette_cu_strong", "stirred", true },
	{ "burette_cu_weak", "still", true },
	{ "burette_permanganate", "tall", true },
	{ "burette_permanganate_weak", "big", true },
	{ "burette_iron", "for_iron", true },
	{ "burette_base", "indicator", true },
	{ "burette_ethanol", "for_ethanol", true },
	{ "burette_cyclohexane", "for_cyclohexane", false },
};

void open(pupil::Pupil &p) {
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
	REQUIRE_MESSAGE(p.ui->choose("drop_plumes", why), why);
}

// the plume drawn in a vessel: its grid's set as its own set's BANDS_ROW names it, something in its bands' columns
bool drawn(const lab::OpticsScene &scene, const std::string &id) {
	using namespace lab::optics_layout;
	const int body = lab::optics_body(scene, id);
	REQUIRE(body >= 0);
	for (const lab::OpticsScene::Held &h : scene.held) {
		if (h.body != body || h.sets.empty()) {
			continue;
		}
		const float own = scene.rows[static_cast<size_t>((h.sets[0] * ROWS_PER_SET + BANDS_ROW) * ROW + ROW - 1)];
		if (own >= 0.0f) {
			return false;
		}
		const size_t head = static_cast<size_t>((static_cast<int>(-own) * ROWS_PER_SET + LIQUID_ROW) * ROW);
		const size_t cells = static_cast<size_t>(scene.rows[head] * scene.rows[head + 1]) * 4;
		return std::any_of(scene.rows.begin() + static_cast<long>(head + ROW), scene.rows.begin() + static_cast<long>(head + ROW + cells), [](float c) { return c > 0.0f; });
	}
	return false;
}

// (Stage 1146) the plume drawn in a vessel: the depth under the surface (cm) of the middle of the drop's liquid its
// columns hold (each band at its knot's share); under nought: none drawn
double middle_cm(const lab::OpticsScene &scene, const std::string &id) {
	using namespace lab::optics_layout;
	if (!drawn(scene, id)) {
		return -1.0;
	}
	const int body = lab::optics_body(scene, id);
	for (const lab::OpticsScene::Held &h : scene.held) {
		if (h.body != body || h.sets.empty()) {
			continue;
		}
		const float own = scene.rows[static_cast<size_t>((h.sets[0] * ROWS_PER_SET + BANDS_ROW) * ROW + ROW - 1)];
		const size_t head = static_cast<size_t>((static_cast<int>(-own) * ROWS_PER_SET + LIQUID_ROW) * ROW);
		const int nx = static_cast<int>(scene.rows[head]), nz = static_cast<int>(scene.rows[head + 1]);
		const double cell_h = static_cast<double>(scene.rows[head + 5]);
		double sum = 0.0, held = 0.0;
		for (int z = 0; z < nz; ++z) {
			for (int x = 0; x < nx; ++x) {
				for (int b = 0; b < lab::drop_plume::BANDS; ++b) {
					const double m = static_cast<double>(scene.rows[head + ROW + static_cast<size_t>((z * nx + x) * 4 + b)]) * lab::drop_plume::KNOTS[static_cast<size_t>(b)];
					sum += m * (z + 0.5) * cell_h;
					held += m;
				}
			}
		}
		return held > 0.0 ? sum / held : -1.0;
	}
	return -1.0;
}

// the vessel's picture as the truth draws it, sampled over its lower three quarters
std::vector<double> picture(const lab::OpticsScene &scene, const std::string &id) {
	using namespace lab::optics_layout;
	const int b = lab::optics_body(scene, id);
	REQUIRE(b >= 0);
	const float *r = &scene.table[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + RECT) * 4];
	std::vector<double> out;
	for (int j = 0; j < 40; ++j) {
		for (int i = 0; i < 24; ++i) {
			double c[3] = {};
			lab::optics_area_truth(scene, static_cast<int>(r[0] + (0.2f + 0.6f * static_cast<float>(i) / 23.0f) * r[2]), static_cast<int>(r[1] + (0.25f + 0.72f * static_cast<float>(j) / 39.0f) * r[3]), 1, c);
			out.insert(out.end(), c, c + 3);
		}
	}
	return out;
}

} // namespace

TEST_CASE("drop plumes' bench, person-paced: from the experiments' list, each burette's tap opened draws a plume as its first drop lands in water or an indicator, ethanol's too, and none for an immiscible liquid (Stage 1080) (Stage 1146)") {
	const double frame = 1.0 / 60.0;
	for (const Station &s : STATIONS) {
		CAPTURE(s.vessel);
		pupil::Pupil p;
		open(p);
		REQUIRE(p.ui->experiment() == "drop_plumes");
		const std::string burette = s.burette;
		CHECK(p.item(burette).place == "on");
		CHECK(p.item(burette).cap == 0.0);
		p.click("item:" + burette);
		for (int k = 0; k < 60; ++k) {
			p.ui->frame(frame);
		}
		p.click("cap:" + burette + "@0.05");
		CHECK(p.item(burette).cap > 0.0);
		CHECK_FALSE(drawn(p.ui->optics(), s.vessel));
		const std::vector<double> before = picture(p.ui->optics(), s.vessel);
		int frames = 0;
		while (frames < 60 * 60 && !(p.item(s.vessel).landed_ml > 0.0)) {
			p.ui->frame(frame);
			++frames;
		}
		REQUIRE(p.item(s.vessel).landed_ml > 0.0);
		// (the plume comes in over ARRIVE_S: seen for a second after)
		bool seen = false;
		double changed = 0.0;
		for (int k = 1; k <= 90; ++k) {
			p.ui->frame(frame);
			seen = seen || drawn(p.ui->optics(), s.vessel);
			if (k % 30 == 0) {
				const std::vector<double> now = picture(p.ui->optics(), s.vessel);
				for (size_t i = 0; i < now.size(); ++i) {
					changed = std::max(changed, std::fabs(now[i] - before[i]));
				}
			}
		}
		MESSAGE(std::string(s.vessel) << ": first drop landed " << frames * frame << " s after the tap; drawn " << seen << "; its picture changed by at most " << changed);
		CHECK(seen == s.plume);
	}
}

TEST_CASE("drop plumes' bench, person-paced: ethanol dripped from a burette into water goes in by its momentum, then rises to lie under the surface (Stage 1146)") {
	const double frame = 1.0 / 60.0;
	pupil::Pupil p;
	open(p);
	p.click("item:burette_ethanol");
	for (int k = 0; k < 60; ++k) {
		p.ui->frame(frame);
	}
	p.click("cap:burette_ethanol@0.05");
	int frames = 0;
	while (frames < 60 * 60 && !(p.item("for_ethanol").landed_ml > 0.0)) {
		p.ui->frame(frame);
		++frames;
	}
	REQUIRE(p.item("for_ethanol").landed_ml > 0.0);
	p.click("cap:burette_ethanol@0"); // (one drop: what follows is its own plume)
	const auto &f = p.item("for_ethanol");
	CHECK(f.landed_g < 0.0);
	CHECK_FALSE(f.landed_apart);
	MESSAGE("its drop " << f.landed_drop_ml << " mL at " << f.landed_m_s << " m/s, g' " << f.landed_g << " m/s^2, nu " << f.landed_nu << " m^2/s, into " << f.liquid_cm << " cm of water");
	std::vector<double> deep;
	for (int k = 0; k < 150; ++k) {
		p.ui->frame(frame);
		const double d = middle_cm(p.ui->optics(), "for_ethanol");
		if (d >= 0.0) {
			deep.push_back(d);
		}
	}
	REQUIRE(deep.size() > 20);
	const auto lowest = std::max_element(deep.begin(), deep.end());
	const size_t at = static_cast<size_t>(lowest - deep.begin());
	MESSAGE("its middle " << deep.front() << " cm down as it lands, " << *lowest << " cm at its deepest (" << at * frame << " s on), " << deep.back() << " cm as it goes (" << (deep.size() - 1) * frame << " s on)");
	CHECK(*lowest > 2.0 * deep.front());
	CHECK(at + 6 < deep.size());
	CHECK(deep.back() < 0.75 * *lowest);
}
