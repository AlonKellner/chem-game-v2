// A secret bench's hover card tells nothing of what the bench keeps (GAME_SPEC §13.10 secret; Stage 1776, Judge's play of
// rust_tells, heavier_water, same_room, full_or_not on main 66c13e0c2): where a vessel's contents, mass or volume are kept,
// the card's level rows (its liquid, its layers, its solids, its mass) and its bar say nothing of them, until the bench is solved.
#include "lab/lab.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"
#include <doctest/doctest.h>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <regex>
#include <string>
#include <vector>

namespace {

// the card's words of a vessel the pointer rests on, from its name's line on
std::vector<std::string> card_of(lab::Ui &ui, const std::string &id, float x, float y) {
	ui.pointer(x + 400.0f, y + 400.0f, false);
	for (int k = 0; k < 20; ++k) {
		ui.frame(1.0 / 60.0);
	}
	ui.pointer(x, y, false);
	for (int k = 0; k < 40; ++k) {
		ui.frame(1.0 / 60.0);
	}
	std::vector<std::string> out;
	const lab::DrawList &d = ui.draw();
	// the card's words: its name's line on, and its bar's (painted before the name, on its left: the words near the name)
	float nx = 0.0f, ny = 0.0f;
	bool found = false;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && std::string(&d.text[static_cast<size_t>(c.first)]) == id) {
			nx = c.x;
			ny = c.y;
			found = true;
			break;
		}
	}
	if (!found) {
		return out;
	}
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && c.x > nx - 230.0f && c.x < nx + 450.0f && c.y > ny - 60.0f && c.y < ny + 260.0f) {
			out.push_back(std::string(&d.text[static_cast<size_t>(c.first)]));
		}
	}
	return out;
}

bool contains(const std::string &t, const char *re) {
	return std::regex_search(t, std::regex(re));
}

// the faults in one card: what its bench keeps of this vessel, told
std::string faults(const std::vector<std::string> &card, const std::string &label, bool contents, bool mass, bool volume) {
	std::string bad;
	for (const std::string &raw : card) {
		std::string t = raw;
		t.erase(std::remove(t.begin(), t.end(), '"'), t.end());
		if (!label.empty() && t.size() > 3 && label.find(t.back() == '.' ? t.substr(0, t.size() - 1) : t) != std::string::npos) { // (the bench's own label on the vessel, fitted to the card, is its author's)
			continue;
		}
		if (contents && contains(t, R"(\((aq|l|s|g)\))")) {
			bad += "[species: " + t + "]";
		}
		if (mass && contains(t, R"([0-9] g\b)") && t.find("g in it") == std::string::npos) {
			bad += "[weight: " + t + "]";
		}
		if (volume && contains(t, R"([0-9] mL)") && t.find("marks") == std::string::npos && !contains(t, R"(^max [0-9.]+ mL$)") && t.find("mark:") == std::string::npos && t.find("its mark") == std::string::npos) {
			bad += "[volume: " + t + "]";
		}
		if (contents && (contains(t, R"(^liquid [0-9].* g)") || contains(t, R"(^solids)") || contains(t, R"(^gas [0-9])") || contains(t, R"(^mass [0-9])"))) {
			bad += "[level row: " + t + "]";
		}
	}
	return bad;
}

} // namespace

TEST_CASE("secret card: over every secret bench, a vessel's card tells nothing of what its bench keeps of it (Stage 1776)") {
	int vessels = 0;
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/puzzles")) {
		if (f.path().extension() != ".json") {
			continue;
		}
		const std::string text = pupil::read("data/puzzles/" + f.path().filename().string());
		if (text.find("\"secret\"") == std::string::npos) {
			continue;
		}
		std::string why;
		auto ui = lab::Ui::open(text, why);
		REQUIRE_MESSAGE(ui != nullptr, f.path().string() << ": " << why);
		ui->frame(1.0 / 60.0);
		ui->set_card_facts(true); // (Stage 1773) the rows are the facts switch\'s
		ui->whole_view();
		ui->frame(1.0 / 60.0);
		const lab::LabView view = ui->lab().view();
		if (!view.secret) {
			continue;
		}
		for (const lab::ItemView &v : view.items) {
			if (v.kind != "vessel") {
				continue;
			}
			const bool c = view.limits.hides(v.id, "contents"), m = view.limits.hides(v.id, "mass"), vol = view.limits.hides(v.id, "volume");
			if (!c && !m && !vol) {
				continue;
			}
			float x = 0.0f, y = 0.0f;
			if (!reach::locate(*ui, "item:" + v.id, x, y)) {
				FAIL(f.path().filename().string() << " " << v.id << ": not on the screen");
			}
			for (const float dy : { -30.0f, -15.0f, 0.0f, 15.0f, 30.0f }) {
				const std::vector<std::string> card = card_of(*ui, v.id, x, y + dy);
				if (dy == 0.0f) {
					REQUIRE_MESSAGE(!card.empty(), f.path().filename().string() << " " << v.id << ": no card came");
				}
				++vessels;
				CHECK_MESSAGE(faults(card, v.label, c, m, vol).empty(), f.path().filename().string() << " " << v.id << " dy " << dy << ": " << faults(card, v.label, c, m, vol));
			}
		}
	}
	CHECK(vessels > 0);
}

