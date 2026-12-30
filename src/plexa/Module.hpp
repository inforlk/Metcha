// El módulo: mandos, conectores y guardado. El sonido está en Engine.hpp.
#pragma once
#include "../plugin.hpp"
#include "Engine.hpp"
#include "Library.hpp"

namespace plexa {

inline std::string hzText(float hz) { return hz >= 1000 ? string::f("%.3g kHz", hz / 1000) : hz >= 100 ? string::f("%.0f Hz", hz) : string::f("%.3g Hz", hz); }
inline std::string secondsText(float s) { return s < 1 ? string::f("%.3g ms", s * 1000) : string::f("%.2f s", s); }
inline std::string gainText(float g) { return g < 1e-4f ? "-inf dB" : string::f("%+.1f dB", 20 * std::log10(g)); }
inline std::string percent(float p) { return string::f("%.0f%%", p * 100); }
inline std::string timeText(float p, bool freeTime) { return freeTime ? secondsText(freeSeconds(p)) : TIMES[choice(p, TIME_COUNT)].name; }

// Lo que vale un mando según el efecto que hay en su ranura.
inline std::string valueText(int fx, int k, float p, bool freeTime) {
	static const char* const VOWELS[] = {"A", "E", "I", "O", "U"};
	switch (fx * 3 + k) {
		case FILTER * 3: return hzText(filterHz(p));
		case FILTER * 3 + 2: return FILTER_TYPES[choice(p, 5)];
		case FORMANT * 3: {
			int i = std::min(3, int(p * 4));
			float f = p * 4 - i;
			return f < .02f ? VOWELS[i] : f > .98f ? VOWELS[i + 1] : string::f("%s-%s %.0f%%", VOWELS[i], VOWELS[i + 1], f * 100);
		}
		case FORMANT * 3 + 1: return string::f("%+.1f st", (p - .5f) * 24);
		case COMB * 3: return hzText(combHz(p));
		case COMB * 3 + 1: return string::f("%+.0f%%", (p * 2 - 1) * 100);
		case DRIVE * 3: return percent(p);
		case DRIVE * 3 + 1: return string::f("%+.0f%%", (p * 2 - 1) * 100);
		case DRIVE * 3 + 2: return DRIVE_MODELS[choice(p, 6)];
		case CRUSH * 3: return string::f("%.1f bit", crushBits(p));
		case CRUSH * 3 + 1: return p < .002f ? "OFF" : hzText(downHz(p));
		case PHASER * 3: return hzText(phaserHz(p));
		case PHASER * 3 + 2: return slowHz(p) <= 0 ? "OFF" : hzText(slowHz(p));
		case CHORUS * 3: return hzText(std::max(.03f, slowHz(p)));
		case PITCH * 3: return string::f("%+d st", semitones(p));
		case PITCH * 3 + 1: return secondsText(grainSeconds(p));
		case PITCH * 3 + 2: return string::f("%.0f ct", p * 50);
		case DELAY * 3: case STUTTER * 3: return timeText(p, freeTime);
		case DELAY * 3 + 2: return string::f("%+.0f%%", (p * 2 - 1) * 100);
		case REVERB * 3 + 1: return secondsText(decaySeconds(p));
		case STUTTER * 3 + 1: return string::f("%+.0f st", std::round((p - .5f) * 48));
		case AMP * 3: case EXT * 3: case EXT * 3 + 1: return gainText(levelGain(p));
		case AMP * 3 + 1: return std::fabs(p - .5f) < .005f ? "C" : string::f("%.0f%% %s", std::fabs(p * 2 - 1) * 100, p < .5f ? "L" : "R");
		case AMP * 3 + 2: case EXT * 3 + 2: return percent(p * 2);
	}
	return percent(p);
}

// Estado de fábrica de las ranuras: suena a Plexa nada más conectar audio.
struct SlotDefault { int fx, path, mode; float rate, depth, mix; int target; const char* steps; };
static const SlotDefault SLOT_DEFAULTS[SLOTS] = {
	{FILTER, PATH_BOTH, SYNC, 3 / 16.f, .3f, 1, 0, "11111111111111111111111111111111"},
	{DRIVE, PATH_A, TRIG, 11 / 16.f, .25f, .7f, 0, "10001000100010001000100010001010"},
	{CRUSH, PATH_B, SYNC, 5 / 16.f, -.3f, .8f, 1, "00110000001100000011000000110011"},
	{STUTTER, PATH_BOTH, TRIG, 5 / 16.f, 0, 1, 0, "00000000000000110000000000001111"},
	{DELAY, PATH_B, SYNC, 3 / 16.f, 0, .5f, 0, "00000010000000100000001000000010"},
	{REVERB, PATH_BOTH, SYNC, 2 / 16.f, 0, .3f, 0, "11111111111111111111111111111111"},
};
static const int JOIN_DEFAULTS[SLOTS - 1] = {STRAIGHT, CROSS, STRAIGHT, CROSS, STRAIGHT};

struct Plexa : Module {
	enum ParamId {
		ENUMS(P1_PARAM, 6), ENUMS(P2_PARAM, 6), ENUMS(P3_PARAM, 6), ENUMS(DEPTH_PARAM, 6), ENUMS(MIX_PARAM, 6),
		ENUMS(FX_PARAM, 6), ENUMS(PATH_PARAM, 6), ENUMS(ON_PARAM, 6), ENUMS(RATE_PARAM, 6), ENUMS(MODE_PARAM, 6),
		ENUMS(TARGET_PARAM, 6), ENUMS(CV_TARGET_PARAM, 6), ENUMS(FREE_TIME_PARAM, 6), ENUMS(JOIN_PARAM, 5),
		BALANCE_PARAM, STEPS_PARAM, STEP_SIZE_PARAM, SWING_PARAM, VARY_PARAM, LOCK_PARAM, MASTER_MIX_PARAM, LEVEL_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		LEFT_INPUT, RIGHT_INPUT, CLOCK_INPUT, RESET_INPUT, VARY_INPUT, SCENE_INPUT, MIX_INPUT, RETURN_INPUT,
		ENUMS(CV_INPUT, 6), ENUMS(GATE_INPUT, 6), INPUTS_LEN
	};
	enum OutputId { SEND_OUTPUT, CURVES_OUTPUT, LEFT_OUTPUT, RIGHT_OUTPUT, OUTPUTS_LEN };
	enum LightId { LIGHTS_LEN };

