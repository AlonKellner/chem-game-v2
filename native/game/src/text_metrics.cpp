// The screen's font measured (Stage 1240, GAME_SPEC §13.25 Text in runs; lab/text_metrics.hpp).
#include "lab/text_metrics.hpp"

#include "lab/font_metrics_data.hpp"

#include <nlohmann/json.hpp>

#include <array>
#include <cmath>
#include <unordered_map>

namespace lab::typeset {

namespace {

struct FaceMetrics {
	int upem = 2048, ascender = 0, descender = 0, notdef = 0;
	std::unordered_map<char32_t, int> advances;
};

const FaceMetrics &metrics(Face face) {
	static const std::array<FaceMetrics, 2> faces = [] {
		std::array<FaceMetrics, 2> out;
		const nlohmann::json file = nlohmann::json::parse(font_metrics_data::FONT_METRICS_JSON);
		for (const nlohmann::json &f : file.at("faces")) {
			const std::string id = f.at("id").get<std::string>();
			FaceMetrics &m = out[id == "bold" ? 1u : 0u];
			m.upem = f.at("units_per_em").get<int>();
			m.ascender = f.at("ascender").get<int>();
			m.descender = f.at("descender").get<int>();
			m.notdef = f.at("notdef").get<int>();
			for (const nlohmann::json &r : f.at("ranges")) {
				auto c = r.at("first").get<char32_t>();
				for (const nlohmann::json &a : r.at("advances")) {
					m.advances.emplace(c++, a.get<int>());
				}
			}
		}
		return out;
	}();
	return faces[face == Face::Bold ? 1u : 0u];
}

} // namespace

int units_per_em(Face face) {
	return metrics(face).upem;
}

double ascender_em(Face face) {
	return static_cast<double>(metrics(face).ascender) / metrics(face).upem;
}

double descender_em(Face face) {
	return static_cast<double>(metrics(face).descender) / metrics(face).upem;
}

bool holds(char32_t c, Face face) {
	return metrics(face).advances.contains(c);
}

int advance_units(char32_t c, Face face) {
	const FaceMetrics &m = metrics(face);
	const auto at = m.advances.find(c);
	return at == m.advances.end() ? m.notdef : at->second;
}

double advance(char32_t c, float size, Face face) {
	const double px = static_cast<double>(advance_units(c, face)) * static_cast<double>(size) / metrics(face).upem;
	return std::floor(px / ADVANCE_STEP + 0.5) * ADVANCE_STEP;
}

double width(std::string_view utf8, float size, Face face) {
	double w = 0.0;
	for (const char32_t c : decode(utf8)) {
		w += advance(c, size, face);
	}
	return w;
}

std::u32string decode(std::string_view s) {
	std::u32string out;
	for (size_t i = 0; i < s.size();) {
		const auto b = static_cast<unsigned char>(s[i]);
		const int n = b < 0x80 ? 1 : (b >> 5) == 0x6 ? 2 : (b >> 4) == 0xe ? 3 : (b >> 3) == 0x1e ? 4 : 0;
		char32_t c = n == 1 ? b : n == 2 ? (b & 0x1fu) : n == 3 ? (b & 0x0fu) : (b & 0x07u);
		bool whole = n > 0 && i + static_cast<size_t>(n) <= s.size();
		for (int k = 1; whole && k < n; ++k) {
			const auto t = static_cast<unsigned char>(s[i + static_cast<size_t>(k)]);
			whole = (t >> 6) == 0x2;
			c = (c << 6) | (t & 0x3fu);
		}
		out.push_back(whole ? c : U'\uFFFD');
		i += whole ? static_cast<size_t>(n) : 1;
	}
	return out;
}

namespace {

bool continues(char c) {
	return (static_cast<unsigned char>(c) & 0xc0) == 0x80;
}

} // namespace

std::string start_of(std::string_view s, size_t bytes) {
	if (bytes >= s.size()) {
		return std::string(s);
	}
	while (bytes > 0 && continues(s[bytes])) { // (the byte after the cut begins a character, or the cut is inside one)
		--bytes;
	}
	return std::string(s.substr(0, bytes));
}

std::string end_of(std::string_view s, size_t bytes) {
	size_t at = s.size() - std::min(bytes, s.size());
	while (at < s.size() && continues(s[at])) {
		++at;
	}
	return std::string(s.substr(at));
}

void drop_last(std::string &s) {
	s = start_of(s, s.empty() ? 0 : s.size() - 1);
}

std::string check_TX2(std::string_view s) {
	for (size_t i = 0; i < s.size();) {
		const auto b = static_cast<unsigned char>(s[i]);
		const size_t n = b < 0x80 ? 1 : (b >> 5) == 0x6 ? 2 : (b >> 4) == 0xe ? 3 : (b >> 3) == 0x1e ? 4 : 0;
		bool whole = n > 0 && i + n <= s.size();
		for (size_t k = 1; whole && k < n; ++k) {
			whole = continues(s[i + k]);
		}
		if (!whole) {
			return "TX2: byte " + std::to_string(i) + " of \"" + std::string(s) + "\" is no whole character";
		}
		i += n;
	}
	return "";
}

} // namespace lab::typeset
