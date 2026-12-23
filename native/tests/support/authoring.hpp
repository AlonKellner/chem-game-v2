// the author mode's screen in tests (Stages 227, 230): a catalogue of benches with unknowns, a widget on the screen, an
// item's spec in the file, D14 (the screen's lab is its file opened), and text typed into a field
#pragma once

#include "lab/lab.hpp"
#include "lab/palette.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <string>
#include <vector>

namespace authoring {

using nlohmann::json;

inline std::string bench_text(const std::string &name) {
	return pupil::read("data/benches/" + name + ".json");
}

// the demo's bench, vinegar's (a range) and the qualitative unknowns' (alternatives), as a catalogue
inline std::string inspector_catalogue() {
	json experiments = json::array();
	for (const std::string &id : { "demo", "vinegar", "qualitative" }) {
		experiments.push_back({ { "id", id }, { "title", id }, { "bench", json::parse(bench_text(id)) } });
	}
	return json{ { "format", "chem-experiments/1" }, { "experiments", experiments } }.dump();
}

// (Stage 679) as a hand finds it: in a shut panel, by its booknote
inline bool on_screen(lab::Ui &ui, const std::string &what) {
	float x = 0.0f, y = 0.0f;
	return reach::locate(ui, what, x, y);
}

inline const json &spec_of(lab::Ui &ui, const std::string &id) {
	static json file;
	file = json::parse(ui.authored_bench());
	for (const json &j : file.at("items")) {
		if (j.value("id", "") == id) {
			return j;
		}
	}
	FAIL("no item " << id << " in the file");
	return file;
}

// D14 on the screen: the lab it shows is its file opened (the palette's entries its supplies)
inline void screen_is_file(lab::Ui &ui, const std::string &what) {
	const json file = json::parse(ui.authored_bench());
	json playing = file;
	playing.erase("limits");
	std::vector<std::string> added;
	std::string why;
	auto from_file = lab::Lab::open(lab::with_palette(playing, lab::palette(*lab::builtin_tables().species), added).dump(), why);
	REQUIRE_MESSAGE(from_file != nullptr, what << ": " << why);
	CHECK_MESSAGE(from_file->digest() == ui.lab().digest(), what << ": the screen's lab is not its file opened");
}

inline void typed(pupil::Pupil &p, const std::string &text) {
	for (const char c : text) {
		p.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(static_cast<unsigned char>(c)));
		p.frames(2);
	}
}

inline void entered(pupil::Pupil &p, const std::string &field, const std::string &text) {
	p.click(field);
	p.frames(2);
	typed(p, text);
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(3);
}


} // namespace authoring
