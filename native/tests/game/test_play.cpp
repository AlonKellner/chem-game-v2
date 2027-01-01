// A play (Stage 33): gestures as data, a frame at a time. The play whose frames a host times (make pass-cost) is
// played here without one, and what it is meant to do is held: a play that stopped doing it would time nothing.
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <fstream>
#include <map>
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
	double most_turn = 0.0, most_pour = 0.0, held_up = 0.0;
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
	CHECK_MESSAGE(most_pour < 330.0, "most_pour " << most_pour); // (Stage 1754: the user's 1.5 s pour: the bell's peak, about twice the mean of what the bottle holds over 1.5 s, 296 mL/s here; Stage 174's five seconds (105) is superseded)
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
