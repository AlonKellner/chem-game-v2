// The pilot of the solids (Stage 1493, T-3D-1, R-3D-1; docs/TDD_1493_PILOT_SOLIDS.md): the stoppers and the tripod drawn
// as solids of real materials, lit by the lab's lights. Their parts are data (data/solids.json): per part a shape (a
// revolved profile, or a cylinder or a box, in cm in the item's frame) and a material by id; each material its own row,
// every number of it with a source (data/sources.json).
//
// Written before the build (Stage 1493's preparation): each fails today, and the TDD says why.
#include "lab/colour.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include "chem/optics.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <fstream>
#include <functional>
#include <memory>
#include <set>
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

// a thing's rectangle as the pass has it, by its name ("burner/flask/leg left"); false where it is not drawn
// (test_smooth_screen.cpp's body_of)
bool body_of(const lab::OpticsScene &scene, const std::string &name, float rect[4]) {
	namespace L = lab::optics_layout;
	const float tag = static_cast<float>(1 + (std::hash<std::string>{}(name) % ((1u << 20) - 1)));
	for (int b = 0; !scene.table.empty() && b < static_cast<int>(scene.table[0]); ++b) {
		const size_t at = static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4;
		if (scene.table[at + static_cast<size_t>(L::IDS) * 4] == tag) {
			for (int k = 0; k < 4; ++k) {
				rect[k] = scene.table[at + static_cast<size_t>(L::RECT) * 4 + static_cast<size_t>(k)];
			}
			return true;
		}
	}
	return false;
}

// what a pixel shows by the truth, as the eye sees it
lab::CieLab seen_at(const lab::OpticsScene &scene, int x, int y) {
	double c[3];
	lab::optics_truth(scene, x, y, c);
	return lab::shown(chem::optics::Xyz{ 0.4124564 * c[0] + 0.3575761 * c[1] + 0.1804375 * c[2], 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2],
			0.0193339 * c[0] + 0.1191920 * c[1] + 0.9503041 * c[2] });
}

std::unique_ptr<lab::Ui> opened(const std::string &bench) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read(bench), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	return ui;
}

bool number_in_cm(const nlohmann::json &x) {
	return x.is_number() && std::isfinite(x.get<double>()) && x.get<double>() >= 0.0 && x.get<double>() < 100.0;
}

} // namespace

TEST_CASE("pilot_solids: the solids file parses: each part a revolved profile, a cylinder or a box in cm, of a material it has (Stage 1493)") {
	const nlohmann::json doc = nlohmann::json::parse(read("data/solids.json"));
	CHECK(doc.at("format") == "chem-solids-1");
	const nlohmann::json &materials = doc.at("materials");
	REQUIRE(materials.is_object());
	for (const auto &[id, m] : materials.items()) {
		CAPTURE(id);
		const std::string kind = m.at("kind").get<std::string>();
		CHECK((kind == "diffuse" || kind == "metal" || kind == "coated"));
		CHECK(m.at("roughness").get<double>() >= 0.0);
		CHECK(m.at("roughness").get<double>() <= 1.0);
		if (kind == "metal") {
			CHECK(m.at("nk").get<std::string>().rfind("optics/", 0) == 0); // its n + k a CSV of data/optics
		} else {
			CHECK(m.contains("reflectance")); // a measured CSV, or base and bands as data/optics/media.json's surfaces
		}
		if (kind == "coated") {
			CHECK(m.at("coat").at("index").get<double>() > 1.0);
			CHECK(materials.contains(m.at("under").get<std::string>()));
		}
	}
	const nlohmann::json &solids = doc.at("solids");
	for (const char *pilot : { "stopper", "tripod", "pipeclay_triangle" }) {
		CAPTURE(pilot);
		REQUIRE(solids.contains(pilot));
		const nlohmann::json &parts = solids.at(pilot).at("parts");
		REQUIRE(!parts.empty());
		std::set<std::string> names;
		for (const nlohmann::json &part : parts) {
			const std::string name = part.at("name").get<std::string>();
			CAPTURE(name);
			CHECK(names.insert(name).second); // a part's name its body's role: once a solid
			CHECK(materials.contains(part.at("material").get<std::string>()));
			const nlohmann::json &shape = part.at("shape");
			const std::string kind = shape.at("kind").get<std::string>();
			if (kind == "lathe") {
				// its outer radius against its height, from its foot up: at least two points, its heights rising
				const nlohmann::json &profile = shape.at("profile");
				REQUIRE(profile.size() >= 2);
				CHECK(profile.size() <= 8); // (what a body's spare vectors hold)
				double last = -1.0;
				for (const nlohmann::json &p : profile) {
					CHECK(number_in_cm(p.at(0)));
					CHECK(number_in_cm(p.at(1)));
					CHECK(p.at(1).get<double>() > last);
					last = p.at(1).get<double>();
				}
			} else if (kind == "cylinder") {
				CHECK(shape.at("from").size() == 3);
				CHECK(shape.at("to").size() == 3);
				CHECK(shape.at("radius").get<double>() > 0.0);
			} else {
				CHECK(kind == "box");
				CHECK(shape.at("size").size() == 3);
			}
		}
	}
}

