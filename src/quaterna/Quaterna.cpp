// Metcha Quaterna: cuatro LFO gráficos.
#include "../plugin.hpp"
#include <osdialog.h>
#include "Engine.hpp"
#include "Library.hpp"
#include "layout.hpp"

namespace metcha_quaterna {
using namespace quaterna;

static const char* const THEME_NAMES[] = {"Pure", "Mono", "Grid"};
static const unsigned THEME_LED_RGB[] = {0xe9f0fa, 0xffac44, 0x62e6d5};
static const unsigned THEME_LCD_RGB[] = {0xe9f0fa, 0xffe1aa, 0x62e6d5};
static const char* const MODE_NAMES[] = {"FREE", "TRIG", "ONE"};
static const int GRIDS[] = {1, 2, 3, 4, 6, 8, 12, 16, 24, 32};
static const int CONTROL_RATE = 16; // muestras entre lecturas de mandos
static const int RATE_CV_RATE = 4; // CV de frecuencia: mayor resolución sin exp2 por muestra

struct Quaterna : Module {
	enum ParamId {
		ENUMS(RATE_PARAM, 4), ENUMS(PHASE_PARAM, 4), ENUMS(RISE_PARAM, 4), ENUMS(SMOOTH_PARAM, 4),
		ENUMS(DEPTH_PARAM, 4), ENUMS(MODE_PARAM, 4), ENUMS(SYNC_PARAM, 4), PARAMS_LEN
	};
	enum InputId {
		// Debajo de cada mando, y después la fila inferior
		ENUMS(RATE_INPUT, 4), ENUMS(PHASE_INPUT, 4), ENUMS(RISE_INPUT, 4), ENUMS(SMOOTH_INPUT, 4), ENUMS(DEPTH_INPUT, 4),
		ALL_RATE_INPUT, CLOCK_INPUT, RESET_INPUT, ALL_DEPTH_INPUT, ENUMS(TRIG_INPUT, 4), INPUTS_LEN
	};
	enum OutputId { ENUMS(OUT_OUTPUT, 4), POLY_OUTPUT, ENUMS(END_OUTPUT, 4), MIX_OUTPUT, OUTPUTS_LEN };
	enum LightId { ENUMS(MODE_LIGHT, 4), ENUMS(SYNC_LIGHT, 4), LIGHTS_LEN };

	// Estado de la interfaz. Las curvas llegan al audio por el buzón de cada LFO.
	Shape shapes[4];
	bool unsent[4] = {};
	int grid[4] = {8, 8, 8, 16};
	int theme = library().defaultTheme;
	bool snap = false;
	std::atomic<bool> bipolar[4], bypassed[4], pingPong[4];
	std::atomic<bool> resetRequested{false};
	int randomIntensity = 50;
	std::atomic<int> ppqn{1};
	std::atomic<float> bpm{120};
	std::atomic<float> shownPhase[4], shownHz[4];

	Lfo lfo[4];
	Lfo::Controls controls[4];
	float depth[4] = {1, 1, 1, 1};
	BeatClock clock;
	dsp::SchmittTrigger clockTrigger, resetTrigger, trigger[4];
	dsp::PulseGenerator endPulse[4];
	int divider = 0;
	// exp y exp2 son lentas en Windows (MinGW): solo se calculan cuando algo cambia.
	struct Cached {
		float in = NAN, out = 0;
		template <class F> float get(float x, F f) {
			if (x != in) {
				in = x;
				out = f(x);
			}
			return out;
		}
	};
	Cached octaveRatio[4], frequency[4], smoothing[4];
	float lastSampleTime = 0;
	int lastModeLight[4] = {-1, -1, -1, -1}, lastSyncLight[4] = {-1, -1, -1, -1};

	struct RateQuantity : ParamQuantity {
		bool sync() { return module && module->params[SYNC_PARAM + paramId - RATE_PARAM].getValue() > .5f; }
		std::string getDisplayValueString() override {
			if (sync()) return DIVISIONS[rateDivision(getValue())].name;
			return string::f("%.3g", std::exp2(rateOctaves(getValue())));
		}
		std::string getUnit() override { return sync() ? "" : " Hz"; }
		void setDisplayValueString(std::string s) override {
			if (sync()) {
				for (int i = 0; i < DIVISION_COUNT; i++)
					if (string::uppercase(string::trim(s)) == DIVISIONS[i].name) setImmediateValue(float(i) / (DIVISION_COUNT - 1));
				return;
			}
			float hz = std::strtof(s.c_str(), nullptr);
			if (hz > 0) setImmediateValue((std::log2(hz) - RATE_MIN) / (RATE_MAX - RATE_MIN));
		}
	};
	struct TimeQuantity : ParamQuantity {
		bool rise = false;
		std::string getDisplayValueString() override {
			float t = rise ? riseSeconds(getValue()) : smoothSeconds(getValue());
			return t < 1 ? string::f("%.3g", t * 1000) : string::f("%.3g", t);
		}
		std::string getUnit() override { return (rise ? riseSeconds(getValue()) : smoothSeconds(getValue())) < 1 ? " ms" : " s"; }
		// Se escribe en segundos, o en milisegundos si termina en "ms".
		void setDisplayValueString(std::string s) override {
			float t = std::strtof(s.c_str(), nullptr);
			if (s.find("ms") != std::string::npos) t /= 1000;
			if (t >= 0) setImmediateValue(std::cbrt(rise ? t / 10 : t));
		}
	};

	Quaterna() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		for (int i = 0; i < 4; i++) {
			std::string n = string::f(" %d", i + 1);
			configParam<RateQuantity>(RATE_PARAM + i, 0, 1, .5f, "Rate" + n);
			configParam(PHASE_PARAM + i, 0, 1, 0, "Phase" + n, "°", 0, 360);
			configParam<TimeQuantity>(RISE_PARAM + i, 0, 1, 0, "Rise" + n)->description = "Fade-in time after each trigger or reset";
			static_cast<TimeQuantity*>(paramQuantities[RISE_PARAM + i])->rise = true;
			configParam<TimeQuantity>(SMOOTH_PARAM + i, 0, 1, 0, "Smooth" + n)->description = "Rounds off corners and jumps";
			configParam(DEPTH_PARAM + i, -1, 1, 1, "Depth" + n, "%", 0, 100)->description = "Output amount; negative values invert the curve";
			configSwitch(MODE_PARAM + i, 0, 2, 0, "Mode" + n, {"Free running", "Retrigger", "One-shot (envelope)"});
			configSwitch(SYNC_PARAM + i, 0, 1, 0, "Clock sync" + n, {"Off (Hz)", "On (divisions)"});
			configInput(TRIG_INPUT + i, "Trigger" + n)->description = "Restarts the curve (Trig and One modes) and the Rise fade-in";
			configInput(RATE_INPUT + i, "Rate" + n + " CV")->description = "1 V/octave; with Sync on, whole octaves";
			configInput(PHASE_INPUT + i, "Phase" + n + " CV")->description = "10 V = one full cycle";
			configInput(RISE_INPUT + i, "Rise" + n + " CV")->description = "0-10 V, added to the Rise knob";
			configInput(SMOOTH_INPUT + i, "Smooth" + n + " CV")->description = "0-10 V, added to the Smooth knob";
			configInput(DEPTH_INPUT + i, "Depth" + n + " CV")->description = "0-10 V, multiplies the Depth knob";
			configOutput(OUT_OUTPUT + i, "LFO" + n);
			configOutput(END_OUTPUT + i, "End of cycle" + n)->description = "10 V, 1 ms pulse";
			configLight(MODE_LIGHT + i, "Mode" + n);
			configLight(SYNC_LIGHT + i, "Sync" + n);
			bipolar[i] = false;
			bypassed[i] = false;
			pingPong[i] = false;
			shownPhase[i] = 0;
			shownHz[i] = 1;
			shapes[i] = defaultShape(i);
			lfo[i].shape.set(shapes[i]);
		}
		configInput(CLOCK_INPUT, "Clock")->description = "Used by LFOs with Sync on. Unpatched: internal tempo (see menu)";
		configInput(RESET_INPUT, "Reset")->description = "Restarts the four LFOs and the clock count";
		configInput(ALL_RATE_INPUT, "All rates CV")->description = "1 V/octave, added to the four LFOs";
		configInput(ALL_DEPTH_INPUT, "All depths CV")->description = "0-10 V, multiplies the four LFOs";
		configOutput(POLY_OUTPUT, "Four LFOs (4 channels)");
		configOutput(MIX_OUTPUT, "Average of the active LFOs");
	}

