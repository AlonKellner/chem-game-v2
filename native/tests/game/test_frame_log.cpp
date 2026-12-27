// The frame log (Stage 1653, docs/TDD_1653_FRAME_LOG.md): the game's own frame times, at the user's own window and load.
// A ring of the last 600 frames, their statistics, the file, and the overlay's corner (F3), tested natively.
#include "lab/frame_log.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

constexpr double FRAME_S = 1.0 / 60.0;

std::unique_ptr<lab::Ui> bench() {
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [12, 7], "contents": {"water": {"g": 150}}}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	return ui;
}

void frames(lab::Ui &ui, int n) {
	for (int k = 0; k < n; ++k) {
		ui.frame(FRAME_S);
	}
}

// a person's pace: a key, a few frames before and after
void press(lab::Ui &ui, lab::Ui::Key key) {
	frames(ui, 3);
	ui.key(key);
	frames(ui, 3);
}

lab::FrameSample sample(double ms) {
	return lab::FrameSample{ ms, 2560, 1440, 2.0, 1.5 };
}

bool drawn(lab::Ui &ui, const std::string &text) {
	return ui.draw().text.find(text) != std::string::npos;
}

std::filesystem::path scratch(const char *name) {
	const std::filesystem::path p = std::filesystem::current_path() / "frame_log_test_1653" / name;
	std::filesystem::remove_all(p);
	return p;
}

std::string slurp(const std::string &path) {
	std::ifstream in(path);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

} // namespace

TEST_CASE("frame log: the ring keeps exactly the last 600 frames in order: fewer than 600, exactly 600, and past it wrapping more than once (Stage 1653)") {
	lab::FrameLog log;
	CHECK(log.size() == 0);
	CHECK(log.frames().empty());
	for (int k = 1; k <= 10; ++k) {
		log.record(sample(k));
	}
	REQUIRE(log.size() == 10);
	CHECK(log.frames().front().ms == 1.0);
	CHECK(log.frames().back().ms == 10.0);
	for (int k = 11; k <= 600; ++k) {
		log.record(sample(k));
	}
	REQUIRE(log.size() == 600);
	CHECK(log.frames().front().ms == 1.0);
	CHECK(log.frames().back().ms == 600.0);
	log.record(sample(601));
	REQUIRE(log.size() == 600);
	CHECK(log.frames().front().ms == 2.0);
	CHECK(log.frames().back().ms == 601.0);
	for (int k = 602; k <= 1750; ++k) {
		log.record(sample(k));
	}
	const auto kept = log.frames();
	REQUIRE(kept.size() == 600);
	CHECK(log.total() == 1750);
	for (size_t k = 0; k < kept.size(); ++k) {
		CHECK(kept[k].ms == doctest::Approx(1151.0 + static_cast<double>(k)));
	}
}

TEST_CASE("frame log: the statistics of a known sequence: mean, nearest-rank p50 and p95, max, fps (Stage 1653)") {
	lab::FrameLog log;
	CHECK(log.stats().frames == 0);
	CHECK(log.stats().fps == 0.0);
	for (int k = 100; k >= 1; --k) { // 1..100 ms, given out of order
		log.record(sample(k));
	}
	const lab::FrameStats s = log.stats();
	CHECK(s.frames == 100);
	CHECK(s.mean_ms == doctest::Approx(50.5));
	CHECK(s.p50_ms == 50.0);
	CHECK(s.p95_ms == 95.0);
	CHECK(s.max_ms == 100.0);
	CHECK(s.fps == doctest::Approx(1000.0 / 50.5));
	lab::FrameLog steady;
	for (int k = 0; k < 30; ++k) {
		steady.record(sample(8.0));
	}
	CHECK(steady.stats().fps == doctest::Approx(125.0));
	CHECK(steady.stats().p95_ms == 8.0);
}

