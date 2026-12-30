// Motor de los cuatro LFO. Sin dependencias de Rack: se prueba en tests/engine.cpp.
#pragma once
#include "Shape.hpp"
#include <atomic>
#include <string>

namespace quaterna {

enum Mode { FREE, TRIG, ONE_SHOT };

struct Division { const char* name; double beats; };
static const Division DIVISIONS[] = {
	{"8 BARS", 32}, {"4 BARS", 16}, {"2 BARS", 8}, {"1 BAR", 4}, {"1/2 D", 3}, {"1/2", 2}, {"1/4 D", 1.5},
	{"1/2 T", 4/3.0}, {"1/4", 1}, {"1/8 D", .75}, {"1/4 T", 2/3.0}, {"1/8", .5}, {"1/16 D", .375},
	{"1/8 T", 1/3.0}, {"1/16", .25}, {"1/16 T", 1/6.0}, {"1/32", .125}
};
static const int DIVISION_COUNT = sizeof(DIVISIONS) / sizeof(*DIVISIONS);
static const float RATE_MIN = -7.f, RATE_MAX = 7.f; // octavas alrededor de 1 Hz

// Mando RATE (0..1 en ambos modos).
inline float rateOctaves(float knob) { return RATE_MIN + (RATE_MAX - RATE_MIN) * knob; }
inline int rateDivision(float knob) {
	return std::max(0, std::min(DIVISION_COUNT - 1, int(std::lround(knob * (DIVISION_COUNT - 1)))));
}
inline float riseSeconds(float knob) { return 10.f * knob * knob * knob; }
inline float smoothSeconds(float knob) { return knob * knob * knob; }

// Copia de la curva para el hilo de audio.
struct AudioShape {
	Point p[MAX_POINTS];
	int n = 2;
	float inverseWidth[MAX_POINTS - 1] = {};
	void set(const Shape& s) {
		n = s.p.size();
		std::copy(s.p.begin(), s.p.end(), p);
		for (int i = 0; i + 1 < n; i++) {
			float w = p[i + 1].x - p[i].x;
			inverseWidth[i] = w > 0 && std::isfinite(1.f / w) ? 1.f / w : 0.f;
		}
	}
};

// Buzón de una sola plaza: la interfaz escribe, el audio lee, y ninguno espera al otro.
struct ShapeMailbox {
	enum State { IDLE, WRITING, READY, READING };
	std::atomic<int> state{IDLE};
	AudioShape slot;
	bool post(const Shape& s) {
		int expected = IDLE;
		if (!state.compare_exchange_strong(expected, WRITING)) {
			expected = READY;
			if (!state.compare_exchange_strong(expected, WRITING)) return false;
		}
		slot.set(s);
		state.store(READY);
		return true;
	}
	bool take(AudioShape& out) {
		if (state.load(std::memory_order_relaxed) != READY) return false;
		int expected = READY;
		if (!state.compare_exchange_strong(expected, READING)) return false;
		out.n = slot.n;
		std::copy(slot.p, slot.p + slot.n, out.p);
		std::copy(slot.inverseWidth, slot.inverseWidth + slot.n - 1, out.inverseWidth);
		state.store(IDLE);
		return true;
	}
};

// Posición musical en negras, enganchada a los pulsos de CLOCK.
struct BeatClock {
	double pulses = -1, inside = 0; // último pulso recibido y fracción hasta el siguiente
	double period = .5, sincePulse = 0;
	double delta = 0; // avance de esta muestra, en negras
	bool measured = false, hasPulse = false, wasExternal = false;
	int previousPpqn = 0;
	double sinceReset = 1;