	// Estado de la interfaz. Las curvas llegan al audio por el buzón de cada ranura.
	Shape shapes[SLOTS];
	bool unsent[SLOTS] = {};
	int grid[SLOTS] = {8, 8, 8, 8, 8, 8};
	int selected = 0;
	int theme = library().defaultTheme;
	bool snap = false;
	std::atomic<int> ppqn{1};
	std::atomic<float> bpm{120};
	std::atomic<float> shownPhase[SLOTS];
	std::atomic<bool> shownOpen[SLOTS];
	std::atomic<int> shownStep{0};

	Engine engine;
	dsp::SchmittTrigger clockTrigger, resetTrigger, varyTrigger, gateTrigger[SLOTS];

	int fxOf(int slot) { return clamp((int) params[FX_PARAM + slot].getValue(), 0, FX_COUNT - 1); }
	bool freeTime(int slot) { return params[FREE_TIME_PARAM + slot].getValue() > .5f; }

	struct EffectQuantity : ParamQuantity {
		int slot() { return (paramId - P1_PARAM) % 6; }
		int which() { return (paramId - P1_PARAM) / 6; }
		Plexa* plexa() { return static_cast<Plexa*>(module); }
		int fx() { return plexa()->fxOf(slot()); }
		std::string getLabel() override { return string::f("%d %s: %s", slot() + 1, FX[fx()].name, FX[fx()].label[which()]); }
		float getDefaultValue() override { return FX[fx()].preset[which()]; }
		std::string getDisplayValueString() override { return valueText(fx(), which(), module->params[paramId].getValue(), plexa()->freeTime(slot())); }
		// Acepta un nombre de la lista (LP24, 1/8 T...) o un porcentaje del recorrido.
		void setDisplayValueString(std::string s) override {
			s = string::uppercase(string::trim(s));
			for (int i = 0; i <= 480; i++) if (string::uppercase(valueText(fx(), which(), i / 480.f, plexa()->freeTime(slot()))) == s) {
				setImmediateValue(i / 480.f);
				return;
			}
			char* end = nullptr;
			float v = std::strtof(s.c_str(), &end);
			if (end != s.c_str()) setImmediateValue(v / 100);
		}
	};
	struct RateQuantity : ParamQuantity {
		std::string getDisplayValueString() override {
			return static_cast<Plexa*>(module)->rateText(paramId - RATE_PARAM);
		}
	};
	std::string rateText(int slot) {
		float v = params[RATE_PARAM + slot].getValue();
		if (int(params[MODE_PARAM + slot].getValue()) != FREE) return DIVISIONS[rateDivision(v)].name;
		float hz = rateHz(v);
		return hz < .1f ? string::f("%.1f s", 1 / hz) : hz < 10 ? string::f("%.2f Hz", hz) : string::f("%.1f Hz", hz);
	}

