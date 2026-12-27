// The screen's side of the item kinds written as components (GAME_SPEC §13; Stage 183, docs/TDD_183_SCREEN_KINDS.md): every
// kind's lab entry has its screen entry and the other way round, and the jacks the screen draws on a kind are its lab
// entry's ports, by name (a lead's terminal is "<id>.<port>": a jack drawn that the lab does not know, or a port with no
// jack to press, would be a lead the player cannot make)
#include "../../game/src/ui_kinds.hpp"

#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <set>
#include <string>

TEST_CASE("Every kind written as components has its screen entry, its jacks its lab entry's ports (Stage 183)") {
	std::set<std::string> lab_names, ui_names;
	for (const lab::KindDef &k : lab::kind_defs()) {
		lab_names.insert(k.name);
	}
	for (const lab::UiKind &k : lab::ui_kinds()) {
		ui_names.insert(k.name);
	}
	// (Stage 185) the instruments' screen entries too
	CHECK(lab_names == ui_names);
	CHECK(lab_names == std::set<std::string>{ "viewer", "thermal", "balance", "spectrophotometer", "electrode", "multimeter", "supply", "led", "resistor", "rack", "centrifuge", "refractometer", "density_meter", "ultracentrifuge", "analytical_ultracentrifuge", "black_card", "water_tap", "mark" }); // (Stage 423: a rack; Stage 468: a centrifuge; Stage 474: a refractometer, a density meter; Stage 508: an ultracentrifuge; Stage 1164: a water tap; Stage 1559: a mark)
	for (const lab::UiKind &k : lab::ui_kinds()) {
		CAPTURE(k.name);
		const lab::KindDef *def = lab::kind_def(k.name);
		REQUIRE(def != nullptr);
		std::set<std::string> ports(def->ports.begin(), def->ports.end()), jacks;
		size_t drawn = 0;
		for (const lab::Jack &j : lab::jacks_of(k.name, lab::Rect{ 0, 0, 100, 100 })) {
			jacks.insert(j.name);
			++drawn;
		}
		CHECK(jacks == ports);
		CHECK(drawn == jacks.size()); // (no jack drawn twice)
		CHECK((k.jacks == nullptr) == def->ports.empty());
		CHECK(k.w > 0.0f);
		CHECK(k.h > 0.0f);
		CHECK(k.body != nullptr);
		CHECK(k.readout != nullptr);
	}
	// the electrode: a rod, no jacks (a lead clips onto its top, by its own id)
	CHECK(lab::rod_kind("electrode"));
	CHECK_FALSE(lab::rod_kind("multimeter"));
	CHECK(lab::jacks_of("electrode", lab::Rect{ 0, 0, 7, 141 }).empty());
	CHECK(lab::settable_kind("supply"));
	CHECK_FALSE(lab::settable_kind("multimeter"));
	CHECK(lab::ui_kind("vessel") == nullptr);
}

TEST_CASE("An instrument's screen entry asks its lab entry where that says it: what stands on it, its commands (Stage 185)") {
	for (const lab::UiKind &k : lab::ui_kinds()) {
		CAPTURE(k.name);
		const lab::KindDef *def = lab::kind_def(k.name);
		REQUIRE(def != nullptr);
		// a stand where the lab's entry says a vessel stands on it, and its commands the lab entry's
		CHECK((k.stand != nullptr) == def->under);
		if (k.stand != nullptr) {
			CHECK(lab::kind_taking(k.stand->on) == def);
			CHECK(lab::kind_taking(k.stand->off) == def);
			CHECK(lab::stand_kind(k.name) == &k);
		}
		// a record button's reading is one its lab entry reads
		if (k.record != nullptr) {
			CHECK(std::find_if(def->reads.begin(), def->reads.end(), [&](const char *r) { return std::string(r) == k.record; }) != def->reads.end());
		}
	}
	// the gestures' kinds, by their lab entries' commands
	CHECK(lab::kind_takes("viewer", "probe"));
	CHECK(lab::kind_takes("thermal", "frame"));
	CHECK(lab::kind_takes("balance", "tare"));
	CHECK(lab::kind_takes("spectrophotometer", "blank"));
	CHECK_FALSE(lab::kind_takes("balance", "probe"));
	CHECK_FALSE(lab::kind_takes("vessel", "probe"));
	CHECK(lab::slider_kind("spectrophotometer") != nullptr);
	CHECK(lab::slider_kind("balance") == nullptr);
	CHECK(lab::ui_kind("balance")->stand->any);
	CHECK_FALSE(lab::ui_kind("spectrophotometer")->stand->any);
	CHECK(lab::ui_kind("viewer")->screen != nullptr);
	CHECK(lab::ui_kind("thermal")->screen != nullptr);
	CHECK(lab::bare_kind("viewer"));
	CHECK_FALSE(lab::bare_kind("balance"));
}

