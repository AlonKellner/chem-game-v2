// The Godot host's Metal source unforced (Stage 446, GAME_SPEC §12.3; docs/TDD_446): a pass's shader container read
// as Godot 4.7's Metal driver writes it, its source without SPIRV-Cross's forced inlining, the container made again;
// anything not as read gives nothing (the host then makes the shader from its SPIR-V as before).
#include "../../hosts/godot/msl_unforced.hpp"

#include <doctest/doctest.h>

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace {

void push(std::vector<uint8_t> &out, uint32_t w) {
	uint8_t b[4];
	std::memcpy(b, &w, 4);
	out.insert(out.end(), b, b + 4);
}

// A container as RenderingShaderContainerMetal::to_bytes lays out one compute stage: its header, reflection (here
// made-up words), the stage's header, its code padded to four bytes, Metal's StageData
std::vector<uint8_t> container(const std::string &code, uint32_t decompressed, uint32_t flags, uint32_t format = msl_unforced::METAL_FORMAT, uint32_t shaders = 1, uint32_t library = 0) {
	std::vector<uint8_t> out;
	for (uint32_t w : { msl_unforced::CONTAINER_MAGIC, 2u, format, 1u, shaders }) push(out, w);
	for (uint32_t w = 0; w < 11; ++w) push(out, 0x1000u + w); // reflection, its name, its sets
	for (uint32_t w : { msl_unforced::STAGE_COMPUTE, static_cast<uint32_t>(code.size()), flags, decompressed }) push(out, w);
	out.insert(out.end(), code.begin(), code.end());
	while (out.size() % 4 != 0) out.push_back(0);
	for (uint32_t w : { 0u, 0u, 1u }) push(out, w);
	for (int i = 0; i < 32; ++i) out.push_back(static_cast<uint8_t>(0xA0 + i));
	push(out, decompressed);
	push(out, library);
	return out;
}

const std::string SOURCE = "#include <metal_stdlib>\n"
		"static inline __attribute__((always_inline))\nfloat f(float x) { return x; }\n"
		"static inline __attribute__((always_inline))\nfloat g(float x) { return f(x) * 2.0; }\n"
		"kernel void main0() {}\n";

} // namespace

TEST_CASE("a Metal container's compute stage is found, its source unforced and the container made again (Stage 446)") {
	const std::vector<uint8_t> bytes = container(SOURCE, static_cast<uint32_t>(SOURCE.size()), 0);
	const auto found = msl_unforced::locate(bytes.data(), bytes.size());
	REQUIRE(found.has_value());
	CHECK(std::string(reinterpret_cast<const char *>(bytes.data() + found->code_at), found->code_size) == SOURCE);
	CHECK(found->flags == 0);
	CHECK(found->source_size == SOURCE.size());
	CHECK(found->hash[0] == 0xA0);

	int count = -1;
	CHECK(msl_unforced::unforced(SOURCE, &count) == SOURCE); // small functions keep their forced inlining
	CHECK(count == 0);
	const std::string source = msl_unforced::unforced(SOURCE, &count, 0);
	CHECK(count == 2);
	CHECK(source.find("always_inline") == std::string::npos);
	CHECK(source == "#include <metal_stdlib>\nstatic inline\nfloat f(float x) { return x; }\nstatic inline\nfloat g(float x) { return f(x) * 2.0; }\nkernel void main0() {}\n");
	CHECK(msl_unforced::unforced(source, &count, 0) == source);
	CHECK(count == 0);
	// a function's body by its lines: g's three, f's one
	const std::string longer = "static inline __attribute__((always_inline))\nfloat f(float x)\n{\n    return x;\n}\n\n"
			"static inline __attribute__((always_inline))\nfloat g(float x)\n{\n    float y = f(x);\n    y *= 2.0;\n    return y;\n}\n\n"
			"kernel void main0()\n{\n}\n";
	CHECK(msl_unforced::unforced(longer, &count, 2) == "static inline __attribute__((always_inline))\nfloat f(float x)\n{\n    return x;\n}\n\n"
			"static inline\nfloat g(float x)\n{\n    float y = f(x);\n    y *= 2.0;\n    return y;\n}\n\nkernel void main0()\n{\n}\n");
	CHECK(count == 1);
	CHECK(msl_unforced::unforced(longer, &count, 3) == longer);
	CHECK(count == 0);
	CHECK(msl_unforced::unforced(longer, &count, 0).find("always_inline") == std::string::npos);
	CHECK(count == 2);

	uint8_t sha[32];
	for (int i = 0; i < 32; ++i) sha[i] = static_cast<uint8_t>(i);
	const std::vector<uint8_t> again = msl_unforced::rebuilt(bytes.data(), *found, source, sha);
	const auto back = msl_unforced::locate(again.data(), again.size());
	REQUIRE(back.has_value());
	CHECK(back->header_at == found->header_at);
	CHECK(std::memcmp(again.data(), bytes.data(), found->header_at) == 0); // all before the stage as it was
	CHECK(std::string(reinterpret_cast<const char *>(again.data() + back->code_at), back->code_size) == source);
	CHECK(back->flags == 0);
	CHECK(back->source_size == source.size());
	CHECK(std::memcmp(back->hash, sha, 32) == 0);
	// StageData's first words (the inputs, invariance, fast math) as they were
	CHECK(std::memcmp(again.data() + again.size() - msl_unforced::STAGE_DATA, bytes.data() + bytes.size() - msl_unforced::STAGE_DATA, msl_unforced::HASH_AT) == 0);
}

