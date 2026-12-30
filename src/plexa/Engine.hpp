// Motor de Plexa: reloj, pasos, curvas, seis ranuras y dos caminos. Sin dependencias de Rack.
#pragma once
#include "Fx.hpp"
#include "Shape.hpp"
#include <atomic>
#include <array>

namespace plexa {

static const int SLOTS = 6, MAX_STEPS = 32, BLOCK = 16;

struct Division { const char* name; double beats; };
static const Division DIVISIONS[] = {
	{"8 BARS", 32}, {"4 BARS", 16}, {"2 BARS", 8}, {"1 BAR", 4}, {"1/2 D", 3}, {"1/2", 2}, {"1/4 D", 1.5},
	{"1/2 T", 4/3.0}, {"1/4", 1}, {"1/8 D", .75}, {"1/4 T", 2/3.0}, {"1/8", .5}, {"1/16 D", .375},
	{"1/8 T", 1/3.0}, {"1/16", .25}, {"1/16 T", 1/6.0}, {"1/32", .125}
};
static const int DIVISION_COUNT = sizeof(DIVISIONS) / sizeof(*DIVISIONS);
inline int rateDivision(float knob) { return choice(knob, DIVISION_COUNT); }
inline float rateHz(float knob) { return fastExp2(-7 + 13 * knob); }
static const Division STEP_SIZES[] = {{"1/4", 1}, {"1/8", .5}, {"1/8 T", 1/3.0}, {"1/16", .25}, {"1/16 T", 1/6.0}, {"1/32", .125}};
static const int STEP_SIZE_COUNT = 6;

enum CurveMode { SYNC, TRIG, ONE_SHOT, FREE, CURVE_MODES };
static const char* const MODE_NAMES[] = {"SYNC", "TRIG", "ONE", "FREE"};
enum Path { PATH_A, PATH_B, PATH_BOTH };
enum Join { STRAIGHT, CROSS, BLEND };
// Destinos de la curva y del CV: P1, P2, P3, MIX; el CV además DEPTH.
static const int TARGETS = 4, CV_TARGETS = 5;

// Copia de la curva para el hilo de audio.
struct AudioShape {
	Point p[MAX_POINTS];
	int n = 2;
	void set(const Shape& s) {
		n = s.p.size();
		std::copy(s.p.begin(), s.p.end(), p);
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
		state.store(IDLE);
		return true;
	}
};

// A complete active-effect bank, published without locks or allocations in audio.
struct AudioCurves {
	int effect = -1, target = 0;
	AudioShape shape[TARGETS];
	float depth[TARGETS] = {};
};
// Single producer / single consumer triple buffer. A newer edit replaces a
// pending one, but neither side ever touches the other's current buffer.
struct CurveMailbox {
	AudioCurves buffers[3];
	std::atomic<int> middle{1};
	int writer = 2, reader = 0;
	AudioCurves& writing() { return buffers[writer]; }
	void publish() { writer = middle.exchange(writer | 4) & 3; }
	const AudioCurves& read(bool& changed) {
		changed = (middle.load(std::memory_order_acquire) & 4) != 0;
		if (changed) reader = middle.exchange(reader) & 3;
		return buffers[reader];
	}
};

// Posición musical en negras, enganchada a los pulsos de CLOCK.
struct BeatClock {
	double pulses = -1, inside = 0; // último pulso recibido y fracción hasta el siguiente
	double period = .5, sincePulse = 0;
	bool measured = false;
	double sinceReset = 1;

