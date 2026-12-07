// The core's own exp and log (chem/math.hpp) against the C library's: the
// tests may call the library, the core may not (ctest core_no_libm).
#include "chem/math.hpp"
#include "rng.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>

namespace {

// the distance between two finite doubles of the same sign, in units in the last place
int64_t ulps(double a, double b) {
	const auto ia = static_cast<int64_t>(std::bit_cast<uint64_t>(a < 0 ? -a : a));
	const auto ib = static_cast<int64_t>(std::bit_cast<uint64_t>(b < 0 ? -b : b));
	return ia > ib ? ia - ib : ib - ia;
}

double uniform(Rng &rng, double lo, double hi) {
	return lo + (hi - lo) * (static_cast<double>(rng.next() >> 11) * 0x1p-53);
}

} // namespace

TEST_CASE("math: exp agrees with the C library within one unit in the last place (Stage 2)") {
	Rng rng(2);
	int64_t worst = 0;
	for (int i = 0; i < 400000; ++i) {
		const double x = i % 4 == 0 ? uniform(rng, -700.0, 700.0) : i % 4 == 1 ? uniform(rng, -40.0, 40.0) : i % 4 == 2 ? uniform(rng, -1.0, 1.0) : uniform(rng, -1e-6, 1e-6);
		const int64_t d = ulps(chem::exp(x), std::exp(x));
		worst = d > worst ? d : worst;
	}
	CHECK(worst <= 1);
	CHECK(chem::exp(0.0) == 1.0);
	CHECK(chem::exp(1.0) == doctest::Approx(2.718281828459045).epsilon(1e-15));
	CHECK(chem::exp(710.0) == std::numeric_limits<double>::infinity());
	CHECK(chem::exp(-746.0) == 0.0);
	CHECK(chem::exp(-740.0) > 0.0); // a subnormal result
	CHECK(std::isnan(chem::exp(std::numeric_limits<double>::quiet_NaN())));
}

TEST_CASE("math: log agrees with the C library within one unit in the last place (Stage 2)") {
	Rng rng(3);
	int64_t worst = 0;
	for (int i = 0; i < 400000; ++i) {
		double x;
		if (i % 3 == 0) {
			x = std::bit_cast<double>(rng.next() & 0x7fefffffffffffffull); // any positive finite double
			if (x == 0.0) {
				continue;
			}
		} else if (i % 3 == 1) {
			x = uniform(rng, 0.5, 2.0);
		} else {
			x = uniform(rng, 1e-3, 1e4);
		}
		const int64_t d = ulps(chem::log(x), std::log(x));
		worst = d > worst ? d : worst;
	}
	CHECK(worst <= 1);
	CHECK(chem::log(1.0) == 0.0);
	CHECK(chem::log(2.0) == doctest::Approx(0.6931471805599453).epsilon(1e-15));
	CHECK(chem::log(0.0) == -std::numeric_limits<double>::infinity());
	CHECK(std::isnan(chem::log(-1.0)));
	CHECK(chem::log(std::numeric_limits<double>::infinity()) == std::numeric_limits<double>::infinity());
	CHECK(chem::log(5e-324) == doctest::Approx(std::log(5e-324)).epsilon(1e-15)); // the smallest subnormal
}

TEST_CASE("math: the values are pinned, bit for bit, on every platform (Stage 2)") {
	// The replays' bit-identity (GAME_SPEC §3) rests on these being the same
	// everywhere. The bits are this implementation's (within one unit in the
	// last place of the true value, not always the nearest: exp(1) is one above).
	const auto bits = [](double v) { return std::bit_cast<uint64_t>(v); };
	CHECK(bits(chem::exp(1.0)) == 0x4005bf0a8b14576aull);
	CHECK(bits(chem::exp(-0.5)) == 0x3fe368b2fc6f960aull);
	CHECK(bits(chem::exp(700.0)) == 0x7f0d945df4f8ec8eull);
	CHECK(bits(chem::exp(-700.0)) == 0x00d14f2b0fb9307full);
	CHECK(bits(chem::exp(1e-9)) == 0x3ff000000044b830ull);
	CHECK(bits(chem::log(10.0)) == 0x40026bb1bbb55516ull);
	CHECK(bits(chem::log(353.15 / 298.15)) == 0x3fc5ab7f4ad5289bull);
	CHECK(bits(chem::log(1e-300)) == 0xc085963447f87fb5ull);
	CHECK(bits(chem::log(0.999999)) == 0xbeb0c6f82d74d230ull);
}

