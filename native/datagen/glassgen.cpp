// chem_glassgen (Stage 68): every shape of the glassware table (data/glassware.json), made at build time as glass::make
// makes it, written out to the last bit for the lab to take as it is (glassware.cpp's glass::find). The same source
// and the same flags as the lab's own (native/CMakeLists.txt), so the same numbers; a test holds each to glass::make
// (test_glassware.cpp). Making them took more than half the time of a short test, and of opening the game.
//
//   chem_glassgen OUT.inc
#include "lab/glassware.hpp"
#include "lab/glassware_data.hpp"

#include <nlohmann/json.hpp>

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

using lab::glass::Chain;
using lab::glass::Piece;
using lab::glass::Vessel;

namespace {

// (Vessel's size where this was written: a member added there is one to write here, then set its size)
// (Stage 212) libc++ (the Mac's) lays a std::string out in 24 bytes, libstdc++ and MSVC's library in 32
// (Stage 1623: its serial, a number each vessel is made with, not written)
#ifdef _LIBCPP_VERSION
inline constexpr size_t VESSEL_SIZE = 688;
#else
inline constexpr size_t VESSEL_SIZE = 704;
#endif
template <size_t N>
struct VesselSize {
	static_assert(N == VESSEL_SIZE, "lab::glass::Vessel has changed: write its new members in shape(), then set its size");
};
[[maybe_unused]] constexpr VesselSize<sizeof(Vessel)> vessel_size{};

std::string hex(double v) {
	char buffer[64];
	std::snprintf(buffer, sizeof buffer, "%a", v);
	return buffer;
}

std::string chain(const Chain &c) {
	std::string out = "{";
	for (const Piece &p : c) {
		out += "P(" + std::string(p.arc ? "true" : "false") + ", " + hex(p.a.r) + ", " + hex(p.a.y) + ", " + hex(p.b.r) + ", " + hex(p.b.y) + ", " + hex(p.centre.r) +
				", " + hex(p.centre.y) + ", " + hex(p.radius) + ", " + hex(p.t0) + ", " + hex(p.t1) + "), ";
	}
	return out + "}";
}

// (Stage 638) each shape a function of its own, never inlined: under ASan every block of one function kept its own
// slots, and built_shapes' frame grew with the table (161 KB at 31 shapes: Stage 606's class)
std::string shape(const Vessel &v, int n) {
	std::ostringstream o;
	o << "[[gnu::noinline]] void shape_" << n << "(std::vector<Vessel> &out) {\n\t{\n\t\tVessel v;\n";
	o << "\t\tv.kind = \"" << v.kind << "\";\n";
	const auto d = [&](const char *name, double x) { o << "\t\tv." << name << " = " << hex(x) << ";\n"; };
	const auto b = [&](const char *name, bool x) { o << "\t\tv." << name << " = " << (x ? "true" : "false") << ";\n"; };
	d("nominal_ml", v.nominal_ml);
	d("diameter", v.diameter);
	d("height", v.height);
	d("wall", v.wall);
	d("floor", v.floor);
	o << "\t\tv.outside = " << chain(v.outside) << ";\n";
	o << "\t\tv.inside = " << chain(v.inside) << ";\n";
	d("pour_ml_s", v.pour_ml_s);
	d("cap_bore", v.cap_bore);
	d("burst", v.burst);
	b("screw_cap", v.screw_cap);
	d("marks_ml", v.marks_ml);
	d("marks_error", v.marks_error);
	d("tolerance_ml", v.tolerance_ml);
	d("graduation_ml", v.graduation_ml);
	d("delivery_s", v.delivery_s);
	d("empty_ml", v.empty_ml);
	d("tap", v.tap);
	d("tip_bore", v.tip_bore);
	d("zero", v.zero);
	b("outlet", v.outlet);
	b("classed", v.classed);
	b("mark", v.mark);
	d("stem", v.stem);
	d("cone_half_angle", v.cone_half_angle);
	d("paper_herzberg_s", v.paper_herzberg_s);
	d("paper_height", v.paper_height);
	d("frit_area", v.frit_area); // (Stage 85)
	d("frit_ml_min_cm2_bar", v.frit_ml_min_cm2_bar);
	d("suction_bar", v.suction_bar);
	d("frit_air_l_min_cm2_bar", v.frit_air_l_min_cm2_bar); // (Stage 773)
	d("pump_l_min", v.pump_l_min);
	d("holds_ml", v.holds_ml);
	d("cake_porosity", v.cake_porosity);
	b("syringe", v.syringe); // (Stage 79)
	d("nozzle_bore", v.nozzle_bore);
	d("nozzle_length", v.nozzle_length);
	d("plunger_least", v.plunger_least);
	d("plunger_most", v.plunger_most);
	d("plunger_friction", v.plunger_friction);
	d("plunger_drag", v.plunger_drag);
	d("plunger_length", v.plunger_length);
	d("handle", v.handle);
	d("clamp", v.clamp);
	b("thermometer", v.thermometer); // (Stage 100)
	d("stem_tall", v.stem_tall);
	d("stem_across", v.stem_across);
	d("stem_bore", v.stem_bore);
	d("ice_mark", v.ice_mark);
	d("glass_grows", v.glass_grows);
	d("glass_conducts", v.glass_conducts);
	b("chamber", v.chamber); // (Stage 101)
	d("stopcock_bore", v.stopcock_bore);
	d("stopcock_length", v.stopcock_length);
	d("pump_sweep", v.pump_sweep);
	d("pump_least", v.pump_least);
	d("pump_efficiency", v.pump_efficiency);
	// (Stage 345) its print and its marks
	o << "\t\tv.print.ink = \"" << v.print.ink << "\";\n";
	d("print.minor", v.print.minor);
	d("print.major", v.print.major);
	d("print.label", v.print.label);
	d("print.line", v.print.line);
	d("print.digit", v.print.digit);
	b("print.ring", v.print.ring);
	o << "\t\tv.marks = {";
	for (const Vessel::Mark &m : v.marks) {
		o << "{" << hex(m.ml) << ", " << hex(m.y) << ", " << hex(m.slope) << ", " << m.rank << ", " << hex(m.label) << "}, ";
	}
	o << "};\n";
	o << "\t\tv.paths = {";
	for (const double x : v.paths) {
		o << hex(x) << ", ";
	}
	o << "};\n";
	d("capacity_cached", v.capacity_cached);
	for (const auto &[name, table] : { std::pair{ "swell_below", &v.swell_below }, std::pair{ "swell_radius", &v.swell_radius } }) { // (Stage 1110)
		o << "\t\tv." << name << " = {";
		for (const double x : *table) {
			o << hex(x) << ", ";
		}
		o << "};\n";
	}
	o << "\t\tout.push_back(std::move(v));\n\t}\n}\n";
	return o.str();
}

} // namespace

