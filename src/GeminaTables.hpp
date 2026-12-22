// Metcha Gemina: wavetables propias, generadas al arrancar (no se copia ningún
// firmware). 128 bancos x 8 ondas x 512 muestras, cada onda con 9 versiones
// limitadas en banda (mipmaps) para que no haya aliasing al subir de tono.
#pragma once
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace gemina {

static const int WN = 512;      // muestras por onda
static const int NW = 8;        // ondas por banco
static const int NB = 128;       // bancos (32 familias x 4)
static const int NMIP = 9;      // niveles: armónicos <= 256 >> nivel
static const int WS = WN + 1;   // +1 muestra de guarda para interpolar

struct Rng {
	uint32_t s;
	explicit Rng(uint32_t seed) : s(seed * 2654435761u + 12345u) {}
	float uni() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s >> 8) * (1.f / 16777216.f); }
	float bi() { return uni() * 2.f - 1.f; }
};

inline void fft(std::vector<std::complex<double>>& a, bool inv) {
	int n = (int) a.size();
	for (int i = 1, j = 0; i < n; i++) {
		int bit = n >> 1;
		for (; j & bit; bit >>= 1) j ^= bit;
		j ^= bit;
		if (i < j) std::swap(a[i], a[j]);
	}
	for (int len = 2; len <= n; len <<= 1) {
		double ang = 2 * M_PI / len * (inv ? 1 : -1);
		std::complex<double> wl(std::cos(ang), std::sin(ang));
		for (int i = 0; i < n; i += len) {
			std::complex<double> w(1);
			for (int j = 0; j < len / 2; j++) {
				auto u = a[i + j], v = a[i + j + len / 2] * w;
				a[i + j] = u + v; a[i + j + len / 2] = u - v; w *= wl;
			}
		}
	}
	if (inv) for (auto& x : a) x /= n;
}

static const char* FAMILY[32] = {"Basic", "Harm", "Formt", "PWM", "FM", "Sync", "Fold", "Grain",
                                 "Bits", "Chip", "Organ", "Metal", "Reso", "Noise", "Phase", "Vox",
                                 "Strng", "LFO", "Vint","Glass","Choir","Brass","Reed","Acid","Drone","Spect","Digit","Pluck","Organx","Sub","Hybrd","Chaos"};