	// ---- hilo de la interfaz
	void setShape(int i, const Shape& s) {
		shapes[i] = s;
		unsent[i] = !lfo[i].mailbox.post(s);
	}
	void sendPending() {
		for (int i = 0; i < 4; i++) if (unsent[i]) unsent[i] = !lfo[i].mailbox.post(shapes[i]);
	}

	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		static const int grids[] = {8, 8, 8, 16};
		for (int i = 0; i < 4; i++) {
			setShape(i, defaultShape(i));
			bipolar[i] = false;
			bypassed[i] = false;
			pingPong[i] = false;
			grid[i] = grids[i];
		}
		snap = false;
		ppqn = 1;
		bpm = 120;
	}
	void onRandomize(const RandomizeEvent& e) override {
		Module::onRandomize(e);
		for (int i = 0; i < 4; i++) {
			params[DEPTH_PARAM + i].setValue(1);
			setShape(i, factoryShapes()[random::u32() % factoryShapes().size()].shape);
		}
	}
	json_t* dataToJson() override {
		json_t* root = json_object();
		json_t* list = json_array();
		for (int i = 0; i < 4; i++) {
			json_t* j = json_object();
			json_object_set_new(j, "points", shapeToJson(shapes[i]));
			json_object_set_new(j, "bipolar", json_boolean(bipolar[i].load()));
			json_object_set_new(j, "bypassed", json_boolean(bypassed[i].load()));
			json_object_set_new(j, "pingPong", json_boolean(pingPong[i].load()));
			json_object_set_new(j, "grid", json_integer(grid[i]));
			json_array_append_new(list, j);
		}
		json_object_set_new(root, "lfos", list);
		json_object_set_new(root, "theme", json_integer(theme));
		json_object_set_new(root, "snap", json_boolean(snap));
		json_object_set_new(root, "randomIntensity", json_integer(randomIntensity));
		json_object_set_new(root, "ppqn", json_integer(ppqn.load()));
		json_object_set_new(root, "bpm", json_real(bpm.load()));
		return root;
	}
	void dataFromJson(json_t* root) override {
		json_t* list = json_object_get(root, "lfos");
		for (int i = 0; i < 4; i++) {
			json_t* j = json_array_get(list, i);
			Shape s;
			if (!j) continue;
			if (shapeFromJson(json_object_get(j, "points"), s)) setShape(i, s);
			bipolar[i] = json_is_true(json_object_get(j, "bipolar"));
			bypassed[i] = json_is_true(json_object_get(j, "bypassed"));
			pingPong[i] = json_is_true(json_object_get(j, "pingPong"));
			int g = json_integer_value(json_object_get(j, "grid"));
			if (g >= 1 && g <= 32) grid[i] = g;
		}
		json_t* j = json_object_get(root, "theme");
		if (j) theme = clamp((int) json_integer_value(j), 0, 2);
		snap = json_is_true(json_object_get(root, "snap"));
		auto* intensity = json_object_get(root, "randomIntensity");
		randomIntensity = json_is_integer(intensity) ? clamp(int(json_integer_value(intensity)), 0, 100) : 50;
		j = json_object_get(root, "ppqn");
		if (j) ppqn = clamp((int) json_integer_value(j), 1, 96);
		j = json_object_get(root, "bpm");
		if (j) bpm = clamp((float) json_number_value(j), 20.f, 300.f);
	}

	bool presetFile(const std::string& path, bool save) {
		if (save) {
			json_t* root = json_object();
			json_object_set_new(root, "format", json_integer(1));
			json_object_set_new(root, "module", json_string("Quaterna"));
			json_t* values = json_array();
			for (int i = 0; i < PARAMS_LEN; ++i) json_array_append_new(values, json_real(params[i].getValue()));
			json_object_set_new(root, "parameters", values);
			json_object_set_new(root, "settings", dataToJson());
			const std::string temp = path + ".tmp";
			bool ok = json_dump_file(root, temp.c_str(), JSON_INDENT(2)) == 0;
			json_decref(root);
			if (ok && !system::rename(temp, path)) {
				const std::string backup = path + ".bak";
				if (system::isFile(path)) {
					if (system::isFile(backup)) system::remove(backup);
				}
				if (system::isFile(path) && system::rename(path, backup)) {
					ok = system::rename(temp, path);
					if (!ok) system::rename(backup, path);
				} else ok = false;
			}
			return ok;
		}
		json_t* root = json_load_file(path.c_str(), 0, nullptr);
		if (!json_is_object(root)) { if (root) json_decref(root); return false; }
		const char* model = json_string_value(json_object_get(root, "module"));
		auto* values = json_object_get(root, "parameters");
		auto* settings = json_object_get(root, "settings");
		auto* curves = json_object_get(settings, "lfos");
		bool ok = model && std::string(model) == "Quaterna" && json_integer_value(json_object_get(root, "format")) == 1 &&
			json_array_size(values) == PARAMS_LEN && json_array_size(curves) == 4;
		for (int i = 0; ok && i < PARAMS_LEN; ++i) {
			auto* v = json_array_get(values, i);
			ok = json_is_number(v) && std::isfinite(json_number_value(v));
		}
		for (int i = 0; ok && i < 4; ++i) {
			Shape shape;
			ok = shapeFromJson(json_object_get(json_array_get(curves, i), "points"), shape);
		}
		if (ok) {
			for (int i = 0; i < PARAMS_LEN; ++i) {
				auto* q = getParamQuantity(i);
				q->setValue(float(json_number_value(json_array_get(values, i))));
			}
			dataFromJson(settings);
		}
		json_decref(root);
		return ok;
	}

	// ---- hilo de audio
	float knobWithCv(int param, int input) {
		float v = params[param].getValue() + inputs[input].getVoltage() * .1f;
		return std::isfinite(v) ? clamp(v, 0.f, 1.f) : params[param].getValue();
	}
	void readRate(int i, float dt, float all) {
		auto& c = controls[i];
		float knob = params[RATE_PARAM + i].getValue(), cv = all + inputs[RATE_INPUT + i].getVoltage();
		if (!std::isfinite(cv)) cv = 0;
		float hz = 1;
		if (c.sync) {
			c.cycleBeats = DIVISIONS[rateDivision(knob)].beats
				* octaveRatio[i].get(-std::round(clamp(cv, -8.f, 8.f)), [](float x) { return std::exp2(x); });
		}
		else {
			hz = frequency[i].get(clamp(rateOctaves(knob) + cv, -12.f, 11.f), [](float x) { return std::exp2(x); });
			c.increment = std::min(.5f, hz * dt);
		}
		shownHz[i].store(hz, std::memory_order_relaxed);
	}
	void readControls(float dt) {
		if (dt != lastSampleTime) {
			lastSampleTime = dt;
			for (auto& c : smoothing) c = Cached();
		}
		float all = inputs[ALL_RATE_INPUT].getVoltage();
		for (int i = 0; i < 4; i++) {
			auto& c = controls[i];
			c.mode = int(params[MODE_PARAM + i].getValue());
			c.sync = params[SYNC_PARAM + i].getValue() > .5f;
			readRate(i, dt, all);
			c.offset = params[PHASE_PARAM + i].getValue();
			c.pingPong = pingPong[i].load(std::memory_order_relaxed);
			float rise = riseSeconds(knobWithCv(RISE_PARAM + i, RISE_INPUT + i));
			c.riseStep = rise > dt ? dt / rise : 1;
			// El mando marca lo que tarda en asentarse un salto (unas 5 constantes de tiempo).
			c.smooth = smoothing[i].get(knobWithCv(SMOOTH_PARAM + i, SMOOTH_INPUT + i), [=](float x) {
				float t = smoothSeconds(x) / 5;
				return t > dt ? 1 - std::exp(-dt / t) : 1.f;
			});
			depth[i] = params[DEPTH_PARAM + i].getValue();
			if (lastModeLight[i] != c.mode) {
				lights[MODE_LIGHT + i].setBrightness(c.mode == TRIG ? .35f : c.mode == ONE_SHOT ? 1.f : 0.f);
				lastModeLight[i] = c.mode;
			}
			if (lastSyncLight[i] != int(c.sync)) {
				lights[SYNC_LIGHT + i].setBrightness(c.sync);
				lastSyncLight[i] = c.sync;
			}
			shownPhase[i].store(lfo[i].shownPhase, std::memory_order_relaxed);
		}
	}
	void process(const ProcessArgs& args) override {
		if (divider == 0 || lastSampleTime != args.sampleTime) readControls(args.sampleTime);
		else if (divider % RATE_CV_RATE == 0) {
			bool allConnected = inputs[ALL_RATE_INPUT].isConnected();
			float all = inputs[ALL_RATE_INPUT].getVoltage();
			for (int i = 0; i < 4; i++)
				if (allConnected || inputs[RATE_INPUT + i].isConnected()) readRate(i, args.sampleTime, all);
		}
		if (++divider >= CONTROL_RATE) divider = 0;

		bool reset = resetTrigger.process(inputs[RESET_INPUT].getVoltage(), .1f, 1.f);
		reset = resetRequested.exchange(false, std::memory_order_relaxed) || reset;
		bool pulse = clockTrigger.process(inputs[CLOCK_INPUT].getVoltage(), .1f, 1.f);
		int pulsesPerBeat = ppqn.load(std::memory_order_relaxed);
		clock.step(args.sampleTime, inputs[CLOCK_INPUT].isConnected(), pulse, pulsesPerBeat, bpm.load(std::memory_order_relaxed), reset);

		float allDepth = inputs[ALL_DEPTH_INPUT].isConnected() ? clamp(inputs[ALL_DEPTH_INPUT].getVoltage() * .1f, -1.f, 1.f) : 1.f;
		float sum = 0;
		int active = 0;
		for (int i = 0; i < 4; i++) {
			auto c = controls[i];
			if (inputs[PHASE_INPUT + i].isConnected()) c.offset += clamp(inputs[PHASE_INPUT + i].getVoltage(), -100.f, 100.f) * .1f;
			bool fired = trigger[i].process(inputs[TRIG_INPUT + i].getVoltage(), .1f, 1.f), end;
			float v = lfo[i].step(c, clock, pulsesPerBeat, fired, reset, end);
			float out = 0;
			// Keep phase and smoothing running in bypass, but skip gain/CV work and mute END immediately.
			if (bypassed[i].load(std::memory_order_relaxed)) {
				endPulse[i].reset();
				end = false;
			}
			else {
				float amount = depth[i] * allDepth * lfo[i].risen;
				if (inputs[DEPTH_INPUT + i].isConnected()) amount *= clamp(inputs[DEPTH_INPUT + i].getVoltage() * .1f, -1.f, 1.f);
				if (bipolar[i].load(std::memory_order_relaxed)) out = (v * 2 - 1) * 5 * amount;
				else out = 10 * (amount >= 0 ? v * amount : (1 - v) * -amount);
				active++;
			}
			outputs[OUT_OUTPUT + i].setVoltage(out);
			outputs[POLY_OUTPUT].setVoltage(out, i);
			sum += out;
			if (end) endPulse[i].trigger(1e-3f);
			outputs[END_OUTPUT + i].setVoltage(endPulse[i].process(args.sampleTime) ? 10 : 0);
		}
		outputs[POLY_OUTPUT].setChannels(4);
		outputs[MIX_OUTPUT].setVoltage(active ? sum / active : 0);
	}
};