	Plexa() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		std::vector<std::string> names;
		for (auto& f : FX) names.push_back(f.name);
		for (int i = 0; i < SLOTS; i++) {
			const auto& d = SLOT_DEFAULTS[i];
			std::string n = string::f("%d ", i + 1);
			configSwitch(FX_PARAM + i, 0, FX_COUNT - 1, d.fx, n + "Effect", names);
			for (int k = 0; k < 3; k++) configParam<EffectQuantity>(P1_PARAM + 6 * k + i, 0, 1, FX[d.fx].preset[k], n);
			configParam(DEPTH_PARAM + i, -1, 1, d.depth, n + "Curve depth", "%", 0, 100)->description = "How far the curve moves its target; negative values invert it";
			configParam(MIX_PARAM + i, 0, 1, d.mix, n + "Mix", "%", 0, 100);
			configSwitch(PATH_PARAM + i, 0, 2, d.path, n + "Path", {"A", "B", "A+B"});
			configSwitch(ON_PARAM + i, 0, 1, 1, n + "Active", {"Off", "On"});
			configParam<RateQuantity>(RATE_PARAM + i, 0, 1, d.rate, n + "Curve rate");
			configSwitch(MODE_PARAM + i, 0, CURVE_MODES - 1, d.mode, n + "Curve mode", {"Follows the clock", "Restarts when the slot opens", "Plays once when the slot opens", "Free running (Hz)"});
			configSwitch(TARGET_PARAM + i, 0, TARGETS - 1, d.target, n + "Curve target", {"1", "2", "3", "Mix"});
			configSwitch(CV_TARGET_PARAM + i, 0, CV_TARGETS - 1, 0, n + "CV target", {"1", "2", "3", "Mix", "Curve depth"});
			configSwitch(FREE_TIME_PARAM + i, 0, 1, 0, n + "Delay and stutter times", {"Clock divisions", "Milliseconds"});
			configInput(CV_INPUT + i, n + "CV")->description = "±10 V covers the whole range. Choose its target in the slot menu";
			configInput(GATE_INPUT + i, n + "Gate")->description = "While high, opens the slot even on empty steps";
			if (i < SLOTS - 1) configSwitch(JOIN_PARAM + i, 0, 2, JOIN_DEFAULTS[i], string::f("Paths after slot %d", i + 1), {"Straight", "Cross", "Mix"});
			shownPhase[i] = 0;
			shownOpen[i] = false;
		}
		configParam(BALANCE_PARAM, 0, 1, .5f, "Balance A / B", "% B", 0, 100);
		configParam(STEPS_PARAM, 1, MAX_STEPS, MAX_STEPS, "Steps")->snapEnabled = true;
		configSwitch(STEP_SIZE_PARAM, 0, STEP_SIZE_COUNT - 1, 3, "Step length", {"1/4", "1/8", "1/8 T", "1/16", "1/16 T", "1/32"});
		configParam(SWING_PARAM, .5f, .75f, .5f, "Swing", "%", 0, 100);
		configParam(VARY_PARAM, 0, 1, .2f, "Variation amount", "%", 0, 100);
		configSwitch(LOCK_PARAM, 0, 1, 0, "Lock pattern", {"Off", "On"});
		configParam(MASTER_MIX_PARAM, 0, 1, 1, "Dry / wet", "%", 0, 100);
		configParam(LEVEL_PARAM, 0, 2, 1, "Output level", " dB", -10, 20);
		configInput(LEFT_INPUT, "Left audio")->description = "Also accepts a stereo (2-channel) cable";
		configInput(RIGHT_INPUT, "Right audio")->description = "Unpatched: copies the left input";
		configInput(CLOCK_INPUT, "Clock")->description = "Unpatched: internal tempo (see menu)";
		configInput(RESET_INPUT, "Reset")->description = "Back to the first step";
		configInput(VARY_INPUT, "Variation trigger")->description = "Each trigger creates a new variation of the pattern";
		configInput(SCENE_INPUT, "Scene CV")->description = "Reserved for a later version: it does nothing yet";
		configInput(MIX_INPUT, "Dry / wet CV")->description = "±10 V, added to the knob";
		configInput(RETURN_INPUT, "Return")->description = "Stereo (2 channels) from the external module";
		configOutput(SEND_OUTPUT, "Send")->description = "Stereo (2 channels) to the external module. Used by the first slot set to EXT";
		configOutput(CURVES_OUTPUT, "Curves")->description = "6 channels, one per slot, 0-10 V";
		configOutput(LEFT_OUTPUT, "Left audio");
		configOutput(RIGHT_OUTPUT, "Right audio");
		configBypass(LEFT_INPUT, LEFT_OUTPUT);
		configBypass(RIGHT_INPUT, RIGHT_OUTPUT);
		defaults();
		for (int i = 0; i < SLOTS; i++) {
			engine.slot[i].shape.set(shapes[i]);
			engine.slot[i].fx.setType(fxOf(i));
		}
		engine.seed = random::u32() | 1;
		engine.setSampleRate(48000);
	}
	void onSampleRateChange(const SampleRateChangeEvent& e) override { engine.setSampleRate(e.sampleRate); }