TEST_CASE("secret card: the same vessel on a bench that keeps nothing tells its rows (Stage 1776)") {
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "cup", "at": [2, 2], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3,
			"contents": {"water": {"g": 20}, "sodium_chloride": {"g": 10}}}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	ui->set_card_facts(true); // (Stage 1773) the rows are the facts switch\'s
	ui->whole_view();
	ui->frame(1.0 / 60.0);
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "item:cup", x, y));
	const std::vector<std::string> card = card_of(*ui, "cup", x, y);
	std::string all;
	for (const std::string &t : card) {
		all += t + " | ";
	}
	CHECK_MESSAGE(contains(all, R"(H2O\(l\))"), all);
}

TEST_CASE("secret card: a bench keeping volume: the bar writes no mL of a bed or a layer, the card tells its weight still (Stage 1776)") {
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "limits": {"secret": [{"hides": ["contents", "volume"]}]}, "items": [
		{"id": "cup", "at": [2, 2], "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 20,
			"contents": {"water": {"g": 20}, "sodium_chloride": {"g": 10}}}],
		"goals": [{"id": "wet", "name": "hand it in", "slot": 1, "terms": [{"quantity": {"what": "water", "measure": "g"}, "compare": "at_least", "value": 10}]}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	ui->set_card_facts(true); // (Stage 1773) the rows are the facts switch\'s
	ui->whole_view();
	ui->frame(1.0 / 60.0);
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "item:cup", x, y));
	const std::vector<std::string> card = card_of(*ui, "cup", x, y);
	REQUIRE(!card.empty());
	std::string all;
	for (const std::string &t : card) {
		all += t + " | ";
	}
	CHECK_MESSAGE(faults(card, "", true, false, true).empty(), all);
	CHECK_MESSAGE(contains(all, R"(g in it)"), all); // (told_of's own line)
}

TEST_CASE("secret card: once the bench is solved, the card tells its species and mL again (Stage 1776)") {
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "limits": {"secret": [{"hides": ["contents", "mass", "volume"]}]}, "items": [
		{"id": "cup", "at": [2, 2], "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 20,
			"contents": {"water": {"g": 20}, "sodium_chloride": {"g": 10}}},
		{"id": "other", "at": [8, 2], "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 20,
			"contents": {"water": {"g": 20}, "sodium_chloride": {"g": 10}}}],
		"goals": [{"id": "wet", "name": "hand it in", "slot": 1, "terms": [{"quantity": {"what": "water", "measure": "g"}, "compare": "at_least", "value": 10}]}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	ui->set_card_facts(true); // (Stage 1773) the rows are the facts switch\'s
	ui->whole_view();
	ui->frame(1.0 / 60.0);
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "item:other", x, y));
	const auto all_of = [&]() {
		std::string all;
		for (const std::string &t : card_of(*ui, "other", x, y)) {
			all += t + " | ";
		}
		return all;
	};
	const std::string before = all_of();
	REQUIRE_MESSAGE(!before.empty(), "no card was read before the solve");
	const bool told_before = contains(before, R"(liquid [0-9.]+ mL, [0-9.]+ g)") || contains(before, R"(H2O\(l\))");
	CHECK_MESSAGE(!told_before, before);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "submit", "item": "cup", "slot": 1})", why), why);
	REQUIRE(ui->lab().advance(1, why));
	REQUIRE_FALSE(ui->lab().view().secret);
	for (int k = 0; k < 10; ++k) {
		ui->frame(1.0 / 60.0);
	}
	REQUIRE(reach::locate(*ui, "item:other", x, y));
	const std::string after = all_of();
	CHECK_MESSAGE(contains(after, R"(liquid [0-9.]+ mL, [0-9.]+ g)"), after); // (its rows and its bar's mL, back)
	CHECK_MESSAGE(contains(after, R"((^| \| )[0-9.]+ mL \|)"), after); // (a whole entry: the bar's own mL; "max 50 mL" is not one)
}