// ------------------------------------------------------------------ deshacer
struct ShapeChange : history::ModuleAction {
	int lfo = 0;
	Shape before, after;
	void apply(const Shape& s) {
		auto* m = dynamic_cast<Quaterna*>(APP->engine->getModule(moduleId));
		if (m) m->setShape(lfo, s);
	}
	void undo() override { apply(before); }
	void redo() override { apply(after); }
};

// ------------------------------------------------------------------ controles
static std::string component(const char* n) { return asset::plugin(pluginInstance, std::string("res/Quaterna/components/") + n); }
static NVGcolor rgb(unsigned c) { return nvgRGB((c >> 16) & 255, (c >> 8) & 255, c & 255); }

struct QKnob : app::SvgKnob {
	QKnob() {
		minAngle = -.83f * M_PI;
		maxAngle = .83f * M_PI;
		setSvg(Svg::load(component("Knob.svg")));
		shadow->opacity = 0;
	}
};
struct QJack : app::SvgPort {
	QJack() {
		setSvg(Svg::load(component("Jack.svg")));
		shadow->opacity = 0;
	}
};
// Botón que avanza de estado con cada clic; el estado se ve en su luz.
struct QButton : app::SvgSwitch {
	QButton() {
		addFrame(Svg::load(component("Button_0.svg")));
		addFrame(Svg::load(component("Button_1.svg")));
		shadow->opacity = 0;
	}
	void onDragStart(const DragStartEvent& e) override {
		SvgSwitch::onDragStart(e);
		if (e.button == GLFW_MOUSE_BUTTON_LEFT) show(1);
	}
	void onDragEnd(const DragEndEvent& e) override {
		SvgSwitch::onDragEnd(e);
		show(0);
	}
	void onChange(const ChangeEvent& e) override { ParamWidget::onChange(e); }
	void show(int frame) {
		sw->setSvg(frames[frame]);
		fb->setDirty();
	}
};
struct QLight : GrayModuleLightWidget {
	QLight() {
		box.size = mm2px(Vec(2.3f, 2.3f));
		bgColor = nvgRGBA(0, 0, 0, 0);
		borderColor = nvgRGBA(0, 0, 0, 0);
		addBaseColor(rgb(THEME_LED_RGB[0]));
	}
	void step() override {
		auto* m = dynamic_cast<Quaterna*>(module);
		baseColors[0] = rgb(THEME_LED_RGB[m ? m->theme : library().defaultTheme]);
		GrayModuleLightWidget::step();
	}
};

// ------------------------------------------------------------------ pantalla y editor
static Shape clipboard;
static bool clipboardFull = false;

struct Screen : widget::OpaqueWidget {
	static constexpr float LEFT = 6, TOP = 17, BOTTOM = 5, HEADER = 13;
	Quaterna* module = nullptr;
	int index = 0;
	Shape preview;
	widget::FramebufferWidget* staticFb = nullptr;
	Shape cachedShape;
	int cachedGrid = -1, cachedTheme = -1;
	bool cachedOff = false;

	enum Grab { NOTHING, POINT, HANDLE, PAINT };
	struct Hit { Grab kind; int i; };
	Hit grab{NOTHING, -1}, hover{NOTHING, -1};
	Shape before;          // curva al empezar el gesto, para deshacer
	bool gesture = false;
	Vec press, cursor;     // ratón, en píxeles del widget
	int lastCell = 0;
	float lastY = 0;
	// Cabecera: un clic actúa; arrastrar arriba o abajo cambia el valor.
	enum Field { NO_FIELD, NUMBER, RATE, MODE, RANGE, GRID, SHAPE };
	Field field = NO_FIELD, hoverField = NO_FIELD;
	bool fieldMoved = false;
	float fieldTravel = 0; // píxeles de arrastre aún sin convertir en pasos
	float oldParam = 0;
	int shapeSlot = -1;
	std::string notice;
	double noticeUntil = 0;

