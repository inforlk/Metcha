#include "../../src/plexa/Engine.hpp"
#include <cstdio>
#include <functional>
#include <vector>
using namespace plexa;
#define CHECK(c) do { if (!(c)) { std::printf("FALLO linea %d: %s\n", __LINE__, #c); std::exit(1); } } while (0)
static bool near(double a, double b, double e) { return std::fabs(a - b) <= e; }
static uint32_t rs = 1;
static float rnd() { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (rs >> 8) / 16777216.f; }
static const float SR = 48000;

// Un efecto suelto con mandos fijos.
struct Solo {
	Fx fx; float p[3]; float beat = .5f; bool freeTime = false; int k = 0;
	Solo(int type, float a, float b, float c, float sr = SR) { p[0] = a; p[1] = b; p[2] = c; fx.setSampleRate(sr); fx.setType(type); }
	f4 step(f4 x) { if (k++ % BLOCK == 0) fx.control(p, beat, freeTime, BLOCK); return fx.process(x); }
	f4 step(float x) { return step(all(x)); }
};
static double tone(const std::vector<float>& v, double hz, double sr = SR) { // amplitud de una frecuencia (ventana Hann)
	double a = 0, b = 0, n = v.size();
	for (size_t i = 0; i < v.size(); i++) { double w = 1 - std::cos(2 * M_PI * i / n), t = 2 * M_PI * hz * i / sr; a += v[i] * w * std::cos(t); b += v[i] * w * std::sin(t); }
	return 2 * std::sqrt(a * a + b * b) / n;
}
static double rms(const std::vector<float>& v) { double s = 0; for (float x : v) s += x * x; return std::sqrt(s / v.size()); }
static double db(double x) { return 20 * std::log10(std::max(x, 1e-12)); }
static float saw(int i, float hz) { double t = i * hz / SR; return 2 * (t - std::floor(t)) - 1; }