TEST_CASE("frame log: the file written, read back whole: header, window, scale, load a second, and every sample, to a folder of the test's own (Stage 1653)") {
	lab::FrameLog log;
	for (int k = 0; k < 700; ++k) { // 100 past the ring
		log.record(lab::FrameSample{ 10.0 + (k % 7), 1920, 1080, 1.0, k < 400 ? 2.5 : 4.0, 0.25 + 0.01 * k }); // the process's CPU a frame: 0.01 s
	}
	const std::filesystem::path dir = scratch("file") / "nested";
	std::string path, why;
	REQUIRE_MESSAGE(log.write(dir.string(), "2026-12-27_10-00-00.000", path, why), why);
	CHECK(std::filesystem::path(path) == dir / "2026-12-27_10-00-00.000.json");
	const nlohmann::json j = nlohmann::json::parse(slurp(path));
	CHECK(j.at("format") == "chem-frame-log/1");
	CHECK(j.at("stamp") == "2026-12-27_10-00-00.000");
	CHECK(j.at("frames") == 600);
	CHECK(j.at("window") == nlohmann::json::array({ 1920, 1080 }));
	CHECK(j.at("scale") == 1.0);
	CHECK(j.at("stats").at("max_ms") == 16.0);
	REQUIRE(j.at("samples").size() == 600);
	CHECK(j.at("samples").at(0).at("ms") == 10.0 + (100 % 7));
	CHECK(j.at("samples").at(599).at("w") == 1920);
	// about 600 frames of ~13 ms: seven or eight seconds, a load each
	CHECK(j.at("load_per_second").size() >= 7);
	CHECK(j.at("load_per_second").size() <= 9);
	CHECK(j.at("load_per_second").at(0) == 2.5); // frame 100 on: the first 300 of those are under 400
	CHECK(j.at("load_per_second").back() == 4.0);
	// a second each: its frames and ms, and the CPU the process used in it (0.01 s a frame)
	const auto &seconds = j.at("seconds");
	REQUIRE(seconds.size() == j.at("load_per_second").size());
	double ms = 0.0;
	int n = 0;
	for (size_t k = 0; k < seconds.size(); ++k) {
		const auto &sec = seconds.at(k);
		ms += sec.at("ms").get<double>();
		n += sec.at("frames").get<int>();
		if (k + 1 < seconds.size()) {
			CHECK(sec.at("ms").get<double>() >= 1000.0); // a second of frame time, to its frame's end
		}
	}
	CHECK(n == 600);
	CHECK(ms == doctest::Approx(log.stats().mean_ms * 600.0));
	CHECK(seconds.at(1).at("cpu_s").get<double>() == doctest::Approx(0.01 * seconds.at(1).at("frames").get<int>()));
	CHECK(seconds.at(1).at("load") == 2.5);
	CHECK(j.at("launch_s").get<double>() == doctest::Approx(log.launch_s()));
	CHECK(log.launch_s() > 9.0); // the 700 frames recorded, 100 of them past the ring
	lab::FrameLog back;
	REQUIRE_MESSAGE(lab::FrameLog::parse(slurp(path), back, why), why);
	CHECK(back.frames() == log.frames());
	CHECK_FALSE(lab::FrameLog::parse("{\"format\": \"other\"}", back, why));
	CHECK_FALSE(lab::FrameLog::parse("not json", back, why));
	std::filesystem::remove_all(scratch("file"));
}

TEST_CASE("frame log: the corner's lines state the statistics, the window, the scale and the load (Stage 1653)") {
	lab::FrameLog log;
	for (int k = 1; k <= 100; ++k) {
		log.record(lab::FrameSample{ static_cast<double>(k), 3024, 1964, 2.0, 3.25 });
	}
	const auto lines = log.overlay_lines();
	REQUIRE(lines.size() == 4);
	CHECK(lines[0] == "frames: 19.8 fps over 100");
	CHECK(lines[1] == "ms: mean 50.5  p95 95.0  max 100.0");
	CHECK(lines[2] == "window: 3024x1964 px, scale 2.00");
	CHECK(lines[3] == "load: 3.25");
	lab::FrameLog unknown;
	unknown.record(lab::FrameSample{ 8.0, 800, 600, 1.0, -1.0 });
	CHECK(unknown.overlay_lines().back() == "load: unknown");
}

TEST_CASE("frame log: the process's own CPU of the last second, a core's share, is a line of the corner where the host gives it (Stage 1653)") {
	lab::FrameLog log;
	for (int k = 0; k < 300; ++k) { // 10 ms frames; 4 ms of CPU each: 0.4 of a core
		log.record(lab::FrameSample{ 10.0, 1920, 1080, 1.0, 1.0, 0.004 * k });
	}
	CHECK(log.cpu_rate() == doctest::Approx(0.4));
	REQUIRE(log.overlay_lines().size() == 5);
	CHECK(log.overlay_lines()[4] == "this game's cpu: 0.40 of a core");
	lab::FrameLog unknown;
	for (int k = 0; k < 30; ++k) {
		unknown.record(sample(10.0));
	}
	CHECK(unknown.cpu_rate() < 0.0);
	CHECK(unknown.overlay_lines().size() == 4);
}

TEST_CASE("frame log: off as opened, it draws nothing and adds nothing to the draw list however many frames are noted; F3 shows it, F3 again hides it (Stage 1653)") {
	auto ui = bench();
	frames(*ui, 5);
	const size_t before = ui->draw().commands.size();
	CHECK_FALSE(ui->frame_log_shown());
	for (int k = 0; k < 50; ++k) {
		ui->frame_note(sample(9.0));
		ui->frame(FRAME_S);
	}
	CHECK(ui->frame_log().size() == 50); // noted always: the file has what the overlay was not on for
	CHECK(ui->draw().commands.size() == before);
	CHECK_FALSE(drawn(*ui, "fps over"));
	float x = 0.0f, y = 0.0f;
	CHECK_FALSE(ui->locate("frame_log", x, y));
	ui->key(lab::Ui::KeyFrameLog);
	frames(*ui, 2);
	CHECK(ui->frame_log_shown());
	CHECK(ui->draw().commands.size() > before);
	ui->key(lab::Ui::KeyFrameLog);
	frames(*ui, 2);
	CHECK_FALSE(ui->frame_log_shown());
	CHECK(ui->draw().commands.size() == before);
}