int main(int argc, char **argv) {
	if (argc != 2) {
		std::fprintf(stderr, "usage: chem_glassgen OUT.inc\n");
		return 2;
	}
	const nlohmann::json table = nlohmann::json::parse(lab::glass::GLASSWARE_JSON);
	std::string body, calls;
	int count = 0;
	for (const nlohmann::json &kind : table.at("kinds")) {
		for (const nlohmann::json &size : kind.at("sizes")) {
			std::string why;
			const auto v = lab::glass::make(kind.at("name").get<std::string>(), size.at("ml").get<double>(), why);
			if (!v) {
				std::fprintf(stderr, "chem_glassgen: %s\n", why.c_str());
				return 1;
			}
			body += shape(*v, count);
			calls += "\tshape_" + std::to_string(count) + "(out);\n";
			++count;
		}
	}
	std::string text = "// Generated by chem_glassgen from data/glassware.json (Stage 68): every shape of the table, as glass::make makes\n"
					   "// it, to the last bit. Included by glassware.cpp alone.\n"
					   "namespace {\n"
					   "inline Piece P(bool arc, double ar, double ay, double br, double by, double cr, double cy, double radius, double t0, double t1) {\n"
					   "\tPiece p;\n\tp.arc = arc;\n\tp.a = { ar, ay };\n\tp.b = { br, by };\n\tp.centre = { cr, cy };\n\tp.radius = radius;\n\tp.t0 = t0;\n\tp.t1 = t1;\n\treturn p;\n}\n"
					   + body + "void built_shapes(std::vector<Vessel> &out) {\n" + calls + "}\n} // namespace\n";
	// written only when it changes, so what includes it is not compiled again for nothing
	{
		std::ifstream in(argv[1], std::ios::binary);
		std::ostringstream was;
		was << in.rdbuf();
		if (in && was.str() == text) {
			return 0;
		}
	}
	std::ofstream out(argv[1], std::ios::binary);
	out << text;
	std::printf("chem_glassgen: %d shapes\n", count);
	return out ? 0 : 1;
}