	void reset() {
		// El pulso que llega junto al reset (hasta 1 ms después) es el pulso cero.
		pulses = 0;
		inside = 0;
		sinceReset = 0;
	}
	double beats(int ppqn) const { return std::max(0.0, pulses + inside) / ppqn; }
	double beatSeconds(int ppqn, double bpm) const { return measured ? period * ppqn : 60 / bpm; }
	// pulse: ha llegado un pulso. external: hay cable en CLOCK. Si no, manda bpm.
	void step(double dt, bool external, bool pulse, int ppqn, double bpm, bool didReset) {
		if (didReset) reset();
		else sinceReset += dt;
		if (!external) {
			if (pulses < 0) pulses = 0;
			inside += dt * bpm / 60 * ppqn;
			if (inside >= 1) {
				double whole = std::floor(inside);
				pulses += whole;
				inside -= whole;
			}
			measured = false;
			sincePulse = 0;
			return;
		}
		sincePulse += dt;
		if (pulse) {
			if (sincePulse > 1e-3 && sincePulse < 10) {
				period = sincePulse;
				measured = true;
			}
			if (sinceReset > 1e-3) pulses += 1;
			inside = 0;
			sincePulse = 0;
		}
		else if (pulses >= 0) {
			// Tras el primer pulso aún no hay tempo medido: se supone el interno.
			if (!measured) period = 60 / (bpm * ppqn);
			// Si el reloj se para, todo espera justo antes del siguiente pulso.
			inside = std::min(inside + dt / period, .999999);
		}
	}
};

// Patrón de pasos. Lo escriben la interfaz y el botón VARY; lo lee el audio.
struct Pattern {
	std::atomic<uint8_t> level[SLOTS][MAX_STEPS]; // probabilidad, 0..100
	std::atomic<uint32_t> flipped[SLOTS];         // variación: pasos invertidos
	std::atomic<bool> locked[SLOTS];
	Pattern() {
		for (int i = 0; i < SLOTS; i++) {
			for (auto& l : level[i]) l = 100;
			flipped[i] = 0;
			locked[i] = false;
		}
	}
	int chance(int slot, int step) const {
		int v = level[slot][step].load(std::memory_order_relaxed);
		if (flipped[slot].load(std::memory_order_relaxed) >> step & 1) v = v ? 0 : 100;
		return v;
	}
	// Fija la variación de una fila como si se hubiera dibujado a mano.
	void bake(int slot) {
		for (int i = 0; i < MAX_STEPS; i++) level[slot][i] = chance(slot, i);
		flipped[slot] = 0;
	}
	template <class Random> void vary(float amount, Random random) {
		for (int i = 0; i < SLOTS; i++) {
			if (locked[i]) continue;
			uint32_t bits = 0;
			for (int k = 0; k < MAX_STEPS; k++) if (random() < amount) bits |= 1u << k;
			flipped[i] = bits;
		}
	}
};

// Paso absoluto que suena en una posición; swing 0,5 = recto.
inline long long stepAt(double beats, double size, double swing) {
	double p = beats / size + 1e-7, pair = std::floor(p / 2);
	return (long long) pair * 2 + (p - pair * 2 >= swing * 2);
}

struct SlotSettings {
	int fx = FILTER, path = PATH_BOTH, mode = SYNC, target = 0, cvTarget = 0;
	bool on = true, freeTime = false;
	float p[3] = {.5f, .5f, .5f}, mix = 1, depth = 0, rate = .5f; // rate: mando 0..1
	float cv = 0;       // ya dividido entre 10 V
	bool gate = false;  // jack GATE en alto
	bool returned = true; // hay cable en RTN (si no, EXT envía y deja pasar)
};

struct Slot {
	Fx fx;
	AudioShape shape;
	ShapeMailbox mailbox;
	CurveMailbox curves;
	int segments[TARGETS] = {};
	SlotSettings set;
	bool stepOpen = false, open = false;
	double phase = 0, captureBeat = 0;
	bool finished = false;
	int segment = 0;
	float curve = 0;
	float mixNow = 1, mixInc = 0;
	float gain = 0;        // apertura, con rampa
	float swap = 1;        // fundido al cambiar de efecto
	bool primed = false, asleep = true;
	int quiet = 0;
	float peak = 0;
	f4 lanes = {};         // 1 en los carriles que pasan por la ranura
	f4 lanesInc = {};

