#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// SHA-256 (FIPS 180-4), for the state digest (GAME_SPEC §13): the same bytes
// give the same digest on every platform.
namespace lab {

class Sha256 {
public:
	void update(const void *data, size_t size);
	void update_u64(uint64_t v); // little-endian
	void update_i64(int64_t v) { update_u64(static_cast<uint64_t>(v)); }
	void update_double(double v); // its IEEE-754 bits
	std::string hex(); // finishes; 64 lower-case hex digits

private:
	void block(const uint8_t *p);
	std::array<uint32_t, 8> h_{ 0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au, 0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u };
	std::array<uint8_t, 64> buffer_{};
	size_t fill_ = 0;
	uint64_t bits_ = 0;
};

// (Stage 1225, GAME_SPEC §4.1 "A model"; docs/roadmap/MODELS.md §5) a model's identity: the SHA-256 over its files'
// bytes, never their parsed values, so the same files give it on every platform (the repository checks text out with
// LF: .gitattributes). Each file in the byte order of its path: the path, a 0 byte, the file's length (8 bytes,
// little-endian), its bytes. A name given twice is hashed once (the first text).
std::string files_sha256(std::vector<std::pair<std::string, std::string>> files);
// (Stage 1225) a model's manifest's identity, the hash it may record of itself: its bytes, with the hex digits of its
// own "hash" (where it records one) read as '0's
std::string manifest_sha256(std::string_view manifest);

} // namespace lab