TEST_CASE("pilot_solids: every number in the solids file has a source, and every measured material its row in DATA_SOURCES (Stage 1493)") {
	const nlohmann::json sources = nlohmann::json::parse(read("data/sources.json"));
	const std::string doc = read("docs/DATA_SOURCES.md");
	bool parts = false, materials = false;
	std::set<std::string> rows;
	for (const nlohmann::json &entry : sources.at("entries")) {
		for (const nlohmann::json &d : entry.at("data")) {
			const std::string path = d.get<std::string>();
			parts = parts || path.rfind("solids.json/solids/", 0) == 0;
			materials = materials || path.rfind("solids.json/materials/", 0) == 0;
			if (path.rfind("solids.json/materials/", 0) == 0 && entry.contains("measured") && entry.contains("doc")) {
				for (const nlohmann::json &row : entry.at("doc")) {
					rows.insert(row.get<std::string>());
				}
			}
		}
	}
	CHECK(parts); // the parts' sizes: real equipment's, each its catalogue's
	CHECK(materials); // the materials' constants
	REQUIRE(!rows.empty());
	for (const std::string &row : rows) {
		CAPTURE(row);
		CHECK(doc.find(row) != std::string::npos);
	}
}

TEST_CASE("pilot_solids: a stopper's drawn body is a solid whose shading varies with the light's angle (Stage 1493)") {
	// the triiodide bench's two stoppers stand on the bench from its start. A slab of one reflectance is one colour at every
	// pixel; a solid of revolution lit by the lab's lights from over and in front is brightest where its side faces the eye
	// and the lights, and darker toward its limbs, where its side turns away
	std::unique_ptr<lab::Ui> ui = opened("data/benches/triiodide.json");
	ui->frame(1.0 / 60.0);
	const lab::OpticsScene &scene = ui->optics();
	float r[4] = {};
	REQUIRE(body_of(scene, "stopper_1/body", r));
	REQUIRE(r[2] > 8.0f); // wide enough to read across
	const int y = static_cast<int>(r[1] + 0.5f * r[3]);
	const int middle = static_cast<int>(r[0] + 0.5f * r[2]), limb = static_cast<int>(r[0] + 0.12f * r[2] + 0.5f);
	REQUIRE(lab::optics_cover(scene, middle, y) > 0.99);
	REQUIRE(lab::optics_cover(scene, limb, y) > 0.99);
	const lab::CieLab at_middle = seen_at(scene, middle, y), at_limb = seen_at(scene, limb, y);
	CAPTURE(at_middle.l);
	CAPTURE(at_limb.l);
	CHECK(lab::eye_difference(at_middle, at_limb) > lab::EYE_VISIBLE);
	CHECK(at_middle.l > at_limb.l);
}

TEST_CASE("pilot_solids: a tripod stands on three legs under its ring, each a solid part of its own (Stage 1493)") {
	// the demo's flask heated by its burner stands on a tripod (ui_compose.cpp, the supports); drawn flat it was a gauze and two
	// legs, seen as bars; as a solid it is its file's parts: a ring, its three legs (the one behind seen between the two in
	// front) and the gauze on its ring
	std::unique_ptr<lab::Ui> ui = opened("data/benches/demo.json");
	std::string why;
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "heat", "burner": "burner", "vessel": "flask"})", why), why);
	for (int k = 0; k < 60; ++k) { // a second: the tripod unfolded (UNFOLD_S)
		ui->frame(1.0 / 60.0);
	}
	const lab::OpticsScene &scene = ui->optics();
	float left[4] = {}, right[4] = {}, back[4] = {}, ring[4] = {}, gauze[4] = {};
	CHECK(body_of(scene, "burner/flask/leg left", left));
	CHECK(body_of(scene, "burner/flask/leg right", right));
	REQUIRE(body_of(scene, "burner/flask/leg back", back));
	REQUIRE(body_of(scene, "burner/flask/ring", ring));
	CHECK(body_of(scene, "burner/flask/gauze", gauze));
	// the leg behind between the two in front, and the ring across all three
	CHECK(back[0] > left[0]);
	CHECK(back[0] + back[2] < right[0] + right[2]);
	CHECK(ring[0] <= left[0] + left[2]);
	CHECK(ring[0] + ring[2] >= right[0]);
}
