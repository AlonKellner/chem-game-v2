#pragma once
// (Stage 446) A compute shader's Metal source without SPIRV-Cross's forced inlining (GAME_SPEC §12.3, docs/TDD_446).
//
// Godot's Metal driver turns a pass's SPIR-V into the Metal Shading Language with SPIRV-Cross, which writes every
// function `static inline __attribute__((always_inline))`: Metal's front end then writes out every call where it is
// made before its back end makes the GPU's code, most of a pass's cold compile (BEAMS_GROUPS: 16.8 s of 24.6). Without
// the attribute on its large functions (KEEP_LINES) the front end leaves them to the back end: the passes' cold compile
// 76 → 22 s on the clock (TDD 446 §3).
//
// SPIRV-Cross reads no option for it and ignores SPIR-V's DontInline, so the host rewrites the source where Godot keeps
// it: the bytes RenderingDevice::shader_compile_binary_from_spirv returns (a RenderingShaderContainer in Metal's format,
// godot 4.7: drivers/metal/rendering_shader_container_metal.h). For one stage the container ends with the stage's
// header, its code (the source, zstd's or as it is), padded to four bytes, and Metal's StageData (its SHA-256 and
// sizes). Everything here is the standard library's: the host decompresses and hashes with Godot's. Anything not as
// read here gives nothing, and the host creates the shader from its SPIR-V as before.
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace msl_unforced {

inline constexpr uint32_t CONTAINER_MAGIC = 0x43535247; // "GRSC", RenderingShaderContainer's
inline constexpr uint32_t METAL_FORMAT = 0x42424242; // RenderingShaderContainerMetal::_format()
inline constexpr uint32_t STAGE_COMPUTE = 4; // RenderingDeviceCommons::SHADER_STAGE_COMPUTE
inline constexpr uint32_t FLAG_ZSTD = 1; // RenderingShaderContainer::COMPRESSION_FLAG_ZSTD
inline constexpr size_t SHADER_HEADER = 16; // stage, compressed size, flags, decompressed size
inline constexpr size_t STAGE_DATA = 52; // 3 words, a SHA-256, the source's and the library's sizes
inline constexpr size_t HASH_AT = 12, SOURCE_SIZE_AT = 44, LIBRARY_SIZE_AT = 48; // within STAGE_DATA
inline constexpr std::string_view FORCED = "static inline __attribute__((always_inline))";
inline constexpr std::string_view FREE = "static inline";

inline uint32_t word(const uint8_t *at) {
	uint32_t w;
	std::memcpy(&w, at, 4);
	return w;
}
inline void put(uint8_t *at, uint32_t w) { std::memcpy(at, &w, 4); }
inline size_t aligned4(size_t n) { return (n + 3) & ~size_t(3); }

// Where the one compute stage's code is in a container
struct Found {
	size_t header_at = 0; // its ShaderHeader
	size_t code_at = 0; // its code, code_size bytes, zstd's where flags say
	uint32_t code_size = 0, flags = 0, source_size = 0;
	size_t stage_at = 0; // Metal's StageData
	const uint8_t *hash = nullptr; // StageData's SHA-256 of the source
};

// The container's one compute stage, its source not compiled ahead (no library): nothing otherwise
inline std::optional<Found> locate(const uint8_t *bytes, size_t size) {
	if (bytes == nullptr || size < 20 + SHADER_HEADER + STAGE_DATA) return std::nullopt;
	if (word(bytes) != CONTAINER_MAGIC || word(bytes + 8) != METAL_FORMAT || word(bytes + 16) != 1) return std::nullopt;
	Found f;
	f.stage_at = size - STAGE_DATA;
	if (word(bytes + f.stage_at + LIBRARY_SIZE_AT) != 0) return std::nullopt;
	f.source_size = word(bytes + f.stage_at + SOURCE_SIZE_AT);
	f.hash = bytes + f.stage_at + HASH_AT;
	// the header is the one whose code, padded, ends where StageData begins
	for (size_t h = 20; h + SHADER_HEADER <= f.stage_at; h += 4) {
		const uint32_t stage = word(bytes + h), compressed = word(bytes + h + 4), flags = word(bytes + h + 8), decompressed = word(bytes + h + 12);
		if (stage != STAGE_COMPUTE || flags > FLAG_ZSTD || decompressed != f.source_size || compressed == 0) continue;
		if (aligned4(h + SHADER_HEADER + compressed) != f.stage_at) continue;
		if (flags == 0 && compressed != decompressed) continue;
		f.header_at = h;
		f.code_at = h + SHADER_HEADER;
		f.code_size = compressed;
		f.flags = flags;
		return f;
	}
	return std::nullopt;
}

// A function's body (from its line "{" to its line "}", SPIRV-Cross's layout) of at most this many lines keeps its forced
// inlining: the screen's pass with every function left to the back end ran 5 to 14 % slower on the GPU (TDD 446 §3),
// and small functions cost the front end little written out (the passes' compile as with none kept)
inline constexpr int KEEP_LINES = 80;

// The source with the forced inlining of every function longer than keep_lines left to the compiler; how many were
inline std::string unforced(std::string_view source, int *count = nullptr, int keep_lines = KEEP_LINES) {
	std::string out;
	out.reserve(source.size());
	int n = 0;
	size_t from = 0;
	for (size_t at = source.find(FORCED); at != std::string_view::npos; at = source.find(FORCED, from)) {
		// the body's lines: "\n{\n" after the signature to the next "\n}\n"
		const size_t open = source.find("\n{\n", at), close = open == std::string_view::npos ? open : source.find("\n}\n", open + 2);
		int lines = 0;
		if (close != std::string_view::npos)
			for (size_t i = open + 3; i < close; ++i) lines += source[i] == '\n' ? 1 : 0;
		// (a body not laid out so keeps it too, as SPIRV-Cross wrote it; keep_lines 0: none kept)
		const bool keep = keep_lines > 0 && (close == std::string_view::npos || lines + 1 <= keep_lines);
		out.append(source.substr(from, at - from));
		out.append(keep ? FORCED : FREE);
		from = at + FORCED.size();
		n += keep ? 0 : 1;
	}
	out.append(source.substr(from));
	if (count != nullptr) *count = n;
	return out;
}

// The container again with the stage's code the given source, as it is (not compressed), and its SHA-256 (32 bytes)
inline std::vector<uint8_t> rebuilt(const uint8_t *bytes, const Found &f, std::string_view source, const uint8_t *sha256) {
	const size_t code_end = aligned4(f.code_at + source.size());
	std::vector<uint8_t> out(code_end + STAGE_DATA, 0);
	std::memcpy(out.data(), bytes, f.header_at);
	put(out.data() + f.header_at, STAGE_COMPUTE);
	put(out.data() + f.header_at + 4, static_cast<uint32_t>(source.size()));
	put(out.data() + f.header_at + 8, 0);
	put(out.data() + f.header_at + 12, static_cast<uint32_t>(source.size()));
	std::memcpy(out.data() + f.code_at, source.data(), source.size());
	uint8_t *stage = out.data() + code_end;
	std::memcpy(stage, bytes + f.stage_at, STAGE_DATA);
	std::memcpy(stage + HASH_AT, sha256, 32);
	put(stage + SOURCE_SIZE_AT, static_cast<uint32_t>(source.size()));
	return out;
}

} // namespace msl_unforced
