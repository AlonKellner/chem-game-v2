// A tile at rest (Stage 550; GAME_SPEC §12.3, §18: O46). A pixel with nothing to do, or whose corrections wait their turn,
// was looked at again by every pass at every frame to find that out: what it looks through, body by body. The squares of
// the screen's grid now say of themselves when that has changed, and a tile found at rest is left alone while they say the
// same. Held here: through the plays, every pixel whose squares say what they said looks through what it did (O46); frames
// that leave what rests alone are the frames that look at every pixel, value for value (O41's check); a temperature that
// shows in no light says nothing, a vessel carried speaks where it is and was alone; and each check fires.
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
constexpr int STEP = 8;

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

std::unique_ptr<lab::Ui> opened() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	return ui;
}

void play_read(lab::Play &play, const std::string &name) {
	std::string why;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/" + name + ".json"), play, why), why);
}

lab::OpticsScene settled() {
	std::unique_ptr<lab::Ui> ui = opened();
	lab::Play play;
	play_read(play, "cost");
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "settled"; ++i) {
		ui->frame(1.0 / 120.0);
	}
	return ui->optics();
}

// the squares that say something else
int spoke(const lab::OpticsScene &a, const lab::OpticsScene &b) {
	int n = 0;
	for (int square = 0; square < L::GRID_COLS * L::GRID_ROWS; ++square) {
		const size_t at = static_cast<size_t>(L::SQUARES_BASE) * 4 + 2 * static_cast<size_t>(square);
		n += a.table[at] != b.table[at] || a.table[at + 1] != b.table[at + 1] ? 1 : 0;
	}
	return n;
}

// two kinds of frames through the same scenes: every pixel looked at, and what rests left alone
struct Rest {
	lab::OpticsFrames whole{ STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP };
	lab::OpticsFrames rest{ STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP };
	int64_t rested = 0, waited = 0;
	explicit Rest(bool blind = false) {
		for (lab::OpticsFrames *f : { &whole, &rest }) {
			f->split(true);
			f->apart(true);
			f->fresh(true);
			f->turns(true);
			f->idle(true);
			f->ray_points(40000.0); // (a fifth of what the bench asks: most pixels wait many frames for a batch)
		}
		rest.rest(true, blind);
	}
	void frame(const lab::OpticsScene &scene) {
		whole.frame(scene);
		rest.frame(scene);
		rested += rest.rested();
		waited += whole.idled();
	}
	std::string held(const lab::OpticsScene &scene) const { return lab::check_O41(whole, rest, scene, STEP / 2, STEP / 2, 1920, 1080, STEP); }
};

// O46 through a play, every `every`-th frame against the one looked at before it
void through(const std::string &name, int every) {
	std::unique_ptr<lab::Ui> ui = opened();
	lab::Play play;
	play_read(play, name);
	lab::OpticsScene before = ui->optics();
	int64_t same = 0, all = 0;
	for (int i = 0; i < 6000 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
		if (i % every == 0) {
			const lab::OpticsScene now = ui->optics();
			int64_t said = 0;
			const std::string why = lab::check_O46(before, now, 16, &said);
			REQUIRE_MESSAGE(why == "", name, " frame ", i, " (", play.mark(), "): ", why);
			same += said;
			all += (1920 / 16) * ((1080 + 8) / 16);
			before = now;
		}
	}
	MESSAGE(name, ": ", same, " of ", all, " pixels' squares said what they said");
	CHECK(same * 4 > all);
	CHECK(same < all); // (and what moved said so: a play that opened nothing holds nothing)
}

} // namespace

TEST_CASE("rest: carried, poured and stirred, every pixel whose squares say what they said looks through what it did (O46) (Stage 550)") {
	through("cost", 7);
}

TEST_CASE("rest: over a flame, brought to the boil, every pixel whose squares say what they said looks through what it did (O46) (Stage 550)") {
	through("boiling", 5);
	through("flames", 5);
}