	const Shape& shape() const { return module ? module->shapes[index] : preview; }
	int grid() const { return module ? module->grid[index] : 8; }
	float px(float x) const { return LEFT + (box.size.x - 2 * LEFT) * x; }
	float py(float y) const { return box.size.y - BOTTOM - (box.size.y - BOTTOM - TOP) * y; }
	float ux(float x) const { return (x - LEFT) / (box.size.x - 2 * LEFT); }
	float uy(float y) const { return (box.size.y - BOTTOM - y) / (box.size.y - BOTTOM - TOP); }
	bool hasHandle(const Shape& s, int i) const {
		const Point &a = s.p[i], &b = s.p[i + 1];
		return px(b.x) - px(a.x) > 9 && std::fabs(b.y - a.y) > .03f;
	}
	Vec handle(const Shape& s, int i) const {
		float x = (s.p[i].x + s.p[i + 1].x) / 2;
		return Vec(px(x), py(segmentValue(s.p[i], s.p[i + 1], x)));
	}
	Hit find(Vec pos) const {
		const Shape& s = shape();
		Hit best{NOTHING, -1};
		float d = 7;
		for (int i = 0; i < (int) s.p.size(); i++) {
			float r = pos.minus(Vec(px(s.p[i].x), py(s.p[i].y))).norm();
			if (r < d) { d = r; best = {POINT, i}; }
		}
		if (best.kind == POINT) return best;
		d = 6;
		for (int i = 0; i + 1 < (int) s.p.size(); i++) if (hasHandle(s, i)) {
			float r = pos.minus(handle(s, i)).norm();
			if (r < d) { d = r; best = {HANDLE, i}; }
		}
		return best;
	}
	void say(const std::string& t) {
		notice = t;
		noticeUntil = system::getTime() + 1.6;
	}

	// ---- cambios
	void commit(const Shape& old, const std::string& name) {
		if (module->shapes[index] == old) return;
		auto* h = new ShapeChange;
		h->moduleId = module->id;
		h->name = name;
		h->lfo = index;
		h->before = old;
		h->after = module->shapes[index];
		APP->history->push(h);
	}
	void change(const std::string& name, std::function<bool(Shape&)> edit) {
		Shape old = module->shapes[index], s = old;
		if (!edit(s)) {
			say("TOO MANY POINTS");
			return;
		}
		module->setShape(index, s);
		commit(old, name);
	}
	void replace(const std::string& name, const Shape& s) {
		change(name, [&](Shape& t) { t = s; return true; });
	}
	bool snapping() const {
		bool ctrl = (APP->window->getMods() & RACK_MOD_MASK) == RACK_MOD_CTRL;
		return module->snap != ctrl;
	}
	Vec target() const {
		Vec t(clamp(ux(cursor.x), 0.f, 1.f), clamp(uy(cursor.y), 0.f, 1.f));
		if (snapping()) t = Vec(std::round(t.x * grid()) / grid(), std::round(t.y * 8) / 8);
		return t;
	}
	void paint() {
		int n = grid();
		float y = clamp(uy(cursor.y), 0.f, 1.f);
		if (snapping()) y = std::round(y * 8) / 8;
		int cell = clamp(int(std::floor(ux(cursor.x) * n)), 0, n - 1);
		Shape s = module->shapes[index];
		int dir = cell >= lastCell ? 1 : -1, count = std::abs(cell - lastCell);
		// Con un gesto rápido se rellenan también las casillas intermedias.
		for (int k = count ? 1 : 0; k <= count; k++) {
			int c = lastCell + dir * k;
			float v = count ? lastY + (y - lastY) * k / count : y;
			if (!s.paintStep(float(c) / n, float(c + 1) / n, v)) say("TOO MANY POINTS");
		}
		lastCell = cell;
		lastY = y;
		module->setShape(index, s);
	}

