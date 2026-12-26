// A vapour on a cold wall, on the bench (GAME_SPEC §11 "Deposits", Stage 425): iodine's vapour in a warm beaker
// deposits on a cold test tube stood in it (a cold finger) and on the beaker's own cooler walls; nothing moves where
// there is no iodine.
#include "chem/optics.hpp"
#include "lab/a11y.hpp"
#include "lab/colour.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/optics_print.hpp"
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"
#include "lab/walls.hpp"
#include "sparse.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <sstream>
#include <string>

namespace {

const lab::ItemView *find(const lab::LabView &view, const std::string &id) {
	for (const lab::ItemView &v : view.items) {
		if (v.id == id) {
			return &v;
		}
	}
	return nullptr;
}

double on(const lab::ItemView &v, size_t from = 0, size_t to = 1000) {
	double mol = 0.0;
	for (const lab::ItemView::Deposit &d : v.deposits) {
		mol += d.species == "iodine" && d.ring >= from && d.ring < to ? d.mol : 0.0;
	}
	return mol;
}

double held(const lab::ItemView &v, const std::string &species) {
	double mol = 0.0;
	for (const lab::SubstanceView &s : v.contents) {
		mol += s.species == species && !s.wall ? s.mol : 0.0;
	}
	return mol;
}

// a 250 mL beaker at 60 C with 2 g of iodine powder, a test tube of ice water at 0 C beside it (`finger`: stood in it)
std::string bench(bool iodine) {
	return std::string(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [10, 7], "celsius": 60, "contents": )") +
		(iodine ? R"({"iodine": {"g": 2, "particles": 1000000}})" : "{}") + R"(},
		{"id": "finger", "kind": "vessel", "volume_ml": 18, "wall": "glass", "glassware": "test_tube", "wall_g": 25, "at": [16, 7], "celsius": 0, "contents": {"water": {"g": 10}}}]})";
}

// two linear sRGB colours apart on the eye metric (test_things.cpp's)
double eye(const double a[3], const double b[3]) {
	const auto seen = [](const double c[3]) {
		return lab::shown(chem::optics::Xyz{ 0.4124564 * c[0] + 0.3575761 * c[1] + 0.1804375 * c[2], 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2],
				0.0193339 * c[0] + 0.1191920 * c[1] + 0.9503041 * c[2] });
	};
	return lab::eye_difference(seen(a), seen(b));
}

std::unique_ptr<lab::Lab> open(bool iodine) {
	std::string why;
	auto l = lab::Lab::open(bench(iodine), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), why);
}

} // namespace

