// Stage 278 (GAME_SPEC §13.18, its third part; §18 D30): every drag a twin, every control a key, targets of 24 pixels
#include "lab/a11y.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace {

// every bench the game ships
std::vector<std::string> benches() {
	std::vector<std::string> out;
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/benches")) {
		if (f.path().extension() == ".json") {
			out.push_back("data/benches/" + f.path().filename().string());
		}
	}
	std::sort(out.begin(), out.end());
	return out;
}

// D30's targets: about every target's centre, a press anywhere in the 24-pixel square takes it, or something whose
// centre is nearer the press; each fault named once
std::string target_faults(const lab::Ui &ui, float least) {
	const std::vector<lab::Ui::PressTarget> targets = ui.press_targets();
	std::map<std::string, const lab::Ui::PressTarget *> by_name;
	for (const lab::Ui::PressTarget &t : targets) {
		by_name[t.name] = &t;
	}
	std::string out;
	for (const lab::Ui::PressTarget &t : targets) {
		for (const float dx : { -11.5f, -6.0f, 0.0f, 6.0f, 11.5f }) {
			bool fault = false;
			for (const float dy : { -11.5f, -6.0f, 0.0f, 6.0f, 11.5f }) {
				const float x = t.x + dx, y = t.y + dy;
				const std::string took = ui.press_takes(x, y, least);
				if (took == t.name) {
					continue;
				}
				const auto other = by_name.find(took);
				const float mine = dx * dx + dy * dy;
				if (other != by_name.end()) {
					const float ox = other->second->x - x, oy = other->second->y - y;
					if (ox * ox + oy * oy <= mine) {
						continue; // (a nearer centre's)
					}
				}
				out += t.name + " at (" + std::to_string(static_cast<int>(dx)) + ", " + std::to_string(static_cast<int>(dy)) + "): " + (took.empty() ? std::string("nothing") : took) + "; ";
				fault = true;
				break;
			}
			if (fault) {
				break;
			}
		}
	}
	return out;
}

} // namespace

TEST_CASE("a11y twins: D30: on every bench, a press anywhere in the 24-pixel square about an item's or a handle's centre takes it, or something whose centre is nearer; its self-test: areas left at 12 pixels are found (Stage 278)") {
	int targets = 0;
	for (const std::string &bench : benches()) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read(bench), why);
		const std::string opened = bench + ": " + why;
		REQUIRE_MESSAGE(ui != nullptr, opened);
		ui->frame(1.0 / 60.0);
		targets += static_cast<int>(ui->press_targets().size());
		const std::string faults = target_faults(*ui, 24.0f);
		const std::string said = bench + ": " + faults;
		CHECK_MESSAGE(faults.empty(), said);
	}
	CHECK(targets > 300);
	// the self-test: a bench of parts and their ports with every area at 12 pixels
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/battery.json"), why);
	REQUIRE(ui != nullptr);
	ui->frame(1.0 / 60.0);
	CHECK(!target_faults(*ui, 12.0f).empty());
}

namespace {

// a bench played to where a line is drawn: the lab's bench, its clock held; a monitor and an alarm out of the drawer,
// the flask set out; or the demo's bench, its condenser's outlet
struct Bench {
	lab::Pupil p;
	explicit Bench(const std::string &bench) {
		std::string why;
		p.ui = lab::Ui::open(pupil::read(bench), why);
		REQUIRE_MESSAGE(p.ui != nullptr, why);
		p.frames(2);
	}
	void click(const std::string &what) {
		std::string why;
		REQUIRE_MESSAGE(p.click(what, why), why);
		p.frames(2);
	}
	void drag(const std::string &what, const std::string &to) {
		std::string why;
		REQUIRE_MESSAGE(p.drag(what, to, why), why);
		p.frames(2);
	}
	// two clicks where a drag would press and let go; `off`: the second three squares to the right of where it should be
	void clicks(const std::string &what, const std::string &to, bool off = false) {
		click(what);
		float x = 0, y = 0;
		REQUIRE(p.ui->locate(to, x, y));
		x += off ? 60.0f : 0.0f; // (three squares: past a flask's side)
		p.ui->pointer(x, y, false);
		p.ui->pointer(x, y, true);
		p.ui->pointer(x, y, false);
		p.frames(2);
	}
};

Bench parts() {
	Bench b("data/benches/lab.json");
	b.click("pause");
	b.drag("item:flask", "square:25,27");
	b.drag("drawer:monitor", "square:15,16");
	b.drag("drawer:alarm", "square:19,16");
	return b;
}

// D30's lines: each drawn by a drag and by two clicks; the digests after, compared; "" alike
std::string lines_faults(bool off) {
	std::string out;
	const auto compare = [&](const std::string &what, Bench a, Bench b, const std::string &from, const std::string &to) {
		a.drag(from, to);
		b.clicks(from, to, off);
		if (a.p.ui->lab().digest() != b.p.ui->lab().digest()) {
			out += what + ": not as its drag; ";
		}
	};
	compare("a sensing line", parts(), parts(), "sense:monitor1", "item:flask");
	compare("a wire", parts(), parts(), "port:monitor1", "item:alarm1");
	const auto demo = [] {
		Bench b("data/benches/demo.json");
		b.click("pause");
		return b;
	};
	compare("a condenser's line", demo(), demo(), "outlet:condenser", "item:beaker");
	return out;
}

} // namespace

TEST_CASE("a11y twins: D30: a sensing line, a wire and a condenser's line drawn by two clicks leave the lab as the drag does, digest for digest; Escape lets a line in hand go; a recorder names it the drag it is; its self-test: the second click three squares off is found (Stage 278)") {
	CHECK(lines_faults(false).empty());
	const std::string off = lines_faults(true);
	CHECK(off.find("a sensing line") != std::string::npos);
	CHECK(off.find("a wire") != std::string::npos);
	CHECK(off.find("a condenser's line") != std::string::npos);
	// Escape: the line in hand let go, none drawn
	Bench b = parts();
	b.click("sense:monitor1");
	b.p.ui->key(lab::Ui::KeyEscape);
	b.click("item:flask");
	bool sensed = false;
	for (const lab::ItemView &v : b.p.ui->lab().view().items) {
		sensed = sensed || (v.id == "monitor1" && !v.part.quantity.item.empty());
	}
	CHECK_FALSE(sensed);
	// recorded as the drag it is: a tutorial recorder names a click's line by where it begins and ends
	Bench r = parts();
	r.p.ui->record_tutorial(true);
	r.clicks("sense:monitor1", "item:flask");
	const std::vector<lab::TutorialGesture> got = r.p.ui->tutorial_recorded();
	REQUIRE(got.size() == 1);
	CHECK(got[0].drag);
	CHECK(got[0].what == "sense:monitor1");
	CHECK(got[0].to == "item:flask");
}
