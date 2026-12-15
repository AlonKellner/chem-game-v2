// A zoomed view traced on an adaptive grid (Stage 201, the study first): of the pixels a vessel seen close covers, how
// many a lattice of every k-th pixel could fill (bilinearly, in linear light, from its block's four corners) within
// what an eye sees, and by which rule a block is told smooth before its inner pixels are traced. Printed where
// LAB_GRID_STUDY is set; it asserts nothing of the picture.
#include "lab/colour.hpp"
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include "part.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <thread>
#include <tuple>
#include <vector>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

double eye_rgb(const double a[3], const double b[3]) {
	const auto seen = [](const double c[3]) {
		return lab::shown(chem::optics::Xyz{ 0.4124564 * c[0] + 0.3575761 * c[1] + 0.1804375 * c[2], 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2],
				0.0193339 * c[0] + 0.1191920 * c[1] + 0.9503041 * c[2] });
	};
	return lab::eye_difference(seen(a), seen(b));
}

// the scene at a play's mark's n-th frame
lab::OpticsScene scene_at(const std::string &play_text, const std::string &mark, int frame) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(play_text, play, why), why);
	int n = 0;
	for (int i = 0; i < 20000 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
		if (play.mark() == mark && ++n == frame) {
			return ui->optics();
		}
	}
	FAIL("the play has no frame " << frame << " of " << mark);
	return {};
}

struct Pixel {
	std::array<double, 3> rgb{};
	std::array<double, 4> key{};
	double cover = 0.0;
};

