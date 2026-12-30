// Potencias y tangente para los coeficientes. Las de MinGW (Windows) son varias veces más lentas.
// Se calculan en double: al redondear a float dan el mismo valor que las de la biblioteca estándar.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>

namespace plexa {

inline double exp2Double(double x) {
	x = x < -1000 ? -1000 : x > 1000 ? 1000 : x;
	double whole = std::floor(x + .5), f = (x - whole) * 0.6931471805599453;
	double y = 1 + f * (1 + f * (1 / 2. + f * (1 / 6. + f * (1 / 24. + f * (1 / 120. + f * (1 / 720. + f * (1 / 5040. + f * (1 / 40320. + f * (1 / 362880.)))))))));
	int64_t bits = int64_t(int(whole) + 1023) << 52;
	double scale;
	std::memcpy(&scale, &bits, 8);
	return y * scale;
}
inline float fastExp2(float x) { return float(exp2Double(x)); }
inline float fastExp(float x) { return float(exp2Double(x * 1.4426950408889634)); }
inline float fastPow10(float x) { return float(exp2Double(x * 3.321928094887362)); }
// Para 0 <= x < pi/2: seno y coseno por serie.
inline float fastTan(float v) {
	double x = v, q = x * x;
	double s = x * (1 - q / 6 * (1 - q / 20 * (1 - q / 42 * (1 - q / 72 * (1 - q / 110 * (1 - q / 156 * (1 - q / 210)))))));
	double c = 1 - q / 2 * (1 - q / 12 * (1 - q / 30 * (1 - q / 56 * (1 - q / 90 * (1 - q / 132 * (1 - q / 182))))));
	return float(s / c);
}

} // namespace plexa