TEST_CASE("deposits: a cold test tube stood in a warm beaker of iodine takes its vapour as crystals on its outside in the beaker's air, none over the beaker's brim; the beaker's iodine, its air's and its walls' and the tube's add up (Stage 425)") {
	auto l = open(true);
	ok(*l, R"({"do": "wait", "seconds": 1})");
	ok(*l, R"({"do": "stand", "item": "finger", "in": "beaker"})");
	const auto total = [&](const lab::LabView &view) {
		const lab::ItemView *b = find(view, "beaker"), *f = find(view, "finger");
		REQUIRE(b != nullptr);
		REQUIRE(f != nullptr);
		return held(*b, "iodine") + held(*b, "iodine_vapour") + on(*b) + on(*f);
	};
	const double before = total(l->view());
	ok(*l, R"({"do": "wait", "seconds": 120})");
	const lab::LabView view = l->view();
	const lab::ItemView *b = find(view, "beaker"), *f = find(view, "finger");
	REQUIRE(b != nullptr);
	REQUIRE(f != nullptr);
	const double tube = on(*f) * 253.809e3, walls = on(*b) * 253.809e3;
	MESSAGE("in two minutes: " << tube << " mg on the tube (" << f->wall_c.front() << " C at its floor), " << walls << " mg on the beaker's walls (" << b->wall_c.back()
			<< " C at its brim, its air " << b->celsius << " C); the iodine in all " << before * 253.809e3 << " mg then, " << total(view) * 253.809e3 << " now");
	CHECK(tube > 0.1);
	// the tube's glass over the beaker's brim faces the room, which takes no iodine (its water: the room's dew, Stage 441):
	// (Stage 591) its top knots hold none
	size_t over = 0;
	for (const lab::ItemView::Deposit &d : f->deposits) {
		for (size_t j = 0; d.species == "iodine" && j < d.knots.size(); ++j) {
			over = d.knots[j] > 0.0 ? std::max(over, j) : over;
		}
	}
	MESSAGE("the tube's highest knot with iodine: " << over << " of " << lab::walls::KNOTS);
	CHECK(over + 1 < lab::walls::KNOTS);
	// (Stage 591, GAME_SPEC §18 WP2) what lies on each wall adds up, each cell's at its own knots; and fires on each corrupted
	CHECK(lab::check_WP2(*f).empty());
	CHECK(lab::check_WP2(*b).empty());
	lab::ItemView bad = *f;
	lab::ItemView::Deposit *iodine = nullptr;
	for (lab::ItemView::Deposit &d : bad.deposits) {
		iodine = d.species == "iodine" && !d.knots.empty() && d.mol > 0.0 && iodine == nullptr ? &d : iodine;
	}
	REQUIRE(iodine != nullptr);
	size_t its = 0; // (its knot holding the most)
	for (size_t j = 0; j < iodine->knots.size(); ++j) {
		its = iodine->knots[j] > iodine->knots[its] ? j : its;
	}
	lab::ItemView more = bad;
	for (lab::ItemView::Deposit &d : more.deposits) {
		if (d.species == iodine->species && d.ring == iodine->ring) {
			d.knots[its] *= 1.001;
		}
	}
	CHECK(lab::check_WP2(more).find("adds to") != std::string::npos);
	lab::ItemView crossed = bad;
	for (lab::ItemView::Deposit &d : crossed.deposits) {
		if (d.species == iodine->species && d.ring == iodine->ring) {
			// moved to a knot of its other cell (the first of the other's, from the split)
			size_t j = 0;
			while (j < d.knots.size() && (0.5 * (lab::walls::knot_from(*lab::glass::find(bad.glassware, bad.nominal_ml), j) + lab::walls::knot_from(*lab::glass::find(bad.glassware, bad.nominal_ml), j + 1)) < bad.wall_split_cm) == (d.ring == 1)) {
				++j;
			}
			REQUIRE(j < d.knots.size());
			d.knots[j] += d.knots[its];
			d.knots[its] = 0.0;
		}
	}
	CHECK(lab::check_WP2(crossed).find("wall's") != std::string::npos);
	lab::ItemView negative = bad;
	for (lab::ItemView::Deposit &d : negative.deposits) {
		if (d.species == iodine->species && d.ring == iodine->ring) {
			d.knots[its] = -d.knots[its];
		}
	}
	CHECK(lab::check_WP2(negative).find("less than nothing") != std::string::npos);
	// what left is what its mouth let out: no more than it had
	CHECK(total(view) <= before);
	// (Stage 589: its walls radiate to its iodine and its bed takes their heat at its side: a tenth of it out, 10.3 %)
	CHECK(total(view) > 0.85 * before);
	// the deposit a row of its wall, not its contents
	bool row = false;
	for (const lab::SubstanceView &s : f->contents) {
		row = row || (s.species == "iodine" && s.wall);
	}
	CHECK(row);
}

TEST_CASE("deposits: with no iodine no iodine deposits: what its walls take is the room's water (Stage 441)") {
	auto l = open(false);
	ok(*l, R"({"do": "stand", "item": "finger", "in": "beaker"})");
	ok(*l, R"({"do": "wait", "seconds": 30})");
	int water = 0; // (Stage 1508) the name's second half: with no deposit at all its one check passed with none
	for (const lab::ItemView &v : l->view().items) {
		for (const lab::ItemView::Deposit &d : v.deposits) {
			CHECK(d.species != "iodine");
			water += d.species == "water" ? 1 : 0;
		}
	}
	CHECK(water > 0);
}