void study(const char *what, const lab::OpticsScene &scene, int x0, int y0, int w, int h) {
	std::vector<Pixel> px(static_cast<size_t>(w) * h);
	const auto began = std::chrono::steady_clock::now();
	std::atomic<int> next_row{ 0 };
	std::vector<std::thread> threads;
	for (unsigned t = 0; t < test_threads(); ++t) {
		threads.emplace_back([&] {
			for (int r = next_row++; r < h; r = next_row++) {
				for (int c = 0; c < w; ++c) {
					Pixel &p = px[static_cast<size_t>(r) * w + c];
					const int x = x0 + c, y = y0 + r;
					p.cover = lab::optics_cover(scene, x, y);
					if (p.cover > 0.0) {
						lab::optics_truth(scene, x, y, p.rgb.data());
					}
					lab::optics_point_key(scene, x + 0.5, y + 0.5, 1.0, p.key.data());
				}
			}
		});
	}
	for (std::thread &t : threads) {
		t.join();
	}
	const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count();
	size_t covered = 0;
	for (const Pixel &p : px) {
		covered += p.cover >= 0.999 ? 1 : 0;
	}
	std::printf("\n== %s: a window %d x %d at (%d, %d), %zu pixels within a body, the truth in %.1f s\n", what, w, h, x0, y0, covered, secs);
	if (const char *ppm = std::getenv("LAB_GRID_PPM")) { // (the window's truth, sRGB, and a map of blocks of 2 whose corners are within 2)
		std::FILE *f = std::fopen(ppm, "wb");
		std::fprintf(f, "P6 %d %d 255\n", 2 * w, h);
		for (int r = 0; r < h; ++r) {
			for (int c = 0; c < 2 * w; ++c) {
				unsigned char out[3] = { 0, 0, 0 };
				if (c < w) {
					double rgb[3] = { px[static_cast<size_t>(r) * w + c].rgb[0], px[static_cast<size_t>(r) * w + c].rgb[1], px[static_cast<size_t>(r) * w + c].rgb[2] };
					for (int ch = 0; ch < 3; ++ch) {
						const double v = std::clamp(rgb[ch], 0.0, 1.0);
						out[ch] = static_cast<unsigned char>(std::lround(255.0 * (v <= 0.0031308 ? 12.92 * v : 1.055 * std::pow(v, 1.0 / 2.4) - 0.055)));
					}
				} else {
					const int bx = ((c - w) / 2) * 2, by = (r / 2) * 2;
					if (bx + 2 < w && by + 2 < h) {
						const Pixel *q[4] = { &px[static_cast<size_t>(by) * w + bx], &px[static_cast<size_t>(by) * w + bx + 2], &px[static_cast<size_t>(by + 2) * w + bx], &px[static_cast<size_t>(by + 2) * w + bx + 2] };
						double apart = 0.0;
						for (int i = 0; i < 4; ++i) {
							for (int j = i + 1; j < 4; ++j) {
								apart = std::max(apart, eye_rgb(q[i]->rgb.data(), q[j]->rgb.data()));
							}
						}
						const bool body = q[0]->cover >= 0.999 && q[3]->cover >= 0.999;
						out[0] = body && apart > 2.0 ? 255 : 0;
						out[1] = body && apart <= 2.0 ? 255 : 0;
						out[2] = body ? 0 : 80;
					}
				}
				std::fwrite(out, 1, 3, f);
			}
		}
		std::fclose(f);
	}
	std::printf("   %-3s %-34s %9s %9s %8s %8s %8s\n", "k", "a block is filled where", "filled", "of body", "worst", "99%", "visible");
	const auto at = [&](int c, int r) -> const Pixel & { return px[static_cast<size_t>(r) * w + c]; };
	for (const int k : { 2, 4, 8 }) {
		for (int rule = 0; rule < 9; ++rule) {
			// 0: the keys alike (every pixel's of the block); 1-3: and the corners within 1, 2, 4 on the eye metric;
			// 4: the corners within 2 alone; 5: the keys of the corners alone, and within 2
			// 6-8: the block's centre traced too, and the corners foretell it within 1, 2, 4
			static const char *names[] = { "the keys alike", "keys, corners within 1", "keys, corners within 2", "keys, corners within 4", "corners within 2", "the corners' keys, within 2", "the centre foretold within 1", "the centre foretold within 2", "the centre foretold within 4" };
			const double tol[] = { 1e30, 1.0, 2.0, 4.0, 2.0, 2.0, 1.0, 2.0, 4.0 };
			std::vector<double> errors;
			size_t filled_body = 0;
			for (int by = 0; by + k < h; by += k) {
				for (int bx = 0; bx + k < w; bx += k) {
					const Pixel *corner[4] = { &at(bx, by), &at(bx + k, by), &at(bx, by + k), &at(bx + k, by + k) };
					bool all_body = true;
					for (const Pixel *p : corner) {
						all_body = all_body && p->cover >= 0.999;
					}
					if (!all_body) {
						continue;
					}
					bool keys = true;
					if (rule <= 3) {
						for (int r = 0; r <= k && keys; ++r) {
							for (int c = 0; c <= k && keys; ++c) {
								keys = at(bx + c, by + r).key == corner[0]->key;
							}
						}
					} else if (rule == 5) {
						for (const Pixel *p : corner) {
							keys = keys && p->key == corner[0]->key;
						}
					}
					if (!keys) {
						continue;
					}
					double apart = 0.0;
					if (rule >= 6) {
						const Pixel &mid = at(bx + k / 2, by + k / 2);
						if (mid.cover < 0.999) {
							continue;
						}
						double fore[3];
						for (int ch = 0; ch < 3; ++ch) {
							fore[ch] = 0.25 * (corner[0]->rgb[ch] + corner[1]->rgb[ch] + corner[2]->rgb[ch] + corner[3]->rgb[ch]);
						}
						apart = eye_rgb(fore, mid.rgb.data());
					} else {
					for (int i = 0; i < 4; ++i) {
						for (int j = i + 1; j < 4; ++j) {
							apart = std::max(apart, eye_rgb(corner[i]->rgb.data(), corner[j]->rgb.data()));
						}
					}
					}
					if (apart > tol[rule]) {
						continue;
					}
					for (int r = 0; r < k; ++r) {
						for (int c = 0; c < k; ++c) {
							if ((r == 0 && c == 0) || (rule >= 6 && r == k / 2 && c == k / 2)) {
								continue; // (the lattice's own, and the centre traced)
							}
							const Pixel &p = at(bx + c, by + r);
							const double u = static_cast<double>(c) / k, v = static_cast<double>(r) / k;
							double fill[3];
							for (int ch = 0; ch < 3; ++ch) {
								fill[ch] = (1 - u) * (1 - v) * corner[0]->rgb[ch] + u * (1 - v) * corner[1]->rgb[ch] + (1 - u) * v * corner[2]->rgb[ch] + u * v * corner[3]->rgb[ch];
							}
							errors.push_back(eye_rgb(fill, p.rgb.data()));
							filled_body += p.cover >= 0.999 ? 1 : 0;
						}
					}
				}
			}
			std::sort(errors.begin(), errors.end());
			const size_t visible = static_cast<size_t>(std::count_if(errors.begin(), errors.end(), [](double e) { return e > lab::EYE_VISIBLE; }));
			std::printf("   %-3d %-34s %9zu %8.1f%% %8.1f %8.2f %8zu\n", k, names[rule], errors.size(), covered > 0 ? 100.0 * static_cast<double>(filled_body) / static_cast<double>(covered) : 0.0,
					errors.empty() ? 0.0 : errors.back(), errors.empty() ? 0.0 : errors[errors.size() * 99 / 100], visible);
		}
	}
	// vertical runs: every k-th row traced, a column's run between two of them filled (linearly) where they foretell the
	// run's middle within tol (that middle traced too); an upright vessel's colour changes across it, little down it
	for (const int k : { 2, 4, 8, 16 }) {
		for (const double tol : { 0.5, 1.0, 2.0 }) {
			std::vector<double> errors;
			size_t filled_body = 0;
			for (int c = 0; c < w; ++c) {
				for (int by = 0; by + k < h; by += k) {
					const Pixel &a = at(c, by), &b = at(c, by + k), &mid = at(c, by + k / 2);
					if (a.cover < 0.999 || b.cover < 0.999 || mid.cover < 0.999) {
						continue;
					}
					double fore[3];
					for (int ch = 0; ch < 3; ++ch) {
						fore[ch] = 0.5 * (a.rgb[ch] + b.rgb[ch]);
					}
					if (eye_rgb(fore, mid.rgb.data()) > tol) {
						continue;
					}
					for (int r = 1; r < k; ++r) {
						if (r == k / 2) {
							continue;
						}
						const Pixel &p = at(c, by + r);
						const double v = static_cast<double>(r) / k;
						double fill[3];
						for (int ch = 0; ch < 3; ++ch) {
							fill[ch] = (1 - v) * a.rgb[ch] + v * b.rgb[ch];
						}
						errors.push_back(eye_rgb(fill, p.rgb.data()));
						filled_body += p.cover >= 0.999 ? 1 : 0;
					}
				}
			}
			std::sort(errors.begin(), errors.end());
			const size_t visible = static_cast<size_t>(std::count_if(errors.begin(), errors.end(), [](double e) { return e > lab::EYE_VISIBLE; }));
			char name[64];
			std::snprintf(name, sizeof name, "rows: the middle foretold within %.1f", tol);
			std::printf("   1x%-2d %-32s %9zu %8.1f%% %8.1f %8.2f %8zu\n", k, name, errors.size(), covered > 0 ? 100.0 * static_cast<double>(filled_body) / static_cast<double>(covered) : 0.0,
					errors.empty() ? 0.0 : errors.back(), errors.empty() ? 0.0 : errors[errors.size() * 99 / 100], visible);
		}
	}
	std::fflush(stdout);
}