TEST_CASE("math: sin and cos agree with the C library within one unit in the last place, by every multiple of pi/2 too (Stage 95)") {
	Rng rng(95);
	int64_t worst_sin = 0, worst_cos = 0;
	const auto take = [&](double x) {
		const int64_t s = ulps(chem::sin(x), std::sin(x)), c = ulps(chem::cos(x), std::cos(x));
		// (where the two results differ in sign, the bits' distance says nothing: none does)
		REQUIRE((chem::sin(x) < 0) == (std::sin(x) < 0));
		REQUIRE((chem::cos(x) < 0) == (std::cos(x) < 0));
		worst_sin = s > worst_sin ? s : worst_sin;
		worst_cos = c > worst_cos ? c : worst_cos;
	};
	for (int i = 0; i < 400000; ++i) {
		take(i % 4 == 0 ? uniform(rng, -0.8, 0.8) : i % 4 == 1 ? uniform(rng, -7.0, 7.0) : i % 4 == 2 ? uniform(rng, -700.0, 700.0) : uniform(rng, -7.9e5, 7.9e5));
	}
	for (int k = -2000; k <= 2000; ++k) { // where the reduction cancels
		for (int j = -3; j <= 3; ++j) {
			double x = k * 1.5707963267948966;
			for (int i = 0; i < (j < 0 ? -j : j); ++i) {
				x = std::nextafter(x, j > 0 ? 1e300 : -1e300);
			}
			if (x != 0.0) {
				take(x);
			}
		}
	}
	CHECK(worst_sin <= 1);
	CHECK(worst_cos <= 1);
	CHECK(chem::sin(0.0) == 0.0);
	CHECK(chem::cos(0.0) == 1.0);
	CHECK(chem::sin(1.5707963267948966) == 1.0);
	CHECK(chem::cos(3.141592653589793) == -1.0);
	CHECK(chem::sin(-0.3) == -chem::sin(0.3));
	CHECK(chem::cos(-0.3) == chem::cos(0.3));
	CHECK(std::isnan(chem::sin(1e6))); // beyond what the reduction holds
	CHECK(std::isnan(chem::cos(-1e6)));
	CHECK(std::isnan(chem::sin(std::numeric_limits<double>::quiet_NaN())));
	CHECK(std::isnan(chem::cos(std::numeric_limits<double>::infinity())));
}

TEST_CASE("math: atan and atan2 agree with the C library within one unit in the last place (Stage 95)") {
	Rng rng(96);
	int64_t worst = 0, worst2 = 0;
	for (int i = 0; i < 400000; ++i) {
		const double x = std::exp(uniform(rng, -40.0, 40.0)) * (i % 2 == 0 ? 1.0 : -1.0);
		const int64_t d = ulps(chem::atan(x), std::atan(x));
		worst = d > worst ? d : worst;
		const double y = std::exp(uniform(rng, -8.0, 8.0)) * (i % 3 == 0 ? 1.0 : -1.0), x2 = std::exp(uniform(rng, -8.0, 8.0)) * (i % 5 < 2 ? 1.0 : -1.0);
		const int64_t d2 = ulps(chem::atan2(y, x2), std::atan2(y, x2));
		worst2 = d2 > worst2 ? d2 : worst2;
	}
	CHECK(worst <= 1);
	CHECK(worst2 <= 1);
	CHECK(chem::atan(0.0) == 0.0);
	CHECK(4.0 * chem::atan(1.0) == 3.141592653589793);
	CHECK(chem::atan(1e300) == 1.5707963267948966);
	CHECK(chem::atan(-1e300) == -1.5707963267948966);
	CHECK(chem::atan2(0.0, 1.0) == 0.0);
	CHECK(chem::atan2(0.0, -1.0) == 3.141592653589793);
	CHECK(chem::atan2(1.0, 0.0) == 1.5707963267948966);
	CHECK(chem::atan2(-1.0, 0.0) == -1.5707963267948966);
	CHECK(chem::atan2(1.0, -1.0) == doctest::Approx(2.356194490192345).epsilon(1e-15));
	CHECK(chem::atan2(-1.0, -1.0) == doctest::Approx(-2.356194490192345).epsilon(1e-15));
	CHECK(std::isnan(chem::atan(std::numeric_limits<double>::quiet_NaN())));
}