TEST_CASE("rest: in the view's zooms, every pixel whose squares say what they said looks through what it did (O46) (Stage 550)") {
	through("zoom", 13);
}

TEST_CASE("rest: among tubes and what stands in a bath, every pixel whose squares say what they said looks through what it did (O46) (Stage 550)") {
	through("nested", 11);
	through("siphon", 17);
}

TEST_CASE("rest: frames that leave what rests alone are the frames that look at every pixel, value for value; at rest and waiting their turns most are left alone (Stage 550)") {
	std::unique_ptr<lab::Ui> ui = opened();
	lab::Play play;
	play_read(play, "cost");
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "settled"; ++i) {
		ui->frame(1.0 / 120.0);
	}
	Rest pair;
	const lab::OpticsScene scene = ui->optics();
	for (int f = 0; f < 30; ++f) {
		pair.frame(scene);
		REQUIRE(pair.held(scene) == "");
	}
	// (the bare wall's pixels are the screen's own, and not counted: of those that wait, nearly every one is left alone)
	MESSAGE("settling: ", pair.rested, " pixels left alone, ", pair.waited, " waited their turns");
	CHECK(pair.waited > 0);
	CHECK(pair.rested * 4 > pair.waited * 3);
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "rest"; ++i) {
		ui->frame(1.0 / 120.0);
		if (i % 4 == 0) {
			const lab::OpticsScene now = ui->optics();
			pair.frame(now);
			REQUIRE(pair.held(now) == "");
		}
	}
	MESSAGE("through the play: ", pair.rested, " pixels left alone, ", pair.waited, " waited their turns");
}

TEST_CASE("rest: the check fires on frames that leave a pixel alone whatever its squares say (Stage 550)") {
	std::unique_ptr<lab::Ui> ui = opened();
	lab::Play play;
	play_read(play, "cost");
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "settled"; ++i) {
		ui->frame(1.0 / 120.0);
	}
	Rest pair(true);
	std::string fired;
	for (int i = 0; i < 6000 && fired.empty() && play.next(*ui) && play.mark() != "rest"; ++i) {
		ui->frame(1.0 / 120.0);
		if (i % 4 == 0) {
			const lab::OpticsScene now = ui->optics();
			pair.frame(now);
			fired = pair.held(now);
		}
	}
	CHECK(fired.find("O41") != std::string::npos);
}

TEST_CASE("rest: a temperature that shows in no light says nothing; one that glows does, and a body moved speaks where it is and was alone (Stage 550)") {
	const lab::OpticsScene scene = settled();
	const size_t body = static_cast<size_t>(L::BODY_VECS) * 4;
	const auto at = [&](int b) { return static_cast<size_t>(L::HEADER_VECS) * 4 + static_cast<size_t>(b) * body; };
	const int count = static_cast<int>(scene.table[0]);
	REQUIRE(count > 2);
	// every body a thousandth of a degree warmer
	lab::OpticsScene warmer = scene;
	for (int b = 0; b < count; ++b) {
		warmer.table[at(b) + L::KELVIN_VEC * 4 + L::KELVIN_PART] += 0.001f;
	}
	REQUIRE(warmer.table != scene.table);
	const uint64_t revision = warmer.squares_revision;
	lab::optics_squares(warmer);
	CHECK(spoke(scene, warmer) == 0);
	CHECK(warmer.squares_revision == revision);
	// seen in the infrared it does
	lab::OpticsScene seen = scene, seen_warmer = warmer;
	seen.table[4 * 4 + 3] = seen_warmer.table[4 * 4 + 3] = 1.0f;
	lab::optics_squares(seen);
	lab::optics_squares(seen_warmer);
	CHECK(spoke(seen, seen_warmer) > 0);
	// a vessel (bent glass, on the bench) a pixel aside
	int vessel = -1;
	for (int b = 0; b < count && vessel < 0; ++b) {
		vessel = scene.table[at(b) + L::FORM * 4] < 0.5f && scene.table[at(b) + L::REFRACT * 4 + 3] > 0.5f ? b : -1;
	}
	REQUIRE(vessel >= 0);
	lab::OpticsScene moved = scene;
	moved.table[at(vessel) + L::RECT * 4] += 1.0f;
	// O46 fires where the table moves and the squares are not asked
	CHECK(lab::check_O46(scene, moved, 8).find("O46") != std::string::npos);
	lab::optics_squares(moved);
	CHECK(lab::check_O46(scene, moved, 8) == "");
	CHECK(moved.squares_revision != scene.squares_revision);
	const int n = spoke(scene, moved);
	MESSAGE(n, " squares of ", L::GRID_COLS * L::GRID_ROWS, " speak of a vessel moved");
	CHECK(n > 0);
	CHECK(n < L::GRID_COLS * L::GRID_ROWS / 4);
}