// (Stage 465) The same lattice with the rays' geometry interpolated, not the colour: Stage 201's study filled a block's
// inner pixels with its corners' colours and found 41 to 53 % of a close bath fillable; a pixel's colour is its own
// (its own place of the wall, its own depth of liquid), but where its rays go changes slowly across a vessel. Here a
// block's inner pixels take their middle rays' landings, passes and chords bilinearly from the block's four corners,
// where the corners' rays go one way (the same bodies by the same routes, each landing); an inner pixel is "filled"
// where its own traced ray is within a tolerance of that. A block is told smooth before its inner pixels are traced
// by its corners' ways and one more ray, its middle's, against the corners' mean: `told` blocks, and of them those
// with an inner pixel past the tolerance (told smooth wrongly).
struct Way {
	lab::OpticsRay ray[3]; // at 450, 550 and 650 nm
};

bool same_way(const lab::OpticsRay &a, const lab::OpticsRay &b) {
	return a.lands && b.lands && a.ways == 1 && b.ways == 1 && a.solid == b.solid && a.bent == b.bent && a.body[0] == b.body[0] && a.body[1] == b.body[1] && a.body[2] == b.body[2] && a.route[0] == b.route[0]
			&& a.route[1] == b.route[1];
}

void geometry_study(const char *what, const lab::OpticsScene &scene, int x0, int y0, int w, int h) {
	std::vector<Way> ways(static_cast<size_t>(w + 1) * (h + 1));
	std::vector<char> covered(ways.size());
	std::atomic<int> next_row{ 0 };
	std::vector<std::thread> threads;
	for (unsigned t = 0; t < test_threads(); ++t) {
		threads.emplace_back([&] {
			for (int r = next_row++; r <= h; r = next_row++) {
				for (int c = 0; c <= w; ++c) {
					const size_t at = static_cast<size_t>(r) * (w + 1) + c;
					covered[at] = lab::optics_cover(scene, x0 + c, y0 + r) >= 0.999 ? 1 : 0;
					for (int n = 0; n < 3; ++n) {
						ways[at].ray[n] = lab::optics_ray(scene, x0 + c + 0.5, y0 + r + 0.5, 450.0 + 100.0 * n);
					}
				}
			}
		});
	}
	for (std::thread &t : threads) {
		t.join();
	}
	size_t within = 0, bent = 0;
	for (int r = 0; r < h; ++r) {
		for (int c = 0; c < w; ++c) {
			const size_t at = static_cast<size_t>(r) * (w + 1) + c;
			within += covered[at] ? 1 : 0;
			bent += covered[at] && ways[at].ray[1].bent > 0 ? 1 : 0;
		}
	}
	std::printf("\n== %s, the rays' geometry: a window %d x %d at (%d, %d), %zu pixels within a body, %zu of them bent\n", what, w, h, x0, y0, within, bent);
	// how far an inner pixel's own ray is from its block's corners' bilinear one: its landing (pixels), what its surfaces
	// passed and its chords (each as a part of the ray's own)
	struct Tolerance {
		const char *name;
		double landing, part;
	};
	for (const Tolerance &tol : { Tolerance{ "0.1 px, 0.2 %", 0.1, 0.002 }, Tolerance{ "0.25 px, 0.5 %", 0.25, 0.005 }, Tolerance{ "0.5 px, 1 %", 0.5, 0.01 }, Tolerance{ "1 px, 2 %", 1.0, 0.02 }, Tolerance{ "2 px, 4 %", 2.0, 0.04 } }) {
		for (int k : { 2, 4, 8, 16 }) {
			size_t blocks = 0, one_way = 0, smooth = 0, told = 0, told_wrongly = 0, pixels = 0, filled = 0, rays = 0;
			for (int by = 0; by + k <= h; by += k) {
				for (int bx = 0; bx + k <= w; bx += k) {
					const auto at = [&](int c, int r) { return static_cast<size_t>(r) * (w + 1) + c; };
					size_t inside = 0;
					for (int r = by; r < by + k; ++r) {
						for (int c = bx; c < bx + k; ++c) {
							inside += covered[at(c, r)] ? 1 : 0;
						}
					}
					if (inside == 0) {
						continue;
					}
					++blocks;
					pixels += inside;
					const Way *q[4] = { &ways[at(bx, by)], &ways[at(bx + k, by)], &ways[at(bx, by + k)], &ways[at(bx + k, by + k)] };
					bool one = covered[at(bx, by)] && covered[at(bx + k, by)] && covered[at(bx, by + k)] && covered[at(bx + k, by + k)];
					for (int n = 0; n < 3 && one; ++n) {
						for (int i = 1; i < 4; ++i) {
							one = one && same_way(q[0]->ray[n], q[i]->ray[n]);
						}
					}
					rays += 1; // (its corner: a lattice's, one a block)
					if (!one) {
						rays += inside; // traced pixel by pixel, as today
						continue;
					}
					++one_way;
					// an inner pixel against the bilinear ray
					const auto apart = [&](int c, int r) {
						const double u = static_cast<double>(c - bx) / k, v = static_cast<double>(r - by) / k;
						const double weight[4] = { (1.0 - u) * (1.0 - v), u * (1.0 - v), (1.0 - u) * v, u * v };
						double most = 0.0;
						const Way &own = ways[at(c, r)];
						for (int n = 0; n < 3; ++n) {
							if (!same_way(own.ray[n], q[0]->ray[n])) {
								return 1.0e9;
							}
							double x = 0.0, y = 0.0, pass[3] = {}, chord[3] = {};
							for (int i = 0; i < 4; ++i) {
								x += weight[i] * q[i]->ray[n].x;
								y += weight[i] * q[i]->ray[n].y;
								for (int b = 0; b < 3; ++b) {
									pass[b] += weight[i] * q[i]->ray[n].pass[b];
									chord[b] += weight[i] * q[i]->ray[n].chord[b];
								}
							}
							most = std::max(most, std::hypot(x - own.ray[n].x, y - own.ray[n].y) / tol.landing);
							for (int b = 0; b < own.ray[n].bent && b < 3; ++b) {
								most = std::max(most, std::abs(pass[b] - own.ray[n].pass[b]) / tol.part);
								// (a chord's error as a part of the light it takes: of a liquid 1 cm deep at an absorbance of 1)
								most = std::max(most, std::abs(chord[b] - own.ray[n].chord[b]) * 2.303 / tol.part);
							}
						}
						return most;
					};
					bool all = true;
					for (int r = by; r < by + k; ++r) {
						for (int c = bx; c < bx + k; ++c) {
							all = all && (!covered[at(c, r)] || apart(c, r) <= 1.0);
						}
					}
					const bool middle = apart(bx + k / 2, by + k / 2) <= 1.0;
					smooth += all ? 1 : 0;
					told += middle ? 1 : 0;
					told_wrongly += middle && !all ? 1 : 0;
					filled += all ? inside : 0;
					rays += middle ? 1 : 1 + inside; // (its middle's ray; and, not told smooth, its pixels')
				}
			}
			std::printf("  within %-15s blocks of %2d: %6zu, %5.1f %% one way, %5.1f %% smooth; told smooth by the middle %5.1f %%, wrongly %5.2f %% of blocks; pixels filled %5.1f %%; rays traced %5.1f %% of a ray a pixel\n", tol.name, k, blocks,
					100.0 * one_way / std::max<size_t>(blocks, 1), 100.0 * smooth / std::max<size_t>(blocks, 1), 100.0 * told / std::max<size_t>(blocks, 1), 100.0 * told_wrongly / std::max<size_t>(blocks, 1),
					100.0 * filled / std::max<size_t>(pixels, 1), 100.0 * rays / std::max<size_t>(pixels, 1));
		}
	}
	std::fflush(stdout);
}