// (Stage 425, decision 6) a deposit's crystals come and grow through size nought: its coat grown in small steps, every
// crystal's ends and width move a little at each, and one that comes is as small as a step's growth
TEST_CASE("a deposit's crystals grow from nothing, a little at each step of its coat (Stage 425)") {
	const lab::glass::Vessel *g = lab::glass::find("test_tube", 18.0);
	REQUIRE(g != nullptr);
	const std::vector<lab::walls::Ring> rings = lab::walls::rings_of(*g);
	REQUIRE(rings.size() > 3);
	// three rings' coats, one twice another's, the third only from halfway on (a ring a gas comes to later)
	const auto coats = [&](double cm3) {
		std::vector<lab::print::Coat> out{ { 1, cm3, true }, { 2, 2.0 * cm3, true } };
		if (cm3 > 0.5e-2) {
			out.push_back({ 3, cm3 - 0.5e-2, true });
		}
		return out;
	};
	// each stroke by its site's height (fixed: a ring's slice and its hash; to a nm, its middle's last bits aside)
	const auto by_site = [&](double cm3) {
		std::map<long long, lab::print::Stroke> out;
		for (const lab::print::Stroke &st : lab::print::deposit(*g, rings, coats(cm3), lab::print::seed_of("finger"))) {
			out[std::llround(0.5 * (st.y0 + st.y1) * 1e9)] = st;
		}
		return out;
	};
	const double step = 2e-5; // cm^3 a step: 1e-4 g of iodine's 4.9 g/cm^3, in 1000 steps to 0.02 cm^3 (a ring a third covered)
	std::map<long long, lab::print::Stroke> was = by_site(0.0);
	CHECK(was.empty());
	double most_move = 0.0, most_new = 0.0;
	size_t came = 0;
	for (int i = 1; i <= 1000; ++i) {
		const std::map<long long, lab::print::Stroke> now = by_site(step * i);
		CHECK(now.size() >= was.size()); // none leaves as its coat grows
		for (const auto &[y, st] : now) {
			const auto before = was.find(y);
			if (before == was.end()) {
				++came;
				most_new = std::max({ most_new, st.half, std::hypot(st.x1 - st.x0, st.y1 - st.y0) });
				continue;
			}
			const lab::print::Stroke &b = before->second;
			most_move = std::max({ most_move, std::abs(st.x0 - b.x0), std::abs(st.y0 - b.y0), std::abs(st.x1 - b.x1), std::abs(st.y1 - b.y1), std::abs(st.half - b.half) });
		}
		was = now;
	}
	CHECK(came > 100);
	// a step moves a crystal by no more than a few thousandths of a cm (a hundredth of a pixel at 6 px a cm, a tenth at 10x)
	CHECK(most_move < 0.003);
	CHECK(most_new < 0.003);
	// grown, a ring's crystals are as long and wide as they come
	for (const auto &[y, st] : by_site(1.0)) {
		CHECK(st.half == doctest::Approx(lab::print::NEEDLE_HALF_CM));
	}
}

// (Stage 425, the user: "add the item id to the hash") a piece's crystals are its own: the same piece and coat the same
// strokes, bit for bit (a replay's); two pieces alike and alike coated, crystals of their own; FNV-1a's value fixed
TEST_CASE("a deposit's crystals are its piece's own: the same id draws the same, two ids alike draw others (Stage 425)") {
	const lab::glass::Vessel *g = lab::glass::find("test_tube", 18.0);
	REQUIRE(g != nullptr);
	const std::vector<lab::walls::Ring> rings = lab::walls::rings_of(*g);
	const std::vector<lab::print::Coat> coats{ { 2, 0.03, true }, { 3, 0.06, true } };
	const auto same = [](const std::vector<lab::print::Stroke> &a, const std::vector<lab::print::Stroke> &b) {
		if (a.size() != b.size()) {
			return false;
		}
		for (size_t i = 0; i < a.size(); ++i) {
			if (a[i].x0 != b[i].x0 || a[i].y0 != b[i].y0 || a[i].x1 != b[i].x1 || a[i].y1 != b[i].y1 || a[i].half != b[i].half) {
				return false;
			}
		}
		return true;
	};
	const std::vector<lab::print::Stroke> one = lab::print::deposit(*g, rings, coats, lab::print::seed_of("finger"));
	const std::vector<lab::print::Stroke> again = lab::print::deposit(*g, rings, coats, lab::print::seed_of("finger"));
	const std::vector<lab::print::Stroke> other = lab::print::deposit(*g, rings, coats, lab::print::seed_of("finger2"));
	REQUIRE(one.size() > 50);
	CHECK(same(one, again));
	CHECK(!same(one, other));
	// as many in all, by the share (within a few: the same coat), not the same places
	CHECK(std::abs(static_cast<double>(one.size()) - static_cast<double>(other.size())) < 0.25 * static_cast<double>(one.size()));
	CHECK(lab::print::seed_of("") == 14695981039346656037ull);
	CHECK(lab::print::seed_of("a") == 0xaf63dc4c8601ec8cull);
}

