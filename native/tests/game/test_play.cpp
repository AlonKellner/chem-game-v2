// A play (Stage 33): gestures as data, a frame at a time. The play whose frames a host times (make pass-cost) is
// played here without one, and what it is meant to do is held: a play that stopped doing it would time nothing.
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <fstream>
#include <map>
#include <sstream>
#include <set>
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

const lab::ItemView &item(const lab::LabView &view, const std::string &id) {
	for (const lab::ItemView &v : view.items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return view.items.front();
}

} // namespace

TEST_CASE("play: a play that is not one is refused, with the reason (Stage 33)") {
	lab::Play play;
	std::string why;
	CHECK_FALSE(lab::Play::read("{}", play, why));
	CHECK_FALSE(why.empty());
	why.clear();
	CHECK_FALSE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"button": "twice"}]})", play, why));
	CHECK(why.find("twice") != std::string::npos);
	why.clear();
	CHECK_FALSE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"wait": 3}]})", play, why));
	CHECK(why.find("wait") != std::string::npos);
	CHECK(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"to": [10, 20], "frames": 3, "mark": "there"}]})", play, why));
	CHECK_FALSE(play.over());
}

TEST_CASE("play: the play a host times sets the bench up, carries the bottle, pours it by hand and stirs, then runs at 600x (Stage 33, 36)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	std::map<std::string, int> frames;
	double most_turn = 0.0, most_pour = 0.0, held_up = 0.0, held_first = -1.0;
	for (int i = 0; i < 6000 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
		++frames[play.mark()];
		const lab::LabView now = ui->lab().view();
		const lab::ItemView *acid = nullptr; // (Stage 61: a supply, no item, until the play takes a copy out)
		for (const lab::ItemView &v : now.items) {
			acid = v.id == "acid" ? &v : acid;
		}
		if (acid == nullptr) {
			CHECK(frames["settled"] == 0); // (out before the bench is set)
			continue;
		}
		most_turn = std::max(most_turn, acid->turn);
		if (acid->pours_ml_s > 0.0) {
			held_first = held_first < 0.0 ? acid->liquid_ml : held_first; // (what the bottle held when its flow began)
		}
		most_pour = std::max(most_pour, acid->pours_ml_s);
		if (play.mark() == "stir") {
			held_up = std::max(held_up, item(now, "flask").suspended);
		}
	}
	CHECK(play.over());
	CHECK_MESSAGE(play.missed().empty(), "not on the screen when its step came: " << play.missed());
	CHECK(frames["settled"] == 60);
	CHECK(frames["carry"] == 90);
	CHECK(frames["pour"] == 481);
	CHECK(frames["stir"] == 360);
	CHECK(frames["fast"] == 360); // (Stage 36: and on at 600 times the clock's speed)
	const lab::LabView view = ui->lab().view();
	const lab::ItemView &flask = item(view, "flask");
	const lab::ItemView &acid = item(view, "acid");
	// the bottle was turned past level and ran at a hand's rate (Stage 172: some thirty millilitres a second, for the
	// three and a half seconds these frames hold it); what ran is in the flask, with the powder tipped in before
	CHECK(most_turn > 1.5);
	CHECK(most_pour > 20.0);
	CHECK_MESSAGE(most_pour < 1.095 * (1.0 / (0.75 * 1.5)) * held_first, "most_pour " << most_pour << " of " << held_first << " mL"); // (Stage 1754: the 1.5 s pour's top is all / (0.75 x 1.5 s), 0.889 of what the bottle holds a second; the user's figure lets it 9.1 % over: 1.095 x that. Stage 174's five seconds, 105, is superseded)
	CHECK(flask.liquid_ml > 30.0);
	CHECK(acid.liquid_ml < 215.0);
	CHECK(flask.place == "bench");
	CHECK(acid.place == "bench");
	// stirred: a vortex stands in it, and it holds powder up while it stirs (Stage 44: the acid dissolves the
	// malachite, so after the half hour at 600x none is left to hold up)
	CHECK(flask.swirl_j > 0.0);
	CHECK(flask.vortex > 0.0);
	CHECK(held_up > 0.0);
}