int main() {
	// --- piezas
	for (int i = -30; i <= 30; i++) CHECK(near(nearest(all(i + .3f))[0], i, 1e-6));
	for (int steep = 0; steep < 2; steep++) { // rechazo de las medias bandas: subir y mirar la imagen
		f4 z[12] = {}, o[2]; std::vector<float> v; double hz = steep ? 18000 : 6000;
		for (int i = 0; i < 24000; i++) { Fx::upsample(all(std::sin(2 * M_PI * hz * i / SR)), z, o, steep); v.push_back(o[0][0]); v.push_back(o[1][0]); }
		std::vector<float> t(v.begin() + 8000, v.end());
		std::printf("media banda %d: señal %.2f dB, imagen %.1f dB\n", steep, db(tone(t, hz, 96000)), db(tone(t, 48000 - hz, 96000)));
		CHECK(near(db(tone(t, hz, 96000)), 0, .1)); CHECK(db(tone(t, 48000 - hz, 96000)) < (steep ? -60 : -45));
	}
	{ // saturación suave en reposo: transparente y sin retardo audible
		Solo d(DRIVE, 0, .5f, 0); std::vector<float> v; for (int i = 0; i < 48000; i++) { float y = d.step(float(.1 * std::sin(2 * M_PI * 440 * i / SR)))[0]; if (i > 9600) v.push_back(y); }
		std::printf("DRIVE a cero: %.2f dB\n", db(tone(v, 440) / .1)); CHECK(near(db(tone(v, 440) / .1), -1.4, .5)); }
	for (int m : {0, 1, 3, 5}) { // aliasing de un seno de 5 kHz con mucha ganancia
		Solo d(DRIVE, .6f, .5f, m / 5.f); std::vector<float> v; for (int i = 0; i < 48000; i++) { float y = d.step(float(.7 * std::sin(2 * M_PI * 5010 * i / SR)))[0]; if (i >= 24000) v.push_back(y); }
		double worst = 0; for (int h = 11; h < 60; h += 2) { double f = std::fmod(5010. * h, 48000); if (f > 24000) f = 48000 - f; if (f < 16000) worst = std::max(worst, tone(v, f)); }
		std::printf("aliasing %s: %.0f dB\n", DRIVE_MODELS[m], db(worst / tone(v, 5010))); CHECK(db(worst / tone(v, 5010)) < -30); }

	// --- cada efecto hace lo que dice
	{ Solo f(FILTER, std::log2(1000 / 20.f) / 9.97f, 0, 0); std::vector<float> a, b;
	  for (int i = 0; i < 48000; i++) { float y = f.step(f4{float(std::sin(2 * M_PI * 100 * i / SR)), float(std::sin(2 * M_PI * 8000 * i / SR)), 0, 0})[0], z = f.fx.s[0][2]; (void) z; a.push_back(y); }
	  Solo g(FILTER, std::log2(1000 / 20.f) / 9.97f, 0, 0); for (int i = 0; i < 48000; i++) b.push_back(g.step(float(std::sin(2 * M_PI * 8000 * i / SR)))[0]);
	  std::printf("LP24 1 kHz: 100 Hz %.1f dB, 8 kHz %.1f dB\n", db(tone(a, 100)), db(tone(b, 8000))); CHECK(near(db(tone(a, 100)), 0, .6)); CHECK(db(tone(b, 8000)) < -65); }
	for (int st : {-24, -12, -5, 7, 12, 24}) {
		Solo p(PITCH, (st + 24) / 48.f, .6f, 0); std::vector<float> v; for (int i = 0; i < 96000; i++) { float y = p.step(float(std::sin(2 * M_PI * 440 * i / SR)))[0]; if (i > 48000) v.push_back(y); }
		double best = 0, at = 0, want = 440 * std::pow(2, st / 12.); for (double f = want * .9; f < want * 1.1; f += 1) { double a = tone(v, f); if (a > best) { best = a; at = f; } }
		CHECK(near(at / want, 1, .035)); }
	{ Solo c(COMB, std::log2(220 / 32.703f) / 6, .95f, 0); std::vector<float> v; for (int i = 0; i < 48000; i++) { float y = c.step(i < 200 ? rnd() - .5f : 0.f)[0]; if (i > 1000 && i < 30000) v.push_back(y); }
	  double best = 0, at = 0; for (double f = 200; f < 240; f += .25) { double a = tone(v, f); if (a > best) { best = a; at = f; } } std::printf("COMB 220 Hz: %.2f\n", at); CHECK(near(at, 220, 1.5)); }
	{ Solo d(DELAY, 6 / 11.f, .5f, .5f); int first = -1; float peak = 0; int peakAt = 0; for (int i = 0; i < 30000; i++) { float y = d.step(i == 10 ? 1.f : 0.f)[0]; if (first < 0 && std::fabs(y) > .1f) first = i; if (i < 14000 && std::fabs(y) > peak) { peak = std::fabs(y); peakAt = i; } }
	  CHECK(near(peakAt - 10, 12000, 2)); } // 1/8 a 120 BPM = 250 ms
	{ Solo s(STUTTER, 3 / 11.f, .5f, 0); std::vector<float> in, out; for (int i = 0; i < 24000; i++) { in.push_back(rnd() - .5f); out.push_back(s.step(in.back())[0]); }
	  for (int i = 200; i < 5800; i += 7) { CHECK(near(out[i], in[i], 1e-6)); CHECK(near(out[i + 6000], in[i], 1e-3)); CHECK(near(out[i + 12000], in[i], 1e-3)); } } // 1/16 = 6000 muestras
	{ Solo r(REVERB, .5f, .45f, 0); double e1 = 0, e2 = 0, corr = 0, l2 = 0, r2 = 0; for (int i = 0; i < 96000; i++) { f4 y = r.step(i < 4800 ? rnd() - .5f : 0.f); if (i > 9600 && i < 14400) e1 += y[0] * y[0]; if (i > 48000 && i < 52800) e2 += y[0] * y[0]; if (i > 9600) { corr += y[0] * y[1]; l2 += y[0] * y[0]; r2 += y[1] * y[1]; } }
	  double t60 = 60 / (10 * std::log10(e1 / e2)) * .8; std::printf("REVERB: T60 %.2f s (pedido %.2f), correlación %.2f\n", t60, decaySeconds(.45f), corr / std::sqrt(l2 * r2));
	  CHECK(near(t60 / decaySeconds(.45f), 1, .25)); CHECK(std::fabs(corr / std::sqrt(l2 * r2)) < .4); }

	// --- nivel de cada efecto con sus ajustes de fábrica, sobre una sierra a ±5 V
	for (int t = 0; t < EXT; t++) { Solo f(t, FX[t].preset[0], FX[t].preset[1], FX[t].preset[2]); std::vector<float> a, b; for (int i = 0; i < 96000; i++) { float x = saw(i, 110); float y = f.step(x)[0]; if (i > 24000) { a.push_back(x); b.push_back(y); } }
		std::printf("nivel %-8s %+5.1f dB\n", FX[t].name, db(rms(b) / rms(a))); CHECK(db(rms(b) / rms(a)) < 5 && db(rms(b) / rms(a)) > -14); }

	// --- nada explota: ruido fuerte, mandos al azar y saltos, a varias frecuencias de muestreo
	for (float sr : {44100.f, 96000.f, 192000.f}) for (int t = 0; t < EXT; t++) { Solo f(t, .5f, .5f, .5f, sr); float top = 0;
		for (int i = 0; i < 150000; i++) { if (i % 997 == 0) for (auto& x : f.p) x = rnd() < .3f ? float(rnd() < .5f) : rnd(); if (i % 5003 == 0) { f.beat = .1f + rnd() * 3; f.freeTime = rnd() < .5f; }
			f4 y = f.step(f4{rnd() * 4 - 2, rnd() * 4 - 2, float(i & 64 ? 2 : -2), 0}); for (int k = 0; k < 4; k++) { CHECK(std::isfinite(y[k])); top = std::max(top, std::fabs(y[k])); } }
		if (top > 30) { std::printf("%s a %.0f: pico %.1f\n", FX[t].name, sr, top); CHECK(false); } }

	// --- motor completo
	auto run = [](Engine& e, int n, std::function<float(int)> in, std::function<void(int, float, float)> out) { for (int i = 0; i < n; i++) { float l, r, x = in(i); e.process(x, x, all(0), false, false, &l, &r); out(i, l, r); } };
	auto setup = [](Engine& e, float sr = SR) { e.setSampleRate(sr); for (int i = 0; i < SLOTS; i++) { auto& s = e.slot[i]; s.set.on = false; s.set.fx = i; s.fx.setType(i); for (int k = 0; k < 3; k++) s.set.p[k] = FX[i].preset[k]; s.shape.set(defaultShape(i)); } };
	{ Engine e; setup(e); run(e, 9600, [](int i) { return saw(i, 100); }, [](int i, float l, float r) { CHECK(near(l, saw(i, 100), 1e-6) && l == r); }); } // todo apagado: señal intacta
	{ // caminos: un AMP a cero en A solo calla A; con cruce, B pasa por él
		Engine e; setup(e); auto& s = e.slot[0]; s.set.fx = AMP; s.fx.setType(AMP); s.set.on = true; s.set.p[0] = 0; s.set.path = PATH_A; e.set.balance = 0; float last = 1;
		run(e, 9600, [](int) { return .5f; }, [&](int, float l, float) { last = l; }); CHECK(near(last, 0, 1e-4));
		e.set.balance = 1; run(e, 9600, [](int) { return .5f; }, [&](int, float l, float) { last = l; }); CHECK(near(last, .5, 1e-4));
		e.set.join[0] = CROSS; run(e, 9600, [](int) { return .5f; }, [&](int, float l, float) { last = l; }); CHECK(near(last, 0, 1e-4));
		e.set.join[0] = BLEND; run(e, 9600, [](int) { return .5f; }, [&](int, float l, float) { last = l; }); CHECK(near(last, .25, 1e-4)); }
	{ // pasos: a 120 BPM, 1/16 = 6000 muestras; solo suena el paso pedido
		Engine e; setup(e); auto& s = e.slot[2]; s.set.fx = AMP; s.fx.setType(AMP); s.set.on = true; s.set.p[0] = 0; e.set.steps = 4; for (int k = 0; k < MAX_STEPS; k++) e.pattern.level[2][k] = k == 2 ? 100 : 0;
		run(e, 96000, [](int) { return 1.f; }, [&](int i, float l, float) { int k = i / 6000 % 4, in = i % 6000; if (in > 300 && in < 5900) CHECK(near(l, k == 2 ? 0 : 1, 1e-4)); }); }
	{ int c = 0; Engine e; setup(e); e.slot[0].set.on = true; for (int k = 0; k < MAX_STEPS; k++) e.pattern.level[0][k] = 30; long long last = -1; int total = 0;
	  run(e, 48000 * 60, [](int) { return 0.f; }, [&](int, float, float) { if (e.absolute != last) { last = e.absolute; total++; c += e.slot[0].stepOpen; } }); std::printf("probabilidad 30%%: %.0f%% de %d pasos\n", 100. * c / total, total); CHECK(near(double(c) / total, .3, .08)); }
	CHECK(stepAt(0, .25, .5) == 0 && stepAt(.25, .25, .5) == 1 && stepAt(.26, .25, .6) == 0 && stepAt(.31, .25, .6) == 1 && stepAt(.5, .25, .6) == 2);
	{ // variación: no toca filas bloqueadas y se puede quitar
		Pattern p; p.locked[1] = true; p.level[0][3] = 40; p.vary(.5f, rnd); int d = 0; for (int k = 0; k < 32; k++) { d += p.chance(0, k) != p.level[0][k]; CHECK(p.chance(1, k) == 100); } CHECK(d > 6 && d < 26);
		int c = p.chance(0, 3); p.bake(0); CHECK(p.chance(0, 3) == c && p.flipped[0] == 0); }
	{ // reloj externo: 1/8 cada 0,3 s con reset; el paso sigue al reloj
		Engine e; setup(e); e.set.external = true; e.set.ppqn = 2; float l, r; for (int i = 0; i < 144000; i++) { e.process(0, 0, all(0), i % 14400 == 0, i == 0, &l, &r); if (i > 30000 && i % 14400 == 7200 + 100) CHECK(e.absolute == (i / 14400) * 2 + 1); } CHECK(near(e.beatSeconds(), .6, 1e-3)); }
	{ // cola: el eco sigue sonando al cerrar la ranura y luego se duerme
		Engine e; setup(e); auto& s = e.slot[0]; s.set.fx = DELAY; s.fx.setType(DELAY); s.set.on = true; s.set.mix = 1; s.set.p[0] = 3 / 11.f; s.set.p[1] = .3f; double tail = 0;
		run(e, 6100, [](int i) { return i < 3000 ? saw(i, 200) : 0.f; }, [](int, float, float) {}); s.set.on = false; run(e, 6000, [](int) { return 0.f; }, [&](int, float l, float) { tail += l * l; }); CHECK(tail > 1);
		run(e, 48000 * 9, [](int) { return 0.f; }, [](int, float, float) {}); CHECK(s.asleep); }
	{ // sin chasquidos: abrir, cerrar y cambiar de efecto sobre un tono grave
		for (int t = 0; t < EXT; t++) { Engine e; setup(e); auto& s = e.slot[0]; s.set.fx = t; for (int k = 0; k < 3; k++) s.set.p[k] = FX[t].preset[k]; if (t == CRUSH) s.set.p[0] = s.set.p[1] = 0; float before = 0, worst = 0;
			for (int i = 0; i < 96000; i++) { if (i % 9000 == 4000) s.set.on = !s.set.on; if (i == 60000) s.set.fx = (t + 1) % EXT; float l, r, x = .5f * std::sin(2 * M_PI * 50 * i / SR); e.process(x, x, all(0), false, false, &l, &r); if (i && t != DRIVE && t != COMB) worst = std::max(worst, std::fabs(l - before)); before = l; }
			std::printf("salto máximo %-8s %.4f\n", FX[t].name, worst); CHECK(worst < .06f); } }
	{ // EXT: lo enviado vuelve, con nivel unidad
		Engine e; setup(e); auto& s = e.slot[0]; s.set.fx = EXT; s.fx.setType(EXT); s.set.on = true; for (int k = 0; k < 3; k++) s.set.p[k] = FX[EXT].preset[k]; f4 back = all(0); float l = 0, r;
		for (int i = 0; i < 9600; i++) { e.process(.5f, .5f, back, false, false, &l, &r); back = e.send * -1.f; } CHECK(near(l, -.5, 1e-3)); }
	{ // todo a la vez, al azar, durante un rato
		Engine e; setup(e); for (int i = 0; i < 48000 * 20; i++) { if (i % 2400 == 0) { auto& s = e.slot[int(rnd() * 5.99f)]; s.set.fx = int(rnd() * 12.99f); s.set.on = rnd() < .8f; s.set.path = int(rnd() * 2.99f); s.set.mode = int(rnd() * 3.99f); s.set.target = int(rnd() * 3.99f); s.set.cvTarget = int(rnd() * 4.99f); s.set.cv = rnd() * 2 - 1; s.set.depth = rnd() * 2 - 1; s.set.rate = rnd(); for (auto& p : s.set.p) p = rnd(); e.set.join[int(rnd() * 4.99f)] = int(rnd() * 2.99f); e.set.bpm = 30 + 270 * rnd(); e.pattern.vary(.3f, rnd); }
			float l, r; e.process(saw(i, 80), rnd() - .5f, e.send, false, false, &l, &r); CHECK(std::isfinite(l) && std::fabs(l) < 60); } }
	{ Engine e; setup(e); for (auto& s : e.slot) s.set.on = true; float l, r; e.process(NAN, 0, all(0), false, false, &l, &r); for (int i = 0; i < 4800; i++) e.process(.1f, .1f, all(0), false, false, &l, &r); CHECK(std::isfinite(l)); }
	std::puts("Pruebas del motor: OK");
}