	// ---- ratón
	void onHover(const HoverEvent& e) override {
		OpaqueWidget::onHover(e);
		if (!module || grab.kind != NOTHING || field != NO_FIELD) return;
		hoverField = e.pos.y <= HEADER ? fieldAt(e.pos.x) : NO_FIELD;
		hover = hoverField == NO_FIELD ? find(e.pos) : Hit{NOTHING, -1};
	}
	void onLeave(const LeaveEvent& e) override {
		hover = {NOTHING, -1};
		hoverField = NO_FIELD;
	}
	void onButton(const ButtonEvent& e) override {
		if (!module) return;
		if (e.action != GLFW_PRESS) {
			OpaqueWidget::onButton(e);
			return;
		}
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT) {
			e.consume(this);
			auto* menu = createMenu();
			if (e.pos.y > HEADER) pointMenu(menu, find(e.pos), e.pos);
			shapeMenu(menu);
			return;
		}
		if (e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		e.consume(this);
		press = cursor = e.pos;
		grab = {NOTHING, -1};
		gesture = false;
		if (e.pos.y <= HEADER) {
			field = fieldAt(e.pos.x);
			fieldMoved = false;
			fieldTravel = 0;
			if (field == RATE || field == MODE) oldParam = module->params[fieldParam()].getValue();
			if (field == SHAPE) {
				before = module->shapes[index];
				shapeSlot = -1;
			}
			return;
		}
		before = module->shapes[index];
		gesture = true;
		if ((e.mods & RACK_MOD_MASK) == GLFW_MOD_SHIFT) {
			grab = {PAINT, 0};
			lastCell = clamp(int(std::floor(ux(e.pos.x) * grid())), 0, grid() - 1);
			lastY = uy(e.pos.y);
			paint();
			return;
		}
		take(find(e.pos));
	}
	// Coge un punto o un tramo sin que dé un salto hacia el ratón.
	void take(Hit h) {
		grab = hover = h;
		const Shape& s = module->shapes[index];
		if (h.kind == POINT) cursor = Vec(px(s.p[h.i].x), py(s.p[h.i].y));
		if (h.kind == HANDLE) cursor = handle(s, h.i);
	}
	void onDoubleClick(const DoubleClickEvent& e) override {
		if (!module || !gesture || press.y <= HEADER || grab.kind == PAINT) return;
		Shape s = module->shapes[index];
		if (grab.kind == POINT) {
			s.erase(grab.i);
			grab = hover = {NOTHING, -1};
			module->setShape(index, s);
		}
		else if (grab.kind == HANDLE) {
			s.p[grab.i].mid = .5f;
			module->setShape(index, s);
			grab = {NOTHING, -1};
		}
		else {
			cursor = press;
			Vec t = target();
			int i = s.insert(t.x, t.y);
			if (i < 0) {
				say("TOO MANY POINTS");
				return;
			}
			module->setShape(index, s);
			take({POINT, i}); // se puede seguir arrastrando sin soltar
		}
	}
	void onDragMove(const DragMoveEvent& e) override {
		if (!module || e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		if (field != NO_FIELD) {
			dragField(-e.mouseDelta.y);
			return;
		}
		if (grab.kind == NOTHING) return;
		cursor = cursor.plus(e.mouseDelta.div(getAbsoluteZoom()));
		if (grab.kind == PAINT) {
			paint();
			return;
		}
		Shape s = module->shapes[index];
		if (grab.i >= (int) s.p.size()) return;
		if (grab.kind == POINT) {
			Vec t = target();
			s.move(grab.i, t.x, t.y);
		}
		else if (grab.i + 1 < (int) s.p.size()) {
			Point& a = s.p[grab.i];
			float span = s.p[grab.i + 1].y - a.y;
			if (std::fabs(span) < 1e-4f) return;
			float r = clamp((uy(cursor.y) - a.y) / span, 0.f, 1.f);
			if (a.type == SMOOTH) r = .5f + std::asin(2 * r - 1) / float(M_PI);
			a.mid = clampMid(r, a.type);
		}
		module->setShape(index, s);
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		if (module && field != NO_FIELD) {
			Field f = field;
			field = NO_FIELD;
			if (!fieldMoved) clickField(f);
			else if (f == SHAPE) commit(before, "change LFO shape");
			else if (f == RATE || f == MODE) commitParam(f);
			return;
		}
		if (module && gesture) commit(before, "edit LFO curve");
		gesture = false;
		grab = {NOTHING, -1};
	}

	// ---- cabecera y menús
	Field fieldAt(float x) const {
		float w = box.size.x;
		return x < 15 ? NUMBER : x < 62 ? RATE : x < w - 114 ? MODE : x < w - 78 ? RANGE : x < w - 38 ? GRID : SHAPE;
	}
	int fieldParam(Field f) const { return (f == RATE ? Quaterna::RATE_PARAM : Quaterna::MODE_PARAM) + index; }
	int fieldParam() const { return fieldParam(field); }
	void commitParam(Field f) {
		float now = module->params[fieldParam(f)].getValue();
		if (now == oldParam) return;
		auto* h = new history::ParamChange;
		h->moduleId = module->id;
		h->paramId = fieldParam(f);
		h->oldValue = oldParam;
		h->newValue = now;
		APP->history->push(h);
	}
	void clickField(Field f) {
		if (f == NUMBER) module->bypassed[index] = !module->bypassed[index];
		if (f == RANGE) module->bipolar[index] = !module->bipolar[index];
		if (f == SHAPE) shapeMenu(createMenu());
		if (f == MODE) {
			auto* q = module->paramQuantities[fieldParam(f)];
			q->setValue(int(q->getValue() + 1) % 3);
			commitParam(f);
		}
		if (f == GRID) {
			auto* menu = createMenu();
			menu->addChild(createMenuLabel("Grid"));
			gridItems(menu);
		}
	}
	// up: píxeles de pantalla hacia arriba.
	void dragField(float up) {
		fieldTravel += up;
		// Un pequeño temblor del ratón sigue siendo un clic.
		if (!fieldMoved && std::fabs(fieldTravel) < 4) return;
		fieldMoved = true;
		bool sync = module->params[Quaterna::SYNC_PARAM + index].getValue() > .5f;
		if (field == RATE && !sync) {
			bool fine = (APP->window->getMods() & RACK_MOD_MASK) == RACK_MOD_CTRL;
			auto* q = module->paramQuantities[fieldParam()];
			q->setValue(q->getValue() + fieldTravel * (fine ? .0002f : .002f));
			fieldTravel = 0;
			return;
		}
		float pixels = field == SHAPE || field == RATE ? 10 : 14;
		int steps = int(fieldTravel / pixels);
		if (!steps) return;
		fieldTravel -= steps * pixels;
		if (field == RATE) {
			auto* q = module->paramQuantities[fieldParam()];
			q->setValue(float(clamp(rateDivision(q->getValue()) + steps, 0, DIVISION_COUNT - 1)) / (DIVISION_COUNT - 1));
		}
		else if (field == MODE) {
			auto* q = module->paramQuantities[fieldParam()];
			q->setValue(clamp(int(q->getValue()) + steps, 0, 2));
		}
		else if (field == RANGE) module->bipolar[index] = steps > 0;
		else if (field == GRID) {
			int n = sizeof(GRIDS) / sizeof(*GRIDS), i = 0;
			while (i < n - 1 && GRIDS[i] < grid()) i++;
			module->grid[index] = GRIDS[clamp(i + steps, 0, n - 1)];
		}
		else if (field == SHAPE) stepShape(steps);
	}
	// Recorre los presets de fábrica y, a continuación, las curvas del usuario.
	void stepShape(int steps) {
		const auto& factory = factoryShapes();
		library().refresh();
		const auto& mine = library().entries;
		int f = factory.size(), n = f + mine.size();
		auto at = [&](int i) -> const Shape& { return i < f ? factory[i].shape : mine[i - f].shape; };
		if (shapeSlot < 0) {
			for (int i = 0; i < n && shapeSlot < 0; i++) if (at(i) == module->shapes[index]) shapeSlot = i;
			// Una curva dibujada a mano no está en la lista: se empieza por un extremo.
			if (shapeSlot < 0) shapeSlot = steps > 0 ? -1 : 0;
		}
		shapeSlot = ((shapeSlot + steps) % n + n) % n;
		module->setShape(index, at(shapeSlot));
		say(shapeSlot < f ? std::string(factory[shapeSlot].name) : mine[shapeSlot - f].name);
	}
	void gridItems(Menu* menu) {
		for (int g : GRIDS) menu->addChild(createCheckMenuItem(string::f("%d", g), "",
			[=]() { return module->grid[index] == g; }, [=]() { module->grid[index] = g; }));
		menu->addChild(new MenuSeparator);
		menu->addChild(createBoolPtrMenuItem("Snap to grid (Ctrl inverts it)", "", &module->snap));
	}
	void pointMenu(Menu* menu, Hit h, Vec pos) {
		if (h.kind == POINT) {
			bool edge = h.i == 0 || h.i == (int) shape().p.size() - 1;
			menu->addChild(createMenuItem("Delete point", "Double click", [=]() { change("delete LFO point", [=](Shape& s) { s.erase(h.i); return true; }); }, edge));
		}
		else menu->addChild(createMenuItem("Add point here", "Double click", [=]() {
			change("add LFO point", [=](Shape& s) { return s.insert(clamp(ux(pos.x), 0.f, 1.f), uy(pos.y)) >= 0; });
		}));
		int i = h.kind == HANDLE ? h.i : shape().segmentAt(clamp(ux(pos.x), 0.f, 1.f));
		if (h.kind != POINT) menu->addChild(createSubmenuItem("Segment type", "", [=](Menu* sub) {
			const char* names[] = {"Curve", "Smooth (S)", "Parabola"};
			for (int t = 0; t < SEGMENT_TYPES; t++) sub->addChild(createCheckMenuItem(names[t], "",
				[=]() { return i < (int) shape().p.size() && shape().p[i].type == t; },
				[=]() { change("change LFO segment", [=](Shape& s) {
					Point& q = s.p[i];
					q.type = t;
					q.mid = t == PARABOLA && q.mid == .5f ? .75f : clampMid(q.mid, t);
					return true;
				}); }));
		}));
		menu->addChild(new MenuSeparator);
	}
	static Shape randomSteps(int n) {
		std::vector<float> v(n);
		for (auto& y : v) y = random::uniform();
		return steps(v);
	}
	struct NameField : ui::TextField {
		Screen* screen;
		void onSelectKey(const SelectKeyEvent& e) override {
			if (e.action == GLFW_PRESS && (e.key == GLFW_KEY_ENTER || e.key == GLFW_KEY_KP_ENTER)) {
				std::string name = string::trim(text);
				if (!name.empty()) screen->say(library().save(name, screen->shape()) ? "SAVED" : "SAVE ERROR");
				getAncestorOfType<ui::MenuOverlay>()->requestDelete();
				e.consume(this);
				return;
			}
			TextField::onSelectKey(e);
		}
	};
	void shapeMenu(Menu* menu) {
		menu->addChild(createMenuLabel(string::f("LFO %d curve", index + 1)));
		menu->addChild(createCheckMenuItem("Ping Pong", "", [=]() { return module->pingPong[index].load(); },
			[=]() { module->pingPong[index] = !module->pingPong[index].load(); }));
		menu->addChild(createSubmenuItem("Smart Randomize", "", [=](Menu* sub) {
			for (int amount : {10, 25, 50, 75, 100})
				sub->addChild(createCheckMenuItem(string::f("Intensity %d%%", amount), "", [=]() {
					return module->randomIntensity == amount;
				}, [=]() { module->randomIntensity = amount; }));
			sub->addChild(createMenuItem("Randomize curve", "", [=]() {
				change("smart randomize curve", [=](Shape& s) {
					for (auto& p : s.p) p.y = clamp(p.y + (random::uniform() * 2.f - 1.f) * module->randomIntensity / 100.f, 0.f, 1.f);
					return true;
				});
			}));
		}));
		const auto& all = factoryShapes();
		std::string last;
		for (const auto& f : all) {
			if (last == f.category) continue;
			last = f.category;
			std::string category = last;
			menu->addChild(createSubmenuItem(category, "", [=](Menu* sub) {
				for (const auto& g : factoryShapes()) if (category == g.category) {
					const ShapePreset* preset = &g;
					sub->addChild(createMenuItem(g.name, "", [=]() { replace("load LFO shape", preset->shape); }));
				}
				if (category == "Steps") for (int n : {8, 16})
					sub->addChild(createMenuItem(string::f("Random %d", n), "", [=]() { replace("random LFO steps", randomSteps(n)); }));
			}));
		}
		menu->addChild(createSubmenuItem("My curves", "", [=](Menu* sub) {
			library().refresh();
			for (const auto& entry : library().entries) {
				Shape s = entry.shape;
				sub->addChild(createMenuItem(entry.name, "", [=]() { replace("load LFO shape", s); }));
			}
			if (!library().entries.empty()) {
				sub->addChild(new MenuSeparator);
				sub->addChild(createSubmenuItem("Delete", "", [=](Menu* del) {
					for (const auto& entry : library().entries) {
						std::string name = entry.name;
						del->addChild(createMenuItem(name, "", [=]() { library().erase(name); }));
					}
				}));
			}
			sub->addChild(createMenuLabel("Save current curve: type a name + Enter"));
			auto* field = new NameField;
			field->screen = this;
			field->box.size.x = 190;
			field->placeholder = "Name";
			sub->addChild(field);
		}));
		menu->addChild(new MenuSeparator);
		for (bool save : {false, true}) menu->addChild(createMenuItem(save ? "Export curve JSON..." : "Import curve JSON...", "", [=]() {
			auto* filters = osdialog_filters_parse("JSON:json");
			char* path = osdialog_file(save ? OSDIALOG_SAVE : OSDIALOG_OPEN, nullptr, save ? "MetchaCurve.json" : nullptr, filters);
			osdialog_filters_free(filters);
			if (!path) return;
			bool ok = false;
			if (save) {
				json_t* root = json_object();
				json_object_set_new(root, "format", json_integer(1));
				json_object_set_new(root, "points", shapeToJson(shape()));
				ok = json_dump_file(root, path, JSON_INDENT(2)) == 0;
				json_decref(root);
			} else {
				json_t* root = json_load_file(path, 0, nullptr);
				Shape imported;
				ok = json_is_object(root) && json_integer_value(json_object_get(root, "format")) == 1 &&
					shapeFromJson(json_object_get(root, "points"), imported);
				if (ok) replace("import LFO curve", imported);
				if (root) json_decref(root);
			}
			free(path);
			if (!ok) osdialog_message(OSDIALOG_ERROR, OSDIALOG_OK, "Could not read or write curve.");
		}));
		menu->addChild(createMenuItem("Copy curve", "", [=]() { clipboard = shape(); clipboardFull = true; }));
		menu->addChild(createMenuItem("Paste curve", "", [=]() { replace("paste LFO curve", clipboard); }, !clipboardFull));
		menu->addChild(createMenuItem("Flip horizontally", "", [=]() { change("flip LFO curve", [](Shape& s) { s.flipHorizontal(); return true; }); }));
		menu->addChild(createMenuItem("Flip vertically", "", [=]() { change("flip LFO curve", [](Shape& s) { s.flipVertical(); return true; }); }));
		menu->addChild(createMenuItem("Repeat twice", "", [=]() { change("repeat LFO curve", [](Shape& s) { return s.duplicate(); }); }));
		menu->addChild(new MenuSeparator);
		menu->addChild(createSubmenuItem("Grid", string::f("%d", grid()), [=](Menu* sub) { gridItems(sub); }));
		menu->addChild(createMenuLabel("Shift + drag: paint steps on the grid"));
	}

	// ---- dibujo
	void text(NVGcontext* vg, float x, const std::string& t, int align, NVGcolor c, float size = 8.8f) {
		nvgFontFaceId(vg, APP->window->uiFont->handle);
		nvgFontSize(vg, size);
		nvgTextLetterSpacing(vg, 0);
		nvgTextAlign(vg, align | NVG_ALIGN_MIDDLE);
		nvgFillColor(vg, c);
		nvgText(vg, x, 7.4f, t.c_str(), nullptr);
	}
	void trace(NVGcontext* vg, const Shape& s) {
		nvgBeginPath(vg);
		nvgMoveTo(vg, px(0), py(s.p[0].y));
		for (size_t i = 0; i + 1 < s.p.size(); i++) {
			const Point &a = s.p[i], &b = s.p[i + 1];
			bool straight = a.y == b.y || a.x == b.x || (a.type == CURVE && a.mid == .5f) || (a.type == PARABOLA && a.mid == .5f);
			int n = straight ? 1 : clamp(int((px(b.x) - px(a.x)) / 2) + 6, 6, 60);
			for (int k = 1; k <= n; k++) {
				float x = k == n ? b.x : a.x + (b.x - a.x) * k / n;
				nvgLineTo(vg, px(x), py(k == n ? b.y : segmentValue(a, b, x)));
			}
		}
	}
	void dot(NVGcontext* vg, Vec at, float r, NVGcolor c) {
		nvgBeginPath(vg);
		nvgCircle(vg, at.x, at.y, r);
		nvgFillColor(vg, c);
		nvgFill(vg);
	}
	std::string rateText() {
		if (!module) return "1.00 Hz";
		float knob = module->params[Quaterna::RATE_PARAM + index].getValue();
		if (module->params[Quaterna::SYNC_PARAM + index].getValue() > .5f) return DIVISIONS[rateDivision(knob)].name;
		float hz = module->shownHz[index];
		return hz < .1f ? string::f("%.1f s", 1 / hz) : hz < 10 ? string::f("%.2f Hz", hz) : hz < 100 ? string::f("%.1f Hz", hz) : string::f("%.0f Hz", hz);
	}
	// Cache the background, grid, curve and normal edit points. The playhead,
	// header and selection are still drawn live on the original light layer.
	struct StaticArt : widget::Widget {
		Screen* owner = nullptr;
		void draw(const DrawArgs& args) override { owner->drawStatic(args); }
	};
	void initCache() {
		staticFb = new widget::FramebufferWidget;
		staticFb->box.size = box.size;
		auto* art = new StaticArt;
		art->owner = this;
		art->box.size = box.size;
		staticFb->addChild(art);
		addChild(staticFb);
	}
	void draw(const DrawArgs&) override {} // Static framebuffer is drawn only on layer 1.
	void step() override {
		if (staticFb) {
			int t = module ? module->theme : library().defaultTheme;
			bool off = module && module->bypassed[index];
			if (cachedGrid != grid() || cachedTheme != t || cachedOff != off || !(cachedShape == shape())) {
				cachedShape = shape();
				cachedGrid = grid();
				cachedTheme = t;
				cachedOff = off;
				staticFb->setDirty();
			}
			staticFb->bypassed = gesture || field == SHAPE;
		}
		OpaqueWidget::step();
	}
	void drawStatic(const DrawArgs& args) {
		NVGcontext* vg = args.vg;
		nvgSave(vg);
		float w = box.size.x;
		bool off = module && module->bypassed[index];
		NVGcolor accent = off ? nvgRGB(0x62, 0x66, 0x6a) : rgb(THEME_LCD_RGB[module ? module->theme : library().defaultTheme]);
		auto tone = [&](float a) { return nvgTransRGBAf(accent, a); };
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0, 0, w, box.size.y, 2);
		nvgFillPaint(vg, nvgRadialGradient(vg, w / 2, box.size.y / 2, box.size.y * .2f, w * .65f,
			nvgLerpRGBA(nvgRGB(5, 5, 5), accent, .036f), nvgRGB(5, 5, 5)));
		nvgFill(vg);

		// Rejilla
		int n = grid(), major = n % 4 == 0 ? n / 4 : n % 3 == 0 ? n / 3 : 1;
		for (int pass = 0; pass < 2; pass++) {
			nvgBeginPath(vg);
			for (int i = 0; i <= n; i++) if ((i % major == 0) == (pass == 1)) {
				nvgMoveTo(vg, px(float(i) / n), py(1));
				nvgLineTo(vg, px(float(i) / n), py(0));
			}
			for (int i = 0; i <= 4; i++) if ((i % 2 == 0) == (pass == 1)) {
				nvgMoveTo(vg, px(0), py(i / 4.f));
				nvgLineTo(vg, px(1), py(i / 4.f));
			}
			nvgStrokeWidth(vg, .6f);
			nvgStrokeColor(vg, tone(pass ? .22f : .10f));
			nvgStroke(vg);
		}

		// Curva
		const Shape& s = shape();
		trace(vg, s);
		nvgLineTo(vg, px(1), py(0));
		nvgLineTo(vg, px(0), py(0));
		nvgClosePath(vg);
		nvgFillColor(vg, tone(.13f));
		nvgFill(vg);
		trace(vg, s);
		nvgLineJoin(vg, NVG_ROUND);
		nvgStrokeWidth(vg, 1.3f);
		nvgStrokeColor(vg, accent);
		nvgStroke(vg);
		for (int i = 0; i + 1 < (int) s.p.size(); i++) if (hasHandle(s, i)) {
			Vec at = handle(s, i);
			dot(vg, at, 1.9f, tone(.75f));
			dot(vg, at, 1.1f, nvgRGB(5, 5, 5));
		}
		for (int i = 0; i < (int) s.p.size(); i++) {
			Vec at(px(s.p[i].x), py(s.p[i].y));
			dot(vg, at, s.p.size() > 40 ? 1.4f : 2.1f, accent);
		}
		nvgRestore(vg);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer != 1) return;
		if (staticFb) {
			staticFb->draw(args);
			if (!staticFb->bypassed && !args.fb && staticFb->getImageHandle() < 0) drawStatic(args);
		}
		else drawStatic(args);
		NVGcontext* vg = args.vg;
		nvgSave(vg);
		float w = box.size.x;
		bool off = module && module->bypassed[index];
		NVGcolor accent = off ? nvgRGB(0x62, 0x66, 0x6a) : rgb(THEME_LCD_RGB[module ? module->theme : library().defaultTheme]);
		auto tone = [&](float a) { return nvgTransRGBAf(accent, a); };
		int n = grid();
		const Shape& s = shape();
		Hit active = grab.kind != NOTHING ? grab : hover;
		if (active.kind == HANDLE && active.i >= 0 && active.i + 1 < (int) s.p.size() && hasHandle(s, active.i)) {
			Vec at = handle(s, active.i);
			dot(vg, at, 2.8f, accent);
			dot(vg, at, 1.7f, nvgRGB(5, 5, 5));
		}
		if (active.kind == POINT && active.i >= 0 && active.i < (int) s.p.size()) {
			Vec at(px(s.p[active.i].x), py(s.p[active.i].y));
			dot(vg, at, 5, tone(.25f));
			dot(vg, at, 2.7f, accent);
		}

