// The smell at the pointer (T-SMELL-7, Stage 1992; GAME_SPEC §12.5 The smell at the pointer; docs/roadmap/SMELL.md §9): a look as
// the shader takes it, its strength, its pulse and its words (lab/smell_look.hpp); and its card on a real bench, a hand's
// pace through it.
#include "lab/smell_look.hpp"
#include "lab/text_metrics.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <optional>
#include <sstream>

namespace {

std::shared_ptr<const lab::Smells> table() {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/smell/table.json");
	std::stringstream text;
	text << in.rdbuf();
	std::string why;
	auto out = lab::Smells::read(text.str(), why);
	REQUIRE_MESSAGE(out != nullptr, why);
	return out;
}

constexpr const char *BENCH = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "solvent", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [26, 22],
		"contents": {"acetone": {"g": 40}}},
	{"id": "water", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [40, 22],
		"contents": {"water": {"g": 100}}}]})";

std::unique_ptr<lab::Ui> bench(const char *text) {
	std::string why;
	auto ui = lab::Ui::open(text, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	return ui;
}

void frames(lab::Ui &ui, int n) {
	for (int k = 0; k < n; ++k) {
		ui.frame(1.0 / 60.0);
		(void)ui.optics();
		(void)ui.draw();
	}
}

std::optional<lab::a11y::Element> element(lab::Ui &ui, const std::string &name) {
	for (lab::a11y::Element &e : ui.elements()) {
		if (e.name == name) {
			return e;
		}
	}
	return std::nullopt;
}

const lab::DrawCommand *disc(const lab::DrawList &list) {
	const auto at = std::find_if(list.commands.begin(), list.commands.end(), [](const lab::DrawCommand &c) { return c.type == lab::DrawCommand::Smell; });
	return at == list.commands.end() ? nullptr : &*at;
}

} // namespace

TEST_CASE("smell look: a row's sixteen numbers are the shader's as the research draws them, acetone's and ammonia's (Stage 1992)") {
	// (tools/smell/smell/looks.py colour_lab and OKLab to sRGB, procedural.soft_of, on data/smell/table.json's rows)
	const auto smells = table();
	const lab::smell::Look a = lab::smell::look_of(smells->of_species("acetone_vapour")->look), n = lab::smell::look_of(smells->of_species("ammonia")->look);
	const std::array<double, 3> front{ 0.8691906928, 0.9161069216, 0.9590802928 }, back{ 0.7598783472, 0.4253970576, 0.3780665994 }, other{ 0.2170328955, 0.1737691743, 0.2951616756 };
	for (size_t k = 0; k < 3; ++k) {
		CHECK(a.front[k] == doctest::Approx(front[k]).epsilon(1e-8));
		CHECK(a.back[k] == doctest::Approx(back[k]).epsilon(1e-8));
		CHECK(n.back[k] == doctest::Approx(other[k]).epsilon(1e-8));
	}
	CHECK(a.soft == doctest::Approx(0.3472077242).epsilon(1e-8));
	CHECK(a.after == 0.0);
	CHECK(n.after == doctest::Approx(0.0060863782).epsilon(1e-6));
	CHECK(a.knobs[2] == lab::smell::DIRECTION); // (held: no row's own)
	CHECK(a.knobs[8] == smells->of_species("acetone_vapour")->look[13]);
}

TEST_CASE("smell look: its strength is over the room's level or the strongest in view, its pulse a second in three with no step, its level in words rises with it (Stage 1992)") {
	CHECK(lab::smell::shown(0.165, 0.1) == doctest::Approx(0.5)); // (under the room's level: by its own strength)
	CHECK(lab::smell::shown(0.3, 0.6) == doctest::Approx(0.5)); // (over it: by the strongest)
	CHECK(lab::smell::shown(0.6, 0.6) == 1.0);
	CHECK(lab::smell::shown(0.0, 0.0) == 0.0);
	double last = lab::smell::pulse(0.0), most = 0.0, step = 0.0;
	CHECK(last == 0.0);
	for (int k = 1; k <= 720; ++k) {
		const double p = lab::smell::pulse(k / 120.0);
		step = std::max(step, std::fabs(p - last));
		most = std::max(most, p);
		last = p;
	}
	CHECK(most == doctest::Approx(1.0));
	CHECK(step < 0.03);
	CHECK(lab::smell::pulse(2.0) == 0.0);
	std::vector<std::string> said;
	for (const double i : { 0.03, 0.1, 0.25, 0.5, 0.8 }) {
		said.emplace_back(lab::smell::level_word(i));
	}
	CHECK(said == std::vector<std::string>{ "barely there", "faint", "clear", "strong", "overpowering" });
}