TEST_CASE("play: a step at rest begins once the view is: the frames while a zoom's view still moves are given unmarked, then the step's own, as many as it says (Stage 187)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	// (Stage 280) the machine's clock a second on at every frame, as under a heavy load: the view rests by the screen's
	// own, its frames' seconds (VIEW_QUIET_MS of 1/120 s frames), whatever the machine's says
	double now_ms = 0.0;
	ui->set_clock([&] { return now_ms; });
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"to": [900, 500], "frames": 2}, {"frames": 4, "zoom": 1.25, "mark": "zoom"}, {"rest": true, "frames": 5, "mark": "close"}]})", play, why), why);
	std::vector<std::string> marks;
	std::vector<bool> moving;
	for (int i = 0; i < 100 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
		marks.push_back(play.mark());
		moving.push_back(ui->view_moving());
		now_ms += 1000.0;
	}
	int zoom = 0, close = 0, between = 0;
	for (size_t i = 0; i < marks.size(); ++i) {
		zoom += marks[i] == "zoom" ? 1 : 0;
		close += marks[i] == "close" ? 1 : 0;
		between += i >= 6 && marks[i].empty() ? 1 : 0;
		if (marks[i] == "close") {
			CHECK_FALSE(moving[i]); // (every frame of the step at rest)
		}
	}
	CHECK(zoom == 4);
	CHECK(close == 5);
	CHECK(between == static_cast<int>(std::ceil(lab::Ui::VIEW_QUIET_MS * 120.0 / 1000.0)) - 1); // (the zoom's last notch, then until the view rests: 14 frames)
	// a step at rest whose view never moved begins at once
	lab::Play still;
	REQUIRE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"rest": true, "frames": 3, "mark": "now"}]})", still, why));
	REQUIRE(still.next(*ui));
	CHECK(still.mark() == "now");
}

TEST_CASE("play: a play's frames are the screen's clock's, not the machine's: a zoom, its rest, a carry and a pour give the same marks, the same view at rest and the same scenes whether the machine's clock stands or leaps a second a frame (Stage 280)") {
	const char *text = R"({"format": "chem-play/1", "steps": [{"to": [900, 500], "frames": 2}, {"frames": 4, "zoom": 1.25, "mark": "zoom"}, {"rest": true, "frames": 10, "mark": "close"},
		{"to": "item:acid", "button": "click"}, {"to": "item:flask", "frames": 30, "mark": "carry"}, {"button": "down", "mark": "pour"}, {"frames": 60, "mark": "pour"}, {"button": "up"}, {"frames": 20, "mark": "after"}]})";
	struct Frame {
		std::string mark;
		bool moving = false;
		bool made = false; // (the scene made again at this frame: revisions are the process's count, not a screen's)
		std::vector<float> table;
		bool operator==(const Frame &) const = default;
	};
	const auto run = [&](double leap_ms) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		double now_ms = 0.0;
		ui->set_clock([&] { return now_ms; });
		lab::Play play;
		REQUIRE_MESSAGE(lab::Play::read(text, play, why), why);
		std::vector<Frame> frames;
		uint64_t last = 0;
		for (int i = 0; i < 400 && play.next(*ui); ++i) {
			ui->frame(1.0 / 120.0);
			const lab::OpticsScene &scene = ui->optics();
			frames.push_back({ play.mark(), ui->view_moving(), scene.revision != last, scene.table });
			last = scene.revision;
			now_ms += leap_ms;
		}
		return frames;
	};
	const std::vector<Frame> standing = run(0.0), leaping = run(1000.0);
	REQUIRE(standing.size() == leaping.size());
	int close = 0, pour = 0, moving = 0;
	for (size_t i = 0; i < standing.size(); ++i) {
		CHECK_MESSAGE(standing[i] == leaping[i], "frame " << i << " (" << standing[i].mark << ")");
		close += standing[i].mark == "close" ? 1 : 0;
		moving += standing[i].moving ? 1 : 0;
		pour += standing[i].mark == "pour" ? 1 : 0;
	}
	CHECK(close == 10);
	CHECK(pour > 60);
	const int waited = static_cast<int>(std::ceil(lab::Ui::VIEW_QUIET_MS * 120.0 / 1000.0)) - 1; // (14 frames given unmarked until the view rests)
	CHECK(moving == 4 + waited - 1); // (the zoom's 4 frames, then those it waited: the last of them at rest once run)
}