// Una muestra de la onda w (0..7) del banco de familia f, variante v (0..3), en t (0..1)
inline double gen(int f, int v, int w, double t, Rng& rng, const std::vector<double>& rnd) {
	const double P = 2 * M_PI;
	double x = 0, ww = w / 7.0;
	switch (f) {
	case 0: { // Basic: seno -> triángulo -> sierra -> cuadrada -> pulsos
		double s = std::sin(P * t), tri = 1 - 4 * std::fabs(t - 0.5), saw = 1 - 2 * t, sq = t < 0.5 ? 1 : -1;
		double seq[8] = {s, tri, 0.5 * (tri + saw), saw, 0.5 * (saw + sq), sq, t < 0.3 ? 1. : -1., t < 0.12 ? 1. : -1.};
		x = seq[w];
		if (v > 0) x = std::tanh(x * (1 + v * 1.2)) / std::tanh(1 + v * 1.2);
		break;
	}
	case 1: { // Harm: aditiva con pendiente espectral variable
		double slope = 2.2 - ww * 1.7;
		for (int k = 1; k <= 64; k++) {
			if (v == 1 && k % 2 == 0) continue;            // solo impares
			if (v == 2 && k > 1 && k % 3 == 0) continue;   // sin múltiplos de 3
			double a = std::pow(k, -slope);
			if (v == 3) a *= 0.5 + 0.5 * std::cos(k * 0.6 * (1 + ww * 2));
			x += a * std::sin(P * k * t);
		}
		break;
	}
	case 2: case 15: { // Formt / Vox: armónicos con picos de formante (vocales)
		static const double F[5][3] = {{730, 1090, 2440}, {530, 1840, 2480}, {270, 2290, 3010}, {570, 840, 2410}, {300, 870, 2240}};
		double pos = ww * 4, fr = pos - std::floor(pos); int a = (int) pos, b = a < 4 ? a + 1 : 4;
		double f0 = (f == 2 ? 110.0 : 70.0) * (1 + 0.35 * v);
		for (int k = 1; k <= 120; k++) {
			double hz = k * f0, amp = 0;
			for (int j = 0; j < 3; j++) {
				double fc = F[a][j] * (1 - fr) + F[b][j] * fr, bw = (f == 2 ? 90.0 : 60.0) * (1 + j);
				amp += std::exp(-0.5 * (hz - fc) * (hz - fc) / (bw * bw)) / (1 + j * 0.8);
			}
			x += (amp + 0.02 / k) * std::sin(P * k * t + (f == 15 ? k * 0.7 : 0));
		}
		break;
	}
	case 3: { // PWM
		double pw = 0.5 - ww * 0.46;
		x = t < pw ? 1 : -1;
		if (v >= 2) x = 0.6 * x + 0.4 * (1 - 2 * t);
		if (v % 2) x = (t < pw ? 1 : -1) * (v == 3 ? (1 - t) : 1);
		break;
	}
	case 4: { // FM de 2 operadores
		static const int R[4] = {1, 2, 3, 5};
		double I = ww * (2.0 + v * 1.5);
		x = std::sin(P * t + I * std::sin(P * R[v] * t));
		break;
	}
	case 5: { // Sync: sierra sincronizada con ventana
		double ratio = 1 + ww * (2 + v * 2.5), ph = std::fmod(t * ratio, 1.0);
		x = (v % 2 ? std::sin(P * ph) : (1 - 2 * ph)) * (v >= 2 ? (1 - t) : 1);
		break;
	}
	case 6: { // Fold: seno plegado
		double g = 1 + ww * (2 + v * 2), s = (v % 2 ? 1 - 4 * std::fabs(t - 0.5) : std::sin(P * t)) * g;
		x = std::sin(s * M_PI / 2);
		break;
	}
	case 7: { // Grain: armónicos aleatorios con más riqueza en cada onda
		int nh = 3 + (int) (ww * (20 + v * 12));
		for (int k = 1; k <= nh; k++) x += rnd[k] / std::sqrt(k) * std::sin(P * k * t + rnd[64 + k] * 3);
		break;
	}
	case 8: { // Bits: seno/sierra cuantizados
		double lv = std::pow(2, 7 - w * 0.85), s = v < 2 ? std::sin(P * t) : 1 - 2 * t;
		if (v % 2) s = std::sin(P * t + std::sin(P * 2 * t));
		x = std::round(s * lv) / lv;
		break;
	}
	case 9: { // Chip: pulsos de 4 bits y triángulo escalonado
		static const double D[4] = {0.125, 0.25, 0.5, 0.75};
		if (w < 4) x = t < D[(w + v) % 4] ? 1 : -1;
		else { double tri = 1 - 4 * std::fabs(t - 0.5); x = std::round(tri * (2 + (w - 4) * (v + 1))) / (2 + (w - 4) * (v + 1)); }
		break;
	}
	case 10: { // Organ: registros (drawbars)
		static const int H[9] = {1, 2, 3, 4, 6, 8, 10, 12, 16};
		for (int k = 0; k < 9; k++) {
			double d = 0.5 + 0.5 * std::sin(k * (1.3 + v * 0.7) + ww * 5);
			if (k == 0) d = 1;
			x += d * std::sin(P * H[k] * t);
		}
		break;
	}
	case 11: { // Metal: parciales altos y dispersos
		for (int k = 1; k <= 6; k++) {
			int h = 1 + (int) std::round(k * k * (1.5 + v) * (0.3 + ww));
			x += std::sin(P * h * t + k) / k;
		}
		break;
	}
	case 12: { // Reso: sierra con pico resonante que sube
		double peak = 2 + ww * (10 + v * 10), q = 1.5 + v;
		for (int k = 1; k <= 96; k++) {
			double a = 1.0 / k * (1 + 6 * std::exp(-0.5 * (k - peak) * (k - peak) / (q * q)));
			x += a * std::sin(P * k * t);
		}
		break;
	}
	case 13: { // Noise: ruido periódico filtrado (más claro en cada onda)
		int nh = 8 + (int) (ww * (40 + v * 60));
		for (int k = 1; k <= nh && k < 250; k++) x += rnd[128 + k] * std::sin(P * k * t + rnd[384 + k % 120] * 3) / std::pow(k, 0.3);
		break;
	}
	case 14: { // Phase: distorsión de fase (estilo CZ)
		double d = 0.5 - ww * 0.48, ph = t < d ? 0.5 * t / d : 0.5 + 0.5 * (t - d) / (1 - d);
		if (v == 1) ph = std::fmod(t * (1 + ww * 4), 1.0) * (1 - t) + t * 0;
		if (v == 2) ph = std::pow(t, 1 + ww * 4);
		x = v == 3 ? std::cos(P * ph) * (1 - t) : std::cos(P * ph);
		break;
	}
	case 16: { // Strng: cuerda frotada (rica, brillante, con resonancias de caja)
		static const double BODY[4][3] = {{280, 520, 1150}, {200, 450, 950}, {380, 720, 1500}, {240, 610, 2100}};
		double f0 = 98.0 + 30.0 * v, bright = 1.45 - ww * 0.75;   // presión del arco
		int pos = 9 - w;                                            // punto de frotado: hueco en múltiplos
		for (int k = 1; k <= 140; k++) {
			double hz = k * f0, a = std::pow(k, -bright), body = 0.35;
			for (int j = 0; j < 3; j++) body += std::exp(-0.5 * std::pow((hz - BODY[v][j]) / (60.0 + 40 * j), 2)) * (1.4 - 0.3 * j);
			if (pos > 1 && k % pos == 0) a *= 0.25;
			x += a * body * std::sin(P * k * t + (k % 2 ? 0 : 0.3 * v));
		}
		break;
	}
	case 17: { // LFO: formas para modulación (rampa, picos, escalones, rebotes)
		double tri = 1 - 4 * std::fabs(t - 0.5), saw = 1 - 2 * t;
		switch ((w + v * 2) % 8) {
		case 0: x = std::sin(P * t); break;
		case 1: x = tri; break;
		case 2: x = -saw; break;
		case 3: x = saw; break;
		case 4: x = t < 0.5 ? 1 : -1; break;
		case 5: x = 2 * std::exp(-6 * t) - 1; break;                                  // decaimiento
		case 6: { int st = (int) (t * 8); x = rnd[200 + st + v * 8]; break; }            // muestreo aleatorio
		default: x = 2 * std::fabs(std::sin(P * 2 * t * (1 + t))) * (1 - t) - 0.6; break; // rebotes
		}
		if (v >= 2) x = std::tanh(x * (v == 2 ? 2.5 : 0.7)) / std::tanh(v == 2 ? 2.5 : 0.7);
		break;
	}
 default: {
  const double a=P*t, u=ww, r=v+1, z=std::sin(a);
  switch(f) {
   case 18: x=std::tanh((1+r*.5)*(z+(1-2*t)*(.2+u)+.14*std::sin(2*a))); break;
   case 19: x=z+.48*std::sin((4+r)*a+u*std::sin(3*a))+.24*std::sin((10+v*3)*a); break;
   case 20: for(int k=1;k<40;k++) x+=std::sin(k*a)*(.35/k+std::exp(-std::pow((k-3-r-u*6)/1.8,2))+.4*std::exp(-std::pow((k-14-r+u*5)/2,2))); break;
   case 21: x=std::tanh((1+u*5)*(z+.35*std::sin(2*a)+r*.14*(1-2*t))); break;
   case 22: for(int k=1;k<36;k+=2) x+=std::sin(k*a+.15*v)*std::pow(k,-1.7+u)*(1+.6*std::cos(k*r)); break;
   case 23: x=1-2*t+.7*std::sin(a*(3+v*2)+u*8*z)*std::exp(-t*3); break;
   case 24: x=z+.7*std::sin(2*a+u*std::sin(a*r))+.3*std::cos(a*(r+3)); break;
   case 25: for(int k=1;k<=48;k++) x+=std::sin(k*a+rnd[k]*r)*(.2/k+std::exp(-std::pow((k-2-u*29-v)/3,2))); break;
   case 26: x=std::round((3+r)*std::sin(a+u*3*std::sin(a*(r+1))))/(3+r); break;
   case 27: for(int k=1;k<48;k++) x+=std::sin(k*a)*std::sin(k*P/(5+r))*std::exp(-k*(.3-.27*u)); break;
   case 28: x=std::sin(a+.3*std::cos(2*a))+.45*std::cos(3*a+u*std::sin(r*a))+.15*std::sin((5+r)*a); break;
   case 29: x=std::tanh(z*(1+u*r))+.15*std::sin((r+1)*a); break;
   case 30: x=(1-u)*(1-2*t)+u*std::sin(a+r*std::sin(3*a))+.12*std::sin(r*a); break;
   case 31: x=std::sin(a+(1+u*4)*std::sin(a*(r+2)+r*std::cos(7*a)))+.12*rnd[int(t*64)]; break;
  }
  break;
 }
 }
 (void) rng;
	return x;
}