TEST_CASE("frame log: the overlay's drawn text is the statistics of the frames noted, and Ui::locate finds its corner on the screen (Stage 1653)") {
	auto ui = bench();
	for (int k = 1; k <= 20; ++k) {
		ui->frame_note(lab::FrameSample{ static_cast<double>(k), 1710, 1107, 2.0, 0.5 });
	}
	ui->key(lab::Ui::KeyFrameLog);
	frames(*ui, 2);
	const lab::FrameLog &log = ui->frame_log();
	for (const std::string &line : log.overlay_lines()) {
		CHECK_MESSAGE(drawn(*ui, line), line);
	}
	CHECK(drawn(*ui, "window: 1710x1107 px, scale 2.00"));
	CHECK(drawn(*ui, "load: 0.50"));
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("frame_log", x, y));
	CHECK(x > 1500.0f);
	CHECK(y > 900.0f);
	ui->frame_note(sample(500.0)); // a slow frame moves what it says
	frames(*ui, 1);
	CHECK(drawn(*ui, "max 500.0"));
}

TEST_CASE("frame log: at a person's pace F3 toggles it on the screen's own key path; F4 and F3-off each write a NEW file, said in the corner for 3 s; the exit writes only frames new since the last write (Stage 1653)") {
	const std::filesystem::path dir = scratch("keys");
	auto ui = bench();
	ui->set_frame_log_dir(dir.string(), "run");
	std::string path, why;
	CHECK_FALSE(ui->write_frame_log(path, why, true)); // never on: the exit leaves nothing
	CHECK_FALSE(std::filesystem::exists(dir));
	for (int k = 0; k < 90; ++k) {
		ui->frame_note(sample(11.0));
		ui->frame(FRAME_S);
	}
	press(*ui, lab::Ui::KeyFrameLog);
	CHECK(ui->frame_log_shown());
	CHECK_FALSE(std::filesystem::exists(dir)); // on: not written yet
	press(*ui, lab::Ui::KeyFrameLogSave);
	CHECK(std::filesystem::exists(dir / "run_1.json"));
	CHECK(drawn(*ui, "saved: ")); // where it went is said in the corner
	CHECK_FALSE(drawn(*ui, "not saved"));
	CHECK(drawn(*ui, "run_1.json")); // the path's tail, its file's name whole
	CHECK(ui->frame_log_shown()); // F4 leaves it on
	ui->frame_note(sample(30.0));
	press(*ui, lab::Ui::KeyFrameLog);
	CHECK_FALSE(ui->frame_log_shown());
	REQUIRE(std::filesystem::exists(dir / "run_2.json")); // off: written, as a file of its own
	CHECK(std::filesystem::exists(dir / "run_1.json")); // the first, never written over
	CHECK(drawn(*ui, "run_2.json")); // off, the word of it stands in the corner...
	frames(*ui, 200); // ...3 s, and then no more
	CHECK_FALSE(drawn(*ui, "run_2.json"));
	CHECK_FALSE(drawn(*ui, "saved: "));
	lab::FrameLog back;
	REQUIRE_MESSAGE(lab::FrameLog::parse(slurp((dir / "run_2.json").string()), back, why), why);
	CHECK(back.size() == 91);
	CHECK(back.frames().back().ms == 30.0);
	CHECK(lab::FrameLog::parse(slurp((dir / "run_1.json").string()), back, why));
	CHECK(back.size() == 90); // what was there when F4 was pressed
	CHECK_FALSE(ui->write_frame_log(path, why, true)); // the exit: nothing new since the last write
	CHECK_FALSE(std::filesystem::exists(dir / "run_3.json"));
	ui->frame_note(sample(12.0));
	CHECK(ui->write_frame_log(path, why, true)); // the exit, with a frame since
	CHECK(std::filesystem::exists(dir / "run_3.json"));
	CHECK(std::filesystem::path(path) == dir / "run_3.json");
	std::filesystem::remove_all(dir);
}

TEST_CASE("frame log: a file that cannot be written is said so, and is not counted as a save (Stage 1653)") {
	const std::filesystem::path dir = scratch("refused");
	std::filesystem::create_directories(dir);
	{
		std::ofstream(dir / "blocker") << "a file where the folder would be";
	}
	auto ui = bench();
	ui->set_frame_log_dir((dir / "blocker" / "inside").string(), "run");
	ui->frame_note(sample(9.0));
	press(*ui, lab::Ui::KeyFrameLog);
	press(*ui, lab::Ui::KeyFrameLogSave);
	CHECK(drawn(*ui, "not saved: "));
	CHECK_FALSE(drawn(*ui, "saved: /"));
	std::string path, why;
	CHECK_FALSE(ui->write_frame_log(path, why, true)); // still unsaved: the exit tries again, and says why
	CHECK_FALSE(why.empty());
	std::filesystem::remove_all(dir);
}