	static float readShape(const AudioShape& shape, int& segment, float x) {
		if (segment > shape.n - 2 || x < shape.p[segment].x) segment = 0;
		while (segment < shape.n - 2 && x >= shape.p[segment + 1].x) segment++;
		return segmentValue(shape.p[segment], shape.p[segment + 1], x);
	}
	float read(float x) { return readShape(shape, segment, x); }

	// Una vez por bloque.
	void control(double beats, double beatDelta, double beat, double dt, bool restarted, int n) {
		mailbox.take(shape);
		if (asleep) { // dormida no recorre las rampas muestra a muestra
			mixNow += mixInc * n;
			lanes += lanesInc * float(n);
		}
		bool wasOpen = open;
		open = set.on && (stepOpen || set.gate);
		bool opened = open && !wasOpen;

		// Curva
		double cycle = DIVISIONS[rateDivision(set.rate)].beats;
		if (set.mode == SYNC) {
			phase = beats / cycle;
			phase -= std::floor(phase);
		}
		else if (restarted || (opened && set.mode != FREE)) {
			phase = 0;
			finished = false;
		}
		else if (!(finished && set.mode == ONE_SHOT)) {
			finished = false;
			phase += set.mode == FREE ? std::min(.5, rateHz(set.rate) * dt * n) : beatDelta / cycle;
			if (phase >= 1) {
				if (set.mode == ONE_SHOT) {
					phase = 1;
					finished = true;
				}
				else phase -= std::floor(phase);
			}
		}
		bool changed;
		const auto& bank = curves.read(changed);
		if (changed) for (auto& index : segments) index = 0;
		bool independent = bank.effect >= 0;
		bool matching = bank.effect == set.fx;
		int target = matching ? bank.target : set.target;
		curve = matching ? readShape(bank.shape[target], segments[target], float(phase))
			: independent ? 0.f : read(float(phase));

		// Cambio de efecto: se funde a la señal limpia, se cambia y se vuelve.
		if (set.fx != fx.type) {
			if (swap <= 0 || asleep) {
				fx.setType(set.fx);
				swap = 0;
				quiet = 0;
			}
		}
		if (opened && asleep) {
			asleep = false;
			quiet = 0;
			// El coro y el tono conservan su memoria; el eco y la reverb ya están en silencio.
			if (fx.type != CHORUS && fx.type != PITCH) fx.reset();
			else if (fx.type == CHORUS) fx.c[4] = 0; // la realimentación entra poco a poco
		}
		if (opened && fx.type == STUTTER) {
			captureBeat = beats;
			fx.capture();
		}
		// Si se queda abierto, el repetidor renueva lo grabado cada compás.
		if (fx.type == STUTTER && (beats - captureBeat >= 4 || beats < captureBeat)) {
			captureBeat = beats;
			fx.capture();
		}

		float depth = set.depth, mix = set.mix, p[3] = {set.p[0], set.p[1], set.p[2]};
		if (set.cvTarget != 4) (set.cvTarget == 3 ? mix : p[set.cvTarget]) += set.cv;
		if (matching) {
			for (int t = 0; t < TARGETS; t++) {
				// The panel knob edits the selected lane. During a selection change,
				// use the published depth until the control and bank agree.
				float d = t == target && set.target == target ? depth : bank.depth[t];
				if (t == target && set.cvTarget == 4) d = clampf(d + set.cv, -1, 1);
				if (d == 0) continue;
				float v = t == target ? curve : readShape(bank.shape[t], segments[t], float(phase));
				(t == 3 ? mix : p[t]) += d * v;
			}
		}
		else if (!independent) {
			if (set.cvTarget == 4) depth = clampf(depth + set.cv, -1, 1);
			(set.target == 3 ? mix : p[set.target]) += depth * curve;
		}
		for (auto& x : p) x = clamp1(x);
		mix = clamp1(mix);
		if (!primed) mixNow = mix;
		mixInc = (mix - mixNow) * .45f / n;
		f4 want = set.path == PATH_A ? f4{1, 1, 0, 0} : set.path == PATH_B ? f4{0, 0, 1, 1} : all(1);
		if (!primed) lanes = want;
		lanesInc = (want - lanes) * (.2f / n);
		primed = true;
		if (!asleep) fx.control(p, beat, set.freeTime, n);

		// A dormir: cerrado del todo y sin cola audible.
		if (!asleep && !open && gain <= 0) {
			quiet = !FX[fx.type].tail || peak < 1e-5f ? quiet + n : 0;
			int patience = !FX[fx.type].tail ? 0 : fx.type == DELAY ? fx.mask : int(fx.sampleRate * .3f);
			if (quiet > patience) asleep = true;
		}
		peak = 0;
	}