namespace {

// (Stage 1274) What the open details draw over one another: each of its lines of text (they begin where its first does, the
// totals') against each control's face, each other line and each caption, as the draw list has them. A line's box: its small
// letters' height over its baseline (where another is drawn over that, it cannot be read) and half its size a letter
std::vector<std::string> details_overlaps(const lab::DrawList &d) {
	const auto said = [&](const lab::DrawCommand &c) { return std::string(d.text.c_str() + c.first, static_cast<size_t>(c.count)); };
	const lab::DrawCommand *first = nullptr;
	for (const lab::DrawCommand &c : d.commands) {
		first = first == nullptr && c.type == lab::DrawCommand::Text && said(c).rfind("every element, mass", 0) == 0 ? &c : first;
	}
	REQUIRE(first != nullptr);
	struct Box {
		std::string what;
		float x0, y0, x1, y1;
	};
	std::vector<Box> rows, others;
	const float x = first->x, left = x - 16.0f, right = left + 520.0f;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.y < first->y - 20.0f || c.x < left || c.x > right) {
			continue;
		}
		if (c.type == lab::DrawCommand::Text && c.count > 0) {
			const Box b{ said(c), c.x, c.y - 0.72f * c.h, c.x + 0.5f * c.h * static_cast<float>(c.count), c.y };
			(c.x == x ? rows : others).push_back(b);
		} else if (c.type == lab::DrawCommand::Rect && c.w > 20.0f && c.w < 420.0f && c.h > 10.0f && c.h < 60.0f) {
			others.push_back(Box{ "a control " + std::to_string(static_cast<int>(c.w)) + " wide", c.x, c.y, c.x + c.w, c.y + c.h });
		}
	}
	std::vector<std::string> out;
	for (size_t i = 0; i < rows.size(); ++i) {
		const auto over = [&](const Box &b) {
			const Box &a = rows[i];
			if (a.x0 < b.x1 && b.x0 < a.x1 && a.y0 < b.y1 && b.y0 < a.y1) {
				out.push_back("'" + a.what + "' over '" + b.what + "'");
			}
		};
		std::for_each(rows.begin() + static_cast<std::ptrdiff_t>(i) + 1, rows.end(), over);
		std::for_each(others.begin(), others.end(), over);
	}
	return out;
}

} // namespace

TEST_CASE("details: whatever is chosen on whichever bench, no line is drawn over a control, a caption or another line (Stage 1274)") {
	std::set<std::string> kinds;
	int read = 0;
	std::set<std::filesystem::path> benches;
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/benches")) {
		benches.insert(f.path());
	}
	for (const std::filesystem::path &path : benches) {
		std::ifstream in(path);
		std::ostringstream bench;
		bench << in.rdbuf();
		std::string why;
		const auto ui = lab::Ui::open(bench.str(), why);
		REQUIRE_MESSAGE(ui != nullptr, path.string() << ": " << why);
		ui->whole_view();
		for (const lab::ItemView &v : ui->lab().view().items) {
			float x = 0, y = 0;
			if (v.place != "bench" || !ui->locate("item:" + v.id, x, y)) {
				continue;
			}
			ui->key(lab::Ui::KeyEscape);
			ui->pointer(x, y, false, lab::Ui::ModRight); // chosen by the right button
			ui->pointer(x, y, true, lab::Ui::ModRight);
			ui->pointer(x, y, false, lab::Ui::ModRight);
			if (!ui->locate("booknote:details", x, y)) {
				continue;
			}
			ui->pointer(x, y, false); // (Stage 679: the details open under the pointer)
			for (int i = 0; i < 30; ++i) {
				ui->frame(1.0 / 60.0);
			}
			const lab::DrawList &d = ui->draw();
			if (std::none_of(d.commands.begin(), d.commands.end(), [&](const lab::DrawCommand &c) {
					return c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first).rfind("every element, mass", 0) == 0;
				})) {
				continue;
			}
			++read;
			kinds.insert(v.kind);
			for (const std::string &o : details_overlaps(d)) {
				FAIL_CHECK(path.stem().string() << ", " << v.id << " (" << v.kind << "): " << o);
			}
		}
	}
	MESSAGE(read << " items read, of " << kinds.size() << " kinds");
	CHECK(read > 100);
	CHECK(kinds.size() > 10);
}
