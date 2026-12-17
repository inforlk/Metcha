// Metcha Gemina: motor de sonido (sin dependencias de Rack, se puede probar aparte).
// Dos osciladores wavetable, combinador, eco/resonador, vocoder, acordes,
// percusión, sincronía y plegador. Los osciladores corren a 2x y se diezman.
#pragma once
#include "GeminaTables.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace gemina {

static const float C4 = 261.6256f;
static const int OS = 2;

// ------------------------------------------------------------------ menús
enum Lfo { LFO_OSC2, LFO_OSC1, LFO_BOTH, LFO_OFF };
enum SyncMode { SY_HARD, SY_SOFT, SY_REV, SY_HOLD, SY_BUMP, SY_2EQ1, SY_1EQ2, SY_OFF };
enum PulseSrc { PU_O1, PU_EOC, PU_O2, PU_NO2, PU_OR, PU_AND, PU_XOR, PU_GLCH };
enum ModADest { MA_PHASE, MA_COMBO, MA_SHAPE, MA_VOCODER };
enum Combo { CB_OSC1, CB_RING, CB_MIN, CB_PONG, CB_INLV, CB_AND, CB_XOR, CB_GLCH };

static const char* SYNC_NAMES[8] = {"Sy:Reset", "Sy:Half", "Sy:Rvrse", "Sy:Wait", "Sy:Kick", "Sy:1>2", "Sy:2>1", "Sy:Off"};
static const char* PULSE_NAMES[8] = {"p1+", "cyc", "p2+", "p2-", "or", "and", "xor", "bits"};
static const char* MODA_NAMES[4] = {"Aux:Phs", "Aux:Join", "Aux:Shap", "Aux:Voc"};
static const char* COMBO_NAMES[8] = {"solo", "mult", "low", "flip", "weav", "and", "xor", "bits"};
static const float QRATIO[16] = {1 / 8.f, 3 / 16.f, 1 / 4.f, 5 / 16.f, 3 / 8.f, 1 / 2.f, 5 / 8.f, 3 / 4.f, 1, 5 / 4.f, 3 / 2.f, 2, 3, 4, 6, 8};

// 64 tipos de acorde: 8 voces en semitonos sobre la raíz (diseño propio)
struct ChordDef { const char* name; int n; int t[6]; };
static const ChordDef CHORD_BASE[64] = {
	{"uniso", 1, {0}}, {"m2nd", 2, {0, 1}}, {"M2nd", 2, {0, 2}}, {"m3rd", 2, {0, 3}}, {"M3rd", 2, {0, 4}},
	{"4th", 2, {0, 5}}, {"trito", 2, {0, 6}}, {"5th", 2, {0, 7}}, {"aug5", 2, {0, 8}}, {"6th", 2, {0, 9}},
	{"m7th", 2, {0, 10}}, {"M7th", 2, {0, 11}}, {"octav", 2, {0, 12}}, {"suboc", 2, {0, -12}}, {"2oct", 3, {0, 12, 24}},
	{"min", 3, {0, 3, 7}}, {"minI1", 3, {3, 7, 12}}, {"minI2", 3, {7, 12, 15}},
	{"maj", 3, {0, 4, 7}}, {"majI1", 3, {4, 7, 12}}, {"majI2", 3, {7, 12, 16}},
	{"sus", 3, {0, 5, 7}}, {"aug", 3, {0, 4, 8}}, {"dim", 3, {0, 3, 6}}, {"maj6", 4, {0, 4, 7, 9}},
	{"maj7", 4, {0, 4, 7, 11}}, {"7M1st", 4, {4, 7, 11, 12}}, {"7M2nd", 4, {7, 11, 12, 16}}, {"7M3rd", 4, {11, 12, 16, 19}},
	{"dom", 4, {0, 4, 7, 10}}, {"7D1st", 4, {4, 7, 10, 12}}, {"7D2nd", 4, {7, 10, 12, 16}}, {"7D3rd", 4, {10, 12, 16, 19}},
	{"min7", 4, {0, 3, 7, 10}}, {"7m1st", 4, {3, 7, 10, 12}}, {"7m2nd", 4, {7, 10, 12, 15}}, {"7m3rd", 4, {10, 12, 15, 19}},
	{"hdim7", 4, {0, 3, 6, 10}}, {"7h1st", 4, {3, 6, 10, 12}}, {"7h2nd", 4, {6, 10, 12, 15}}, {"7h3rd", 4, {10, 12, 15, 18}},
	{"dim7", 4, {0, 3, 6, 9}}, {"7d1st", 4, {3, 6, 9, 12}}, {"7d2nd", 4, {6, 9, 12, 15}}, {"7d3rd", 4, {9, 12, 15, 18}},
	{"7sus", 4, {0, 5, 7, 10}}, {"7s1st", 4, {5, 7, 10, 12}}, {"7s2nd", 4, {7, 10, 12, 17}}, {"7s3rd", 4, {10, 12, 17, 19}},
	{"D9th", 5, {0, 4, 7, 10, 14}}, {"9D2nd", 5, {7, 10, 12, 14, 16}}, {"Dm9th", 5, {0, 4, 7, 10, 13}}, {"Dm9-2", 5, {7, 10, 12, 13, 16}},
	{"maj9", 5, {0, 4, 7, 11, 14}}, {"9M2nd", 5, {7, 11, 12, 14, 16}}, {"min9", 5, {0, 3, 7, 10, 14}}, {"9m2nd", 5, {7, 10, 12, 14, 15}},
	{"M6/9", 5, {0, 4, 7, 9, 14}}, {"m6/9", 5, {0, 3, 7, 9, 14}}, {"9b5", 5, {0, 4, 6, 10, 14}}, {"9#5", 5, {0, 4, 8, 10, 14}},
	{"D11th", 6, {0, 4, 7, 10, 14, 17}}, {"m11th", 6, {0, 3, 7, 10, 14, 17}}, {"wide", 6, {-12, 0, 7, 12, 19, 24}},
};
inline int chordVoice(int type, int v) {
	const ChordDef& c = CHORD_BASE[type];
	return c.t[v % c.n];
}

