// A tube on a centrifuge rotor's way eases its axis onto the layout's whole pixel by the way's own clock (Stage 1139,
// GAME_SPEC §12.3, §12.8 SM1; docs/TDD_1139_ROTOR_EASE.md): carried into the rotor and lifted out of it, at the
// experiment's first view, it never steps sideways by a whole pixel of the layout at once.
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return {};
}

} // namespace

// (Stage 1139) spin_law's steps 5 to 7 at a person's pace: tube A and the balance carried into the bench centrifuge, its
// lid shut, spun until it stops, opened, and both unloaded. Each 1/60 s frame is played again in parts as SM1's walk
// halves one (GAME_SPEC §18 SM1, its reach a pixel): what a tube's drawn axis moves in one part differs from what it moved
// in the part before by less than a pixel of the screen. Snapped to the layout's whole pixel (Stage 644's way: no `on_its_way`), it stepped by one, 1 to 3
// of the screen's at Stage 679's first view.
TEST_CASE("rotor ease: a tube carried into a centrifuge's rotor and lifted out of it by a person's hand, at a person's pace, never steps by a pixel from one part of a frame to the next, at the experiment's first view (Stage 1139)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/spin_law.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->reset_view(); // (the experiment's first view, Stage 679: a layout pixel is more than the screen's)
	const double frame = 1.0 / 60.0;
	constexpr int PARTS = 32;
	for (int k = 0; k < 40; ++k) {
		ui->frame(frame);
	}
	MESSAGE("the view's scale " << ui->view().scale);
	CHECK(ui->view().scale > 1.0f);
	const auto at = [&](const std::string &what, float &x, float &y) { REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), "not on the screen: " << what); };
	// a tube's drawn axis on the screen (its rectangle's middle as the pass has it); false where it is not drawn
	const auto axis = [&](const std::string &id, float &x) {
		const lab::OpticsScene &scene = ui->optics();
		const int b = lab::optics_body(scene, id);
		if (b < 0) {
			return false;
		}
		const size_t r = static_cast<size_t>(lab::optics_layout::HEADER_VECS + b * lab::optics_layout::BODY_VECS + lab::optics_layout::RECT) * 4;
		x = scene.table[r] + 0.5f * scene.table[r + 2];
		return true;
	};
	int parts_seen = 0;
	float most = 0.0f;
	// frames played in parts, each tube's axis read after every part: what it moves in a part differs from what it moved in
	// the part before by less than a pixel of the screen (a hand's speed changes smoothly; a snap to a whole pixel of the
	// layout moves it by a whole one in one part and by none in the next)
	const auto watch = [&](int frames, const std::vector<std::string> &tubes) {
		std::vector<float> was(tubes.size(), 0.0f), step_was(tubes.size(), 0.0f);
		std::vector<int> had(tubes.size(), 0); // (how many parts running it was drawn)
		for (int f = 0; f < frames; ++f) {
			for (int p = 0; p < PARTS; ++p) {
				ui->frame(frame / PARTS);
				for (size_t t = 0; t < tubes.size(); ++t) {
					float x = 0.0f;
					const bool drawn = axis(tubes[t], x);
					const float step = x - was[t];
					if (drawn && had[t] >= 2) {
						const float change = std::abs(step - step_was[t]);
						most = std::max(most, change);
						++parts_seen;
						CHECK_MESSAGE(change < 1.0f, tubes[t] << " moved " << step << " px in frame " << f << ", part " << p << ", after " << step_was[t] << " in the part before");
					}
					had[t] = drawn ? had[t] + 1 : 0;
					was[t] = x;
					step_was[t] = step;
				}
			}
		}
	};
	const auto click = [&](const std::string &what, int mods = 0) {
		float x = 0, y = 0;
		at(what, x, y);
		ui->pointer(x, y, false, mods);
		ui->frame(frame);
		ui->pointer(x, y, true, mods);
		ui->pointer(x, y, false, mods);
		for (int k = 0; k < 20; ++k) { // (a third of a second between a person's clicks)
			ui->frame(frame);
		}
	};
	// a click to pick it up, frames while it is carried, a click to put it down over the centrifuge; then its way in
	const auto carry_in = [&](const std::string &id) {
		float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		at("item:" + id, x0, y0);
		at("item:centrifuge", x1, y1);
		ui->pointer(x0, y0, false);
		ui->pointer(x0, y0, true);
		ui->pointer(x0, y0, false);
		for (int k = 1; k <= 30; ++k) {
			const float s = static_cast<float>(k) / 30.0f;
			ui->pointer(x0 + s * (x1 - x0), y0 + s * (y1 - y0), false);
			ui->frame(frame);
		}
		ui->pointer(x1, y1, true);
		ui->pointer(x1, y1, false);
		watch(36, { id }); // (its way: HAND_S to the mouth and INTO_S down, 0.45 s, and after)
		CHECK(item(ui->lab(), id).place == "held");
	};
	carry_in("a");
	carry_in("balance");
	click("item:centrifuge", lab::Ui::ModRight); // (its controls shown, as spin_law's step says)
	click("lid:centrifuge");
	click("timer:centrifuge:+"); // (a minute: it stops by itself)
	click("spin:centrifuge");
	CHECK(item(ui->lab(), "centrifuge").spin.turning);
	for (int k = 0; k < 10 && item(ui->lab(), "centrifuge").spin.turning; ++k) {
		REQUIRE(ui->lab().command(R"({"do": "wait", "seconds": 30})", why));
	}
	REQUIRE_FALSE(item(ui->lab(), "centrifuge").spin.turning);
	for (int k = 0; k < 20; ++k) {
		ui->frame(frame);
	}
	click("item:centrifuge", lab::Ui::ModRight);
	click("lid:centrifuge");
	// out: each up from its bucket and on to its place on the bench
	for (int n = 0; n < 2; ++n) {
		float x = 0, y = 0;
		at("unload:centrifuge", x, y);
		ui->pointer(x, y, false);
		ui->frame(frame);
		ui->pointer(x, y, true);
		ui->pointer(x, y, false);
		watch(36, { "a", "balance" });
	}
	CHECK(item(ui->lab(), "a").place == "bench");
	CHECK(item(ui->lab(), "balance").place == "bench");
	MESSAGE("parts read " << parts_seen << "; the most a tube's move changed from one part to the next " << most << " px");
	CHECK(parts_seen > 4 * 36 * PARTS / 2);
}
