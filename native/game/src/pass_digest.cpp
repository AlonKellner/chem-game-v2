// The pass's digest (Stage 242; GAME_SPEC §12.3): a sample's pixels as the frames left them, bit for bit, in 32
// hexadecimal digits. It reads the frames through their own face (lab/optics_scene.hpp: OpticsFrames; in a file and a header of its own, so the
// renderer's key does not move with it), so it is the
// same digest whatever arithmetic and whatever build of the per-pixel source stepped them.
#include "lab/pass_digest.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace lab {

namespace {

// FNV-1a over a double's eight bytes, as they are (a zero's sign and a NaN's bits are bits the builds must agree on)
struct Hash {
	uint64_t a = 0xcbf29ce484222325ull, b = 0x84222325cbf29ce4ull;
	void take(double v) {
		uint64_t bits = 0;
		std::memcpy(&bits, &v, sizeof bits);
		for (int k = 0; k < 8; ++k) {
			const uint64_t byte = (bits >> (8 * k)) & 0xffu;
			a = (a ^ byte) * 0x100000001b3ull;
			b = (b ^ (byte + 0x9eu)) * 0x100000001b3ull;
		}
	}
};

} // namespace

std::string optics_frames_digest(const OpticsFrames &frames, const OpticsScene &scene, int x0, int y0, int x1, int y1, int step, std::vector<double> *colours) {
	Hash hash;
	for (int y = y0; y < y1; y += step) {
		for (int x = x0; x < x1; x += step) {
			double hist[4], prox[4], aux[4], colour[3];
			frames.state(x, y, hist, prox, aux);
			frames.colour(scene, x, y, colour);
			for (int k = 0; k < 4; ++k) {
				hash.take(hist[k]);
				hash.take(prox[k]);
				hash.take(aux[k]);
			}
			for (int k = 0; k < 3; ++k) {
				hash.take(colour[k]);
				if (colours != nullptr) {
					colours->push_back(colour[k]);
				}
			}
		}
	}
	char out[40];
	std::snprintf(out, sizeof out, "%016llx%016llx", static_cast<unsigned long long>(hash.a), static_cast<unsigned long long>(hash.b));
	return out;
}

} // namespace lab