	// external/returned: envío y retorno, solo en la ranura EXT que tiene los conectores.
	f4 process(f4 x, float ramp, bool ownsLoop, f4* send, f4 returned) {
		mixNow += mixInc;
		lanes += lanesInc;
		gain = open ? std::min(1.f, gain + ramp) : std::max(0.f, gain - ramp);
		bool changing = set.fx != fx.type;
		if (changing) swap = std::max(0.f, swap - ramp);
		else if (swap < 1 && fx.ready()) swap = std::min(1.f, swap + ramp);
		bool tail = FX[fx.type].tail;
		f4 wet;
		if (fx.type == EXT) {
			for (int k = 0; k < 8; k++) fx.c[k] += fx.inc[k];
			if (!ownsLoop) return x;
			*send = x * (fx.c[0] * gain);
			if (!set.returned) return x;
			wet = Fx::widen(returned * fx.c[1], fx.c[2]);
		}
		else wet = fx.process(tail ? x * gain : x);
		f4 y;
		float m = mixNow * swap;
		if (tail) {
			f4 a = vabs(wet);
			peak = std::max(peak, std::max(std::max(a[0], a[1]), std::max(a[2], a[3])));
			y = wet * m - x * (m * gain);
		}
		else y = (wet - x) * (m * gain);
		return x + y * lanes;
	}
	// Un valor no finito no debe quedarse dentro.
	void rescue() {
		fx.reset();
		gain = 0;
		primed = false;
	}
};

struct Settings {
	int join[SLOTS - 1] = {};
	float balance = .5f, mix = 1, level = 1;
	int steps = 32, stepSize = 3, ppqn = 1;
	float swing = .5f, bpm = 120;
	bool external = false;
};

struct Engine {
	Slot slot[SLOTS];
	Pattern pattern;
	Settings set;
	BeatClock clock;
	int tick = 0;
	double beats = 0, lastBeats = 0;
	long long absolute = -1;
	int step = 0;
	bool pendingReset = false, primed = false;
	float dt = 1 / 48000.f, ramp = .01f;
	float joins[SLOTS - 1][2] = {}, joinInc[SLOTS - 1][2] = {}; // cruce y mezcla
	float joined[SLOTS - 1] = {}; // cuánto pasa al otro camino
	bool joining = true;          // alguna unión se está moviendo
	float balance = .5f, balanceInc = 0, mix = 1, mixInc = 0, level = 1, levelInc = 0;
	int loopOwner = -1;
	f4 send = {};
	uint32_t seed = 0x9e3779b9;

	void setSampleRate(float sr) {
		dt = 1 / sr;
		ramp = 1 / (.003f * sr);
		for (int i = 0; i < SLOTS; i++) {
			slot[i].fx.setSampleRate(sr);
			slot[i].fx.noise = seed + i * 7919;
			slot[i].asleep = true;
			slot[i].open = false;
			slot[i].gain = 0;
			slot[i].primed = false;
		}
	}
	float random() {
		seed ^= seed << 13;
		seed ^= seed >> 17;
		seed ^= seed << 5;
		return (seed >> 8) * (1.f / 16777216);
	}
	double beatSeconds() const { return clock.beatSeconds(set.ppqn, set.bpm); }