// the window of w x h that holds most of the pixels the scene's bodies cover: its middle
void fullest_window(const lab::OpticsScene &scene, int w, int h, int &cx, int &cy) {
	int best = -1;
	cx = 960;
	cy = 540;
	for (int y = 0; y + h <= 1080; y += 32) {
		for (int x = 0; x + w <= 1920; x += 32) {
			int n = 0;
			for (int yy = y; yy < y + h; yy += 8) {
				for (int xx = x; xx < x + w; xx += 8) {
					n += lab::optics_cover(scene, xx, yy) >= 0.999 ? 1 : 0;
				}
			}
			if (n > best) {
				best = n;
				cx = x + w / 2;
				cy = y + h / 2;
			}
		}
	}
}

} // namespace

TEST_CASE("grid: what a lattice of every k-th pixel fills of a vessel seen close by its rays' geometry, printed where LAB_GRID_STUDY is set (Stage 465)") {
	if (std::getenv("LAB_GRID_STUDY") == nullptr) {
		return;
	}
	const int w = std::atoi(std::getenv("LAB_GRID_W") != nullptr ? std::getenv("LAB_GRID_W") : "256"), h = std::atoi(std::getenv("LAB_GRID_H") != nullptr ? std::getenv("LAB_GRID_H") : "256");
	for (const auto &[play, mark, what] : { std::tuple{ "data/plays/zoom_beaker.json", "hold 2.4x", "a beaker of acid at 2.4x" }, std::tuple{ "data/plays/zoom_beaker.json", "hold 6x", "a beaker of acid at 6x" },
				 std::tuple{ "data/plays/zoom.json", "hold 2.4x", "Le Chatelier's bench at 2.4x" }, std::tuple{ "data/plays/zoom.json", "hold 6x", "Le Chatelier's bench at 6x" } }) {
		const lab::OpticsScene scene = scene_at(read(play), mark, 30);
		int cx = 0, cy = 0;
		fullest_window(scene, w, h, cx, cy);
		geometry_study(what, scene, cx - w / 2, cy - h / 2, w, h);
	}
}

