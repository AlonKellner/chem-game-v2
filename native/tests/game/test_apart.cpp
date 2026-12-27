// The parts read apart (Stage 221; GAME_SPEC §12.3, §18: O37): on the GPU a kept beam's band parts (each its light and
// its correction's ray) are put in a list by the full pass, read a thread a part by the parts pass, and the pixel's
// history takes them in a finishing pass; the CPU's frames read them so too, pixel by pixel (OpticsFrames::apart).
// Held here: frames so read are, pixel for pixel, the frames read with the parts in place, to rounding (the order of
// a sum's terms alone differs), settled, through a re-colouring and a stretch of a play in motion, with the lean pass
// first and every invocation's globals fresh, as on the GPU; parts are read apart at all; and O37 fires on parts read apart without their corrections' rays.
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cstdint>
#include <fstream>
#include <utility>
#include <vector>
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

constexpr int STEP = 8;
namespace L = lab::optics_layout;

// every body's colour changed as the scene's composing changes it: its rows of light, and its content's tag
lab::OpticsScene dyed(const lab::OpticsScene &scene, float by) {
	lab::OpticsScene out = scene;
	const size_t row = static_cast<size_t>(L::ROW), set_rows = static_cast<size_t>(L::ROWS_PER_SET) * row;
	const int count = static_cast<int>(out.table[0]);
	for (int b = 0; b < count; ++b) {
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

struct Pair {
	lab::OpticsFrames whole{ STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP };
	lab::OpticsFrames apart{ STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP };
	explicit Pair(bool blind = false) {
		whole.split(true);
		apart.split(true);
		apart.apart(true, blind);
		apart.fresh(true); // (Stage 242) each pixel, and each part, begun as a GPU's invocation begins
		whole.fresh(true);
	}
	void frame(const lab::OpticsScene &scene) {
		whole.frame(scene);
		apart.frame(scene);
	}
	std::string o37(const lab::OpticsScene &scene) const { return lab::check_O37(whole, apart, scene, STEP / 2, STEP / 2, 1920, 1080, STEP); }
};

// the cost play to its mark
void to_mark(lab::Ui &ui, lab::Play &play, const std::string &mark) {
	for (int i = 0; i < 6000 && play.next(ui) && play.mark() != mark; ++i) {
		ui.frame(1.0 / 120.0);
	}
}

} // namespace

TEST_CASE("apart: frames whose kept beams' parts are read apart are the frames read with them in place, to rounding (O37) (Stage 221)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	to_mark(*ui, play, "settled");
	Pair pair;
	const lab::OpticsScene scene = ui->optics();
	for (int f = 0; f < 6; ++f) {
		pair.frame(scene);
		REQUIRE(pair.o37(scene) == "");
	}
	// a change of colour alone: the kept beams are read again, their parts apart
	const lab::OpticsScene dark = dyed(scene, 3.0f);
	for (int f = 0; f < 3; ++f) {
		pair.frame(dark);
		CHECK(pair.o37(dark) == "");
	}
	MESSAGE("a change of colour alone: ", pair.apart.corrections(), " corrections, ", pair.apart.rays(), " rays");
	CHECK(pair.apart.corrections() > 0);
	// and on through the play: a vessel carried, poured, stirred
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "rest"; ++i) {
		ui->frame(1.0 / 120.0);
		if (i % 4 == 0) {
			const lab::OpticsScene now = ui->optics();
			pair.frame(now);
			REQUIRE(pair.o37(now) == "");
		}
	}
}

// (Stage 1681) the same play read at other frames: every frame of its pour to its rest, and at twice the step (a pour at twice
// the pace reached a pixel whose parts read apart and in place parted: the bubbles' cache, kept by a point alone, answered
// for another layer's flocs when a pixel's parts share it in place)
TEST_CASE("apart: the cost play's every frame, and at twice the step, are the frames read with the parts in place (O37) (Stage 1681)") {
	for (int stride = 1; stride <= 2; ++stride) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		lab::Play play;
		REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
		to_mark(*ui, play, "settled");
		Pair pair;
		for (int f = 0; f < 6; ++f) {
			pair.frame(ui->optics());
		}
		for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "rest"; ++i) {
			ui->frame(stride / 120.0);
			const lab::OpticsScene now = ui->optics();
			pair.frame(now);
			INFO("step ", stride, "/120 s, frame ", i);
			REQUIRE(pair.o37(now) == "");
		}
	}
}