// The air's shimmer and the tiles: the wall by a flame, and by a vessel over one, seen eight times closer
TEST_CASE("rest: the air bends no line of sight by the most it may, and where the wall shows one light as far about a pixel as that, the pixel shows the same however the air moves (Stage 550)") {
	for (const char *name : { "shimmer", "shimmer_vessel" }) {
		std::unique_ptr<lab::Ui> ui = opened();
		lab::Play play;
		play_read(play, name);
		for (const char *mark : { "4x", "8x" }) {
			for (int i = 0; i < 6000 && play.mark() != mark && play.next(*ui); ++i) {
				ui->frame(1.0 / 120.0);
			}
			REQUIRE(play.mark() == mark);
			lab::OpticsScene scene = ui->optics();
			REQUIRE(scene.table[static_cast<size_t>(L::SHIMMER_VEC) * 4] >= 1.0f);
			lab::OpticsScene still = scene;
			still.table[static_cast<size_t>(L::SHIMMER_VEC) * 4] = 0.0f;
			const double most = lab::optics_shimmer_most(scene);
			constexpr int EVERY = 5;
			lab::OpticsFrames moved(2, 2, 1920 / EVERY, 1080 / EVERY, 16.0, EVERY), unmoved(2, 2, 1920 / EVERY, 1080 / EVERY, 16.0, EVERY);
			moved.frame(scene);
			unmoved.frame(still);
			double bent = 0.0, apart = 0.0, elsewhere = 0.0;
			int even = 0, not_even = 0;
			for (const float phase : { 4.0f, 4.2f, 11.7f }) {
				scene.phase = still.phase = phase;
				for (int y = 2; y < 1080; y += EVERY) {
					for (int x = 2; x < 1920; x += EVERY) {
						double box[4], a[4], b[4];
						moved.seen_box(scene, x + 0.5, y + 0.5, 1.0, box);
						const double off = std::max({ std::abs(box[0] - x), std::abs(box[1] - x - 1.0), std::abs(box[2] - y), std::abs(box[3] - y - 1.0) });
						bent = std::max(bent, off);
						if (off == 0.0) {
							continue;
						}
						moved.shown(scene, x, y, a);
						unmoved.shown(still, x, y, b);
						const double d = std::max({ std::abs(a[0] - b[0]), std::abs(a[1] - b[1]), std::abs(a[2] - b[2]) });
						if (lab::optics_wall_even(scene, x, y)) {
							++even;
							apart = std::max(apart, d);
						} else {
							++not_even;
							elsewhere = std::max(elsewhere, d);
						}
					}
				}
			}
			MESSAGE(name, " at ", mark, ": the air bends by ", bent, " px at the most of ", most, "; ", even, " pixels over an even wall, the most moved ", apart * 255.0, " levels; ", not_even, " by its lines, ", elsewhere * 255.0);
			CHECK(bent > 0.0);
			CHECK(bent < 0.75 * most); // (the bound is no part of the picture)
			CHECK(even > 1000);
			CHECK(apart < 0.01 / 255.0);
			CHECK(elsewhere > 1.0 / 255.0);
		}
	}
}