TEST_CASE("grid: what a lattice of every k-th pixel fills of a vessel seen close, and within what, printed where LAB_GRID_STUDY is set (Stage 201)") {
	if (std::getenv("LAB_GRID_STUDY") == nullptr) {
		return;
	}
	const lab::OpticsScene close = scene_at(read("data/plays/tubes.json"), "close", 200);
	// the bath's pixels: where the scene's bodies cover, every 4th pixel
	int lo_x = 1920, lo_y = 1080, hi_x = 0, hi_y = 0;
	for (int y = 0; y < 1080; y += 4) {
		for (int x = 0; x < 1920; x += 4) {
			if (lab::optics_cover(close, x, y) >= 0.999) {
				lo_x = std::min(lo_x, x);
				lo_y = std::min(lo_y, y);
				hi_x = std::max(hi_x, x);
				hi_y = std::max(hi_y, y);
			}
		}
	}
	std::printf("the bodies seen close: (%d, %d) to (%d, %d)\n", lo_x, lo_y, hi_x, hi_y);
	const int w = std::min(hi_x - lo_x, std::atoi(std::getenv("LAB_GRID_W") != nullptr ? std::getenv("LAB_GRID_W") : "256"));
	const int h = std::min(hi_y - lo_y, std::atoi(std::getenv("LAB_GRID_H") != nullptr ? std::getenv("LAB_GRID_H") : "256"));
	// the window that holds most of their pixels (every 8th pixel counted)
	int best = -1, cx = 0, cy = 0;
	for (int y = lo_y; y + h <= hi_y + 4; y += 32) {
		for (int x = lo_x; x + w <= hi_x + 4; x += 32) {
			int n = 0;
			for (int yy = y; yy < y + h; yy += 8) {
				for (int xx = x; xx < x + w; xx += 8) {
					n += lab::optics_cover(close, xx, yy) >= 0.999 ? 1 : 0;
				}
			}
			if (n > best) {
				best = n;
				cx = x + w / 2;
				cy = y + h / 2;
			}
		}
	}
	study("Le Chatelier's bath seen close, its middle", close, cx - w / 2, cy - h / 2, w, h);
}