struct Settings {
	int bank[2] = {0, 4};
	int multi[2] = {0, 0};        // 0..3 -> 1, 2, 4, 8 ondas
	int sync = SY_HARD, pulse = PU_EOC, modA = MA_PHASE, combo = CB_OSC1;
	int tilt = 0, drive = 30, echo = 0, chordType = 18, detune = 20, decay = 60;
	bool comboB = false, tiltB = false, driveB = false, echoB = false, detuneB = false, decayB = false;
	bool quant = false, intSync = false, chord = false, perc = false;
	int lfo = LFO_OFF;
};

// Controles ya combinados con sus CV (los calcula el módulo)
struct Controls {
	float coarse = 0, fine = 0;      // octavas, semitonos
	float pitch1 = 0, pitch2 = 0;    // V/oct
	float ratio = 0.5f;              // 0..1
	float intfm = 0;                 // 0..1
	float fm1 = 0;                   // -1..1 (FM lineal externa)
	float shape1 = 0, shape2 = 0;    // 0..1
	float modA = 0;                  // -1..1 (audio)
	float modB = 0;                  // -1..1
	float fold = 0;                  // 0..1
	float foldIn = 0; bool foldInConn = false;
	bool syncHigh = false;
};

struct Out {
	float out1 = 0, out2 = 0, pulse = 0, fold = 0;   // voltios
	float o1raw = 0, o2raw = 0;
	bool eoc = false;
};

// ------------------------------------------------------------------ filtros 2x
struct HalfBand {
	static const int N = 47;
	float h[N];
	HalfBand() {
		const int c = N / 2;
		double sum = 0;
		for (int i = 0; i < N; i++) {
			double x = i - c, s = x == 0 ? 0.5 : std::sin(M_PI * x / 2) / (M_PI * x);
			double a = 5.0, r = (2.0 * i / (N - 1) - 1), w = bessel(a * std::sqrt(std::max(0.0, 1 - r * r))) / bessel(a);
			h[i] = (float) (s * w); sum += h[i];
		}
		for (auto& v : h) v = (float) (v / sum);
	}
	static double bessel(double x) { double s = 1, t = 1; for (int k = 1; k < 25; k++) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; }
};
static const HalfBand& halfband() { static HalfBand hb; return hb; }