// (the review's major, the Judge 12-31) a vessel carried over another with no press: the faint pair stands; then the button held for the aim
TEST_CASE("secret card: carried over another vessel, the faint bars write no mL of what is in the vessels, the aim no species (Stage 1776)") {
	std::string why;
	const std::string bench = R"({"format": "chem-bench/2", "room": {"celsius": 20}, "limits": {"secret": [{"hides": ["contents", "volume"]}]}, "items": [
		{"id": "cup", "at": [2, 2], "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 20,
			"contents": {"water": {"g": 20}}},
		{"id": "other", "at": [8, 2], "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 20,
			"contents": {"water": {"g": 10}}}]})";
	const auto words_of = [](lab::Ui &ui) {
		std::vector<std::string> out;
		const lab::DrawList &d = ui.draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text) {
				out.emplace_back(&d.text[static_cast<size_t>(c.first)]);
			}
		}
		return out;
	};
	const auto run = [&](bool hold) {
		auto ui = lab::Ui::open(bench, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->frame(1.0 / 60.0);
		ui->set_card_facts(true); // (Stage 1773) the rows are the facts switch\'s
		ui->whole_view();
		ui->frame(1.0 / 60.0);
		lab::Play play;
		REQUIRE_MESSAGE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"to": "item:cup", "frames": 20, "button": "click"}, {"to": "item:other", "frames": 60}, {"frames": 90}]})", play, why), why);
		while (play.next(*ui)) {
			ui->frame(1.0 / 60.0);
			(void)ui->optics();
			ui->draw();
		}
		if (hold) {
			float pl = 0, pt = 0, pr = 0, pb = 0;
			REQUIRE(ui->locate("panel:pair:tl", pl, pt));
			REQUIRE(ui->locate("panel:pair:br", pr, pb));
			ui->pointer((pl + pr) / 2.0f, (pt + pb) / 2.0f, true); // (the button held on the pair: the pour's aim)
			for (int k = 0; k < 30; ++k) {
				ui->frame(1.0 / 60.0);
				(void)ui->optics();
				ui->draw();
			}
		}
		const std::vector<std::string> w = words_of(*ui);
		std::string all;
		for (const std::string &t : w) {
			all += t + " | ";
		}
		return all;
	};
	const std::string faint = run(false);
	REQUIRE_MESSAGE(faint.find("max 50 mL") != std::string::npos, "the faint pair stands (its bar's max is written): ", faint);
	CHECK_MESSAGE(!contains(faint, R"((^| \| )[0-9.]+ mL \|)"), faint); // (a whole entry "N mL": "max 50 mL" is the glass's own)
	const std::string aim = run(true);
	// (the aim's paint_bar calls still write the bar's own "N mL left" / "N mL after" and each surface's and bed's mL: left, said in the TDD; only species are checked here)
	// (it shows "19 mL left" and "10 mL after": the pour's remaining and the target's total, which give the volumes away by themselves: told to the Judge, not built round)
	CHECK_MESSAGE(!contains(aim, R"(\(aq\)|\(l\))"), aim);
}

