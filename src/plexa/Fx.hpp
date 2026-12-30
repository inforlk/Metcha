// Los efectos de Plexa. Sin dependencias de Rack: se prueban en tests/engine.cpp.
// Cada muestra es un vector de cuatro: A izq, A der, B izq, B der. Los dos caminos cuestan lo mismo que uno.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include "FastMath.hpp"
#if defined(__SSE__)
#include <xmmintrin.h>
#endif

namespace plexa {

typedef float f4 __attribute__((vector_size(16)));
typedef int32_t i4 __attribute__((vector_size(16)));

inline f4 all(float x) { return f4{x, x, x, x}; }
inline f4 leftRight(float l, float r) { return f4{l, r, l, r}; }
inline f4 pick(i4 m, f4 a, f4 b) { return (f4) ((m & (i4) a) | (~m & (i4) b)); }
#if defined(__SSE__)
inline f4 vmin(f4 a, f4 b) { return (f4) _mm_min_ps((__m128) a, (__m128) b); }
inline f4 vmax(f4 a, f4 b) { return (f4) _mm_max_ps((__m128) a, (__m128) b); }
inline bool any(i4 m) { return _mm_movemask_ps((__m128) m); }
#else
inline f4 vmin(f4 a, f4 b) { return pick(a < b, a, b); }
inline f4 vmax(f4 a, f4 b) { return pick(a > b, a, b); }
inline bool any(i4 m) { return m[0] | m[1] | m[2] | m[3]; }
#endif
inline f4 vabs(f4 a) { return (f4) ((i4) a & i4{0x7fffffff, 0x7fffffff, 0x7fffffff, 0x7fffffff}); }
inline f4 limit(f4 x, float a) { return vmax(vmin(x, all(a)), all(-a)); }
inline f4 swapSides(f4 x) { return f4{x[1], x[0], x[3], x[2]}; }
inline f4 swapPaths(f4 x) { return f4{x[2], x[3], x[0], x[1]}; }
inline f4 nearest(f4 x) {
	f4 r = x + pick(x < all(0), all(-.5f), all(.5f));
	return __builtin_convertvector(__builtin_convertvector(r, i4), f4);
}
static const i4 LEFT_LANES = {-1, 0, -1, 0};
// Tanh aproximada, exacta en los extremos.
inline f4 soft(f4 x) {
	x = limit(x, 3);
	f4 s = x * x;
	return x * (27 + s) / (27 + 9 * s);
}
// Transparente hasta 1,5 (7,5 V); por encima comprime. Sujeta resonancias y realimentaciones.
inline f4 knee(f4 x) {
	if (!any(~(vabs(x) <= all(1.5f)))) return x; // lo normal: se ahorra la división
	f4 c = limit(x, 1.5f);
	return c + soft((x - c) * .5f) * 1.5f;
}
inline float clamp1(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
// Seno por parábola corregida, x en ciclos.
inline float sine(float x) {
	x -= std::floor(x);
	float t = x < .5f ? 16 * x * (.5f - x) : -16 * (x - .5f) * (1 - x);
	return .225f * (t * std::fabs(t) - t) + t;
}

enum FxType { FILTER, FORMANT, COMB, DRIVE, CRUSH, PHASER, CHORUS, PITCH, DELAY, REVERB, STUTTER, AMP, EXT, FX_COUNT };
struct FxInfo {
	const char* name;
	const char* label[3];
	float preset[3], mix;
	bool tail; // al cerrarse deja sonar la cola
};
static const FxInfo FX[FX_COUNT] = {
	{"FILTER", {"CUTOFF", "RESO", "TYPE"}, {.35f, .45f, 0}, 1, false},
	{"FORMANT", {"VOWEL", "SHIFT", "SHARP"}, {.25f, .5f, .5f}, 1, false},
	{"COMB", {"TUNE", "FEEDBK", "DAMP"}, {.4f, .85f, .3f}, 1, false},
	{"DRIVE", {"DRIVE", "TONE", "MODEL"}, {.45f, .5f, 0}, 1, false},
	{"CRUSH", {"CRUSH", "DOWN", "JITTER"}, {.6f, .5f, 0}, 1, false},
	{"PHASER", {"FREQ", "FEEDBK", "RATE"}, {.4f, .6f, .35f}, .5f, false},
	{"CHORUS", {"RATE", "DEPTH", "FLANGE"}, {.3f, .5f, 0}, .5f, false},
	{"PITCH", {"PITCH", "GRAIN", "DETUNE"}, {.75f, .5f, 0}, 1, false},
	{"DELAY", {"TIME", "FEEDBK", "COLOR"}, {.5454545f, .5f, .4f}, .35f, true},
	{"REVERB", {"SIZE", "DECAY", "DAMP"}, {.5f, .45f, .4f}, .35f, true},
	{"STUTTER", {"LENGTH", "PITCH", "DECAY"}, {.2727273f, .5f, 0}, 1, false},
	{"AMP", {"LEVEL", "PAN", "WIDTH"}, {.7071068f, .5f, .5f}, 1, false},
	{"EXT", {"SEND", "RETURN", "WIDTH"}, {.7071068f, .7071068f, .5f}, 1, true},
};
static const char* const FILTER_TYPES[] = {"LP24", "LP12", "BP", "HP", "NOTCH"};
static const char* const DRIVE_MODELS[] = {"SOFT", "HARD", "TUBE", "FOLD", "DIODE", "FUZZ"};
struct Time { const char* name; float beats; };
static const Time TIMES[] = {{"1/64", .0625f}, {"1/32", .125f}, {"1/16 T", 1 / 6.f}, {"1/16", .25f}, {"1/8 T", 1 / 3.f},
	{"1/16 D", .375f}, {"1/8", .5f}, {"1/4 T", 2 / 3.f}, {"1/8 D", .75f}, {"1/4", 1}, {"1/4 D", 1.5f}, {"1/2", 2}};
static const int TIME_COUNT = 12;
inline int choice(float p, int n) { return std::max(0, std::min(n - 1, int(p * (n - 1) + .5))); }

// Valores que hay detrás de cada mando; la interfaz los usa para mostrarlos.
inline float filterHz(float p) { return 20 * fastExp2(p * 9.97f); }
inline float combHz(float p) { return 32.703f * fastExp2(p * 6); }
inline float phaserHz(float p) { return 80 * fastExp2(p * 6.5f); }
inline float slowHz(float p) { return p < .02f ? 0 : .03f * fastExp2(p * 8.5f); }
inline float crushBits(float p) { return 16 - 14.5f * p; }
inline float downHz(float p) { return 48000 * fastExp2(-p * 7.5f); }
inline float freeSeconds(float p) { return .005f * fastExp2(p * 8.6f); } // 5 ms - 1,94 s
inline float decaySeconds(float p) { return .2f * fastExp2(p * 6.7f); }
inline float grainSeconds(float p) { return .015f + .135f * p * p; }
inline int semitones(float p) { float s = p * 48 - 24; return s < 0 ? -int(.5 - s) : int(s + .5); }
inline float levelGain(float p) { return 2 * p * p; }

struct Fx {
	// Memoria compartida por todos los efectos con retardo. `filled` evita borrarla al cambiar.
	f4* buffer = nullptr;
	int mask = 0, w = 0, filled = 0;
	float sampleRate = 48000;

	int type = FILTER;
	float c[8] = {}, goal[8] = {}, inc[8] = {}; // coeficientes con rampa de un bloque
	bool primed = false;
	float seenP[3] = {}, seenBeat = 0; // con qué valores se calculó goal
	bool seenFree = false, known = false;
	f4 s[24] = {};  // estados de filtros
	f4 up[4][12] = {};
	float phase = 0, phase2 = 0;
	int model = 0;
	// Retardo: dos cabezas con fundido.
	float headA = 0, headB = 0, wanted = 0, blend = 1;
	// Reverb
	int lineSize = 0, diffuserSize = 0;
	float size = 1, sizeGoal = 1, lineGain[8] = {};
	float tapSize = -1; // tamaño para el que valen los retardos enteros
	int tap[8] = {}, diffuserTap[4] = {};
	// Repetidor
	int captured = 0;
	bool live = true;
	float loopPos = 0, loopTime = 0, loopLength = 1, loopGain = 1, nextLength = 1;
	uint32_t noise = 1;
	f4 held = {};

	Fx() {}
	~Fx() { std::free(buffer); }
	Fx(const Fx&) = delete;
	Fx& operator=(const Fx&) = delete;

	// Reserva memoria: no llamar desde process().
	void setSampleRate(float sr) {
		int need = int(sr * 2.5f), n = 1024;
		while (n < need) n *= 2;
		if (n != mask + 1) {
			std::free(buffer);
			buffer = (f4*) std::calloc(n, sizeof(f4));
			mask = buffer ? n - 1 : 0;
		}
		sampleRate = sr;
		known = false;
		lineSize = n / 16;
		diffuserSize = n / 64;
		tapSize = -1;
		reset();
	}
	void reset() {
		for (auto& v : s) v = all(0);
		for (auto& k : up) for (auto& v : k) v = all(0);
		w = filled = 0;
		phase = phase2 = 0;
		primed = false;
		blend = 1;
		capture();
		held = all(0);
	}
	void setType(int t) {
		type = t;
		known = false;
		reset();
	}
	// El repetidor vuelve a grabar desde aquí.
	void capture() {
		captured = 0;
		live = true;
		loopPos = loopTime = 0;
		loopGain = 1;
	}

	// ---- memoria
	void write(f4 x) {
		buffer[w] = x;
		w = (w + 1) & mask;
		if (filled <= mask) filled++;
	}
	// d >= 1: 1 es la última muestra escrita.
	f4 at(int d) const { return d <= filled ? buffer[(w - d) & mask] : all(0); }
	f4 read(float d) const {
		int i = int(d);
		float f = d - i;
		if (i >= filled) return at(i) * (1 - f);
		f4 a = buffer[(w - i) & mask];
		return a + (buffer[(w - i - 1) & mask] - a) * f;
	}

	static float warp(float hz, float sr) { return fastTan(float(M_PI) * std::min(hz, sr * .47f) / sr); }
	static float pole(float hz, float sr) { return 1 - fastExp(-2 * float(M_PI) * std::min(hz, sr * .45f) / sr); }

	// Una vez por bloque de n muestras. p: mandos ya modulados, 0..1. beat: segundos por negra.
	void control(const float* p, float beat, bool freeTime, int n) {
		float* g = goal;
		// Con los mandos quietos los coeficientes ya están calculados. Phaser y coro giran siempre.
		bool same = known && primed && type != PHASER && type != CHORUS && p[0] == seenP[0] && p[1] == seenP[1] && p[2] == seenP[2]
			&& beat == seenBeat && freeTime == seenFree;
		if (!same) {
			for (int k = 0; k < 3; k++) seenP[k] = p[k];
			seenBeat = beat;
			seenFree = freeTime;
			known = true;
			aim(p, beat, freeTime, n);
		}
		for (int k = 0; k < 8; k++) {
			if (!primed) c[k] = g[k];
			// Medio milisegundo de suavizado además de la rampa: las curvas con escalones no chasquean.
			inc[k] = (g[k] - c[k]) * (primed ? .45f : 0) / n;
		}
		primed = true;
	}
	// Los coeficientes que piden los mandos.
	void aim(const float* p, float beat, bool freeTime, int n) {
		const float sr = sampleRate;
		float* g = goal;
		switch (type) {
			case FILTER: {
				static const float weights[5][4] = {{1, 0, 0, 1}, {1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {1, 0, 1, 0}};
				int t = choice(p[2], 5);
				g[0] = warp(filterHz(p[0]), sr);
				g[1] = 2 - 1.93f * std::sqrt(p[1]) * (t == 0 ? .96f : 1);
				if (t == 0) g[1] = std::max(g[1], .12f);
				for (int i = 0; i < 4; i++) g[2 + i] = weights[t][i];
				if (t == 2) g[3] = std::max(g[1], .35f); // el paso banda conserva su nivel
				break;
			}
			case FORMANT: {
				static const float hz[5][3] = {{730, 1090, 2440}, {530, 1840, 2480}, {270, 2290, 3010}, {570, 840, 2410}, {300, 870, 2240}};
				static const float octaves[4][3] = {{-0.461904104f, 0.755377631f, 0.0234589728f}, {-0.973032952f, 0.315641832f, 0.279423366f}, {1.07800251f, -1.44688637f, -0.320730341f}, {-0.925999419f, 0.0506260731f, -0.105534414f}}; // de una vocal a la siguiente
				static const float gain[5][3] = {{1, .7f, .3f}, {1, .5f, .32f}, {1, .35f, .3f}, {1, .6f, .15f}, {1, .4f, .12f}};
				float v = p[0] * 4, shift = fastExp2((p[1] - .5f) * 2);
				int i = std::min(3, int(v));
				v -= i;
				for (int k = 0; k < 3; k++) {
					g[k] = warp(hz[i][k] * fastExp2(octaves[i][k] * v) * shift, sr);
					g[3 + k] = (gain[i][k] + (gain[i + 1][k] - gain[i][k]) * v) * (2.8f + 3.4f * p[2]);
				}
				g[6] = .5f * fastExp2(-3.6f * p[2]);
				break;
			}
			case COMB:
				g[1] = (p[1] * 2 - 1) * .985f;
				g[2] = pole(20000 * fastExp2(-5 * p[2]), sr);
				g[0] = std::max(1.f, sr / combHz(p[0]) - (1 - g[2]) / g[2]); // el filtro también retrasa
				g[3] = 1 - .6f * std::fabs(p[1] * 2 - 1);
				break;
			case DRIVE: {
				model = choice(p[2], 6);
				// El plegado multiplica los armónicos muy deprisa: con menos ganancia ya recorre todo su margen.
				float decades = p[0] * (model == 3 ? 1.2f : 2.1f), a = fastPow10(decades);
				g[0] = a;
				g[1] = .85f * fastPow10(-.35f * decades);
				g[2] = 1 + std::max(0.f, .5f - p[1]) * .8f - std::max(0.f, p[1] - .5f) * 1.7f;
				g[3] = 1 + std::max(0.f, p[1] - .5f) * .8f - std::max(0.f, .5f - p[1]) * 1.9f;
				g[4] = pole(900, sr);
				g[5] = pole(12, sr);
				break;
			}
			case CRUSH:
				g[0] = fastExp2(crushBits(p[0]) - 1);
				g[1] = p[1] < .002f ? 1 : std::min(1.f, downHz(p[1]) / sr);
				g[2] = p[2];
				break;
			case PHASER: {
				float rate = slowHz(p[2]);
				phase += rate * n / sr;
				phase -= std::floor(phase);
				for (int k = 0; k < 2; k++) {
					float f = phaserHz(p[0]) * (rate > 0 ? fastExp2(1.4f * sine(phase + .25f * k)) : 1);
					float t = warp(std::max(30.f, f), sr);
					g[k] = (t - 1) / (t + 1);
				}
				g[2] = p[1] * .93f;
				break;
			}
			case CHORUS: {
				phase += std::max(.03f, slowHz(p[0])) * n / sr;
				phase -= std::floor(phase);
				float center = .0125f - .0102f * p[2], swing = center * .8f * p[1];
				for (int k = 0; k < 2; k++) {
					g[k] = 1 + sr * (center + swing * sine(phase + .25f * k));
					g[2 + k] = 1 + sr * (center * 1.37f + swing * sine(phase + .5f + .25f * k));
				}
				g[4] = p[2] * .88f;
				g[5] = 1 - p[2]; // la segunda voz solo suena como chorus
				break;
			}
			case PITCH: {
				float t = semitones(p[0]) / 12.f, cents = p[2] * .5f / 12;
				float window = sr * grainSeconds(p[1]);
				g[0] = (1 - fastExp2(t + cents)) / window;
				g[1] = (1 - fastExp2(t - cents)) / window;
				g[2] = window;
				break;
			}
			case DELAY: {
				float t = seconds(p[0], beat, freeTime) * sr;
				wanted = std::max(2.f, std::floor(t));
				if (!primed) headA = headB = wanted;
				g[0] = p[1] * 1.02f;
				// Izquierda: cinta oscura. Derecha: agudo y sin graves.
				g[1] = pole(700 * fastExp2(std::min(1.f, p[2] * 2) * 4.8f), sr);
				g[2] = pole(20 * fastExp2(std::max(0.f, p[2] * 2 - 1) * 5), sr);
				break;
			}
			case REVERB: {
				static const float ms[8] = {29.7f, 37.1f, 41.1f, 45.3f, 53.9f, 61.7f, 71.9f, 80.3f};
				sizeGoal = .25f + 1.6f * p[0];
				if (!primed) size = sizeGoal;
				float t60 = decaySeconds(p[1]);
				for (int k = 0; k < 8; k++) lineGain[k] = fastPow10(-3 * ms[k] * .001f * sizeGoal / t60);
				g[0] = pole(18000 * fastExp2(-4.5f * p[2]), sr);
				g[1] = .75f + .45f * p[0];
				break;
			}
			case STUTTER:
				nextLength = std::max(16.f, seconds(p[0], beat, freeTime) * sr);
				g[0] = fastExp2(std::round((p[1] - .5f) * 48) / 12);
				g[1] = p[2];
				break;
			case AMP: {
				g[0] = levelGain(p[0]);
				float pan = p[1] * 2 - 1;
				g[1] = std::min(1.f, 1 - pan);
				g[2] = std::min(1.f, 1 + pan);
				g[3] = p[2] * 2;
				break;
			}
			case EXT:
				g[0] = levelGain(p[0]);
				g[1] = levelGain(p[1]);
				g[2] = p[2] * 2;
				break;
		}
	}
	float seconds(float p, float beat, bool freeTime) const {
		float t = freeTime ? freeSeconds(p) : TIMES[choice(p, TIME_COUNT)].beats * beat;
		while (t * sampleRate > mask - 8) t *= .5f;
		return t;
	}

	// Lo que debe seguir ocurriendo con el efecto dormido: el coro y el tono necesitan pasado.
	void idle(f4 x) {
		if (type == CHORUS || type == PITCH) write(x);
	}

	// Un efecto recién puesto que lee el pasado espera a tenerlo.
	bool ready() const {
		return type == CHORUS ? filled > .025f * sampleRate : type == PITCH ? filled > c[2] + 4 : true;
	}

	f4 process(f4 x) {
		for (int k = 0; k < 8; k++) c[k] += inc[k];
		switch (type) {
			case FILTER: return filter(x);
			case FORMANT: return formant(x);
			case COMB: {
				f4 d = read(c[0]);
				s[0] += (d - s[0]) * c[2];
				f4 y = knee(x * c[3] + s[0] * c[1]);
				write(y);
				return y;
			}
			case DRIVE: return drive(x);
			case CRUSH: {
				phase += c[1] * (1 + c[2] * (random() - .5f) * 1.6f);
				if (c[1] >= .999f && c[2] < .01f) held = x;
				else if (phase >= 1) {
					phase -= std::floor(phase);
					held = x;
				}
				return nearest(held * c[0]) / c[0];
			}
			case PHASER: {
				f4 a = leftRight(c[0], c[1]), v = x + knee(s[6]) * c[2];
				for (int k = 0; k < 6; k++) {
					f4 y = a * v + s[k];
					s[k] = v - a * y;
					v = y;
				}
				s[6] = v;
				return v;
			}
			case CHORUS: {
				f4 a = pick(LEFT_LANES, read(c[0]), read(c[1]));
				f4 y = a;
				if (c[5] > .001f) y = a * (1 - .3f * c[5]) + pick(LEFT_LANES, read(c[2]), read(c[3])) * (.7f * c[5]);
				write(x + knee(a) * c[4]);
				return y;
			}
			case PITCH: {
				write(x);
				phase += c[0];
				phase -= std::floor(phase);
				phase2 += c[1];
				phase2 -= std::floor(phase2);
				f4 l = grains(phase);
				if (c[0] == c[1]) {
					phase2 = phase;
					return l;
				}
				return pick(LEFT_LANES, l, grains(phase2));
			}
			case DELAY: return delay(x);
			case REVERB: return reverb(x);
			case STUTTER: return stutter(x);
			case AMP: {
				f4 y = widen(x, c[3]);
				return y * leftRight(c[0] * c[1], c[0] * c[2]);
			}
		}
		return x;
	}
	static f4 widen(f4 x, float width) {
		f4 o = swapSides(x), mid = (x + o) * .5f;
		return mid + (x - mid) * width;
	}
	float random() {
		noise = noise * 1664525u + 1013904223u;
		return (noise >> 8) * (1.f / 16777216);
	}

	// ---- filtros de variables de estado (TPT)
	struct Bands { f4 low, band, high; };
	Bands svf(f4 x, int i, float g, float k) {
		float a1 = 1 / (1 + g * (g + k)), a2 = g * a1, a3 = g * a2;
		f4 v3 = x - s[i + 1], v1 = s[i] * a1 + v3 * a2, v2 = s[i + 1] + s[i] * a2 + v3 * a3;
		s[i] = knee(2 * v1 - s[i]);
		s[i + 1] = 2 * v2 - s[i + 1];
		return {v2, v1, x - v1 * k - v2};
	}
	f4 filter(f4 x) {
		Bands b = svf(x, 0, c[0], c[1]);
		f4 y = b.low * c[2] + b.band * c[3] + b.high * c[4];
		Bands d = svf(y, 2, c[0], 1.6f);
		return y + (d.low - y) * c[5];
	}
	f4 formant(f4 x) {
		f4 y = all(0);
		for (int k = 0; k < 3; k++) y += svf(x, 2 * k, c[k], c[6]).band * (c[6] * c[3 + k]);
		return y;
	}

	// ---- saturación con sobremuestreo x4
	// Medias bandas de dos ramas de pasatodos. 69 dB la primera etapa, 53 dB la segunda.
	static f4 chain(f4 x, f4* z, const float* a, int n) {
		for (int i = 0; i < n; i++) {
			f4 y = z[i] + (x - z[i + 1]) * a[i];
			z[i] = x;
			x = y;
		}
		z[n] = x;
		return x;
	}
	static const float* halfA() { static const float a[] = {.07711507983241622f, .4820706250610472f, .7968204713315797f, .9412514277740471f}; return a; }
	static const float* halfB() { static const float a[] = {.2659685265210946f, .6651041532634957f, .8841015085506159f, .9820054141886075f}; return a; }
	static const float* fastA() { static const float a[] = {.12073211751675449f, .6632020224193995f}; return a; }
	static const float* fastB() { static const float a[] = {.3903621872345006f, .890786832653497f}; return a; }
	static void upsample(f4 x, f4* z, f4* out, bool steep) {
		int n = steep ? 4 : 2;
		out[0] = chain(x, z, steep ? halfA() : fastA(), n);
		out[1] = chain(x, z + 6, steep ? halfB() : fastB(), n);
	}
	static f4 downsample(const f4* in, f4* z, bool steep) {
		int n = steep ? 4 : 2;
		f4 a = chain(in[1], z, steep ? halfA() : fastA(), n);
		f4 b = chain(in[0], z + 6, steep ? halfB() : fastB(), n);
		return (a + b) * .5f;
	}
	f4 shaped(f4 x) const {
		switch (model) {
			case 0: return soft(x);
			case 1: return limit(x, 1);
			case 2: return soft(x + .45f) - .4219f + soft(x * .3f) * .12f;
			case 3: { // plegado: seno de la entrada
				f4 t = x * .25f;
				t -= nearest(t);
				f4 p = t * (8 - 16 * vabs(t));
				return p * (.775f + .225f * vabs(p));
			}
			case 4: return soft(vmax(x, all(0)) * 1.4f) + soft(vmin(x, all(0)) * .25f) * .5f;
			default: return x * 5 / (1 + 5 * vabs(x));
		}
	}
	f4 drive(f4 x) {
		f4 two[2], four[2], half[2];
		upsample(x * c[0], up[0], two, true);
		for (int i = 0; i < 2; i++) {
			upsample(two[i], up[1], four, false);
			four[0] = shaped(four[0]);
			four[1] = shaped(four[1]);
			half[i] = downsample(four, up[2], false);
		}
		f4 y = downsample(half, up[3], true);
		s[1] += (y - s[1]) * c[5]; // sin continua
		y -= s[1];
		s[0] += (y - s[0]) * c[4];
		return (s[0] * c[2] + (y - s[0]) * c[3]) * c[1];
	}

	// ---- tono: dos granos cruzados
	f4 grains(float ph) const {
		float other = ph + .5f;
		other -= std::floor(other);
		float g = .5f - .5f * sine(ph + .25f); // coseno alzado: los dos granos suman 1
		return read(2 + ph * c[2]) * g + read(2 + other * c[2]) * (1 - g);
	}

	// ---- eco
	f4 delay(f4 x) {
		if (blend >= 1 && wanted != headA) {
			headB = headA;
			headA = wanted;
			blend = 0;
		}
		f4 y = at(int(headA));
		if (blend < 1) {
			blend = std::min(1.f, blend + 60 / sampleRate);
			f4 old = at(int(headB));
			y = old + (y - old) * blend;
		}
		s[0] += (y - s[0]) * c[1];
		s[1] += (s[0] - s[1]) * c[2];
		f4 colored = s[0] - s[1];
		write(x + knee(colored) * c[0]);
		return colored;
	}

	// ---- reverb: cuatro difusores y ocho líneas realimentadas
	f4 lineRead(int base, int length, float d) const {
		int i = int(d);
		float f = d - i;
		f4 a = i <= filled ? buffer[base + ((w - i) & (length - 1))] : all(0);
		if (f == 0) return a;
		f4 b = i < filled ? buffer[base + ((w - i - 1) & (length - 1))] : all(0);
		return a + (b - a) * f;
	}
	f4 reverb(f4 x) {
		static const float ms[8] = {29.7f, 37.1f, 41.1f, 45.3f, 53.9f, 61.7f, 71.9f, 80.3f};
		static const float diffuse[4] = {4.77f, 3.59f, 12.73f, 9.31f};
		// El tamaño se desliza despacio y al llegar cae en muestras enteras, que no apagan los agudos.
		bool moving = std::fabs(sizeGoal - size) > 1e-4f;
		if (moving) size += (sizeGoal - size) * (8 / sampleRate);
		else size = sizeGoal;
		float k = sampleRate * .001f;
		if (!moving && size != tapSize) {
			tapSize = size;
			for (int i = 0; i < 8; i++) tap[i] = int(ms[i] * size * k);
			for (int i = 0; i < 4; i++) diffuserTap[i] = int(diffuse[i] * k);
		}
		const float damp = c[0];
		f4* memory = buffer + 8 * lineSize;
		for (int i = 0; i < 4; i++, memory += diffuserSize) {
			int far = moving ? int(diffuse[i] * k) : diffuserTap[i];
			f4 d = far <= filled ? memory[(w - far) & (diffuserSize - 1)] : all(0);
			f4 v = x - d * .65f;
			memory[w & (diffuserSize - 1)] = v;
			x = d + v * .65f;
		}
		f4 line[8], sum = all(0);
		for (int i = 0; i < 8; i++) {
			const f4* m = buffer + i * lineSize;
			f4 v;
			if (moving) v = lineRead(i * lineSize, lineSize, ms[i] * size * k);
			else v = tap[i] <= filled ? m[(w - tap[i]) & (lineSize - 1)] : all(0);
			s[i] += (v - s[i]) * damp;
			line[i] = s[i] * lineGain[i];
			sum += line[i];
		}
		f4 share = sum * .25f;
		f4 even = all(0), odd = all(0);
		for (int i = 0; i < 8; i++) {
			f4 back = line[i] - share;
			if (i & 2) back = swapSides(back);
			buffer[i * lineSize + (w & (lineSize - 1))] = knee(x * (i & 4 ? -.35f : .35f) + back);
			if (i & 1) odd += i & 2 ? -line[i] : line[i];
			else even += i & 2 ? -line[i] : line[i];
		}
		w = (w + 1) & mask;
		if (filled <= mask) filled++;
		return pick(LEFT_LANES, even, odd) * c[1];
	}

	// ---- repetidor: la primera pasada suena en directo y después se repite lo grabado
	f4 stutter(f4 x) {
		if (captured <= mask) buffer[captured++] = x;
		f4 y;
		float edge;
		if (live) {
			loopLength = nextLength;
			y = x;
			edge = loopLength - loopTime; // el principio enlaza con el sonido directo
		}
		else {
			int i = int(loopPos), last = std::min(captured - 1, mask);
			f4 a = buffer[std::min(i, last)], b = buffer[std::min(i + 1, last)];
			y = (a + (b - a) * (loopPos - i)) * loopGain;
			edge = std::min(std::min(loopTime, loopLength - loopTime), std::min(loopPos, loopLength - loopPos) / c[0]);
			loopPos += c[0];
			while (loopPos >= loopLength) loopPos -= loopLength;
		}
		float fade = std::min(sampleRate * .002f, loopLength * .2f);
		if (edge < fade) y = y * std::max(0.f, edge / fade);
		loopTime += 1;
		if (loopTime >= loopLength) {
			live = false;
			loopTime = loopPos = 0;
			loopLength = nextLength;
			loopGain *= 1 - .6f * c[1];
		}
		return y;
	}
};

} // namespace plexa