// (Stage 425) the pass reads up to 96 strokes that begin within the longest's reach of a place along its axis
// (optics_pixel.glsl PRINT_TRIED): every glassware vessel, each ring wholly coated inside and out, holds fewer
TEST_CASE("a deposit's crystals: fewer than the pass reads at any place, on every vessel (Stage 425)") {
	size_t vessels = 0;
	for (const lab::glass::Offer &o : lab::glass::offered()) {
		for (const double ml : o.ml) {
			const lab::glass::Vessel *g = lab::glass::find(o.kind, ml);
			if (g == nullptr || g->height <= 0.0) {
				continue;
			}
			const std::vector<lab::walls::Ring> rings = lab::walls::rings_of(*g);
			for (const bool outside : { false, true }) {
				std::vector<lab::print::Coat> coats;
				for (size_t k = 0; k < rings.size(); ++k) {
					coats.push_back({ k, 10.0, outside });
				}
				const std::vector<lab::print::Stroke> strokes = lab::print::deposit(*g, rings, coats, lab::print::seed_of("finger"));
				if (strokes.empty()) {
					continue;
				}
				++vessels;
				std::vector<double> lo;
				double longest = 0.0;
				for (const lab::print::Stroke &st : strokes) {
					lo.push_back(std::min(st.y0, st.y1) - st.half);
					longest = std::max(longest, std::abs(st.y1 - st.y0) + 2.0 * st.half);
				}
				std::sort(lo.begin(), lo.end());
				size_t most = 0;
				for (size_t a = 0, b = 0; b < lo.size(); ++b) {
					while (lo[b] - lo[a] > longest) {
						++a;
					}
					most = std::max(most, b - a + 1);
				}
				INFO(o.kind << " " << ml << " mL, " << (outside ? "outside" : "inside") << ": " << strokes.size() << " crystals");
				CHECK(most < 80);
			}
		}
	}
	CHECK(vessels > 10);
}

