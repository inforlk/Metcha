// Curva dibujable: puntos unidos por tramos con tensión. Sin dependencias de Rack.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace quaterna {

enum Segment { CURVE, SMOOTH, PARABOLA, SEGMENT_TYPES };
static const int MAX_POINTS = 160;

inline float clampf(float v, float lo, float hi) {
	return v < lo ? lo : v > hi ? hi : v;
}

// Un punto y el tramo que sale de él. `mid` es la altura relativa del tramo en su mitad.
struct Point {
	float x, y, mid;
	int type;
	Point(float x = 0, float y = 0, float mid = .5f, int type = CURVE) : x(x), y(y), mid(mid), type(type) {}
	bool operator==(const Point& o) const {
		return x == o.x && y == o.y && mid == o.mid && type == o.type;
	}
};

inline float clampMid(float mid, int type) {
	return type == PARABOLA ? clampf(mid, .25f, .75f) : clampf(mid, .01f, .99f);
}

// Media onda de coseno, 0..1 (serie de Taylor, error < 4e-6: evita std::cos por muestra).
inline float cosineStep(float t) {
	float a = (t - .5f) * 3.14159265f, b = a * a;
	return .5f + .5f * a * (1.f + b * (-1.f/6 + b * (1.f/120 + b * (-1.f/5040 + b * (1.f/362880)))));
}

// Recorrido 0..1 dentro de un tramo; en t = 0,5 vale `mid` (en SMOOTH, su versión suavizada).
inline float segmentCurve(float t, float mid, int type) {
	if (type == PARABOLA) {
		float a = 4 * mid - 1;
		return t * (a + (1 - a) * t);
	}
	float u = t;
	if (mid != .5f) u = t * mid / (t * mid + (1 - t) * (1 - mid));
	return type == SMOOTH ? cosineStep(u) : u;
}
inline float segmentValue(const Point& a, const Point& b, float x) {
	float w = b.x - a.x;
	if (w <= 0) return b.y;
	return a.y + (b.y - a.y) * segmentCurve(clampf((x - a.x) / w, 0, 1), a.mid, a.type);
}

struct Shape {
	std::vector<Point> p;

	Shape() : p{Point(0, 0), Point(1, 0)} {}
	Shape(std::vector<Point> points) : p(std::move(points)) { sanitize(); }
	bool operator==(const Shape& o) const { return p == o.p; }

	// Deja la curva en un estado válido, venga de donde venga (patch, portapapeles...).
	void sanitize() {
		for (auto& q : p) {
			if (!std::isfinite(q.x) || !std::isfinite(q.y) || !std::isfinite(q.mid)) q = Point(1, 0);
			q.type = q.type < 0 || q.type >= SEGMENT_TYPES ? int(CURVE) : q.type;
			q.x = clampf(q.x, 0, 1);
			q.y = clampf(q.y, 0, 1);
			q.mid = clampMid(q.mid, q.type);
		}
		std::stable_sort(p.begin(), p.end(), [](const Point& a, const Point& b) { return a.x < b.x; });
		if ((int) p.size() > MAX_POINTS) p.resize(MAX_POINTS);
		if (p.empty()) p.push_back(Point(0, 0));
		if (p.size() == 1) p.push_back(Point(1, p[0].y));
		p.front().x = 0;
		p.back().x = 1;
	}

	// Índice del tramo que contiene x (en un salto vertical, el de la derecha).
	int segmentAt(float x) const {
		int i = 0;
		while (i < (int) p.size() - 2 && x >= p[i + 1].x) i++;
		return i;
	}
	float eval(float x) const {
		int i = segmentAt(x);
		return segmentValue(p[i], p[i + 1], x);
	}

	// Añade un punto y devuelve su índice, o -1 si no caben más.
	int insert(float x, float y) {
		if ((int) p.size() >= MAX_POINTS) return -1;
		int i = segmentAt(x);
		p.insert(p.begin() + i + 1, Point(clampf(x, 0, 1), clampf(y, 0, 1), .5f, p[i].type));
		p[i].mid = .5f;
		return i + 1;
	}
	bool erase(int i) {
		if (i <= 0 || i >= (int) p.size() - 1) return false;
		p.erase(p.begin() + i);
		return true;
	}
	// Mueve un punto sin cruzar a sus vecinos; los extremos solo suben y bajan.
	void move(int i, float x, float y) {
		if (i < 0 || i >= (int) p.size()) return;
		if (i > 0 && i < (int) p.size() - 1) p[i].x = clampf(x, p[i - 1].x, p[i + 1].x);
		p[i].y = clampf(y, 0, 1);
	}