TEST_CASE("smell look: a mixture is said by its parts' first words, each once and the stronger's first; a source's word for strength is left out; a borrowed smell says like what (Stage 1992)") {
	const auto smells = table();
	const lab::smell::Part parts[] = { { 1e-3, smells->of_species("ammonia") }, { 1e-3, smells->of_species("sulfur_dioxide") } };
	const lab::smell::Words both = lab::smell::words_of(lab::smell::point(parts), parts);
	MESSAGE("ammonia with sulfur dioxide: " << both.line());
	REQUIRE(both.words.size() == 4);
	CHECK(std::find(both.words.begin(), both.words.end(), "ammoniacal") != both.words.end());
	CHECK(std::find(both.words.begin(), both.words.end(), "burnt matches") != both.words.end());
	for (const std::string &w : both.words) {
		CHECK(std::count(both.words.begin(), both.words.end(), w) == 1);
	}
	const lab::smell::Part gas[] = { { 1e-2, smells->of_species("butane_vapour") } };
	CHECK(lab::smell::words_of(lab::smell::point(gas), gas).line() == "gassy, gasoline, disagreeable"); // ("faint" left out)
	const lab::smell::Part kin[] = { { 1e-2, smells->of_species("dodecane_vapour") } };
	CHECK(lab::smell::words_of(lab::smell::point(kin), kin).line() == "like butane");
	CHECK(lab::smell::words_of(lab::smell::Point{}, {}).words.empty());
}

TEST_CASE("smell card: a hand that rests over acetone is shown its smell in words after half a second, every word inside the card and in the tree; gone again, no smell is left (Stage 1992)") {
	auto ui = bench(BENCH);
	ui->set_smells(table());
	float x = 0, y = 0;
	frames(*ui, 120);
	REQUIRE(ui->locate("item:solvent", x, y));
	ui->pointer(x + 30.0f, y - 90.0f, false);
	frames(*ui, 20);
	CHECK(ui->smell_shown().level == 0.0); // (a third of a second: passed over)
	CHECK_FALSE(element(*ui, "smell:card").has_value());
	frames(*ui, 60);
	const lab::Ui::SmellShown s = ui->smell_shown();
	CHECK(s.level == 1.0);
	CHECK(s.words == "solvent, ketonic, sharp, sweetish");
	const auto told = element(*ui, "smell:card");
	REQUIRE(told.has_value());
	CHECK(told->value.find(s.words) != std::string::npos);
	CHECK(told->value.find(s.says) != std::string::npos);
	const lab::DrawList &list = ui->draw();
	const lab::DrawCommand *d = disc(list);
	REQUIRE(d != nullptr);
	CHECK(d->count == 11);
	CHECK((d->color & 0xffu) > 0u);
	CHECK(d->x >= s.x);
	CHECK(d->y + d->h <= s.y + s.h);
	int lines = 0;
	for (const lab::DrawCommand &c : list.commands) { // (a line of it past its edge would be seen cut by nothing, over the room)
		if (c.type == lab::DrawCommand::Text && c.x > s.x && c.x < s.x + s.w && c.y > s.y && c.y < s.y + s.h) {
			++lines;
			CHECK(c.x >= d->x + d->w);
			CHECK(static_cast<double>(c.x) + lab::typeset::width(std::string_view(list.text).substr(static_cast<size_t>(c.first), static_cast<size_t>(c.count)), c.h) <= static_cast<double>(s.x + s.w));
		}
	}
	CHECK(lines >= 2);
	// (it lies on neither the glass nor the pointer)
	float gx = 0, gy = 0;
	REQUIRE(ui->locate("item:solvent", gx, gy));
	CHECK_FALSE((gx > s.x && gx < s.x + s.w && gy > s.y && gy < s.y + s.h));
	CHECK_FALSE((x + 30.0f > s.x && x + 30.0f < s.x + s.w && y - 90.0f > s.y && y - 90.0f < s.y + s.h));
	ui->pointer(x - 900.0f > 20.0f ? x - 900.0f : 20.0f, 20.0f, false);
	frames(*ui, 60);
	CHECK(ui->smell_shown().level == 0.0);
	CHECK(disc(ui->draw()) == nullptr);
}