	// ---- hilo de la interfaz
	void setShape(int i, const Shape& s) {
		shapes[i] = s;
		unsent[i] = !engine.slot[i].mailbox.post(s);
	}
	void sendPending() {
		for (int i = 0; i < SLOTS; i++) if (unsent[i]) unsent[i] = !engine.slot[i].mailbox.post(shapes[i]);
	}
	void setRow(int slot, const char* steps) {
		for (int k = 0; k < MAX_STEPS; k++) engine.pattern.level[slot][k] = steps[k] == '1' ? 100 : 0;
		engine.pattern.flipped[slot] = 0;
	}
	void defaults() {
		for (int i = 0; i < SLOTS; i++) {
			setShape(i, defaultShape(i));
			setRow(i, SLOT_DEFAULTS[i].steps);
			engine.pattern.locked[i] = false;
			grid[i] = 8;
		}
		selected = 0;
		snap = false;
	}
	// Pone un efecto con sus ajustes de partida. El cambio se deshace como cualquier mando.
	void loadFx(int slot, int fx) {
		if (fx == fxOf(slot)) return;
		params[FX_PARAM + slot].setValue(fx);
		for (int k = 0; k < 3; k++) params[P1_PARAM + 6 * k + slot].setValue(FX[fx].preset[k]);
		params[MIX_PARAM + slot].setValue(FX[fx].mix);
	}
	// Recorrido sencillo: todo en serie, sin pasos ni curvas.
	void cleanChain() {
		for (int i = 0; i < SLOTS; i++) {
			params[PATH_PARAM + i].setValue(PATH_BOTH);
			params[ON_PARAM + i].setValue(0);
			params[DEPTH_PARAM + i].setValue(0);
			if (i < SLOTS - 1) params[JOIN_PARAM + i].setValue(STRAIGHT);
			for (int k = 0; k < MAX_STEPS; k++) engine.pattern.level[i][k] = 100;
			engine.pattern.flipped[i] = 0;
		}
	}

	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		// Los mandos de los efectos toman por defecto el valor del efecto cargado: ahora, el de fábrica.
		for (int i = 0; i < SLOTS; i++) for (int k = 0; k < 3; k++) params[P1_PARAM + 6 * k + i].setValue(FX[SLOT_DEFAULTS[i].fx].preset[k]);
		defaults();
		ppqn = 1;
		bpm = 120;
	}
	// Azar con criterio: efectos, curvas y patrones nuevos; el nivel y la mezcla general no se tocan.
	void onRandomize(const RandomizeEvent& e) override {
		auto roll = []() { return random::uniform(); };
		static const int lengths[] = {2, 4, 8, 16};
		for (int i = 0; i < SLOTS; i++) {
			int fx = random::u32() % EXT;
			params[FX_PARAM + i].setValue(fx);
			for (int k = 0; k < 3; k++) params[P1_PARAM + 6 * k + i].setValue(clamp(FX[fx].preset[k] + (roll() - .5f) * .6f, 0.f, 1.f));
			params[MIX_PARAM + i].setValue(clamp(FX[fx].mix - roll() * .3f, .15f, 1.f));
			params[DEPTH_PARAM + i].setValue(roll() - .5f);
			params[TARGET_PARAM + i].setValue(roll() < .75f ? 0 : 1);
			params[PATH_PARAM + i].setValue(random::u32() % 3);
			params[MODE_PARAM + i].setValue(roll() < .6f ? SYNC : TRIG);
			params[RATE_PARAM + i].setValue((2 + random::u32() % 11) / 16.f);
			if (i < SLOTS - 1) params[JOIN_PARAM + i].setValue(random::u32() % 3);
			setShape(i, factoryShapes()[random::u32() % factoryShapes().size()].shape);
			// Un motivo corto que se repite suena más a ritmo que 32 pasos sueltos.
			int n = lengths[random::u32() % 4];
			float density = .2f + .6f * roll();
			uint32_t bits = random::u32();
			for (int k = 0; k < MAX_STEPS; k++) {
				int j = k % n;
				bool hit = ((bits >> j) & 1 ? .35f : .75f) < density + (j == int(bits >> 28) % n ? 1 : 0);
				engine.pattern.level[i][k] = hit ? 100 : 0;
			}
			engine.pattern.flipped[i] = 0;
		}
	}
	json_t* dataToJson() override {
		json_t* root = json_object();
		json_t* list = json_array();
		for (int i = 0; i < SLOTS; i++) {
			json_t* j = json_object();
			json_object_set_new(j, "points", shapeToJson(shapes[i]));
			json_object_set_new(j, "grid", json_integer(grid[i]));
			json_t* row = json_array();
			for (auto& l : engine.pattern.level[i]) json_array_append_new(row, json_integer(l.load()));
			json_object_set_new(j, "steps", row);
			json_object_set_new(j, "variation", json_integer(engine.pattern.flipped[i].load()));
			json_object_set_new(j, "locked", json_boolean(engine.pattern.locked[i].load()));
			json_array_append_new(list, j);
		}
		json_object_set_new(root, "slots", list);
		json_object_set_new(root, "selected", json_integer(selected));
		json_object_set_new(root, "theme", json_integer(theme));
		json_object_set_new(root, "snap", json_boolean(snap));
		json_object_set_new(root, "ppqn", json_integer(ppqn.load()));
		json_object_set_new(root, "bpm", json_real(bpm.load()));
		return root;
	}
	void dataFromJson(json_t* root) override {
		json_t* list = json_object_get(root, "slots");
		for (int i = 0; i < SLOTS; i++) {
			json_t* j = json_array_get(list, i);
			if (!j) continue;
			Shape s;
			if (shapeFromJson(json_object_get(j, "points"), s)) setShape(i, s);
			int g = json_integer_value(json_object_get(j, "grid"));
			if (g >= 1 && g <= 32) grid[i] = g;
			json_t* row = json_object_get(j, "steps");
			if (json_is_array(row)) for (int k = 0; k < MAX_STEPS; k++) engine.pattern.level[i][k] = clamp((int) json_integer_value(json_array_get(row, k)), 0, 100);
			engine.pattern.flipped[i] = (uint32_t) json_integer_value(json_object_get(j, "variation"));
			engine.pattern.locked[i] = json_is_true(json_object_get(j, "locked"));
		}
		selected = clamp((int) json_integer_value(json_object_get(root, "selected")), 0, SLOTS - 1);
		json_t* j = json_object_get(root, "theme");
		if (j) theme = clamp((int) json_integer_value(j), 0, 2);
		snap = json_is_true(json_object_get(root, "snap"));
		j = json_object_get(root, "ppqn");
		if (j) ppqn = clamp((int) json_integer_value(j), 1, 96);
		j = json_object_get(root, "bpm");
		if (j) bpm = clamp((float) json_number_value(j), 20.f, 300.f);
	}

	// ---- hilo de audio
	static float safe(float v) { return std::isfinite(v) ? v : 0.f; }
	int pick(int param) { return int(params[param].getValue() + .5f); }
	void readControls() {
		for (int i = 0; i < SLOTS; i++) {
			auto& s = engine.slot[i].set;
			s.fx = fxOf(i);
			s.path = pick(PATH_PARAM + i);
			s.mode = pick(MODE_PARAM + i);
			s.target = pick(TARGET_PARAM + i);
			s.cvTarget = pick(CV_TARGET_PARAM + i);
			s.on = pick(ON_PARAM + i);
			s.freeTime = pick(FREE_TIME_PARAM + i);
			for (int k = 0; k < 3; k++) s.p[k] = params[P1_PARAM + 6 * k + i].getValue();
			s.mix = params[MIX_PARAM + i].getValue();
			s.depth = params[DEPTH_PARAM + i].getValue();
			s.rate = params[RATE_PARAM + i].getValue();
			s.cv = clamp(safe(inputs[CV_INPUT + i].getVoltage()) * .1f, -1.f, 1.f);
			gateTrigger[i].process(inputs[GATE_INPUT + i].getVoltage(), .1f, 1.f);
			s.gate = gateTrigger[i].isHigh();
			s.returned = inputs[RETURN_INPUT].isConnected();
			if (i < SLOTS - 1) engine.set.join[i] = pick(JOIN_PARAM + i);
			shownPhase[i].store(float(engine.slot[i].phase), std::memory_order_relaxed);
			shownOpen[i].store(engine.slot[i].open, std::memory_order_relaxed);
			outputs[CURVES_OUTPUT].setVoltage(engine.slot[i].curve * 10, i);
		}
		shownStep.store(engine.step, std::memory_order_relaxed);
		auto& g = engine.set;
		g.balance = params[BALANCE_PARAM].getValue();
		g.steps = pick(STEPS_PARAM);
		g.stepSize = pick(STEP_SIZE_PARAM);
		g.swing = params[SWING_PARAM].getValue();
		g.mix = clamp(params[MASTER_MIX_PARAM].getValue() + safe(inputs[MIX_INPUT].getVoltage()) * .1f, 0.f, 1.f);
		g.level = params[LEVEL_PARAM].getValue();
		g.ppqn = ppqn.load(std::memory_order_relaxed);
		g.bpm = bpm.load(std::memory_order_relaxed);
		g.external = inputs[CLOCK_INPUT].isConnected();
		outputs[CURVES_OUTPUT].setChannels(SLOTS);
		outputs[SEND_OUTPUT].setChannels(2);
	}
	void process(const ProcessArgs& args) override {
		if (engine.wantsControl()) readControls();
		if (varyTrigger.process(inputs[VARY_INPUT].getVoltage(), .1f, 1.f) && !pick(LOCK_PARAM))
			engine.pattern.vary(params[VARY_PARAM].getValue(), [&]() { return engine.random(); });
		bool pulse = clockTrigger.process(inputs[CLOCK_INPUT].getVoltage(), .1f, 1.f);
		bool reset = resetTrigger.process(inputs[RESET_INPUT].getVoltage(), .1f, 1.f);

		float left = safe(inputs[LEFT_INPUT].getVoltage()) * .2f, right = left;
		if (inputs[RIGHT_INPUT].isConnected()) right = safe(inputs[RIGHT_INPUT].getVoltage()) * .2f;
		else if (inputs[LEFT_INPUT].getChannels() >= 2) right = safe(inputs[LEFT_INPUT].getVoltage(1)) * .2f;
		float backLeft = safe(inputs[RETURN_INPUT].getVoltage()) * .2f;
		float backRight = inputs[RETURN_INPUT].getChannels() >= 2 ? safe(inputs[RETURN_INPUT].getVoltage(1)) * .2f : backLeft;

		float l, r;
		engine.process(left, right, leftRight(backLeft, backRight), pulse, reset, &l, &r);
		outputs[LEFT_OUTPUT].setVoltage(l * 5);
		outputs[RIGHT_OUTPUT].setVoltage(r * 5);
		const f4 send = engine.send;
		int path = engine.loopOwner < 0 ? int(PATH_A) : engine.slot[engine.loopOwner].set.path;
		float a = path == PATH_B ? 0 : path == PATH_A ? 5 : 2.5f, b = path == PATH_A ? 0 : path == PATH_B ? 5 : 2.5f;
		outputs[SEND_OUTPUT].setVoltage(send[0] * a + send[2] * b, 0);
		outputs[SEND_OUTPUT].setVoltage(send[1] * a + send[3] * b, 1);
	}
};

} // namespace plexa