// (Stage 425, test at a person's pace) the experiment on the screen: the burner put under the beaker, lit, its valve half
// open, the cold finger stood in it, the clock sped up as a person does to watch: the tube's crystals are a print of
// their own on it, in iodine's surface, each grown from nothing (none leaves while the coat grows), and the pass draws
// them as the truth
TEST_CASE("deposits: the cold finger experiment at a person's pace: the tube stood in the warm beaker takes a coat of crystals drawn on it, grown from nothing, frame by frame; the pass as the truth (Stage 425)") {
	namespace L = lab::optics_layout;
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/cold_finger.json");
	REQUIRE(static_cast<bool>(in));
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	auto ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto pause = [&](double seconds) {
		for (int k = 0; k < static_cast<int>(seconds * 60.0); ++k) {
			ui->frame(1.0 / 60.0);
		}
	};
	// the tube's deposit's body: its id "finger/deposit/iodine"'s (ui_compose.cpp's `thing`, its tag optics_scene.cpp's), a print
	// (FORM.x 4, FORM.w under nought) whose strokes are each their own width (its block's count under nought); its
	// crystals, and its rectangle
	const float tube = static_cast<float>(1 + (std::hash<std::string>{}("finger/deposit/iodine") % ((1u << 20) - 1)));
	const auto coat = [&](float rect[4]) {
		const lab::OpticsScene &scene = ui->optics();
		if (scene.table.empty()) {
			return 0;
		}
		const int count = static_cast<int>(scene.table[0]);
		for (int b = 0; b < count; ++b) {
			const size_t at = static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4;
			const float *form = &scene.table[at + static_cast<size_t>(L::FORM) * 4];
			if (scene.table[at + static_cast<size_t>(L::IDS) * 4] != tube || form[0] != 4.0f || form[3] > -0.5f) {
				continue;
			}
			const int start = static_cast<int>(scene.table[at + static_cast<size_t>(L::MORE) * 4] + 0.5f);
			const float n = scene.images[static_cast<size_t>(start) * 4];
			if (n < 0.0f) {
				std::copy_n(&scene.table[at + static_cast<size_t>(L::RECT) * 4], 4, rect);
				return static_cast<int>(-n);
			}
		}
		return 0;
	};
	float rect[4] = {};
	std::string missed;
	pause(1.5);
	REQUIRE_MESSAGE(lab::drag(*ui, "item:burner", "item:beaker", missed), missed);
	pause(1.5);
	REQUIRE_MESSAGE(lab::tap(*ui, "item:burner", missed), missed);
	pause(1.0);
	REQUIRE_MESSAGE(lab::tap(*ui, "valve:burner@0.5", missed), missed);
	pause(1.5);
	CHECK(coat(rect) == 0);
	REQUIRE_MESSAGE(lab::drag(*ui, "item:finger", "item:beaker", missed), missed);
	pause(1.0);
	REQUIRE_MESSAGE(lab::tap(*ui, "panel:stand", missed), missed);
	pause(1.5);
	REQUIRE_MESSAGE(lab::tap(*ui, "speed:10", missed), missed);
	// a minute and a half of the lab's: the crystals never fewer from one frame to the next, and few at a time
	int was = coat(rect), most_new = 0, fewer = 0;
	for (int k = 0; k < 9 * 60; ++k) {
		ui->frame(1.0 / 60.0);
		const int now = coat(rect);
		fewer += now < was ? 1 : 0;
		most_new = std::max(most_new, now - was);
		was = now;
	}
	const lab::LabView view = ui->lab().view();
	const lab::ItemView *finger = find(view, "finger"), *beaker = find(view, "beaker");
	REQUIRE(finger != nullptr);
	REQUIRE(beaker != nullptr);
	CHECK(finger->place == "in");
	MESSAGE("after 90 s of the lab's: " << on(*finger) * 253.8e3 << " mg on the tube, " << on(*beaker) * 253.8e3 << " mg on the beaker's walls at " << beaker->celsius << " C; " << was << " crystals drawn, at most " << most_new << " come in a frame");
	CHECK(on(*finger) * 253.8e3 > 50.0);
	CHECK(was > 100);
	CHECK(fewer == 0);
	CHECK(most_new < 10);
	// its rectangle on the tube: within its outline across (a11y's element: the tube as the screen has it)
	const lab::a11y::Element *f = nullptr;
	const std::vector<lab::a11y::Element> tree = ui->elements();
	for (const lab::a11y::Element &e : tree) {
		f = e.name == "item:finger" ? &e : f;
	}
	REQUIRE(f != nullptr);
	MESSAGE("the coat's rectangle " << rect[0] << ", " << rect[1] << ", " << rect[2] << " x " << rect[3] << "; the tube's " << f->x << ", " << f->y << ", " << f->w << " x " << f->h);
	CHECK(rect[2] > 0.0f);
	CHECK(rect[3] > 0.0f);
	// the pass as the truth over the coat (a pixel in four each way, at most 150: the truth's rays cross both vessels'
	// glass): a pixel's first estimate within the eye's least almost everywhere. (Stage 443) Under the sanitizers
	// sparsely (sparse.hpp): every third of those pixels each way, at most a ninth as many, a half of the rays across
	// (the truth was 55 of the case's 59 s in the release build, past 300 s under ASan)
	const lab::OpticsScene &scene = ui->optics();
	const int stride = 4 * sparse(), most = 150 / (sparse() * sparse()), rays = 8 / std::min(sparse(), 2);
	int compared = 0, over = 0, covered = 0;
	for (int y = static_cast<int>(rect[1]); y < static_cast<int>(rect[1] + rect[3]) && compared < most; y += stride) {
		for (int x = static_cast<int>(rect[0]); x < static_cast<int>(rect[0] + rect[2]) && compared < most; x += stride) {
			if (lab::optics_cover(scene, x, y) <= 0.0) {
				continue;
			}
			++covered;
			double shown[3], truth[3];
			lab::optics_truth(scene, x, y, shown);
			lab::optics_area_truth(scene, x, y, rays, truth);
			over += eye(shown, truth) >= lab::EYE_VISIBLE ? 1 : 0;
			++compared;
		}
	}
	MESSAGE(covered << " pixels of the coat, " << over << " over the eye's least");
	CHECK(covered > 0);
	CHECK(over * 20 <= compared);
}