TEST_CASE("apart: O37 fires on parts read apart without their corrections' rays (Stage 221)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	to_mark(*ui, play, "settled");
	Pair pair(true);
	const lab::OpticsScene scene = ui->optics();
	for (int f = 0; f < 6; ++f) {
		pair.frame(scene);
	}
	const lab::OpticsScene dark = dyed(scene, 3.0f);
	std::string fired;
	for (int f = 0; f < 3 && fired.empty(); ++f) {
		pair.frame(dark);
		fired = pair.o37(dark);
	}
	CHECK(fired != "");
}

// DIAG (Stage 1681, throwaway): which globals a part's begin resets must it not, for parts read apart to read as in place
namespace {
using Mask = std::pair<uint64_t, uint64_t>;
// the first frame (or -1) at which each mask's frames part from the whole's, over the play at twice the step
std::vector<int> replay(const std::vector<Mask> &masks, int until) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	to_mark(*ui, play, "settled");
	lab::OpticsFrames whole{ STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP };
	whole.split(true);
	whole.fresh(true);
	std::vector<std::unique_ptr<lab::OpticsFrames>> parts;
	for (const Mask &m : masks) {
		parts.push_back(std::make_unique<lab::OpticsFrames>(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP));
		parts.back()->split(true);
		parts.back()->apart(true, false);
		parts.back()->fresh(true);
		parts.back()->diag(m.first, m.second);
	}
	std::vector<int> first(masks.size(), -1);
	for (int f = 0; f < 6; ++f) {
		const lab::OpticsScene sc = ui->optics();
		whole.frame(sc);
		for (auto &p : parts) {
			p->frame(sc);
		}
	}
	for (int i = 0; i < until && play.next(*ui) && play.mark() != "rest"; ++i) {
		ui->frame(2.0 / 120.0);
		const lab::OpticsScene now = ui->optics();
		whole.frame(now);
		for (size_t k = 0; k < parts.size(); ++k) {
			parts[k]->frame(now);
			if (first[k] < 0 && !lab::check_O37(whole, *parts[k], now, STEP / 2, STEP / 2, 1920, 1080, STEP).empty()) {
				first[k] = i;
			}
		}
	}
	return first;
}
} // namespace

TEST_CASE("apart: DIAG which globals") {
	const uint64_t ALL = ~0ull;
	std::vector<int> bits;
	for (int b = 0; b < 128; ++b) {
		bits.push_back(b);
	}
	const auto mask_of = [](const std::vector<int> &set) {
		Mask m{ 0, 0 };
		for (int b : set) {
			(b < 64 ? m.first : m.second) |= 1ull << (b % 64);
		}
		return m;
	};
	for (int round = 0; round < 8 && bits.size() > 1; ++round) {
		std::vector<std::vector<int>> groups;
		const size_t n = bits.size(), g = n < 4 ? n : 4;
		for (size_t k = 0; k < g; ++k) {
			groups.emplace_back(bits.begin() + static_cast<long>(n * k / g), bits.begin() + static_cast<long>(n * (k + 1) / g));
		}
		std::vector<Mask> masks;
		for (const auto &s : groups) {
			masks.push_back(mask_of(s));
		}
		masks.push_back(round == 0 ? Mask{ ALL, ALL } : mask_of(bits)); // (the set so far: must hold)
		masks.push_back(Mask{ 0, 0 });
		const std::vector<int> first = replay(masks, 560);
		std::string line;
		for (size_t k = 0; k < first.size(); ++k) {
			line += std::to_string(first[k]) + " ";
		}
		MESSAGE("DIAG round ", round, " set of ", n, " -> first fails (groups..., whole set, none): ", line);
		int pick = -1;
		for (size_t k = 0; k < groups.size() && pick < 0; ++k) {
			pick = first[k] < 0 ? static_cast<int>(k) : -1;
		}
		if (pick < 0) {
			MESSAGE("DIAG no single group holds; stop");
			break;
		}
		bits = groups[static_cast<size_t>(pick)];
	}
	std::string names;
	for (int b : bits) {
		names += std::to_string(b) + ":" + lab::OpticsFrames::diag_name(b) + " ";
	}
	MESSAGE("DIAG leaking globals: ", names);
}