	// Añade a `out` el trozo [a, b] de un tramo (sin su punto final) y devuelve la altura en b.
	// La curva y la parábola recortadas son de su mismo tipo; la S se reparte en cuatro curvas.
	static float cut(const Point& from, const Point& to, float a, float b, std::vector<Point>& out) {
		int type = from.type == PARABOLA ? int(PARABOLA) : int(CURVE);
		int pieces = from.type == SMOOTH ? 4 : 1;
		float yb = 0;
		for (int i = 0; i < pieces; i++) {
			float x0 = a + (b - a) * i / pieces, x1 = a + (b - a) * (i + 1) / pieces;
			float ya = segmentValue(from, to, x0), ym = segmentValue(from, to, (x0 + x1) / 2);
			yb = segmentValue(from, to, x1);
			float mid = std::fabs(yb - ya) < 1e-6f ? .5f : (ym - ya) / (yb - ya);
			out.push_back(Point(x0, ya, clampMid(mid, type), type));
		}
		return yb;
	}
	// Pinta un escalón plano de altura y entre x0 y x1, respetando el resto de la curva.
	bool paintStep(float x0, float x1, float y) {
		const float eps = 1e-5f;
		y = clampf(y, 0, 1);
		if (x1 - x0 < eps) return false;
		std::vector<Point> out;
		if (x0 > eps) {
			size_t i = 0;
			while (p[i].x < x0 - eps) out.push_back(p[i++]);
			float left;
			if (p[i].x > x0 + eps) {
				out.pop_back();
				left = cut(p[i - 1], p[i], p[i - 1].x, x0, out);
			}
			else left = p[i].y;
			if (std::fabs(left - y) > eps) out.push_back(Point(x0, left));
		}
		out.push_back(Point(std::max(0.f, x0), y));
		if (x1 < 1 - eps) {
			int i = (int) p.size() - 1;
			while (p[i].x > x1 + eps) i--;
			std::vector<Point> right;
			if (p[i].x < x1 - eps) cut(p[i], p[i + 1], x1, p[i + 1].x, right);
			else right.push_back(p[i]);
			right[0].x = x1;
			if (std::fabs(right[0].y - y) > eps) out.push_back(Point(x1, y));
			out.insert(out.end(), right.begin(), right.end());
			out.insert(out.end(), p.begin() + i + 1, p.end());
		}
		else out.push_back(Point(1, y));
		// Un punto en medio de dos tramos planos iguales sobra.
		for (size_t i = 1; i + 1 < out.size();) {
			if (std::fabs(out[i - 1].y - out[i].y) < eps && std::fabs(out[i + 1].y - out[i].y) < eps) out.erase(out.begin() + i);
			else i++;
		}
		if ((int) out.size() > MAX_POINTS) return false;
		p.swap(out);
		sanitize();
		return true;
	}

	void flipVertical() {
		for (auto& q : p) q.y = 1 - q.y;
	}
	void flipHorizontal() {
		std::vector<Point> r(p.size());
		for (size_t i = 0; i < p.size(); i++) {
			const Point& q = p[p.size() - 1 - i];
			r[i] = Point(1 - q.x, q.y);
			if (i + 1 < p.size()) {
				const Point& seg = p[p.size() - 2 - i];
				r[i].mid = clampMid(1 - seg.mid, seg.type);
				r[i].type = seg.type;
			}
		}
		p.swap(r);
		p.front().x = 0;
		p.back().x = 1;
	}
	// Repite la curva dos veces en el mismo ciclo.
	bool duplicate() {
		if ((int) p.size() * 2 > MAX_POINTS) return false;
		std::vector<Point> r;
		for (int k = 0; k < 2; k++) for (const auto& q : p) r.push_back(Point((q.x + k) / 2, q.y, q.mid, q.type));
		size_t join = p.size();
		if (r[join - 1].y == r[join].y) r.erase(r.begin() + join - 1);
		p.swap(r);
		return true;
	}
};

// ---------------------------------------------------------------- presets de fábrica
inline Shape steps(const std::vector<float>& v) {
	std::vector<Point> p;
	int n = v.size();
	for (int i = 0; i < n; i++) {
		if (i == 0 || v[i] != v[i - 1]) {
			if (i) p.push_back(Point(float(i) / n, v[i - 1]));
			p.push_back(Point(float(i) / n, v[i]));
		}
	}
	p.push_back(Point(1, v[n - 1]));
	return Shape(p);
}

