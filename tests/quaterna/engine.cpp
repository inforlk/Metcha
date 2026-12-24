#include "../../src/quaterna/Engine.hpp"
#include <cstdio>
#include <cstdlib>
#include <random>
using namespace quaterna;
#define CHECK(c) do { if (!(c)) { std::printf("FALLO %s:%d %s\n", __FILE__, __LINE__, #c); std::exit(1); } } while (0)
static bool near(double a, double b, double e = 1e-4) { return std::fabs(a - b) < e; }
static bool valid(const Shape& s) {
	if (s.p.size() < 2 || (int) s.p.size() > MAX_POINTS || s.p.front().x != 0 || s.p.back().x != 1) return false;
	for (size_t i = 0; i < s.p.size(); i++) {
		if (!(s.p[i].y >= 0 && s.p[i].y <= 1)) return false;
		if (i && s.p[i].x < s.p[i - 1].x) return false;
	}
	return true;
}
int main() {
	// Presets: válidos, dentro de rango y con la forma prometida.
	auto preset = [](const char* n) { for (auto& f : factoryShapes()) if (std::string(f.name) == n) return f.shape; std::abort(); };
	for (auto& f : factoryShapes()) {
		CHECK(valid(f.shape));
		for (int i = 0; i <= 1000; i++) { float v = f.shape.eval(i / 1000.f); CHECK(v >= -1e-5 && v <= 1 + 1e-5); }
	}
	for (int i = 0; i <= 100; i++) {
		double x = i / 100.;
		CHECK(near(preset("Sine").eval(x), .5 - .5 * std::cos(2 * M_PI * x), 1e-5));
		CHECK(near(preset("Parabola").eval(x), 4 * x * (1 - x), 1e-5));
		Shape s = preset("Double pluck");
		Shape h = s; h.flipHorizontal();
		CHECK(valid(h));
		if (i % 25 && i != 0) CHECK(near(h.eval(1 - x), s.eval(x), 1e-3));
		h.flipHorizontal(); h.flipVertical();
		CHECK(near(h.eval(x), 1 - s.eval(x), 1e-4));
	}
	// Pintar escalones no altera el resto de la curva.
	std::mt19937 rng(1);
	for (int k = 0; k < 4000; k++) {
		auto& all = factoryShapes();
		Shape s = all[rng() % all.size()].shape, before;
		int grid = 1 + rng() % 32;
		for (int j = 0; j < 8; j++) {
			before = s;
			int c = rng() % grid; float y = (rng() % 101) / 100.f;
			float a = float(c) / grid, b = float(c + 1) / grid;
			CHECK(s.paintStep(a, b, y));
			CHECK(valid(s));
			CHECK(near(s.eval((a + b) / 2), y));
			for (int i = 0; i < 40; i++) {
				float x = (i + .37f) / 40;
				if (x < a - 1e-3 || x > b + 1e-3) CHECK(near(s.eval(x), before.eval(x), .04));
			}
		}
	}
	// Ediciones al azar: nunca dejan una curva inválida.
	Shape s;
	for (int k = 0; k < 200000; k++) {
		auto r = [&] { return (int(rng() % 1400) - 200) / 1000.f; };
		switch (rng() % 6) {
		case 0: s.insert(clampf(r(), 0, 1), r()); break;
		case 1: s.erase(int(rng() % 170) - 3); break;
		case 2: case 3: s.move(int(rng() % 170) - 3, r(), r()); break;
		case 4: { float a = clampf(r(), 0, .9f); s.paintStep(a, a + .1f, r()); break; }
		case 5: if (rng() % 50 == 0) s.duplicate(); if (rng() % 9 == 0) s.flipHorizontal(); break;
		}
		CHECK(valid(s));
		CHECK(std::isfinite(s.eval(clampf(r(), 0, 1))));
	}
	Shape bad(std::vector<Point>{Point(NAN, 2), Point(.3f, INFINITY), Point(-4, .5f, 7, 99)});
	CHECK(valid(bad));

	const double sr = 48000;
	auto make = [](Lfo& l, const Shape& sh) { l.shape.set(sh); };
	// Libre: 2 Hz da 2 ciclos por segundo.
	{ Lfo l; make(l, preset("Saw up")); BeatClock ck; Lfo::Controls c; c.increment = 2 / sr; int ends = 0; bool e;
	  for (int i = 0; i < 480000 + 10; i++) { l.step(c, ck, 1, false, false, e); ends += e; } CHECK(ends == 20); }
	// Una pasada: acaba, se queda en el valor final y vuelve a empezar con otro disparo.
	{ Lfo l; make(l, preset("Saw up")); BeatClock ck; Lfo::Controls c; c.increment = 10 / sr; c.mode = ONE_SHOT; int ends = 0; bool e; float v = 0;
	  l.step(c, ck, 1, true, false, e);
	  for (int i = 0; i < 48000; i++) { v = l.step(c, ck, 1, false, false, e); ends += e; }
	  CHECK(ends == 1 && v == 1); v = l.step(c, ck, 1, true, false, e); CHECK(v == 0);
	  for (int i = 0; i < 2400; i++) v = l.step(c, ck, 1, false, false, e);
	  CHECK(near(v, .5, 1e-3)); }
	// Sync: exacto con el reloj durante mucho tiempo, también con tresillos y cambios de tempo.
	for (int div = 0; div < DIVISION_COUNT; div++) for (int mode = 0; mode < 2; mode++) for (int ppqn : {1, 4, 24}) {
		Lfo l; make(l, preset("Saw up")); BeatClock ck; Lfo::Controls c; c.sync = true; c.mode = mode; c.cycleBeats = DIVISIONS[div].beats;
		int ends = 0; bool e; double t = 0; long pulses = 0; double limit = 96 * ppqn;
		for (long i = 0; pulses < limit; i++) {
			bool pulse = i == 0 || t >= 1;
			if (i) { if (pulse) { t -= 1; pulses++; } }
			double bpm = pulses < 48 * ppqn ? 120 : 173;
			ck.step(1 / sr, true, pulse, ppqn, 120, i == 0);
			l.step(c, ck, ppqn, false, i == 0, e); ends += e;
			t += bpm / 60 * ppqn / sr;
		}
		int want = int(std::lround(96 / DIVISIONS[div].beats));
		// Un acelerón brusco puede saltarse, como mucho, los ciclos que quedaban hasta el pulso.
		int jump = int(std::ceil(.31 / ppqn / DIVISIONS[div].beats)), miss = want - ends;
		if (miss < 0 || miss > jump + (mode == TRIG ? 1 : 0)) { std::printf("div %s modo %d ppqn %d: %d de %d\n", DIVISIONS[div].name, mode, ppqn, ends, want); return 1; }
	}
	// Reloj interno a 120 BPM y reloj parado.
	{ BeatClock ck; for (int i = 0; i < 48000; i++) ck.step(1 / sr, false, false, 1, 120, false); CHECK(near(ck.beats(1), 2, 1e-3)); }
	{ BeatClock ck; for (int i = 0; i < 48000 * 5; i++) ck.step(1 / sr, true, i % 24000 == 0 && i < 72000, 1, 120, i == 0); CHECK(near(ck.beats(1), 3, 1e-3)); }
	// First external clock edge must not measure time since insertion.
	{ BeatClock ck; for (int i = 0; i < 48000; i++) ck.step(1 / sr, true, false, 1, 120, false);
	  ck.step(1 / sr, true, true, 1, 120, false); CHECK(!ck.measured);
	  for (int i = 0; i < 23999; i++) ck.step(1 / sr, true, false, 1, 120, false);
	  ck.step(1 / sr, true, true, 1, 120, false); CHECK(ck.measured && near(ck.period, .5)); }
	// Changing PPQN alone preserves beat position.
	{ BeatClock ck; for (int i = 0; i < 12345; i++) ck.step(1 / sr, false, false, 1, 120, false);
	  double before = ck.beats(1); ck.step(1 / sr, false, false, 24, 120, false);
	  CHECK(near(ck.beats(24), before + 2 / sr, 1e-8)); }
	// FREE trigger restarts RISE only, without losing a phase sample.
	{ Lfo l; make(l, preset("Saw up")); BeatClock ck; Lfo::Controls c; c.increment = .01; bool e;
	  l.step(c, ck, 1, false, false, e); double before = l.phase;
	  l.step(c, ck, 1, true, false, e); CHECK(near(l.phase, before + .01, 1e-8)); }
	// Precomputed segment width matches the reference evaluator, also at vertical jumps.
	for (const auto& f : factoryShapes()) {
	  Lfo l; make(l, f.shape);
	  for (int i = 0; i <= 1000; i++) { float x = i / 1000.f; CHECK(near(l.read(x), f.shape.eval(x), 2e-5)); }
	}
	// RISE y SMOOTH.
	{ Lfo l; make(l, steps({1})); BeatClock ck; Lfo::Controls c; c.riseStep = 1 / sr; c.mode = TRIG; bool e; l.step(c, ck, 1, true, false, e);
	  for (int i = 0; i < 24000; i++) l.step(c, ck, 1, false, false, e);
	  CHECK(near(l.risen, .5, 1e-3)); }
	{ Lfo l; make(l, preset("Square")); BeatClock ck; Lfo::Controls c; c.increment = 4 / sr; c.smooth = .002f; bool e; float last = 1, jump = 0;
	  for (int i = 0; i < 48000; i++) { float v = l.step(c, ck, 1, false, false, e); jump = std::max(jump, std::fabs(v - last)); last = v; CHECK(v >= 0 && v <= 1); }
	  CHECK(jump < .01); }
	// Buzón: la última curva llega.
	{ Lfo l; make(l, Shape()); CHECK(l.mailbox.post(preset("Square"))); CHECK(l.mailbox.post(preset("Saw down"))); BeatClock ck; Lfo::Controls c; bool e; CHECK(l.step(c, ck, 1, false, false, e) == 1); CHECK(l.shape.n == 2); }
	std::puts("Pruebas del motor: OK");
}