// (Stage 1754, the judge 2027-01-01) One plan at every frame rate: the scripted play's hand-poured bottle at 30, 60, 120 and 144 frames a second. What the
// view tells of the stream is what the plan told and the bottle lost, as the bar reads it: no frame past 1.095 x the bell's top (all / (0.75 x 1.5 s), the
// user's 9.1 %), no change over a lab step (a 60th of a second, or a frame if longer) beyond ui.23's 0.08 of the top, and what it tells over the pour
// (by the lab's clock) is what left the bottle, within 0.15 mL (the view tells the rate of the step before the frame)
TEST_CASE("play: the hand's pour is one plan at 30, 60, 120 and 144 frames a second: the bell's top, its steps and what left the bottle (Stage 1754)") {
	for (const double hz : { 30.0, 60.0, 120.0, 144.0 }) {
		CAPTURE(hz);
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui, why);
		lab::Play play;
		REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
		int64_t ticks_was = 0;
		double held = -1.0, after = 0.0, told = 0.0, most = 0.0, drops = 0.0; // (drops: what left as drops, each counted once, by when it left)
		std::set<int64_t> dropped;
		double bottle_is = 0.0, apart = 0.0, clock = 0.0, first_s = -1.0, last_s = 0.0;
		std::vector<double> flows; // (each frame from the first with flow: the stream's rate)
		for (int i = 0; i < 6000 && play.next(*ui); ++i) {
			ui->frame(1.0 / hz);
			const int64_t now_ticks = ui->lab().view().ticks;
			const double lab_dt = static_cast<double>(now_ticks - ticks_was) / 6.0e7;
			ticks_was = now_ticks;
			for (const lab::ItemView &v : ui->lab().view().items) {
				if (v.id != "acid") {
					continue;
				}
				const double bottle_was = bottle_is;
				bottle_is = v.liquid_ml;
				if (v.pours_ml_s > 0.0 || held >= 0.0) {
					held = held < 0.0 ? std::max(v.liquid_ml, bottle_was) : held; // (the bottle before the step that first let go)
					flows.push_back(v.pours_ml_s);
					most = std::max(most, v.pours_ml_s);
					told += v.pours_ml_s * lab_dt;
					clock += lab_dt;
					first_s = first_s < 0.0 && v.pours_ml_s > 0.0 ? clock - lab_dt : first_s;
					last_s = v.pours_ml_s > 0.0 ? clock : last_s;
					for (const auto &d : v.drop_falls) {
						drops += dropped.insert(d.left).second ? d.ml : 0.0;
					}
					after = v.liquid_ml;
					apart = std::max(apart, std::fabs(told - (held - v.liquid_ml))); // (at every frame: what is told of the steps so far against what has left)
				}
			}
		}
		REQUIRE(held > 200.0);
		const double top = held / (0.75 * 1.5);
		const size_t back = static_cast<size_t>(std::ceil(hz / 60.0 - 1.0e-9)); // (frames in a lab step of a 60th of a second, at least one)
		double steepest = 0.0;
		for (size_t k = back; k < flows.size(); ++k) {
			steepest = std::max(steepest, std::fabs(flows[k] - flows[k - back]));
		}
		const double window = static_cast<double>(back) / hz; // s
		for (size_t k = back; k < flows.size(); ++k) {
			if (std::fabs(flows[k] - flows[k - back]) >= steepest - 1e-12) {
				MESSAGE("steepest at frame " << k << ": " << flows[k - back] << " -> " << flows[k]);
			}
		}
		MESSAGE(hz << " Hz: held " << held << " mL, most " << most << " mL/s (top " << top << "), steepest " << steepest << " mL/s over " << window << " s, told " << told << " mL over " << last_s - first_s << " s (at most " << apart << " from what had left at a frame) and " << drops << " as drops, left the bottle " << held - after << " mL");
		CHECK(most <= 1.095 * top);
		CHECK(most >= 0.92 * top);
		CHECK(steepest <= 0.08 * top * window * 60.0);
		CHECK(std::fabs(told + drops - (held - after)) <= 0.1); // (the drop that leaves when the plan ends is the one thing a flow does not tell: counted by its own record)
		CHECK(last_s - first_s <= 1.5 + 1.0e-6); // (the entire pour lasts 1.5 seconds and not any longer: the first frame with a stream to the last)
		CHECK(last_s - first_s >= 1.4);
		CHECK(apart <= 0.1); // (and at every frame of the pour, step by step: the stream's told is what left in the steps so far, before that drop)
	}
}