TEST_CASE("math: the sine's, the cosine's and the arctangent's values are pinned, bit for bit (Stage 95)") {
	const auto bits = [](double v) { return std::bit_cast<uint64_t>(v); };
	// (this implementation's: within one unit in the last place of the true value; the replays rest on them)
	CHECK(bits(chem::sin(1.0)) == 0x3feaed548f090ceeull);
	CHECK(bits(chem::cos(1.0)) == 0x3fe14a280fb5068cull);
	CHECK(bits(chem::sin(0.5)) == 0x3fdeaee8744b05f0ull);
	CHECK(bits(chem::cos(2.5)) == 0xbfe9a2f7ef858b7dull);
	CHECK(bits(chem::sin(100.0)) == 0xbfe03425b78c4db8ull);
	CHECK(bits(chem::cos(-1234.5)) == 0xbfefa8f2ceb78372ull);
	CHECK(bits(chem::atan(0.5)) == 0x3fddac670561bb4full);
	CHECK(bits(chem::atan(3.0)) == 0x3ff3fc176b7a8560ull);
	CHECK(bits(chem::atan2(1.0, -2.0)) == 0x40056c6e7397f5aeull);
}

// (Stage 257, R-CORE-3) chem::portable: the C library's functions, their meaning in every domain, chem's bits

TEST_CASE("math: the portable functions agree with the C library within a few units in the last place (Stage 257)") {
	namespace pm = chem::portable;
	Rng rng(257);
	struct Worst {
		const char *name;
		int64_t most = 0;
	};
	Worst w[10] = { { "cbrt" }, { "hypot" }, { "tan" }, { "asin" }, { "acos" }, { "log10" }, { "expm1" }, { "tanh" }, { "pow whole" }, { "pow neg whole" } };
	const auto note = [](Worst &x, double a, double b) {
		const int64_t d = ulps(a, b);
		x.most = d > x.most ? d : x.most;
	};
	double pow_most = 0.0; // (pow's error over the bound of exp(p log x): a few ulps times p ln x)
	for (int i = 0; i < 200000; ++i) {
		const double a = uniform(rng, 1e-3, 1e3), p = uniform(rng, -4.0, 4.0);
		const double bound = (3.0 + 1.5 * std::fabs(p * std::log(a))) * 0x1p-52;
		pow_most = std::max(pow_most, std::fabs(pm::pow(a, p) - std::pow(a, p)) / std::pow(a, p) / bound);
		const double c = uniform(rng, -1e6, 1e6);
		note(w[0], pm::cbrt(c), std::cbrt(c));
		const double hx = uniform(rng, -1e3, 1e3), hy = uniform(rng, -1e3, 1e3);
		note(w[1], pm::hypot(hx, hy), std::hypot(hx, hy));
		const double t = uniform(rng, -1.5, 1.5);
		note(w[2], pm::tan(t), std::tan(t));
		const double s = uniform(rng, -1.0, 1.0);
		note(w[3], pm::asin(s), std::asin(s));
		note(w[4], pm::acos(s), std::acos(s));
		const double l = std::exp(uniform(rng, -700.0, 700.0));
		note(w[5], pm::log10(l), std::log10(l));
		const double e = i % 2 == 0 ? uniform(rng, -1e-6, 1e-6) : uniform(rng, -5.0, 5.0);
		note(w[6], pm::expm1(e), std::expm1(e));
		note(w[7], pm::tanh(e), std::tanh(e));
		const double n = std::floor(uniform(rng, -9.0, 9.0));
		note(w[8], pm::pow(a, n), std::pow(a, n));
		note(w[9], pm::pow(-a, n), std::pow(-a, n));
	}
	CHECK(pow_most <= 1.0);
	for (int i = 0; i < 20000; ++i) {
		const double far = uniform(rng, 1e6, 1e9);
		// (past 8e5 rad the reduction is fmod by a double's 2 pi: its error grows with x, a few parts in 1e16 of x)
		CHECK(std::fabs(pm::sin(far) - std::sin(far)) < far * 1e-15);
		CHECK(std::fabs(pm::cos(far) - std::cos(far)) < far * 1e-15);
	}
	// (hypot: correctly rounded, the C library's within an ulp of it (Apple's often sqrt(x x + y y)); a whole power: a
	// rounding a multiply, up to 9.) The bound is ours and the C library's own together: glibc's cbrt and tanh are
	// further from the truth than Apple's (its libm-test-ulps), 3 and 4 ulps from ours on Linux's runners; Windows'
	// expm1 3 from ours (Stage 281: main's smoke on Windows).
#if defined(__APPLE__)
	const int64_t most[10] = { 1, 1, 3, 2, 2, 2, 2, 3, 8, 8 };
#elif defined(_WIN32)
	const int64_t most[10] = { 4, 1, 3, 2, 2, 2, 3, 5, 8, 8 };
#else
	const int64_t most[10] = { 4, 1, 3, 2, 2, 2, 2, 5, 8, 8 };
#endif
	for (int i = 0; i < 10; ++i) {
		INFO(std::string(w[i].name), ": ", w[i].most);
		CHECK(w[i].most <= most[i]);
	}
}