		// Posición actual
		if (!off) {
			float x = module ? clamp(module->shownPhase[index].load(), 0.f, 1.f) : .32f;
			Vec at(px(x), py(s.eval(x)));
			nvgBeginPath(vg);
			nvgMoveTo(vg, at.x, py(1));
			nvgLineTo(vg, at.x, py(0));
			nvgStrokeWidth(vg, .8f);
			nvgStrokeColor(vg, nvgRGBA(255, 255, 255, 110));
			nvgStroke(vg);
			dot(vg, at, 5, tone(.25f));
			dot(vg, at, 2.6f, nvgRGB(255, 255, 255));
		}

		// Cabecera
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 4, 2.6f, 9, 9, 1.5f);
		nvgFillColor(vg, accent);
		nvgFill(vg);
		text(vg, 8.5f, string::f("%d", index + 1), NVG_ALIGN_CENTER, nvgRGB(8, 9, 10));
		Field lit = field != NO_FIELD ? field : hoverField;
		auto shade = [&](Field f, float a) { return tone(lit == f ? 1 : a); };
		text(vg, 18, rateText(), NVG_ALIGN_LEFT, tone(1));
		if (system::getTime() < noticeUntil) text(vg, w - 42, notice, NVG_ALIGN_RIGHT, tone(1));
		else {
			if (grab.kind == POINT && grab.i < (int) s.p.size())
				text(vg, 66, string::f("%.0f / %.0f%%", s.p[grab.i].x * 100, s.p[grab.i].y * 100), NVG_ALIGN_LEFT, tone(1));
			else text(vg, 66, off ? "OFF" : MODE_NAMES[module ? int(module->params[Quaterna::MODE_PARAM + index].getValue()) : 0], NVG_ALIGN_LEFT, shade(MODE, .6f));
			text(vg, w - 95, module && module->bipolar[index] ? "±5V" : "0-10V", NVG_ALIGN_CENTER, shade(RANGE, .7f));
			text(vg, w - 57, string::f("GRID %d", n), NVG_ALIGN_CENTER, shade(GRID, .7f));
		}
		text(vg, w - 6, "SHAPE", NVG_ALIGN_RIGHT, shade(SHAPE, .9f));
		nvgRestore(vg);
	}
};