TEST_CASE("smell card: nothing of it changes at once as a hand sniffs about: its share, its place and its strength a little each frame (SM1) (Stage 1992)") {
	auto ui = bench(BENCH);
	ui->set_smells(table());
	frames(*ui, 120);
	float x = 0, y = 0;
	REQUIRE(ui->locate("item:solvent", x, y));
	ui->pointer(x + 30.0f, y - 90.0f, false);
	lab::Ui::SmellShown last = ui->smell_shown();
	double share = 0.0, strength = 0.0;
	float moved = 0.0f;
	for (int k = 0; k < 420; ++k) {
		if (k > 90 && k < 290) { // (a slow sniff to the side and back, 180 px a second)
			ui->pointer(x + 30.0f + 3.0f * static_cast<float>(k < 190 ? k - 90 : 290 - k), y - 90.0f, false);
		}
		frames(*ui, 1);
		const lab::Ui::SmellShown s = ui->smell_shown();
		share = std::max(share, std::fabs(s.level - last.level));
		if (last.level > 0.0 && s.level > 0.0) {
			strength = std::max(strength, std::fabs(s.intensity - last.intensity));
			moved = std::max(moved, std::hypot(s.x - last.x, s.y - last.y));
		}
		last = s;
	}
	CHECK(last.level == 1.0);
	CHECK(share <= 1.0 / 60.0 / 0.25 + 1e-9);
	CHECK(strength < 0.03);
	CHECK(moved < 60.0f); // (its easing's first step across half the room)
}

TEST_CASE("smell card: a bench with no odour shows none, a copy with no table none, smells off none; still, nothing of it moves, and the lab's clock stopped it goes on moving (Stage 1992)") {
	const auto smells = table();
	const auto over = [&](lab::Ui &ui, const char *what) {
		frames(ui, 120);
		float x = 0, y = 0;
		REQUIRE(ui.locate(what, x, y));
		ui.pointer(x + 30.0f, y - 90.0f, false);
		frames(ui, 90);
	};
	auto none = bench(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "water", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [26, 22],
			"contents": {"water": {"g": 100}}}]})");
	none->set_smells(smells);
	over(*none, "item:water");
	CHECK(none->smell_shown().level == 0.0);
	auto bare = bench(BENCH);
	over(*bare, "item:solvent");
	CHECK(bare->smell_shown().level == 0.0);
	std::string why;
	auto off = bench(BENCH);
	off->set_smells(smells);
	REQUIRE_MESSAGE(off->set_settings(R"({"format": "chem-settings/1", "smells": "off"})", why), why);
	over(*off, "item:solvent");
	CHECK(off->smell_shown().level == 0.0);
	const auto numbers = [](lab::Ui &ui) {
		const lab::DrawList &list = ui.draw();
		const lab::DrawCommand *d = disc(list);
		REQUIRE(d != nullptr);
		return std::vector<float>(list.points.begin() + 2 * d->first + 18, list.points.begin() + 2 * d->first + 21); // (the pulse, the bands' shift)
	};
	auto still = bench(BENCH);
	still->set_smells(smells);
	REQUIRE_MESSAGE(still->set_settings(R"({"format": "chem-settings/1", "smells": "still"})", why), why);
	CHECK(still->settings().find("\"still\"") != std::string::npos);
	over(*still, "item:solvent");
	const std::vector<float> was = numbers(*still);
	frames(*still, 47);
	CHECK(numbers(*still) == was);
	CHECK(was[0] == 0.0f);
	auto shown = bench(BENCH);
	shown->set_smells(smells);
	over(*shown, "item:solvent");
	float px = 0, py = 0;
	REQUIRE(shown->locate("pause", px, py));
	shown->pointer(px, py, true);
	shown->pointer(px, py, false);
	REQUIRE(shown->paused());
	over(*shown, "item:solvent");
	const std::vector<float> first = numbers(*shown);
	frames(*shown, 30);
	CHECK(numbers(*shown)[1] == doctest::Approx(first[1] + 0.5 * 0.11).epsilon(1e-3)); // (by the host's seconds)
}