struct ShapePreset {
	const char* category;
	const char* name;
	Shape shape;
};
inline const std::vector<ShapePreset>& factoryShapes() {
	typedef Point P;
	static const char *W = "Waves", *C = "Parabolas & curves", *R = "Rhythm", *S = "Steps";
	static const std::vector<ShapePreset> list = {
		{W, "Sine", Shape({P(0, 0, .5f, SMOOTH), P(.5f, 1, .5f, SMOOTH), P(1, 0)})},
		{W, "Triangle", Shape({P(0, 0), P(.5f, 1), P(1, 0)})},
		{W, "Saw up", Shape({P(0, 0), P(1, 1)})},
		{W, "Saw down", Shape({P(0, 1), P(1, 0)})},
		{W, "Square", Shape({P(0, 1), P(.5f, 1), P(.5f, 0), P(1, 0)})},
		{W, "Pulse 25%", Shape({P(0, 1), P(.25f, 1), P(.25f, 0), P(1, 0)})},
		{W, "Trapezoid", Shape({P(0, 0), P(.2f, 1), P(.5f, 1), P(.7f, 0), P(1, 0)})},
		{C, "Parabola", Shape({P(0, 0, .75f, PARABOLA), P(.5f, 1, .25f, PARABOLA), P(1, 0)})},
		{C, "Parabola inverted", Shape({P(0, 1, .75f, PARABOLA), P(.5f, 0, .25f, PARABOLA), P(1, 1)})},
		{C, "Double parabola", Shape({P(0, 0, .75f, PARABOLA), P(.25f, 1, .25f, PARABOLA), P(.5f, 0, .75f, PARABOLA), P(.75f, 1, .25f, PARABOLA), P(1, 0)})},
		{C, "Bounce", Shape({P(0, 1, .25f, PARABOLA), P(.3f, 0, .75f, PARABOLA), P(.49f, .55f, .25f, PARABOLA), P(.68f, 0, .75f, PARABOLA), P(.78f, .22f, .25f, PARABOLA), P(.88f, 0, .75f, PARABOLA), P(.94f, .07f, .25f, PARABOLA), P(1, 0)})},
		{C, "Exponential up", Shape({P(0, 0, .12f), P(1, 1)})},
		{C, "Exponential down", Shape({P(0, 1, .88f), P(1, 0)})},
		{C, "Logarithmic up", Shape({P(0, 0, .88f), P(1, 1)})},
		{C, "Logarithmic down", Shape({P(0, 1, .12f), P(1, 0)})},
		{C, "S-curve up", Shape({P(0, 0, .5f, SMOOTH), P(1, 1)})},
		{C, "S-curve down", Shape({P(0, 1, .5f, SMOOTH), P(1, 0)})},
		{C, "Shark fin", Shape({P(0, 0, .85f), P(.5f, 1, .85f), P(1, 0)})},
		{R, "Sidechain", Shape({P(0, 0), P(.08f, 0, .3f, SMOOTH), P(.6f, 1), P(1, 1)})},
		{R, "Pluck", Shape({P(0, 0), P(.02f, 1, .9f), P(1, 0)})},
		{R, "Double pluck", Shape({P(0, 0, .88f), P(.125f, 1, .8f), P(.5f, .18f), P(.5f, .72f, .78f), P(.75f, .1f), P(.75f, .45f, .75f), P(1, 0)})},
		{R, "ADSR", Shape({P(0, 0, .9f), P(.06f, 1), P(.22f, 1, .82f), P(.55f, .42f), P(.78f, .42f, .8f), P(1, 0)})},
		{R, "Trance gate", steps({1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1})},
		{R, "Gate 3-3-2", steps({1, 1, 0, 1, 1, 0, 1, 0})},
		{R, "Swell and cut", Shape({P(0, 0, .2f), P(.75f, 1), P(.75f, 0), P(1, 0)})},
		{S, "Stairs up 4", steps({0, 1/3.f, 2/3.f, 1})},
		{S, "Stairs down 4", steps({1, 2/3.f, 1/3.f, 0})},
		{S, "Stairs up 8", steps({0, 1/7.f, 2/7.f, 3/7.f, 4/7.f, 5/7.f, 6/7.f, 1})},
		{S, "Stairs down 8", steps({1, 6/7.f, 5/7.f, 4/7.f, 3/7.f, 2/7.f, 1/7.f, 0})},
		{S, "Up and down", steps({0, .25f, .5f, .75f, 1, .75f, .5f, .25f})},
		{S, "Zigzag 8", steps({1, .35f, .75f, .1f, .9f, .5f, .65f, .2f})},
		{"Motion", "Slow bloom", Shape({P(0,0,.2f), P(.7f,1,.75f), P(1,0)})},
		{"Motion", "Twin peaks", Shape({P(0,0), P(.2f,1), P(.5f,.2f), P(.72f,.8f), P(1,0)})},
		{"Motion", "Ripple", steps({.1f,.4f,.9f,.5f,.2f,.7f,1,.3f})},
		{"Motion", "Soft orbit", Shape({P(0,.5f,.5f,SMOOTH), P(.25f,1,.5f,SMOOTH), P(.75f,0,.5f,SMOOTH), P(1,.5f)})},

	};
	return list;
}
inline Shape defaultShape(int lfo) {
	static const char* names[] = {"Sine", "Double pluck", "Zigzag 8", "ADSR"};
	for (const auto& s : factoryShapes()) if (std::string(s.name) == names[lfo & 3]) return s.shape;
	return Shape();
}

} // namespace quaterna