// ------------------------------------------------------------------ módulo
struct QuaternaWidget : ModuleWidget {
	int shownTheme = -1;
	static std::string themePath(int t) { return asset::plugin(pluginInstance, string::f("res/Quaterna/%s.svg", THEME_NAMES[t])); }

	QuaternaWidget(Quaterna* module) {
		typedef Quaterna Q;
		setModule(module);
		shownTheme = module ? module->theme : library().defaultTheme;
		setPanel(createPanel(themePath(shownTheme)));
		for (int i = 0; i < 4; i++) {
			auto* screen = new Screen;
			screen->module = module;
			screen->index = i;
			screen->preview = defaultShape(i);
			screen->box.pos = mm2px(metcha_quaterna_layout::SCREEN_POS[i]);
			screen->box.size = mm2px(metcha_quaterna_layout::SCREEN_SIZE);
			screen->initCache();
			addChild(screen);
			addParam(createParamCentered<QKnob>(mm2px(metcha_quaterna_layout::param::RATE[i]), module, Q::RATE_PARAM + i));
			addParam(createParamCentered<QKnob>(mm2px(metcha_quaterna_layout::param::PHASE[i]), module, Q::PHASE_PARAM + i));
			addParam(createParamCentered<QKnob>(mm2px(metcha_quaterna_layout::param::RISE[i]), module, Q::RISE_PARAM + i));
			addParam(createParamCentered<QKnob>(mm2px(metcha_quaterna_layout::param::SMOOTH[i]), module, Q::SMOOTH_PARAM + i));
			addParam(createParamCentered<QKnob>(mm2px(metcha_quaterna_layout::param::DEPTH[i]), module, Q::DEPTH_PARAM + i));
			addParam(createParamCentered<QButton>(mm2px(metcha_quaterna_layout::param::MODE[i]), module, Q::MODE_PARAM + i));
			addParam(createParamCentered<QButton>(mm2px(metcha_quaterna_layout::param::SYNC[i]), module, Q::SYNC_PARAM + i));
			addChild(createLightCentered<QLight>(mm2px(metcha_quaterna_layout::light::MODE[i]), module, Q::MODE_LIGHT + i));
			addChild(createLightCentered<QLight>(mm2px(metcha_quaterna_layout::light::SYNC[i]), module, Q::SYNC_LIGHT + i));
			addInput(createInputCentered<QJack>(mm2px(metcha_quaterna_layout::in::TRIG[i]), module, Q::TRIG_INPUT + i));
			addInput(createInputCentered<QJack>(mm2px(metcha_quaterna_layout::in::RATE[i]), module, Q::RATE_INPUT + i));
			addInput(createInputCentered<QJack>(mm2px(metcha_quaterna_layout::in::PHASE[i]), module, Q::PHASE_INPUT + i));
			addInput(createInputCentered<QJack>(mm2px(metcha_quaterna_layout::in::RISE[i]), module, Q::RISE_INPUT + i));
			addInput(createInputCentered<QJack>(mm2px(metcha_quaterna_layout::in::SMOOTH[i]), module, Q::SMOOTH_INPUT + i));
			addInput(createInputCentered<QJack>(mm2px(metcha_quaterna_layout::in::DEPTH[i]), module, Q::DEPTH_INPUT + i));
			addOutput(createOutputCentered<QJack>(mm2px(metcha_quaterna_layout::out::OUT[i]), module, Q::OUT_OUTPUT + i));
			addOutput(createOutputCentered<QJack>(mm2px(metcha_quaterna_layout::out::END[i]), module, Q::END_OUTPUT + i));
		}
		addInput(createInputCentered<QJack>(mm2px(metcha_quaterna_layout::CLOCK_INPUT), module, Q::CLOCK_INPUT));
		addInput(createInputCentered<QJack>(mm2px(metcha_quaterna_layout::RESET_INPUT), module, Q::RESET_INPUT));
		addInput(createInputCentered<QJack>(mm2px(metcha_quaterna_layout::ALL_RATE_INPUT), module, Q::ALL_RATE_INPUT));
		addInput(createInputCentered<QJack>(mm2px(metcha_quaterna_layout::ALL_DEPTH_INPUT), module, Q::ALL_DEPTH_INPUT));
		addOutput(createOutputCentered<QJack>(mm2px(metcha_quaterna_layout::POLY_OUTPUT), module, Q::POLY_OUTPUT));
		addOutput(createOutputCentered<QJack>(mm2px(metcha_quaterna_layout::MIX_OUTPUT), module, Q::MIX_OUTPUT));
	}
	void step() override {
		auto* m = static_cast<Quaterna*>(module);
		int theme = m ? m->theme : library().defaultTheme;
		if (theme != shownTheme) {
			shownTheme = theme;
			setPanel(createPanel(themePath(theme)));
		}
		if (m) m->sendPending();
		ModuleWidget::step();
	}
	void appendContextMenu(Menu* menu) override {
		auto* m = static_cast<Quaterna*>(module);
		if (!m) return;
		menu->addChild(new MenuSeparator);
		menu->addChild(createSubmenuItem("Global presets", "", [=](Menu* sub) {
			for (bool save : {false, true}) {
				sub->addChild(createSubmenuItem(save ? "Save slot" : "Load slot", "", [=](Menu* slots) {
					for (int i = 1; i <= 8; ++i) {
						std::string path = asset::user(string::f("MetchaQuaterna-Preset%d.json", i));
						slots->addChild(createMenuItem(string::f("Slot %d", i), "", [=]() {
							if (save && system::isFile(path) && !osdialog_message(OSDIALOG_WARNING, OSDIALOG_YES_NO, "Replace this preset?")) return;
							if (!m->presetFile(path, save)) osdialog_message(OSDIALOG_ERROR, OSDIALOG_OK, "Could not read or write preset.");
						}, !save && !system::isFile(path)));
					}
				}));
				sub->addChild(createMenuItem(save ? "Export JSON..." : "Import JSON...", "", [=]() {
					auto* filters = osdialog_filters_parse("JSON:json");
					char* path = osdialog_file(save ? OSDIALOG_SAVE : OSDIALOG_OPEN, nullptr, save ? "Quaterna.json" : nullptr, filters);
					osdialog_filters_free(filters);
					if (!path) return;
					bool ok = m->presetFile(path, save);
					free(path);
					if (!ok) osdialog_message(OSDIALOG_ERROR, OSDIALOG_OK, "Could not read or write preset.");
				}));
			}
		}));
		menu->addChild(createSubmenuItem("Phase spread", "", [=](Menu* sub) {
			for (int deg : {0, 45, 90, 180}) sub->addChild(createMenuItem(string::f("%d degrees", deg), "", [=]() {
				for (int i = 0; i < 4; ++i) m->params[Quaterna::PHASE_PARAM + i].setValue((i * deg % 360) / 360.f);
			}));
			sub->addChild(createSubmenuItem("Custom spread", "", [=](Menu* custom) {
				for (int deg = 15; deg < 360; deg += 15)
					custom->addChild(createMenuItem(string::f("%d degrees", deg), "", [=]() {
						for (int i = 0; i < 4; ++i) m->params[Quaterna::PHASE_PARAM + i].setValue((i * deg % 360) / 360.f);
					}));
			}));
		}));
		menu->addChild(createSubmenuItem("Copy rate to all", "", [=](Menu* sub) {
			for (int source = 0; source < 4; ++source)
				sub->addChild(createMenuItem(string::f("LFO %d", source + 1), "", [=]() {
					for (int i = 0; i < 4; ++i) {
						m->params[Quaterna::RATE_PARAM + i].setValue(m->params[Quaterna::RATE_PARAM + source].getValue());
						m->params[Quaterna::SYNC_PARAM + i].setValue(m->params[Quaterna::SYNC_PARAM + source].getValue());
					}
				}));
		}));
		menu->addChild(createSubmenuItem("Copy shape to all", "", [=](Menu* sub) {
			for (int source = 0; source < 4; ++source)
				sub->addChild(createMenuItem(string::f("LFO %d", source + 1), "", [=]() {
					const Shape shape = m->shapes[source];
					for (int i = 0; i < 4; ++i) m->setShape(i, shape);
				}));
		}));
		menu->addChild(createMenuItem("Reset phases", "", [=]() { m->resetRequested = true; }));

		menu->addChild(createSubmenuItem("Panel theme", THEME_NAMES[m->theme], [=](Menu* sub) {
			for (int t = 0; t < 3; t++) sub->addChild(createCheckMenuItem(THEME_NAMES[t], "", [=]() { return m->theme == t; }, [=]() { m->theme = t; }));
			sub->addChild(new MenuSeparator);
			sub->addChild(createMenuItem("Use for new modules", "", [=]() {
				library().refresh();
				int previous = library().defaultTheme;
				library().defaultTheme = m->theme;
				if (!library().write()) library().defaultTheme = previous;
			}));
		}));
		static const int rates[] = {1, 2, 4, 24};
		static const char* const names[] = {"1/4 note", "1/8 note", "1/16 note", "24 PPQN"};
		menu->addChild(createSubmenuItem("Clock input pulse", "", [=](Menu* sub) {
			for (int i = 0; i < 4; i++) sub->addChild(createCheckMenuItem(names[i], "", [=]() { return m->ppqn == rates[i]; }, [=]() { m->ppqn = rates[i]; }));
		}));
		menu->addChild(createSubmenuItem("Internal tempo (no clock)", string::f("%.0f BPM", m->bpm.load()), [=](Menu* sub) {
			for (int b : {60, 80, 90, 100, 110, 120, 125, 128, 130, 135, 140, 150, 160, 174}) sub->addChild(createCheckMenuItem(string::f("%d BPM", b), "", [=]() { return m->bpm == b; }, [=]() { m->bpm = b; }));
		}));
		menu->addChild(createBoolPtrMenuItem("Snap points to grid (Ctrl inverts it)", "", &m->snap));
	}
};

} // namespace metcha_quaterna

Model* modelQuaterna = createModel<metcha_quaterna::Quaterna, metcha_quaterna::QuaternaWidget>("Quaterna");