struct Decim2 {
	float buf[2 * HalfBand::N] = {};
	int pos = 0;
	float process(float a, float b) {
		push(a); push(b);
		const float* h = halfband().h; float y = 0;
		// media banda: los coeficientes impares son 0 salvo el central
		for (int i = 0; i < HalfBand::N; i += 2) y += h[i] * buf[pos + i];
		return y + h[HalfBand::N / 2] * buf[pos + HalfBand::N / 2];
	}
	void push(float x) { pos = pos ? pos - 1 : HalfBand::N - 1; buf[pos] = buf[pos + HalfBand::N] = x; }
};
struct Interp2 {
	Decim2 d;
	float hist[2 * HalfBand::N] = {}; int pos = 0;
	void process(float x, float& a, float& b) {
		pos = pos ? pos - 1 : HalfBand::N - 1; hist[pos] = hist[pos + HalfBand::N] = x;
		const float* h = halfband().h; a = b = 0;
		// polifase: coeficientes pares e impares
		for (int i = 0; i < HalfBand::N; i += 2) a += h[i] * hist[pos + i / 2];
		b = h[HalfBand::N / 2] * hist[pos + HalfBand::N / 4];   // fase impar: solo el central
		a *= 2; b *= 2;
	}
};

struct Biquad {
	float b0 = 0, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
	void bandpass(float fc, float q, float sr) {
		float w = 2 * (float) M_PI * fc / sr, al = std::sin(w) / (2 * q), a0 = 1 + al;
		b0 = al / a0; b1 = 0; b2 = -al / a0; a1 = -2 * std::cos(w) / a0; a2 = (1 - al) / a0;
	}
	float process(float x) { float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
};

// ------------------------------------------------------------------ motor
struct Engine {
	float sr = 48000, osr = 96000;
	double ph1[8] = {}, ph2 = 0, phs = 0;
	float fb1[8] = {};
	float dir = 1;
	bool holding = false, holdArmed = false;
	uint16_t latch = 0; bool glitchBit = false, prevBit = false;
	bool prevSync = false;
	float eocTimer = 0;
	Decim2 dec1, dec2;
	Interp2 upF; Decim2 decF;
	// eco
	std::vector<float> dl; int dw = 0; float dTime = 100;
	// vocoder
	Biquad vm[64], vc[64]; float venv[64] = {}; int nv = 0; float vgain = 1;
	// percusión
	float env = 0, envAtk = 0; bool envRise = false;
	float last1 = 0, last2 = 0;
	float dcx1 = 0, dcy1 = 0, dcx2 = 0, dcy2 = 0, dcR = 0.9995f;
	float dcBlock(float x, float& px, float& py) { float y = x - px + dcR * py; px = x; py = y; return y; }

	void setSampleRate(float s) {
		sr = s; osr = s * OS;
		dl.assign((size_t) (s * 8) + 4, 0.f);   // eco de hasta ~8 s
		dw = 0;
		dTime = 100.f;
		nv = 0;
		for (int i = 0; i < 64; i++) {
			float fc = 15.f * std::pow(1000.f, i / 63.f);
			if (fc > sr * 0.45f) break;
			vm[i].bandpass(fc, 8, sr); vc[i].bandpass(fc, 8, sr); nv++;
		}
		vgain = 4.f * std::sqrt(64.f / std::max(nv, 1));
		dcR = std::exp(-2 * (float) M_PI * 4.f / sr);
		vAtt = 1 - std::exp(-1.f / (0.008f * sr));
		dSlew = 1 - std::exp(-1.f / (0.05f * sr));
		lastDecay = -1;
	}
	int foldTail = 0;
	float vAtt = 0, dSlew = 0, envK = 0, vRatio[8] = {}; int lastDecay = -1, lastChord = -1;
	Engine() { setSampleRate(48000); }

	static int mipFor(double inc) {
		double h = 0.5 / std::max(std::fabs(inc), 1e-9);
		int m = (int) std::ceil(std::log2(256.0 / h));
		return std::min(std::max(m, 0), NMIP - 1);
	}
	static inline float readTable(const float* t, double ph) {
		double p = ph * WN; int i = (int) p; float f = (float) (p - i);
		i &= WN - 1;
		return t[i] + (t[i + 1] - t[i]) * f;
	}
	// lectura con forma (posición entre ondas) y MULTI (ondas encadenadas)
	static float readOsc(int bank, float shape, int multi, double ph, int mip) {
		const Tables& T = tables();
		int M = 1 << multi;
		ph -= std::floor(ph);
		double pm = ph * M; int seg = (int) pm; double loc = pm - seg;
		float pos = shape * (NW - 1); int w0 = (int) pos; float fr = pos - w0;
		int a = (w0 + seg) & (NW - 1), b = (w0 + 1 + seg) & (NW - 1);
		float sa = readTable(T.get(bank, a, mip), loc);
		if (fr < 1e-4f) return sa;
		return sa + (readTable(T.get(bank, b, mip), loc) - sa) * fr;
	}
	static inline float wrap(double& p) {
		if (p >= 1 || p < 0) { p -= std::floor(p); return 1; }
		return 0;
	}
	static inline uint16_t toU(float x) { x = std::min(std::max(x, -1.f), 1.f); return (uint16_t) ((x + 1) * 32767.5f); }
	static inline float fromU(uint16_t u) { return u / 32767.5f - 1; }