TEST_CASE("math: the portable functions mean what the C library's mean at their edges (Stage 257)") {
	namespace pm = chem::portable;
	const double inf = std::numeric_limits<double>::infinity(), nan = std::numeric_limits<double>::quiet_NaN();
	// the same meaning: NaN where it is NaN, an infinity or a zero of the same sign exactly, else within a few ulps
	// of the same sign
	const auto close = [](double a, double b) {
		if (std::isnan(a) || std::isnan(b)) {
			return std::isnan(a) && std::isnan(b);
		}
		if (std::signbit(a) != std::signbit(b)) {
			return false;
		}
		if (!std::isfinite(a) || !std::isfinite(b) || a == 0.0 || b == 0.0) {
			return a == b;
		}
		return ulps(a, b) <= 4;
	};
	const double xs[] = { -inf, -8.0, -2.0, -1.0, -0.5, -0.0, 0.0, 0.5, 1.0, 2.0, 8.0, inf, nan };
	const double ps[] = { -inf, -3.0, -2.0, -1.5, -1.0, -0.5, -0.0, 0.0, 0.5, 1.0, 1.5, 2.0, 3.0, inf, nan };
	for (const double x : xs) {
		for (const double p : ps) {
			INFO(x, " ^ ", p);
			CHECK(close(pm::pow(x, p), std::pow(x, p)));
		}
		INFO(x);
		CHECK(close(pm::cbrt(x), std::cbrt(x)));
		CHECK(close(pm::hypot(x, 0.0), std::hypot(x, 0.0)));
		CHECK(close(pm::hypot(x, nan), std::hypot(x, nan)));
		CHECK(close(pm::hypot(nan, x), std::hypot(nan, x)));
		CHECK(close(pm::tanh(x), std::tanh(x)));
		CHECK(close(pm::expm1(x), std::expm1(x)));
		CHECK(close(pm::asin(x), std::asin(x)));
		CHECK(close(pm::acos(x), std::acos(x)));
		CHECK(close(pm::sin(x), std::sin(x)));
		CHECK(close(pm::cos(x), std::cos(x)));
		CHECK(close(pm::tan(x), std::tan(x)));
		CHECK(close(pm::log10(x), std::log10(x)));
		CHECK(close(pm::exp(x), std::exp(x)));
		CHECK(close(pm::log(x), std::log(x)));
		CHECK(close(pm::atan(x), std::atan(x)));
		for (const double y : xs) {
			INFO(y);
			CHECK(close(pm::atan2(y, x), std::atan2(y, x)));
		}
	}
	for (int k = -22; k <= 22; ++k) {
		const double ten = std::pow(10.0, k); // (exact for these, as a decimal literal)
		INFO(k);
		CHECK(pm::log10(ten) == static_cast<double>(k));
	}
	CHECK(pm::cbrt(27.0) == 3.0);
	CHECK(pm::cbrt(-64.0) == -4.0);
	CHECK(pm::pow(3.0, 2.0) == 9.0);
	CHECK(pm::pow(-2.0, 3.0) == -8.0);
	CHECK(pm::pow(2.0, -2.0) == 0.25);
}

TEST_CASE("math: the portable functions' values are pinned, bit for bit (Stage 257)") {
	namespace pm = chem::portable;
	const auto bits = [](double v) { return std::bit_cast<uint64_t>(v); };
	// (this implementation's, the same on every platform: the lab's replays rest on them; CI's Linux runners hold them)
	CHECK(bits(pm::pow(1.2345e6, 0.25)) == 0x4040aa9ba5cf06e5ull);
	CHECK(bits(pm::pow(0.711, 9.0 / 16.0)) == 0x3fea69ddd4d0bb62ull);
	CHECK(bits(pm::pow(-1.7, 3.0)) == 0xc013a6e978d4fdf3ull);
	CHECK(bits(pm::cbrt(0.123)) == 0x3fdfd413004467b1ull);
	CHECK(bits(pm::hypot(3.1, 4.7)) == 0x40168566e3aa6849ull);
	CHECK(bits(pm::tan(0.7)) == 0x3feaf406c2fc78adull);
	CHECK(bits(pm::asin(0.3)) == 0x3fd380159e14f6ffull);
	CHECK(bits(pm::acos(-0.8)) == 0x4003fc176b7a8560ull);
	CHECK(bits(pm::log10(7.25e-5)) == 0xc0108f038db91645ull);
	CHECK(bits(pm::expm1(1e-7)) == 0x3e7ad7f2b1414adbull);
	CHECK(bits(pm::tanh(0.4)) == 0x3fd8511573c242d6ull);
	CHECK(bits(pm::sin(1.0e7)) == 0x3fdaea414a28fc0bull);
}