	void reset() {
		// El pulso que llega junto al reset (hasta 1 ms después) es el pulso cero.
		pulses = 0;
		inside = 0;
		sinceReset = 0;
	}
	double beats(int ppqn) const { return std::max(0.0, pulses + inside) / ppqn; }
	// pulse: ha llegado un pulso. external: hay cable en CLOCK. Si no, manda bpm.
	void step(double dt, bool external, bool pulse, int ppqn, double bpm, bool didReset) {
		// Preserve musical position when the clock resolution changes.
		if (previousPpqn && ppqn != previousPpqn && pulses >= 0) {
			double scaled = (pulses + inside) * ppqn / previousPpqn;
			pulses = std::floor(scaled);
			inside = scaled - pulses;
		}
		if (external != wasExternal || ppqn != previousPpqn) {
			measured = hasPulse = false;
			sincePulse = 0;
			wasExternal = external;
			previousPpqn = ppqn;
		}
		double before = beats(ppqn);
		if (didReset) {
			reset();
			before = 0;
		}
		else sinceReset += dt;
		if (!external) {
			if (pulses < 0) pulses = 0;
			inside += dt * bpm / 60 * ppqn;
			double whole = std::floor(inside);
			pulses += whole;
			inside -= whole;
			measured = false;
			sincePulse = 0;
		}
		else {
			sincePulse += dt;
			if (pulse) {
				if (hasPulse && sincePulse > 1e-3 && sincePulse < 10) {
					period = sincePulse;
					measured = true;
				}
				if (sinceReset > 1e-3) pulses += 1;
				hasPulse = true;
				inside = 0;
				sincePulse = 0;
			}
			else if (pulses >= 0) {
				// Tras el primer pulso aún no hay tempo medido: se supone el interno.
				if (!measured) period = 60 / (bpm * ppqn);
				// Si el reloj se para, el LFO espera justo antes del siguiente pulso.
				inside = std::min(inside + dt / period, .999999);
			}
		}
		delta = std::max(0.0, beats(ppqn) - before);
	}
};

struct Lfo {
	AudioShape shape;
	ShapeMailbox mailbox;
	double phase = 0;     // ciclo sin desplazar, 0..1
	double lastCycle = 0, lastBeats = 0;
	bool finished = false;
	float risen = 1;
	float s1 = 0, s2 = 0; // suavizado
	bool primed = false;
	int segment = 0;
	// Para la pantalla.
	float shownPhase = 0, shownValue = 0;

	struct Controls {
		int mode = FREE;
		bool sync = false;
		bool pingPong = false;
		double increment = 0;  // ciclos por muestra (sin sync)
		double cycleBeats = 1; // negras por ciclo (con sync)
		float offset = 0;      // fase, en ciclos
		float riseStep = 1;    // avance de la entrada gradual por muestra
		float smooth = 1;      // coeficiente del suavizado (1 = sin suavizar)
	};

	float read(float x) {
		if (segment > shape.n - 2) segment = 0;
		if (x < shape.p[segment].x) {
			// Reverse playback usually moves only one segment at a time.
			// For large phase jumps, find the last point <= x in logarithmic time.
			if (segment > 0 && x >= shape.p[segment - 1].x) --segment;
			else {
				int lo = 0, hi = segment;
				while (lo + 1 < hi) {
					int mid = lo + (hi - lo) / 2;
					if (shape.p[mid].x <= x) lo = mid;
					else hi = mid;
				}
				segment = lo;
			}
		}
		while (segment < shape.n - 2 && x >= shape.p[segment + 1].x) segment++;
		const Point& a = shape.p[segment];
		const Point& b = shape.p[segment + 1];
		// Inverse width is prepared off the audio thread; keep very narrow segments exact.
		float inv = shape.inverseWidth[segment];
		if (inv == 0.f) return segmentValue(a, b, x);
		return a.y + (b.y - a.y) * segmentCurve(clampf((x - a.x) * inv, 0, 1), a.mid, a.type);
	}
	void restart(const Controls& c) {
		phase = 0;
		lastCycle = 0;
		finished = false;
		risen = c.riseStep >= 1 ? 1 : 0;
	}
	// Devuelve la curva 0..1 ya suavizada. `end` se activa al acabar un ciclo.
	float step(const Controls& c, const BeatClock& clock, int ppqn, bool trigger, bool reset, bool& end) {
		mailbox.take(shape);
		end = false;
		bool restarted = reset || (trigger && c.mode != FREE);
		if (restarted) restart(c);
		else {
			if (trigger) risen = c.riseStep >= 1 ? 1 : 0;
			else risen = std::min(1.f, risen + c.riseStep);
			if (c.sync && c.mode == FREE) {
				double t = clock.beats(ppqn) / c.cycleBeats;
				double cycle = std::floor(t);
				end = cycle > lastCycle && c.cycleBeats == lastBeats;
				lastCycle = cycle;
				lastBeats = c.cycleBeats;
				phase = t - cycle;
			}
			else if (!finished) {
				phase += c.sync ? clock.delta / c.cycleBeats : c.increment;
				if (phase >= 1) {
					end = true;
					if (c.mode == ONE_SHOT) {
						phase = 1;
						finished = true;
					}
					else phase -= std::floor(phase);
				}
			}
			if (c.mode != ONE_SHOT) finished = false;
		}
		double at = phase + c.offset;
		if (c.mode == ONE_SHOT) at = std::max(0.0, std::min(1.0, at));
		else at -= std::floor(at);
		if (c.pingPong) at = 1.0 - std::abs(2.0 * at - 1.0);
		float x = clampf(float(at), 0, 1);
		float v = read(x);
		shownPhase = x;
		shownValue = v;
		if (c.smooth >= 1 || !primed) {
			s1 = s2 = v;
			primed = true;
		}
		else {
			s1 += c.smooth * (v - s1);
			s2 += c.smooth * (s1 - s2);
		}
		return s2;
	}
};

} // namespace quaterna