	float combine(int mode, float a, float b) {
		switch (mode) {
		case CB_OSC1: return a;
		case CB_RING: return a * b;
		case CB_MIN: return std::min(a, b);
		case CB_PONG: return a > 0 ? a : (b < 0 ? b : 0);
		case CB_INLV: {
			uint16_t x = toU(a), y = toU(b), r = 0;
			for (int i = 15; i >= 0; i--) r |= (((i & 1) ? x : y) >> i & 1) << i;
			return fromU(r);
		}
		case CB_AND: return fromU(toU(a) & toU(b));
		case CB_XOR: return fromU(toU(a) ^ toU(b));
		default: {
			uint16_t x = toU(a), y = toU(b);
			latch = (latch | (x & y)) & ~(uint16_t) (~x & ~y);
			bool bit = latch >> 14 & 1;
			if (bit && !prevBit) {   // flanco del 2º bit: empuja las fases
				for (auto& p : ph1) p += 0.25;
				ph2 += 0.125;
			}
			prevBit = bit; glitchBit = bit;
			return fromU(latch);
		}
		}
	}

	static int modVal(int base, bool on, float mb, int lo, int hi, float span) {
		int v = on ? base + (int) std::lround(mb * span) : base;
		return std::min(std::max(v, lo), hi);
	}