// (Stage 1809, GAME_SPEC §13.10 secret; Stage 1776 left it out) the aim's bars are the vessel's too: the pour's "N mL left", the target's "N mL after",
// each bed's and surface's mL, are not written where the bench keeps the vessel's volume: by the bar's own item, and the target's by its source's too
TEST_CASE("secret aim, at a person's pace: the pour's and the target's bars write no mL where the source or the vessel keeps its volume (Stage 1809)") {
	std::string why;
	const auto bench_of = [](const std::string &hides) {
		return std::string(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "limits": {"secret": [)") + hides + R"(]}, "items": [
		{"id": "cup", "at": [2, 2], "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 20,
			"contents": {"water": {"g": 20}}},
		{"id": "other", "at": [8, 2], "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 20,
			"contents": {"water": {"g": 10}}}]})";
	};
	const auto aim = [&](const std::string &bench) {
		auto ui = lab::Ui::open(bench, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->frame(1.0 / 60.0);
		ui->set_card_facts(true);
		ui->whole_view();
		ui->frame(1.0 / 60.0);
		lab::Play play;
		REQUIRE_MESSAGE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"to": "item:cup", "frames": 20, "button": "click"}, {"to": "item:other", "frames": 60}, {"frames": 90}]})", play, why), why);
		while (play.next(*ui)) {
			ui->frame(1.0 / 60.0);
			(void)ui->optics();
			ui->draw();
		}
		float pl = 0, pt = 0, pr = 0, pb = 0;
		REQUIRE(ui->locate("panel:pair:tl", pl, pt));
		REQUIRE(ui->locate("panel:pair:br", pr, pb));
		ui->pointer((pl + pr) / 2.0f, (pt + pb) / 2.0f, true);
		for (int k = 0; k < 30; ++k) {
			ui->frame(1.0 / 60.0);
			(void)ui->optics();
			ui->draw();
		}
		std::string all;
		const lab::DrawList &d = ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text) {
				all += std::string(&d.text[static_cast<size_t>(c.first)]) + " | ";
			}
		}
		return all;
	};
	const char *told = R"([0-9.]+ mL (left|after|over)|(^| \| )[0-9.]+ mL \|)";
	const std::string both = aim(bench_of(R"({"hides": ["contents", "volume"]})"));
	CHECK_MESSAGE(!contains(both, told), both);
	const std::string source_only = aim(bench_of(R"({"items": ["cup"], "hides": ["volume"]})"));
	CHECK_MESSAGE(!contains(source_only, told), "the source keeps its volume: the target's bar tells it by difference: ", source_only);
	const std::string none = aim(bench_of(R"({"hides": ["contents"]})"));
	CHECK_MESSAGE(contains(none, R"([0-9.]+ mL (left|after))"), "a bench keeping no volume still tells the aim's mL: ", none); // (the control)
}

TEST_CASE("secret aim, at a person's pace: the pinned panel writes a share, never two mL numbers, where the vessel keeps its volume (Stage 1981, F12)") {
	std::string why;
	const auto bench_of = [](const std::string &hides) {
		return std::string(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "limits": {"secret": [)") + hides + R"(]}, "items": [
		{"id": "cup", "at": [2, 2], "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 20,
			"contents": {"water": {"g": 20}}},
		{"id": "other", "at": [8, 2], "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 20,
			"contents": {"water": {"g": 10}}}]})";
	};
	const auto aim = [&](const std::string &bench) {
		auto ui = lab::Ui::open(bench, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->frame(1.0 / 60.0);
		ui->set_card_facts(true);
		ui->whole_view();
		ui->frame(1.0 / 60.0);
		lab::Play play;
		REQUIRE_MESSAGE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"to": "item:cup", "frames": 20, "button": "click"}, {"to": "item:other", "frames": 60}, {"frames": 90}]})", play, why), why);
		while (play.next(*ui)) {
			ui->frame(1.0 / 60.0);
			(void)ui->optics();
			ui->draw();
		}
		float sx = 0, sy = 0;
		REQUIRE(ui->locate("panel:slider@0.5", sx, sy));
		ui->focus("panel:slider@0.5"); // (pinned by a key, as test_faint_bars does: the slider's words are drawn once the choices are pinned)
		ui->key(lab::Ui::KeyRight);
		for (int k = 0; k < 30; ++k) {
			ui->frame(1.0 / 60.0);
			(void)ui->optics();
			ui->draw();
		}
		std::string all;
		const lab::DrawList &d = ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text) {
				all += std::string(&d.text[static_cast<size_t>(c.first)]) + " | ";
			}
		}
		return all;
	};
	const char *two = R"([0-9.]+ mL of [0-9.]+ mL)"; // (two numbers of one vessel give the density against the other's)
	const std::string both = aim(bench_of(R"({"hides": ["contents", "volume"]})"));
	CHECK_MESSAGE(!contains(both, two), both);
	const std::string source_only = aim(bench_of(R"({"items": ["cup"], "hides": ["volume"]})"));
	CHECK_MESSAGE(!contains(source_only, two), source_only);
	CHECK_MESSAGE(contains(source_only, R"([0-9]+% of its liquid)"), "a share alone stands where the mL did: ", source_only);
	const std::string none = aim(bench_of(R"({"hides": ["contents"]})"));
	CHECK_MESSAGE(contains(none, two), "a bench keeping no volume still tells the pour's mL: ", none); // (the control)
}