TEST_CASE("a zstd stage is found by its sizes, and nothing else is read as Metal's compute stage (Stage 446)") {
	// zstd's code: shorter than its source, read as it is, decompressed by the host
	const std::string packed = "zstd frame, 23 bytes..";
	const std::vector<uint8_t> zstd = container(packed, 900, msl_unforced::FLAG_ZSTD);
	const auto found = msl_unforced::locate(zstd.data(), zstd.size());
	REQUIRE(found.has_value());
	CHECK(found->flags == msl_unforced::FLAG_ZSTD);
	CHECK(found->code_size == packed.size());
	CHECK(found->source_size == 900);

	const uint32_t n = static_cast<uint32_t>(SOURCE.size());
	CHECK_FALSE(msl_unforced::locate(nullptr, 0).has_value());
	CHECK_FALSE(msl_unforced::locate(container(SOURCE, n, 0, 0x56565656).data(), container(SOURCE, n, 0, 0x56565656).size()).has_value()); // another driver's
	CHECK_FALSE(msl_unforced::locate(container(SOURCE, n, 0, msl_unforced::METAL_FORMAT, 2).data(), container(SOURCE, n, 0, msl_unforced::METAL_FORMAT, 2).size()).has_value()); // two stages
	CHECK_FALSE(msl_unforced::locate(container(SOURCE, n, 0, msl_unforced::METAL_FORMAT, 1, 4096).data(), container(SOURCE, n, 0, msl_unforced::METAL_FORMAT, 1, 4096).size()).has_value()); // compiled ahead
	CHECK_FALSE(msl_unforced::locate(container(SOURCE, n + 1, 0).data(), container(SOURCE, n + 1, 0).size()).has_value()); // sizes that disagree
	CHECK_FALSE(msl_unforced::locate(container(SOURCE, n, 2).data(), container(SOURCE, n, 2).size()).has_value()); // a compression not known
	std::vector<uint8_t> magic = container(SOURCE, n, 0);
	magic[0] ^= 1;
	CHECK_FALSE(msl_unforced::locate(magic.data(), magic.size()).has_value());
	std::vector<uint8_t> cut = container(SOURCE, n, 0);
	cut.erase(cut.end() - 60, cut.end() - 56); // a word gone from the code: no header's code ends where StageData begins
	CHECK_FALSE(msl_unforced::locate(cut.data(), cut.size()).has_value());
}