	Out process(const Controls& c, const Settings& s) {
		Out o;
		const float mb = c.modB;
		const int combo = modVal(s.combo, s.comboB, mb, 0, 7, 7);
		const float tilt = modVal(s.tilt, s.tiltB, mb, 0, 99, 99) / 99.f;
		const int echo = modVal(s.echo, s.echoB, mb, 0, 99, 99);
		const int detune = modVal(s.detune, s.detuneB, mb, 0, 99, 99);
		const int drive = modVal(s.drive, s.driveB, mb, 0, 99, 99);
		const int decay = modVal(s.decay, s.decayB, mb, 0, 99, 99);

		// frecuencias
		bool lfo1 = s.lfo == LFO_OSC1 || s.lfo == LFO_BOTH, lfo2 = s.lfo == LFO_OSC2 || s.lfo == LFO_BOTH;
		float tune = c.coarse + c.fine / 12.f;
		float f1 = C4 * std::exp2(tune + c.pitch1) / (lfo1 ? 128.f : 1.f);
		float ratio;
		if (s.quant) {
			int qi = std::min(std::max((int) std::lround(c.ratio * 15), 0), 15);
			ratio = QRATIO[qi];
		} else {
			ratio = std::exp2((c.ratio - 0.5f) * 6.f);
		}
		// Rack normaliza pitch2 a pitch1 cuando no hay cable en V/OCT 2.
		float f2 = lfo2 ? C4 / 128.f * std::exp2(c.pitch2) * ratio * (lfo1 ? std::exp2(tune) : 1.f)
		                : C4 * std::exp2(tune + c.pitch2) * ratio;
		f1 = std::min(f1, osr * 0.45f); f2 = std::min(f2, osr * 0.45f);

		// sincronía externa (flanco de subida) y disparo de percusión
		bool ext = c.syncHigh && !prevSync; prevSync = c.syncHigh;
		if (ext && s.perc) { envRise = true; }

		const int nVoices = s.chord ? 8 : 1;
		const float det = s.chord ? detune / 99.f * 7.f : 0.f;   // Hz
		double inc1[8];
		if (s.chord && s.chordType != lastChord) {   // razones de las voces solo al cambiar de acorde
			lastChord = s.chordType;
			for (int v = 0; v < 8; v++) vRatio[v] = std::exp2(chordVoice(s.chordType, v) / 12.f);
		}
		for (int v = 0; v < nVoices; v++) {
			float fv = f1 * (s.chord ? vRatio[v] : 1.f);
			fv += det * ((v & 1) ? 1.f : -1.f) * (0.35f + 0.65f * (v >> 1) / 3.f);
			inc1[v] = fv / osr / (1 << s.multi[0]);   // MULTI: el ciclo recorre M ondas, el tono baja M veces
		}
		const double inc2 = f2 / osr / (1 << s.multi[1]), incS = f1 / osr;
		double incTop = 0;   // la voz más aguda manda en el nivel de mipmap
		for (int v = 0; v < nVoices; v++) incTop = std::max(incTop, std::fabs(inc1[v]));
		// La FM se suma después de dividir por CYCLE. Estimar su desviación
		// máxima con modulador unitario, sin eliminar la fundamental por la FM.
		const double deviation = (4.0 * c.intfm * f2 + 2.0 * std::fabs(c.fm1) * f1) / osr;
		const int cycles = 1 << s.multi[0];
		const int mip1 = std::min(mipFor((incTop + deviation) * cycles),
		                          incTop * cycles > 0.25 ? NMIP - 1 : NMIP - 2);
		const int mip2 = mipFor(inc2 * (1 << s.multi[1]));
		const float sh1 = std::min(std::max(c.shape1, 0.f), 1.f), sh2 = std::min(std::max(c.shape2, 0.f), 1.f);

		float y1[OS], y2[OS], yc[OS];
		for (int k = 0; k < OS; k++) {
			// pulso de sincronía (interno o externo)
			bool pulse = false;
			if (s.intSync) { phs += incS; if (phs >= 1) { phs -= 1; pulse = true; } }
			else if (k == 0 && ext) pulse = true;
			if (pulse) {
				switch (s.sync) {
				case SY_HARD: for (auto& p : ph1) p = 0; ph2 = 0; dir = 1; break;
				case SY_SOFT: for (auto& p : ph1) p *= 0.5; ph2 *= 0.5; break;
				case SY_REV: dir = -dir; break;
				case SY_HOLD: for (auto& p : ph1) p = 0; ph2 = 0; holding = false; holdArmed = true; dir = 1; break;
				case SY_BUMP: for (auto& p : ph1) p += 0.25; ph2 += 0.125; break;
				default: break;
				}
			}
			if (s.sync != SY_HOLD) { holding = false; holdArmed = false; }

			// oscilador 2
			double rp2 = ph2;
			if (s.modA == MA_PHASE) rp2 += c.modA * 0.5f;
			float o2;
			if (s.modA == MA_SHAPE) o2 = readOsc(s.bank[1], sh2, s.multi[1], c.modA * 0.5 + 0.5, 0);
			else o2 = readOsc(s.bank[1], sh2, s.multi[1], rp2, mip2);
			bool w2 = false;
			if (!holding) { ph2 += inc2 * dir; w2 = wrap(ph2) > 0; }

			// oscilador 1 (o 8 voces de acorde): FM interna y externa, inclinación
			float fmAmt = c.intfm * 4.f * o2 * f2 / osr + c.fm1 * 2.f * f1 / osr;
			float sum = 0; bool w1 = false;
			for (int v = 0; v < nVoices; v++) {
				double rp = ph1[v] + tilt * 0.45f * fb1[v];
				float x = readOsc(s.bank[0], sh1, s.multi[0], rp, mip1);
				fb1[v] = x; sum += x;
				if (!holding) {
					ph1[v] += (inc1[v] + fmAmt) * dir;
					if (wrap(ph1[v]) > 0 && v == 0) w1 = true;
				}
			}
			float o1 = s.chord ? sum * 0.35f : sum;
			if (w1) { eocTimer = std::max(0.001f * osr, 4.f); if (s.sync == SY_1EQ2) {} }
			if (s.sync == SY_2EQ1 && w1) ph2 = 0;
			if (s.sync == SY_1EQ2 && w2) for (auto& p : ph1) p = 0;
			if (holdArmed && w1) { holding = true; holdArmed = false; }

			float b = (s.modA == MA_COMBO) ? c.modA : o2;
			yc[k] = combine(combo, o1, b);
			y1[k] = o1; y2[k] = o2;
			if (eocTimer > 0) eocTimer -= 1;
		}
		float comb = dec1.process(yc[0], yc[1]);
		float out2 = dec2.process(y2[0], y2[1]);
		o.o1raw = y1[OS - 1]; o.o2raw = y2[OS - 1];

		// sin continua (salvo en modo LFO, donde la continua es parte de la forma)
		if (!lfo1) comb = dcBlock(comb, dcx1, dcy1);
		if (!lfo2) out2 = dcBlock(out2, dcx2, dcy2);
		// vocoder: MOD A modula, el combinador es la portadora
		if (s.modA == MA_VOCODER) {
			float acc = 0, a = vAtt;
			for (int i = 0; i < nv; i++) {
				float m = std::fabs(vm[i].process(c.modA));
				venv[i] += (m - venv[i]) * a;
				acc += vc[i].process(comb) * venv[i];
			}
			comb = acc * vgain;
		}

		// eco / resonador: tiempo = periodo del oscilador 2 con limitador de pendiente
		float x = comb;
		{
			float target = std::min(std::max(sr / std::max(f2, 0.05f), 2.f), (float) dl.size() - 3);
			dTime += (target - dTime) * dSlew;
			float l = echo / 99.f;
			int n = (int) dl.size();
			double rp = (double) dw - dTime; if (rp < 0) rp += n;
			int i0 = (int) rp; float fr = rp - i0; int i1 = (i0 + 1) % n;
			float d = dl[i0] + (dl[i1] - dl[i0]) * fr;
			float in = echo >= 99 ? 0.f : x;
			dl[dw] = in + d * (echo >= 99 ? 1.f : l * 0.98f);
			dw = (dw + 1) % n;
			x = echo > 0 ? x * (1 - l) + d * l : x;
		}
		// drive (solo con acordes): ganancia 1..3 y saturación cúbica
		if (s.chord) {
			float g = 1 + 2 * drive / 99.f, y = std::min(std::max(x * g, -1.5f), 1.5f);
			x = y - y * y * y / 6.75f;
		}
		// percusión: envolvente exponencial disparada por SYNC
		if (s.perc) {
			if (decay != lastDecay) {   // coeficiente solo cuando cambia DECAY
				lastDecay = decay;
				float dsec = decay < 25 ? 0.002f + decay / 24.f * 0.001f
				           : decay < 50 ? 0.02f + (decay - 25) / 24.f * 0.01f
				           : 0.05f * std::pow(60.f, (decay - 50) / 49.f);
				envK = std::exp(-1.f / (dsec * sr / 6.9f));
			}
			if (envRise) { env += 1.f / (0.0006f * sr); if (env >= 1) { env = 1; envRise = false; } }
			else env *= envK;
			x *= env;
		}
		if (std::fabs(x) > 1.f) x = (x > 0 ? 1.f : -1.f) * (1.f + 0.3f * std::tanh((std::fabs(x) - 1.f) / 0.3f));
		o.out1 = x * 6.f;
		o.out2 = std::min(std::max(out2, -1.3f), 1.3f) * 6.f;

		// plegador (a 2x): entrada OUT 1 o FOLD IN
		{
			float in = c.foldInConn ? c.foldIn / 5.f : o.out1 / 5.f;
			float g = std::min(std::max(c.fold, 0.f), 1.f) * 8.f, a, b;   // a 0 no suena
			if (g > 0 || foldTail > 0) {
				upF.process(in, a, b);
				o.fold = decF.process(folder(a * g), folder(b * g)) * 5.f;
				foldTail = g > 0 ? 64 : foldTail - 1;   // vacía los filtros antes de dormir
			}
		}

		// salida PULSE
		bool p1 = o.o1raw > 0, p2 = o.o2raw > 0, pv = false;
		switch (s.pulse) {
		case PU_O1: pv = p1; break;
		case PU_EOC: pv = eocTimer > 0; break;
		case PU_O2: pv = p2; break;
		case PU_NO2: pv = o.o2raw < 0; break;
		case PU_OR: pv = p1 || p2; break;
		case PU_AND: pv = p1 && p2; break;
		case PU_XOR: pv = p1 != p2; break;
		default: pv = glitchBit; break;
		}
		o.pulse = pv ? 5.f : 0.f;
		o.eoc = eocTimer > 0;
		return o;
	}
	// plegado tipo triángulo con esquinas suaves (un pliegue a partir de ±1)
	static float folder(float x) {
		float t = 0.25f * x + 0.25f;
		t -= std::floor(t);
		float y = 4 * std::fabs(t - 0.5f) - 1;   // triángulo -1..1, pendiente 1 cerca de 0
		y = -y;
		return 1.5f * y - 0.5f * y * y * y;
	}
};

}  // namespace gemina