	bool wantsControl() const { return tick == 0; }
	// Lee los ajustes (ya escritos en set y slot[].set) una vez por bloque.
	void control() {
		beats = clock.beats(set.ppqn);
		bool restarted = pendingReset;
		pendingReset = false;
		double delta = std::max(0.0, beats - lastBeats);
		if (restarted) {
			absolute = -1;
			delta = 0;
		}
		lastBeats = beats;
		long long now = stepAt(beats, STEP_SIZES[set.stepSize].beats, set.swing);
		if (now != absolute) {
			absolute = now;
			step = int(now % std::max(1, set.steps));
			for (int i = 0; i < SLOTS; i++) {
				int c = pattern.chance(i, step);
				slot[i].stepOpen = c >= 100 || (c > 0 && random() * 100 < c);
			}
		}
		double beat = std::max(.02, std::min(20.0, beatSeconds()));
		loopOwner = -1;
		for (int i = 0; i < SLOTS; i++) {
			slot[i].control(beats, delta, beat, dt, restarted, BLOCK);
			if (loopOwner < 0 && slot[i].fx.type == EXT && !slot[i].asleep) loopOwner = i;
		}
		float k = primed ? .2f : 1;
		auto glide = [&](float& now, float& inc, float to) {
			if (!primed) now = to;
			inc = (to - now) * k / BLOCK;
		};
		joining = false;
		for (int i = 0; i < SLOTS - 1; i++) {
			glide(joins[i][0], joinInc[i][0], set.join[i] == CROSS);
			glide(joins[i][1], joinInc[i][1], set.join[i] == BLEND);
			for (int k = 0; k < 2; k++) if (std::fabs(joinInc[i][k]) < 1e-9f) {
				joins[i][k] = set.join[i] == (k ? BLEND : CROSS);
				joinInc[i][k] = 0;
			}
			else joining = true;
			joined[i] = joins[i][0] + .5f * joins[i][1];
		}
		glide(balance, balanceInc, set.balance);
		glide(mix, mixInc, set.mix);
		glide(level, levelInc, set.level);
		primed = true;
	}

	// in: izquierda y derecha, ±1 = ±5 V. returned: retorno externo, A y B.
	void process(float left, float right, f4 returned, bool pulse, bool reset, float* outLeft, float* outRight) {
		clock.step(dt, set.external, pulse, set.ppqn, set.bpm, reset);
		pendingReset |= reset;
		if (tick == 0) control();
		if (++tick >= BLOCK) tick = 0;

		f4 dry = f4{left, right, left, right}, x = dry;
		send = all(0);
		for (int i = 0; i < SLOTS; i++) {
			if (slot[i].asleep) slot[i].fx.idle(x);
			else x = slot[i].process(x, ramp, i == loopOwner, &send, returned);
			if (i == SLOTS - 1) break;
			if (joining) {
				for (int k = 0; k < 2; k++) joins[i][k] += joinInc[i][k];
				joined[i] = joins[i][0] + .5f * joins[i][1];
			}
			if (joined[i] > 1e-5f) x += (swapPaths(x) - x) * joined[i];
		}
		balance += balanceInc;
		mix += mixInc;
		level += levelInc;
		float l = x[0] + (x[2] - x[0]) * balance, r = x[1] + (x[3] - x[1]) * balance;
		l = (left + (l - left) * mix) * level;
		r = (right + (r - right) * mix) * level;
		if (!(std::fabs(l) < 1e4f && std::fabs(r) < 1e4f)) { // también atrapa NaN
			for (auto& s : slot) s.rescue();
			l = r = 0;
		}
		*outLeft = l;
		*outRight = r;
	}
};

} // namespace plexa