struct Tables {
	std::vector<float> data;     // [NB][NW][NMIP][WS]
	char names[NB][8];
	bool built = false;

	const float* get(int b, int w, int m) const { return &data[(((size_t) b * NW + w) * NMIP + m) * WS]; }

	void build(const float* wav=nullptr) {
		if (built) return;
		int count=wav?1:NB;
  data.assign((size_t) count * NW * NMIP * WS, 0.f);
		std::vector<std::complex<double>> spec(WN), tmp(WN);
		for (int b = 0; b < count; b++) {
			int f = b / 4, v = b % 4;
			std::snprintf(names[b], 8, "%s%d", FAMILY[f], v + 1);
			Rng rng(b + 1);
			std::vector<double> rnd(512);
			for (auto& r : rnd) r = rng.bi();
			for (int w = 0; w < NW; w++) {
				for (int i = 0; i < WN; i++) spec[i] = wav ? wav[w*WN+i] : gen(f, v, w, (double) i / WN, rng, rnd);
				fft(spec, false);
				spec[0] = 0;   // sin continua
				for (int m = 0; m < NMIP; m++) {
					int hmax = (WN / 2) >> m;
					for (int k = 0; k < WN; k++) {
						int h = k <= WN / 2 ? k : WN - k;
						tmp[k] = (h > 0 && h < hmax) ? spec[k] : 0.0;
					}
					fft(tmp, true);
					float* dst = &data[(((size_t) b * NW + w) * NMIP + m) * WS];
					for (int i = 0; i < WN; i++) dst[i] = (float) tmp[i].real();
					dst[WN] = dst[0];
				}
			}
			// normaliza el banco entero por el pico del nivel 0 de cada onda
			for (int w = 0; w < NW; w++) {
				float pk = 1e-6f;
				const float* s = get(b, w, 0);
				for (int i = 0; i < WN; i++) pk = std::fmax(pk, std::fabs(s[i]));
				for (int m = 0; m < NMIP; m++) {
					float* d = &data[(((size_t) b * NW + w) * NMIP + m) * WS];
					for (int i = 0; i < WS; i++) d[i] /= pk;
				}
			}
		}
		built = true;
	}
};

inline Tables& tables() {
	static Tables t;
	// Guardia estática C++11: una única construcción incluso con instancias concurrentes.
	static const bool initialized = (t.build(), true);
	(void)initialized;
	return t;
}

}  // namespace gemina
