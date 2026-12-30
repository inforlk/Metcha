// Metcha Gemina: oscilador wavetable doble con pantalla, menús y presets.
#include "plugin.hpp"
#include "GeminaEngine.hpp"
#include "LcdFont.hpp"
#include "layout.hpp"
#include <atomic>
#include <array>
#include <thread>
#include <osdialog.h>
#include "Wave.hpp"
#include "GeminaStep.hpp"
#include "Usability.hpp"
#include "Preferences.hpp"

using namespace gemina;

static const int NKNOB = 8; // COARSE..MODB (lo que guarda un preset)

struct Preset {
	bool favorite = false, locked = false; int category = 0; char name[9] = "Init";
	float knob[NKNOB] = {0, 0, 0, 0.5f, 0, 0, 0, 0};
	Settings s;
};

// Compare only the data stored in a preset; names, favorites, CV and trims
// are deliberately outside the preset-bank sound format.
static bool sameSettings(const Settings& a, const Settings& b) {
	return a.bank[0] == b.bank[0] && a.bank[1] == b.bank[1]&&
		a.multi[0] == b.multi[0] && a.multi[1] == b.multi[1] && a.sync == b.sync&&
		a.pulse == b.pulse && a.modA == b.modA && a.combo == b.combo && a.tilt == b.tilt&&
		a.drive == b.drive && a.echo == b.echo && a.chordType == b.chordType&&
		a.echoMode == b.echoMode && a.echoTiming == b.echoTiming && a.echoFeedback == b.echoFeedback &&
		a.reverbSize == b.reverbSize && a.reverbDecay == b.reverbDecay &&
		a.reverbDamping == b.reverbDamping && a.reverbPredelay == b.reverbPredelay &&
		a.detune == b.detune && a.decay == b.decay && a.comboB == b.comboB&&
		a.tiltB == b.tiltB && a.driveB == b.driveB && a.echoB == b.echoB&&
		a.detuneB == b.detuneB && a.decayB == b.decayB && a.quant == b.quant&&
		a.intSync == b.intSync && a.chord == b.chord && a.perc == b.perc && a.lfo == b.lfo;
}
static bool samePresetSound(const Preset& a, const Preset& b) {
	if (!sameSettings(a.s, b.s)) return false;
	for (int k = 0; k<NKNOB; k++) if (std::fabs(a.knob[k]-b.knob[k])>1e-5f) return false;
	return true;
}
// Search and random selection share exactly the same predicate. Run only on
// the UI thread, over a copied bank, never in the sample-processing path.
static std::vector<int> matchingPresets(const std::vector<Preset>& bank, const std::string& query,
		int category = -1, bool favorites = false, int slotFilter = 0) {
	std::vector<int> matches;
	for (int i = 0; i<int(bank.size()); i++) {
		const auto& p = bank[i];
		if ((slotFilter == 1&&!isFactorySlot(i)) || (slotFilter == 2 && isFactorySlot(i))) continue;
		if ((category >= 0 && p.category != category) || (favorites&&!p.favorite)) continue;
		auto value = string::f("%03d %d %s %s", i+1, i+1, p.name, CATEGORIES[clamp(p.category, 0, 7)]);
		if (matchesSearch(value, query)) matches.push_back(i);
	}
	return matches;
}
static int randomPresetSlot(std::vector<int> matches, int current, uint32_t randomValue) {
	if (matches.size()>1) matches.erase(std::remove(matches.begin(), matches.end(), current), matches.end());
	return matches.empty() ? -1:matches[randomValue%matches.size()];
}

// Presets de fábrica (diseño propio)
#include "FactoryPresets.inc"
static std::vector<Preset> factoryPresets() {
	std::vector<Preset> v(PRESET_SLOTS);
	auto P = [&](int i, const char* n) -> Preset& { Preset& p = v[i]; std::snprintf(p.name, 9, "%s", n); return p; };
	for (int i = 0; i < PRESET_SLOTS; i++) std::snprintf(v[i].name, 9, "User%03d", i + 1);
	P(0, "Init");
	{ Preset& p = P(1, "GlassFM"); p.s.bank[0] = 0; p.s.bank[1] = 4; p.s.quant = true; p.knob[2] = 0.3f; p.knob[3] = 11 / 15.f; p.knob[4] = 0.15f; }
	{ Preset& p = P(2, "RingBell"); p.s.combo = CB_RING; p.s.bank[0] = 44; p.s.bank[1] = 5; p.knob[3] = 0.62f; p.knob[4] = 0.4f; p.knob[5] = 0.3f; }
	{ Preset& p = P(3, "PongBass"); p.knob[0] = -2; p.s.combo = CB_PONG; p.s.bank[0] = 2; p.s.bank[1] = 20; p.s.quant = true; p.knob[3] = 8 / 15.f; p.knob[5] = 0.5f; }
	{ Preset& p = P(4, "XorGrit"); p.s.combo = CB_XOR; p.s.bank[0] = 32; p.s.bank[1] = 0; p.knob[3] = 0.53f; p.knob[4] = 0.3f; }
	{ Preset& p = P(5, "Chord7"); p.s.chord = true; p.s.chordType = 25; p.s.detune = 30; p.s.drive = 40; p.s.bank[0] = 8; p.knob[4] = 0.35f; }
	{ Preset& p = P(6, "MinPad"); p.knob[0] = -1; p.s.chord = true; p.s.chordType = 55; p.s.detune = 50; p.s.echo = 40; p.s.bank[0] = 60; p.knob[4] = 0.6f; }
	{ Preset& p = P(7, "PercKick"); p.knob[0] = -3; p.s.perc = true; p.s.decay = 62; p.s.bank[0] = 0; p.s.bank[1] = 0; p.knob[2] = 0.45f; p.s.quant = true; p.knob[3] = 8 / 15.f; }
	{ Preset& p = P(8, "SyncLead"); p.s.intSync = true; p.s.sync = SY_HARD; p.s.combo = CB_PONG; p.s.bank[1] = 21; p.knob[3] = 0.72f; p.knob[5] = 0.4f; }
	{ Preset& p = P(9, "Glitch"); p.s.combo = CB_GLCH; p.s.bank[0] = 28; p.s.bank[1] = 52; p.knob[3] = 0.55f; p.s.pulse = PU_GLCH; }
	{ Preset& p = P(10, "EchoComb"); p.s.combo = CB_MIN; p.s.echo = 85; p.s.bank[0] = 48; p.s.bank[1] = 12; p.knob[3] = 0.4f; }
	{ Preset& p = P(11, "FoldSaw"); p.s.bank[0] = 0; p.knob[4] = 0.45f; p.knob[6] = 0.55f; }
	{ Preset& p = P(12, "TiltFb"); p.s.tilt = 60; p.s.tiltB = true; p.s.bank[0] = 0; p.knob[4] = 0.1f; }
	{ Preset& p = P(13, "VoxTalk"); p.s.bank[0] = 61; p.s.bank[1] = 9; p.s.combo = CB_OSC1; p.knob[4] = 0.5f; p.s.multi[0] = 1; }
	{ Preset& p = P(14, "ChipArp"); p.s.bank[0] = 36; p.s.bank[1] = 37; p.s.combo = CB_AND; p.s.quant = true; p.knob[3] = 11 / 15.f; }
	{ Preset& p = P(15, "LFOwob"); p.s.lfo = LFO_BOTH; p.s.bank[0] = 0; p.s.bank[1] = 1; p.knob[3] = 0.6f; }
	{ Preset& p = P(16, "Cello"); p.knob[0] = -1.3f; p.s.bank[0] = 64; p.knob[4] = 0.35f; }
	{ Preset& p = P(17, "StrChord"); p.knob[0] = -1; p.s.chord = true; p.s.chordType = 18; p.s.detune = 25; p.s.drive = 25; p.s.bank[0] = 65; p.knob[4] = 0.5f; }
	{ Preset& p = P(18, "LFOramp"); p.s.lfo = LFO_BOTH; p.s.bank[0] = 68; p.s.bank[1] = 69; p.knob[3] = 0.6f; }
	const char* names[] = {"Amber","Quartz","Halo","Horn","Cane","303Rain","Dusk","Prism","Arcade","Harp","Seed","Subzero","Fusion","Entropy","Wax","Crystal","Choir9","Copper","Bamboo","Squawk","Mist","Aether","BitBell","Nylon","Maple","Deep","Aurora","Orbit","Tape","Ice","Cloud","Brass5","Flute","AcidSeq","Tundra","Ripple","Pixel","Kalimba","Bark","Earth","Sunrise","Flux","Velvet","Glisten","Vesper"};
	for(int i = 19; i<64; i++) {
		int j = i-19; Preset& a = P(i,names[j]); a.s.bank[0] = 72+(j%14)*4+j/14; a.s.bank[1] = (j*7+4)%128;
		a.s.combo = (j%14 == 11) ? 0:(8+j%8); a.s.quant = true; a.knob[3] = (8+j%5)/15.f;
		a.knob[4] = .15f+.12f*(j%7); a.knob[5] = .17f*(j%6); a.knob[6] = .07f*(j%5);
		a.s.chord = j%14 == 2 || j%14 == 6; a.s.chordType = 64+j%32; a.s.echo = a.s.chord ? 32:0;
		a.knob[0] = (j%14 == 11 || j%14 == 5) ? -2.f:(a.s.chord ? -1.f:0.f);
	}
	for(int i = 0; i<LEGACY_FACTORY; i++) v[i].category = factoryCategory(i);
	appendFactoryPresets(v);
	return v;
}

// Additional factory sounds are a separate bank: no user slot is overwritten.
static Preset fxFactorySound(int i) {
	static const char* names[] = {"RoomBell","RoomPlk","RoomBass","RoomKeys","HallPad","HallVox","HallAir","HallLead","ShimPad","ShimBell","ShimVox","ShimAir"};
	Preset p;
	i = clamp(i, 0, 11);
	std::snprintf(p.name, 9, "%s", names[i]);
	p.category = i < 4 ? 6 : 4;
	p.s.echoMode = FX_ROOM + i / 4;
	p.s.echo = 30 + (i / 4) * 12;
	p.s.reverbSize = 35 + (i % 4) * 15;
	p.s.reverbDecay = 35 + (i / 4) * 22;
	p.s.reverbDamping = 45;
	p.s.reverbPredelay = 10 + (i % 4) * 10;
	p.s.bank[0] = (i * 11) % NB;
	p.s.bank[1] = (i * 7 + 4) % NB;
	p.s.combo = i % 4 == 1 ? CB_RING : CB_OSC1;
	p.s.chord = i >= 4 && i % 4 == 0;
	p.knob[0] = i == 2 ? -2.f : 0.f;
	p.knob[4] = .2f + .12f * (i % 4);
	return p;
}

struct MetchaGemina : Module {
	enum ParamId {
		// Upper buttons: row 1 and row 2
		TABLE_PARAM, SYNC_PARAM, JOIN_PARAM, TILT_PARAM, AUX_PARAM, CYCLE_PARAM, ECHO_PARAM, DETUNE_PARAM,
		// Main knobs: left to right
		PITCH_PARAM, FINE_PARAM, SHAPE1_PARAM, SHAPE2_PARAM, FOLD_PARAM, FM2_TO_1_PARAM, RATIO_PARAM, MACRO_PARAM,
		// Middle buttons: left to right
		CHORD_PARAM, PERC_PARAM, LFO_PARAM, SYNC1_PARAM, QUANT_PARAM,
		// CV attenuators: upper row, then lower row
		SHAPE1_ATT_PARAM, SHAPE2_ATT_PARAM, FM2_TO_1_ATT_PARAM, FM_ATT_PARAM, FOLD_CV_ATT_PARAM, AUX_ATT_PARAM, RATIO_ATT_PARAM, MACRO_ATT_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		// Upper jack row: left to right
		VOCT1_INPUT, SYNC_TRIG_INPUT, SHAPE1_INPUT, SHAPE2_INPUT, FM2_TO_1_INPUT, VOCT2_INPUT,
		// Lower jack row: left to right
		FM_INPUT, FOLD_CV_INPUT, FOLD_IN_INPUT, AUX_INPUT, RATIO_INPUT, MACRO_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		// Center output block: upper row, then lower row
		MAIN_OUTPUT, OSC2_OUTPUT, PULSE_OUTPUT, FOLD_OUTPUT,
		OUTPUTS_LEN
	};
	enum LightId {
		// Preset, middle row, then output LEDs
		PRESET_LIGHT, CHORD_LIGHT, PERC_LIGHT, LFO1_LIGHT, LFO2_LIGHT, SYNC1_LIGHT, QUANT_LIGHT, MAIN_LIGHT, PULSE_LIGHT,
		LIGHTS_LEN
	};
	// Preset-bank wire format is independent of panel IDs. Keep this order for existing banks.
	static ParamId presetParam(int index) {
		static const ParamId ids[NKNOB] = {PITCH_PARAM, FINE_PARAM, FM2_TO_1_PARAM, RATIO_PARAM, SHAPE1_PARAM, SHAPE2_PARAM, FOLD_PARAM, MACRO_PARAM};
		return ids[index];
	}
	// Preserve button processing priority while making the actual button ID explicit.
	static ParamId buttonParam(int index) {
		static const ParamId ids[13] = {TABLE_PARAM, SYNC_PARAM, AUX_PARAM, CYCLE_PARAM, JOIN_PARAM, TILT_PARAM, ECHO_PARAM, DETUNE_PARAM, SYNC1_PARAM, CHORD_PARAM, QUANT_PARAM, LFO_PARAM, PERC_PARAM};
		return ids[index];
	}

	enum Focus {
		F_BANK1, F_BANK2, F_MULTI1, F_MULTI2, F_CHORDTYPE, F_SYNC, F_PULSE, F_MODA, F_COMBO, F_TILT, F_DRIVE,
		F_ECHO, F_DETUNE, F_DECAY,
		P_SLOT, P_SAVE, P_STEPMODE, P_STEPBEGIN, P_STEPEND, P_STEPDIV
	};
	enum StepMode { ST_OFF, ST_FWD, ST_REV, ST_FWRV, ST_RAND, ST_MODB };

	gemina::Engine voices[16];
	dsp::SchmittTrigger gates[16];
	EchoClock echoClock;
	std::unique_ptr<Tables> wave;
	std::vector<float> samples;
	std::atomic<int> viewMode{0}, brightness{100}, panelTheme{geminaDefaultTheme().load()}, intro{1};
	// Per-module UI preference: never modify immutable descriptions or the DSP.
	std::atomic<bool> controlTooltips{true};
	template<class Base>
	struct DescribedQuantity : Base {
		std::string getDescription() override {
			auto* owner = static_cast<MetchaGemina*>(this->module);
			return owner && !owner->controlTooltips.load() ? std::string{} : Base::getDescription();
		}
	};

	// Runtime-only: restored modules never show the insertion intro.
	std::atomic<bool> restoredFromJson{false};
	bool showStartupIntro(double elapsed) const {
		return !restoredFromJson.load() && intro.load() && elapsed < 2.6;
	}
	std::atomic<int> contextParam{-1};
	std::atomic<unsigned> contextSerial{0};
	void touch(int param) {
		contextParam = param;
		contextSerial.fetch_add(1, std::memory_order_release);
	}
	enum RandomLock { LOCK_PITCH = 1, LOCK_TABLES = 2, LOCK_JOIN = 4, LOCK_SHAPE = 8, LOCK_FM = 16, LOCK_FX = 32 };
	unsigned randomLocks = LOCK_PITCH;
	int randomAmount = 100;
	static constexpr int RECENT_COUNT = 8;
	std::array<int, RECENT_COUNT> recent{{-1, -1, -1, -1, -1, -1, -1, -1}};
	void noteRecent(int i) {
		if (i<0 || i >= PRESET_SLOTS) return;
		auto it = std::find(recent.begin(), recent.end(), i);
		if (it == recent.end()) it = recent.end()-1;
		std::move_backward(recent.begin(), it, it+1);
		recent[0] = i;
		menuDirty = true;
	}

	// The selected browser/STEP slot is independent of the sound loaded.
	// -1 denotes INIT/unsaved; the stored bank is never changed by INIT.
	int loadedSlot = 0;
	struct SoundState {
		Preset sound;
		int slot = 0, loadedSlot = 0;
	};
	SoundState undoSound, redoSound, ab[2], previewOriginal;
	bool previewing = false, previewPresetMode = false, previewMorph = false, previewSaveYes = false;
	int previewFocus = 0, previewNormalFocus = 0, previewLeft = 0, previewRight = 0, previewOsc = 0, previewSlot = -1;
	void previewPreset(int i) {
		if (i<0 || i >= PRESET_SLOTS) return;
		if (!previewing) {
			captureSound(previewOriginal);
			previewPresetMode = presetMode;
			previewMorph = morph;
			previewFocus = focus;
			previewNormalFocus = normalFocus;
			previewLeft = left;
			previewRight = right;
			previewOsc = lcdOsc;
			previewSaveYes = saveYes;
			previewing = true;
		}
		previewSlot = slot = i;
		apply(presets[i]);
		presetMode = true;
		focus = P_SLOT;
		morph = false;
		contextParam = -1;
		menuDirty = true;
		message("Preview");
	}
	void cancelPreview() {
		if (!previewing) return;
		previewing = false;
		previewSlot = -1;
		restoreSound(previewOriginal);
		presetMode = previewPresetMode;
		morph = previewMorph;
		focus = previewFocus;
		normalFocus = previewNormalFocus;
		left = previewLeft;
		right = previewRight;
		lcdOsc = previewOsc;
		saveYes = previewSaveYes;
		menuDirty = true;
		message("Restored");
	}
	void acceptPreview() {
		if (!previewing) return;
		int i = previewSlot;
		Preset audition;
		capture(audition);
		cancelPreview();
		remember();
		slot = loadedSlot = i;
		apply(audition);
		morph = false;
		focus = presetMode ? P_SLOT:F_COMBO;
		normalFocus = F_COMBO;
		left = F_BANK1;
		right = F_COMBO;
		contextParam = -1;
		noteRecent(i);
		message(presets[i].name);
	}
	bool savePreset(int i) {
		if (i<0 || i >= PRESET_SLOTS) return false;
		if (presets[i].locked) {
			message("Locked!");
			return false;
		}
		capture(presets[i]);
		slot = loadedSlot = i;
		bankDirty = menuDirty = true;
		message("Saved!");
		return true;
	}
	void resetBank() {
		for (int i = 0; i<PRESET_SLOTS; i++) if (!presets[i].locked) presets[i] = factory[i];
		bankDirty = true;
	}
	bool undoValid = false, redoValid = false, abValid[2] = {false, false};
	int abActive = 0;
	bool comparing() const {
		return abValid[0] || abValid[1];
	}
	void captureSound(SoundState& st) {
		capture(st.sound);
		st.slot = slot;
		st.loadedSlot = loadedSlot;
	}
	bool modified(const SoundState& st) const {
		return st.loadedSlot<0 || st.loadedSlot >= PRESET_SLOTS||!samePresetSound(st.sound, presets[st.loadedSlot]);
	}
	bool presetModified() {
		SoundState st;
		captureSound(st);
		return modified(st);
	}
	void remember() {
		captureSound(undoSound);
		undoValid = true;
		redoValid = false;
	}
	void restoreSound(const SoundState& st) {
		apply(st.sound);
		slot = st.slot;
		loadedSlot = st.loadedSlot;
		morph = false;
		focus = normalFocus = F_COMBO;
		left = F_BANK1;
		right = F_COMBO;
		if (presetMode) focus = P_SLOT;
		contextParam = -1;
	}
	void undo() {
		if (!undoValid) return;
		captureSound(redoSound);
		redoValid = true;
		restoreSound(undoSound);
		undoValid = false;
		message("Undo");
	}
	void redo() {
		if (!redoValid) return;
		captureSound(undoSound);
		undoValid = true;
		restoreSound(redoSound);
		redoValid = false;
		message("Redo");
	}
	void startAB() {
		captureSound(ab[0]);
		abValid[0] = true;
		abValid[1] = false;
		abActive = 0;
		contextParam = -1;
		menuDirty = true;
		message("Compare");
		compareMessage = true;
	}
	void switchAB() {
		int next = 1-abActive;
		captureSound(ab[abActive]);
		abValid[abActive] = true;
		if (abValid[next]) {
			remember();
			restoreSound(ab[next]);
		}
		abActive = next;
		contextParam = -1;
		menuDirty = true;
		message(next ? "Sound B":"Sound A");
		compareMessage = true;
	}
	void initializeSound() {
		remember();
		apply(Preset{});
		loadedSlot = -1;
		presetMode = morph = false;
		focus = normalFocus = F_COMBO;
		left = F_BANK1;
		right = F_COMBO;
		contextParam = -1;
		menuDirty = true;
		message("Init");
	}
	void loadPreset(int i) {
		if (i<0 || i >= PRESET_SLOTS) return;
		cancelPreview();
		remember();
		noteRecent(i);
		slot = loadedSlot = i;
		apply(presets[i]);
		morph = false;
		focus = presetMode ? P_SLOT:F_COMBO;
		normalFocus = F_COMBO;
		left = F_BANK1;
		right = F_COMBO;
		contextParam = -1;
		menuDirty = true;
		message(presets[i].name);
	}

	std::atomic<float> trace[512];
	std::atomic<unsigned> writePos{0};
	void installWave(std::vector<float> x) {
		std::unique_ptr<Tables> t(new Tables);
		t->build(x.data());
		swapWave(t, x);
		publishMenu();
	}
	template <typename T> static void randomDiscrete(T& candidate, T original, float amount) {
		if (random::uniform() >= amount) candidate = original;
	}
	void smart() {
		remember();
		Preset previous;
		capture(previous);
		Preset a = factory[factorySlot(1+random::u32()%(FACTORY_PRESETS-1))];
		a.s.bank[0] = random::u32()%NB;
		a.s.bank[1] = random::u32()%NB;
		a.knob[4] = random::uniform();
		a.knob[5] = random::uniform();
		a.knob[2] = random::uniform()*.14f;
		a.s.perc = set.perc;
		a.s.lfo = set.lfo;
		a.s.intSync = set.intSync;
		a.s.sync = set.sync;
		a.s.pulse = set.pulse;
		// Preserve explicit echo routing and feedback choices when randomizing.
		a.s.echoMode = previous.s.echoMode;
		a.s.echoTiming = previous.s.echoTiming;
		a.s.echoFeedback = previous.s.echoFeedback;
		a.s.reverbSize = previous.s.reverbSize;
		a.s.reverbDecay = previous.s.reverbDecay;
		a.s.reverbDamping = previous.s.reverbDamping;
		a.s.reverbPredelay = previous.s.reverbPredelay;

		if (randomLocks&LOCK_PITCH) {
			a.knob[0] = previous.knob[0];
			a.knob[1] = previous.knob[1];
		}
		if (randomLocks&LOCK_TABLES) {
			for (int i = 0; i<2; i++) a.s.bank[i] = previous.s.bank[i], a.s.multi[i] = previous.s.multi[i];
		}
		if (randomLocks&LOCK_JOIN) {
			a.s.combo = previous.s.combo;
			a.s.comboB = previous.s.comboB;
			a.s.chord = previous.s.chord;
			a.s.chordType = previous.s.chordType;
		}
		if (randomLocks&LOCK_SHAPE) {
			a.knob[4] = previous.knob[4];
			a.knob[5] = previous.knob[5];
		}
		if (randomLocks&LOCK_FM) {
			a.knob[2] = previous.knob[2];
			a.knob[3] = previous.knob[3];
			a.s.quant = previous.s.quant;
		}
		if (randomLocks&LOCK_FX) {
			a.knob[6] = previous.knob[6];
			a.knob[7] = previous.knob[7];
			a.s.tilt = previous.s.tilt;
			a.s.drive = previous.s.drive;
			a.s.echo = previous.s.echo;
			a.s.tiltB = previous.s.tiltB;
			a.s.driveB = previous.s.driveB;
			a.s.echoB = previous.s.echoB;
			a.s.detune = previous.s.detune;
			a.s.decay = previous.s.decay;
			a.s.detuneB = previous.s.detuneB;
			a.s.decayB = previous.s.decayB;
			a.s.modA = previous.s.modA;
		}
		// Continuous controls move only the chosen fraction towards the candidate.
		// Discrete modes switch with that probability (never interpolate mode IDs).
		if (randomAmount<100) {
			const float amount = randomAmount/100.f;
			for (int i = 0; i<NKNOB; i++) a.knob[i] = previous.knob[i]+(a.knob[i]-previous.knob[i])*amount;
			auto scale = [&](int& v, int old) {
				v = int(std::lround(old+(v-old)*amount));
			};

			for (int i = 0; i<2; i++) {
				randomDiscrete(a.s.bank[i], previous.s.bank[i], amount);
				randomDiscrete(a.s.multi[i], previous.s.multi[i], amount);
			}
			scale(a.s.tilt, previous.s.tilt);
			scale(a.s.drive, previous.s.drive);
			scale(a.s.echo, previous.s.echo);
			scale(a.s.detune, previous.s.detune);
			scale(a.s.decay, previous.s.decay);
			randomDiscrete(a.s.combo, previous.s.combo, amount);
			randomDiscrete(a.s.pulse, previous.s.pulse, amount);
			randomDiscrete(a.s.modA, previous.s.modA, amount);
			randomDiscrete(a.s.chordType, previous.s.chordType, amount);
			randomDiscrete(a.s.chord, previous.s.chord, amount);
			randomDiscrete(a.s.quant, previous.s.quant, amount);
			randomDiscrete(a.s.comboB, previous.s.comboB, amount);
			randomDiscrete(a.s.tiltB, previous.s.tiltB, amount);
			randomDiscrete(a.s.driveB, previous.s.driveB, amount);
			randomDiscrete(a.s.echoB, previous.s.echoB, amount);
			randomDiscrete(a.s.detuneB, previous.s.detuneB, amount);
			randomDiscrete(a.s.decayB, previous.s.decayB, amount);
		}
		apply(a);
		morph = false;
		menuDirty = true;
		message("Random");
	}
	std::atomic<int> quality{gemina::ECO};
	Settings set;
	const std::vector<Preset> factory = factoryPresets();
	std::vector<Preset> presets = factory;
	int focus = F_COMBO, normalFocus = F_COMBO;
	int left = F_BANK1, right = F_COMBO; // lo que muestra cada línea del LCD
	static bool isLeft(int f) { return f <= F_MODA; }
	int lcdOsc = 0; // banco que muestra la línea 1
	bool presetMode = false, morph = false, saveYes = false;
	int slot = 0, stepMode = ST_OFF, stepBegin = 0, stepEnd = 15, stepDiv = 1, stepCount = 0, stepDir = 1;
	char msg[9] = {}; float msgTime = 0; bool compareMessage = false;
	std::atomic<int> encDelta{0}, encPress{0};
	dsp::BooleanTrigger btn[13];
	dsp::SchmittTrigger syncTrig;
	float peakHold = 0, pulseLed = 0;
	bool syncHigh = false;
	float morphT = 0, modBNow = 0;
	int comboNow = 0;

#include "MenuExchange.inc"
	MetchaGemina() {
		for(auto& a:trace) a.store(0);
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		tables(); // genera las wavetables aquí, no en el hilo de audio
		configButton<DescribedQuantity<engine::SwitchQuantity>>(TABLE_PARAM, "Table / Save");
		configButton<DescribedQuantity<engine::SwitchQuantity>>(SYNC_PARAM, "Sync + pulse / Step");
		configButton<DescribedQuantity<engine::SwitchQuantity>>(JOIN_PARAM, "Join mode");
		configButton<DescribedQuantity<engine::SwitchQuantity>>(TILT_PARAM, "Tilt / Chord drive");
		configButton<DescribedQuantity<engine::SwitchQuantity>>(AUX_PARAM, "Aux / Morph");
		configButton<DescribedQuantity<engine::SwitchQuantity>>(CYCLE_PARAM, "Cycle / Load / Chord type");
		configButton<DescribedQuantity<engine::SwitchQuantity>>(ECHO_PARAM, "FX");
		configButton<DescribedQuantity<engine::SwitchQuantity>>(DETUNE_PARAM, "Chord detune / Perc. decay");
		configParam<DescribedQuantity<engine::ParamQuantity>>(PITCH_PARAM, -4.f, 4.f, 0.f, "Pitch (coarse)", " oct");
		configParam<DescribedQuantity<engine::ParamQuantity>>(FINE_PARAM, -1.f, 1.f, 0.f, "Fine", " semitones");
		configParam<DescribedQuantity<engine::ParamQuantity>>(SHAPE1_PARAM, 0.f, 1.f, 0.f, "Shape 1 (wave in bank)", "%", 0, 100);
		configParam<DescribedQuantity<engine::ParamQuantity>>(SHAPE2_PARAM, 0.f, 1.f, 0.f, "Shape 2 (wave in bank)", "%", 0, 100);
		configParam<DescribedQuantity<engine::ParamQuantity>>(FOLD_PARAM, 0.f, 1.f, 0.f, "Fold", "%", 0, 100);
		configParam<DescribedQuantity<engine::ParamQuantity>>(FM2_TO_1_PARAM, 0.f, 1.f, 0.f, "FM 2>1 (osc 2 -> osc 1)", "%", 0, 100);
		configParam<DescribedQuantity<engine::ParamQuantity>>(RATIO_PARAM, 0.f, 1.f, 0.5f, "Ratio osc 2 / osc 1 (echo time)");
		configParam<DescribedQuantity<engine::ParamQuantity>>(MACRO_PARAM, -1.f, 1.f, 0.f, "Macro", "%", 0, 100);
		configButton<DescribedQuantity<engine::SwitchQuantity>>(CHORD_PARAM, "Chord mode");
		configButton<DescribedQuantity<engine::SwitchQuantity>>(PERC_PARAM, "Percussion mode");
		configButton<DescribedQuantity<engine::SwitchQuantity>>(LFO_PARAM, "LFO mode");
		configButton<DescribedQuantity<engine::SwitchQuantity>>(SYNC1_PARAM, "Sync 1 (osc 1 syncs osc 2)");
		configButton<DescribedQuantity<engine::SwitchQuantity>>(QUANT_PARAM, "Quantize ratio");
		configParam<DescribedQuantity<engine::ParamQuantity>>(SHAPE1_ATT_PARAM, 0.f, 1.f, 1.f, "Shape 1 CV attenuator", "%", 0, 100);
		configParam<DescribedQuantity<engine::ParamQuantity>>(SHAPE2_ATT_PARAM, 0.f, 1.f, 1.f, "Shape 2 CV attenuator", "%", 0, 100);
		configParam<DescribedQuantity<engine::ParamQuantity>>(FM2_TO_1_ATT_PARAM, 0.f, 1.f, 1.f, "FM 2>1 CV attenuator", "%", 0, 100);
		configParam<DescribedQuantity<engine::ParamQuantity>>(FM_ATT_PARAM, 0.f, 1.f, 1.f, "FM CV attenuator", "%", 0, 100);
		configParam<DescribedQuantity<engine::ParamQuantity>>(FOLD_CV_ATT_PARAM, 0.f, 1.f, 1.f, "Fold CV attenuator", "%", 0, 100);
		configParam<DescribedQuantity<engine::ParamQuantity>>(AUX_ATT_PARAM, 0.f, 1.f, 1.f, "Aux CV attenuator", "%", 0, 100);
		configParam<DescribedQuantity<engine::ParamQuantity>>(RATIO_ATT_PARAM, 0.f, 1.f, 1.f, "Ratio CV attenuator", "%", 0, 100);
		configParam<DescribedQuantity<engine::ParamQuantity>>(MACRO_ATT_PARAM, 0.f, 1.f, 1.f, "Macro CV attenuator", "%", 0, 100);
		configInput(VOCT1_INPUT, "V/oct 1");
		configInput(SYNC_TRIG_INPUT, "Sync / trigger");
		configInput(SHAPE1_INPUT, "Shape 1 CV");
		configInput(SHAPE2_INPUT, "Shape 2 CV");
		configInput(FM2_TO_1_INPUT, "FM 2>1 CV");
		configInput(VOCT2_INPUT, "V/oct 2 (normalled to V/oct 1)");
		configInput(FM_INPUT, "FM (linear, audio)");
		configInput(FOLD_CV_INPUT, "Fold CV");
		configInput(FOLD_IN_INPUT, "Fold in (normalled to Main)");
		configInput(AUX_INPUT, "Aux (audio)");
		configInput(RATIO_INPUT, "Ratio CV");
		configInput(MACRO_INPUT, "Macro CV");
		configOutput(MAIN_OUTPUT, "Main (joined)");
		configOutput(OSC2_OUTPUT, "Osc 2");
		configOutput(PULSE_OUTPUT, "Pulse");
		configOutput(FOLD_OUTPUT, "Fold");
		// Descriptive native Rack tooltips; physical panel labels stay minimal.
		auto describe = [&](int id, const char* text) {
			getParamQuantity(id)->description = text;
		};
		describe(TABLE_PARAM, "Select OSC 1/2 wavetable bank. In preset mode, SAVE opens the confirmation.");
		describe(SYNC_PARAM, "Select sync behavior or pulse output. In preset mode, STEP edits sequencing.");
		describe(JOIN_PARAM, "Choose how the two oscillators are combined with the preset encoder.");
		describe(TILT_PARAM, "Adjust spectral tilt, or drive in chord mode.");
		describe(AUX_PARAM, "Choose the AUX modulation destination; in preset mode, toggle MORPH.");
		describe(CYCLE_PARAM, "Select oscillator cycles / chord type. In preset mode, LOAD confirms the selected or previewed sound.");
		describe(ECHO_PARAM, "Adjust FX mix with the encoder. Menu 12 selects delay or reverb and their parameters.");
		describe(DETUNE_PARAM, "Adjust chord detune or percussion decay with the encoder.");
		describe(PITCH_PARAM, "Coarse pitch in octaves, applied to both oscillators.");
		describe(FINE_PARAM, "Fine tuning in semitones.");
		describe(SHAPE1_PARAM, "Interpolate between the eight waves in OSC 1's selected bank.");
		describe(SHAPE2_PARAM, "Interpolate between the eight waves in OSC 2's selected bank.");
		describe(FOLD_PARAM, "Amount of wavefolding.");
		describe(FM2_TO_1_PARAM, "Internal frequency modulation from oscillator 2 to oscillator 1.");
		describe(RATIO_PARAM, "OSC 2 frequency relative to OSC 1; quantized when QUANT is active. Controls echo time when OSC 2 period is selected.");
		describe(MACRO_PARAM, "Bipolar modulation of assigned targets (menu 5); preset blend in MORPH mode.");
		describe(CHORD_PARAM, "Toggle eight-voice chord synthesis.");
		describe(PERC_PARAM, "Toggle percussion envelope, triggered by SYNC/TRIG.");
		describe(LFO_PARAM, "Cycle oscillator 1, oscillator 2, both, or neither in LFO mode.");
		describe(SYNC1_PARAM, "Toggle internal synchronization: oscillator 1 resets oscillator 2.");
		describe(QUANT_PARAM, "Snap oscillator 2 ratio to musical intervals.");
		for (int id:{
			SHAPE1_ATT_PARAM, SHAPE2_ATT_PARAM, FM2_TO_1_ATT_PARAM, FM_ATT_PARAM, FOLD_CV_ATT_PARAM, AUX_ATT_PARAM, RATIO_ATT_PARAM, MACRO_ATT_PARAM
		})
			describe(id, "Scale the adjacent CV input from 0% (off) to 100% (full signal).");
		configBypass(VOCT1_INPUT, MAIN_OUTPUT);
		publishMenu();
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		echoClock.setSampleRate(e.sampleRate);
		for (auto& v:voices) v.setSampleRate(e.sampleRate);
	}

	void onReset() override {
		consumeEdits(true);
		echoClock.reset();
		quality.store(gemina::ECO);
		previewing = false;
		previewSlot = -1;
		set = Settings();
		resetBank();
		recent.fill(-1);
		randomAmount = 100;
		undoValid = redoValid = abValid[0] = abValid[1] = false;
		abActive = 0;
		randomLocks = LOCK_PITCH;
		msgTime = 0;
		compareMessage = false;
		focus = normalFocus = F_COMBO;
		left = F_BANK1;
		right = F_COMBO;
		presetMode = morph = false;
		slot = loadedSlot = 0;
		stepMode = ST_OFF;
		lcdOsc = 0;
		menuDirty = bankDirty = true;
		publishMenu();
	}

	// --------------------------------------------------------------- presets
	void capture(Preset& p) {
		for (int i = 0; i < NKNOB; i++) p.knob[i] = params[presetParam(i)].getValue();
		p.s = set;
	}
	void apply(const Preset& p) {
		for (int i = 0; i < NKNOB; i++) params[presetParam(i)].setValue(p.knob[i]);
		for(auto& v:voices) v.smoothChange();
		set = p.s;
	}
	void message(const char* m) { std::snprintf(msg, 9, "%s", m); msgTime = 1.2f; compareMessage = false; }

	// --------------------------------------------------------------- botones
	void press(ParamId b) {
		menuDirty = true;
		if(previewing) {if (b == CYCLE_PARAM) {acceptPreview(); return;}cancelPreview();}
		if (presetMode) {
			switch (b) {
			case TABLE_PARAM:   // SAVE
				if (focus != P_SAVE) { focus = P_SAVE; saveYes = false; }
				else { if (saveYes) savePreset(slot); focus = P_SLOT; }
				return;
			case SYNC_PARAM:   // STEP
				focus = focus == P_STEPMODE ? P_STEPBEGIN : focus == P_STEPBEGIN ? P_STEPEND : focus == P_STEPEND ? P_STEPDIV : P_STEPMODE;
				return;
			case AUX_PARAM: morph = !morph; focus = P_SLOT; message(morph ? "Morph on" : "Morphoff"); return;
			case CYCLE_PARAM: loadPreset(slot); return;
			default: break;
			}
		}
		switch (b) {
		case TABLE_PARAM: focus = focus == F_BANK1 ? F_BANK2 : F_BANK1; lcdOsc = focus == F_BANK2; break;
		case SYNC_PARAM: focus = focus == F_SYNC ? F_PULSE : F_SYNC; break;
		case AUX_PARAM: focus = F_MODA; break;
		case CYCLE_PARAM: focus = focus == F_MULTI1 ? F_MULTI2 : focus == F_MULTI2 ? F_CHORDTYPE : F_MULTI1;
			if (focus != F_CHORDTYPE) lcdOsc = focus == F_MULTI2;
			break;
		case JOIN_PARAM: focus = F_COMBO; break;
		case TILT_PARAM: if (set.chord) focus = F_DRIVE; else focus = F_TILT; break;
		case ECHO_PARAM: focus = F_ECHO; break;
		case DETUNE_PARAM:
			if (set.chord && set.perc) focus = focus == F_DETUNE ? F_DECAY : F_DETUNE;
			else if (set.perc) focus = F_DECAY;
			else focus = F_DETUNE;
			break;
		case SYNC1_PARAM: set.intSync = !set.intSync; break;
		case CHORD_PARAM: set.chord = !set.chord; break;
		case QUANT_PARAM: set.quant = !set.quant; break;
		case LFO_PARAM: set.lfo = (set.lfo + 1) % 4; break;
		case PERC_PARAM: set.perc = !set.perc; break;

		// Continuous controls are not handled by the button dispatcher.
		case PITCH_PARAM:
		case FINE_PARAM:
		case SHAPE1_PARAM:
		case SHAPE2_PARAM:
		case FOLD_PARAM:
		case FM2_TO_1_PARAM:
		case RATIO_PARAM:
		case MACRO_PARAM:
		case SHAPE1_ATT_PARAM:
		case SHAPE2_ATT_PARAM:
		case FM2_TO_1_ATT_PARAM:
		case FM_ATT_PARAM:
		case FOLD_CV_ATT_PARAM:
		case AUX_ATT_PARAM:
		case RATIO_ATT_PARAM:
		case MACRO_ATT_PARAM:
		case PARAMS_LEN:
			break;
		}
		normalFocus = focus;
		if (isLeft(focus)) left = focus; else if (focus <= F_DECAY) right = focus;
	}

	void turn(int d) {
		menuDirty = true;
		auto clampi = [](int v, int lo, int hi) { return std::min(std::max(v, lo), hi); };
		auto wrapi = [](int v, int n) { return ((v % n) + n) % n; };
		switch (focus) {
		case F_BANK1: set.bank[0] = wrapi(set.bank[0] + d, NB + (wave ? 1 : 0)); break;
		case F_BANK2: set.bank[1] = wrapi(set.bank[1] + d, NB + (wave ? 1 : 0)); break;
		case F_MULTI1: set.multi[0] = clampi(set.multi[0] + d, 0, 3); break;
		case F_MULTI2: set.multi[1] = clampi(set.multi[1] + d, 0, 3); break;
		case F_CHORDTYPE: set.chordType = wrapi(set.chordType + d, 96); break;
		case F_SYNC: set.sync = wrapi(set.sync + d, 8); break;
		case F_PULSE: set.pulse = wrapi(set.pulse + d, 8); break;
		case F_MODA: set.modA = wrapi(set.modA + d, 4); break;
		case F_COMBO: set.combo = wrapi(set.combo + d, 16); break;
		case F_TILT: set.tilt = clampi(set.tilt + d, 0, 99); break;
		case F_DRIVE: set.drive = clampi(set.drive + d, 0, 99); break;
		case F_ECHO: set.echo = clampi(set.echo + d, 0, 99); break;
		case F_DETUNE: set.detune = clampi(set.detune + d, 0, 99); break;
		case F_DECAY: set.decay = clampi(set.decay + d, 0, 99); break;
		case P_SLOT: if (previewing) previewPreset(wrapi(slot+d,PRESET_SLOTS)); else slot = wrapi(slot + d, PRESET_SLOTS); break;
		case P_SAVE: saveYes = d > 0; break;
		case P_STEPMODE: stepMode = clampi(stepMode + d, 0, 5); break;
		case P_STEPBEGIN: stepBegin = clampi(stepBegin + d, 0, PRESET_SLOTS-1); break;
		case P_STEPEND: stepEnd = clampi(stepEnd + d, 0, PRESET_SLOTS-1); break;
		case P_STEPDIV: stepDiv = clampi(stepDiv + d, 1, 8); break;
		}
	}

	void togglePresetMode() {
		if(previewing) {cancelPreview(); return;}
		presetMode = !presetMode;
		if (presetMode) { focus = P_SLOT; }
		else { focus = normalFocus; morph = false; }
	}

	void stepPreset(float modB) {
		int lo = std::min(stepBegin, stepEnd), hi = std::max(stepBegin, stepEnd), n = hi - lo + 1;
		if (++stepCount < stepDiv) return;
		stepCount = 0;
		menuDirty = true;
		switch (stepMode) {
		case ST_FWD: slot = slot < lo || slot >= hi ? lo : slot + 1; break;
		case ST_REV: slot = slot <= lo || slot > hi ? hi : slot - 1; break;
		case ST_FWRV:
			slot = bounceSlot(slot, lo, hi, stepDir);
			break;
		case ST_RAND: slot = lo + (int) (random::uniform() * n) % n; break;
		case ST_MODB: slot = lo + std::min(n - 1, (int) ((modB + 1) / 2 * n)); break;
		}
		apply(presets[slot]);
		loadedSlot = slot;
	}

	// --------------------------------------------------------------- audio
	void process(const ProcessArgs& args) override {
		consumeEdits();
		for (int i = 0; i < 13; i++)
			if (btn[i].process(params[buttonParam(i)].getValue() > 0)) press(buttonParam(i));
		int ep = encPress.exchange(0);
		if (ep) togglePresetMode();
		int ed = encDelta.exchange(0);
		if (ed) turn(ed);
		if (msgTime > 0) msgTime -= args.sampleTime;

		int channels = 1;
		for (auto& input : inputs) channels = std::max(channels, input.getChannels());
		for (auto& output : outputs) output.setChannels(channels);
		for (int channel = 0; channel < channels; channel++) {
			auto cv = [&](int in, int att) { return inputs[in].getPolyVoltage(channel) * params[att].getValue(); };
			float modB = clamp(params[MACRO_PARAM].getValue() + cv(MACRO_INPUT, MACRO_ATT_PARAM) / 5.f, -1.f, 1.f);
			if(!channel) modBNow = modB;
			if(!channel) comboNow = clamp(set.combo + (int) std::lround(modB * 15), 0, 15);

			bool sh = gates[channel].process(inputs[SYNC_TRIG_INPUT].getPolyVoltage(channel), 0.1f, 0.3f);
			bool syncHigh = gates[channel].isHigh();
			if (!channel) echoClock.tick(inputs[SYNC_TRIG_INPUT].isConnected(), sh);
			if (!channel && sh && presetMode && !previewing && stepMode != ST_OFF) stepPreset(modB);

			// valores de los knobs (con morph hacia el preset elegido si está activo)
			float k[NKNOB];
			for (int i = 0; i < NKNOB; i++) k[i] = params[presetParam(i)].getValue();
			Settings s = set;
			bool morphing = presetMode && morph;
			if (morphing) {
				float t = (modB + 1) / 2; if (!channel) morphT = t;
				const Preset& p = presets[slot];
				for (int i = 0; i < NKNOB - 1; i++) k[i] += (p.knob[i] - k[i]) * t;
				auto li = [&](int a, int b) { return (int) std::lround(a + (b - a) * t); };
				s.tilt = li(set.tilt, p.s.tilt); s.drive = li(set.drive, p.s.drive); s.echo = li(set.echo, p.s.echo);
				s.detune = li(set.detune, p.s.detune); s.decay = li(set.decay, p.s.decay);
				s.echoFeedback = li(set.echoFeedback, p.s.echoFeedback);
				s.reverbSize = li(set.reverbSize, p.s.reverbSize);
				s.reverbDecay = li(set.reverbDecay, p.s.reverbDecay);
				s.reverbDamping = li(set.reverbDamping, p.s.reverbDamping);
				s.reverbPredelay = li(set.reverbPredelay, p.s.reverbPredelay);
				if (t > 0.5f) {
					bool keepSync = s.intSync, keepPerc = s.perc;
					int tl = s.tilt, dr = s.drive, ec = s.echo, dt = s.detune, dc = s.decay;
					int ef = s.echoFeedback;
					int rs = s.reverbSize, rd = s.reverbDecay, rp = s.reverbPredelay, rf = s.reverbDamping;
					s = p.s; s.intSync = keepSync; s.perc = keepPerc;
					s.tilt = tl; s.drive = dr; s.echo = ec; s.detune = dt; s.decay = dc;
					s.echoFeedback = ef;
					s.reverbSize = rs; s.reverbDecay = rd; s.reverbPredelay = rp; s.reverbDamping = rf;
				}
			}

			Controls c;
			c.coarse = k[0]; c.fine = k[1];
			c.intfm = clamp(k[2] + cv(FM2_TO_1_INPUT, FM2_TO_1_ATT_PARAM) / 10.f, 0.f, 1.f);
			c.ratio = clamp(k[3] + cv(RATIO_INPUT, RATIO_ATT_PARAM) / 10.f, 0.f, 1.f);
			c.shape1 = clamp(k[4] + cv(SHAPE1_INPUT, SHAPE1_ATT_PARAM) / 10.f, 0.f, 1.f);
			c.shape2 = clamp(k[5] + cv(SHAPE2_INPUT, SHAPE2_ATT_PARAM) / 10.f, 0.f, 1.f);
			c.fold = clamp(k[6] + cv(FOLD_CV_INPUT, FOLD_CV_ATT_PARAM) / 10.f, 0.f, 1.f);
			c.modB = morphing ? 0.f : modB;
			float fm1V = inputs[FM_INPUT].getPolyVoltage(channel), modAV = inputs[AUX_INPUT].getPolyVoltage(channel);
			c.fm1 = clamp(fm1V * params[FM_ATT_PARAM].getValue() / 5.f, -1.f, 1.f);
			c.modA = clamp(modAV * params[AUX_ATT_PARAM].getValue() / 5.f, -1.f, 1.f);
			c.pitch1 = inputs[VOCT1_INPUT].getPolyVoltage(channel);
			c.pitch2 = inputs[VOCT2_INPUT].isConnected() ? inputs[VOCT2_INPUT].getPolyVoltage(channel) : c.pitch1;
			c.foldInConn = inputs[FOLD_IN_INPUT].isConnected();
			c.foldIn = inputs[FOLD_IN_INPUT].getPolyVoltage(channel);
			c.syncHigh = syncHigh;
			c.echoClockPeriod = echoClock.seconds;

			auto& eng = voices[channel]; eng.setQuality(quality.load(std::memory_order_relaxed));
			Out o = eng.process(c, s);
			outputs[MAIN_OUTPUT].setVoltage(o.out1,channel);
			outputs[OSC2_OUTPUT].setVoltage(o.out2,channel);
			outputs[PULSE_OUTPUT].setVoltage(o.pulse,channel);
			outputs[FOLD_OUTPUT].setVoltage(o.fold,channel);

			if(channel) continue;
			if(viewMode.load()) {unsigned w = writePos.load(); trace[w%512].store(o.out1); writePos.store(w+1);}
			if ((displayCounter++ & 255u) == 0) publishDisplay();

			// luces
			if (std::fabs(fm1V) > 5.f || std::fabs(modAV) > 5.f) peakHold = 0.1f;
			peakHold -= args.sampleTime;
			bool lfo1 = s.lfo == LFO_OSC1 || s.lfo == LFO_BOTH, lfo2 = s.lfo == LFO_OSC2 || s.lfo == LFO_BOTH;
			float dt = args.sampleTime;
			lights[PRESET_LIGHT].setBrightness(presetMode ? 1.f : 0.f);
			lights[SYNC1_LIGHT].setBrightness(s.intSync);
			lights[CHORD_LIGHT].setBrightness(s.chord);
			lights[QUANT_LIGHT].setBrightness(s.quant);
			lights[PERC_LIGHT].setBrightness(s.perc);
			lights[LFO1_LIGHT].setBrightness(lfo1);
			lights[LFO2_LIGHT].setBrightness(lfo2);
			lights[MAIN_LIGHT].setBrightnessSmooth(lfo1 ? (o.out1 > 0) : (peakHold > 0), dt);
			lights[PULSE_LIGHT].setBrightnessSmooth(lfo2 ? (o.out2 > 0) : o.pulse / 5.f, dt);
		}
		if (menuDirty) publishMenu();
	}

	// --------------------------------------------------------------- pantalla
	// Pantalla: línea 1 = columna izquierda (banco, multi,
	// acorde, sync, pulse, mod A), línea 2 = columna derecha (combo, tilt, eco,
	// detune, decay). Cursor (bloque) en el primer carácter de la línea que edita
	// el encoder. Con MOD B activo: valor-base y desplazamiento de MOD B.
	struct Display {
		Settings set;
		int focus = F_COMBO, left = F_BANK1, right = F_COMBO, slot = 0;
		int stepMode = ST_OFF, stepBegin = 0, stepEnd = 15, stepDiv = 1, comboNow = 0;
		bool presetMode = false, morph = false, saveYes = false;
		int loadedSlot = 0,abActive = 0;
		bool previewing = false,presetEdited = false,comparing = false,compareMessage = false,abReady[2] = {false,false},abEdited[2] = {false,false};
		char abName[2][9] = {{},{}};
		float morphT = 0, modBNow = 0, msgTime = 0;
		char presetName[9] = "Init", msg[9] = {};
		int lcdCursor() const { return presetMode ? -1 : (isLeft(focus) ? 0 : 1); }
		void lcd(char* l1, char* l2) const {
	#define p(d, ...) std::snprintf(d, 9, __VA_ARGS__)
			const Tables& T = tables();
			if (presetMode) {
				static const char* sm[6] = {" Off", " Fwd", " Rev", "FwRv", "Rand", "ModB"};
				switch (focus) {
				case P_SAVE: p(l1, "Save %03d", clamp(slot, 0, PRESET_SLOTS-1) + 1); p(l2, "%s", saveYes ? "Save?YES" : "Save? NO"); break;
				case P_STEPMODE: p(l1, "Step%s", sm[stepMode]); p(l2, "%03d-%03d%d", clamp(stepBegin, 0, PRESET_SLOTS-1) + 1, clamp(stepEnd, 0, PRESET_SLOTS-1) + 1, clamp(stepDiv, 1, 8)); break;
				case P_STEPBEGIN: p(l1, "Beg  %03d", clamp(stepBegin, 0, PRESET_SLOTS-1) + 1); p(l2, "Step%s", sm[stepMode]); break;
				case P_STEPEND: p(l1, "End  %03d", clamp(stepEnd, 0, PRESET_SLOTS-1) + 1); p(l2, "Step%s", sm[stepMode]); break;
				case P_STEPDIV: p(l1, "Div    %d", clamp(stepDiv, 1, 8)); p(l2, "Step%s", sm[stepMode]); break;
				default:
					if (morph) { p(l1, "Mrph %03d", clamp(slot, 0, PRESET_SLOTS-1) + 1); p(l2, "%s", morphT < 0.02f ? "Pnl     " : morphT > 0.98f ? "     Prs" : "Pnl->Prs"); }
					else { p(l1, "%s", presetName); p(l2, "Load %03d", clamp(slot, 0, PRESET_SLOTS-1) + 1); }
				}
			} else {
				switch (left) {
				case F_BANK1: case F_BANK2: { int o = left == F_BANK2; p(l1, "%d:%6s", o + 1, set.bank[o] == NB ? "Custom":T.names[set.bank[o]]); break; }
				case F_MULTI1: p(l1, "Cyc1:  %d", 1 << set.multi[0]); break;
				case F_MULTI2: p(l1, "Cyc2:  %d", 1 << set.multi[1]); break;
				case F_CHORDTYPE: p(l1, "CH:%5s", CHORD_BASE[set.chordType].name); break;
				case F_SYNC: p(l1, "%s", SYNC_NAMES[set.sync]); break;
				case F_PULSE: p(l1, "pls:%s", PULSE_NAMES[set.pulse]); break;
				case F_MODA: p(l1, "%s", MODA_NAMES[set.modA]); break;
				}
				float mb = modBNow * 99.f;
				auto bm = [&](const char* tag, const char* ab, int v, bool b) {
					if (b) { int o = (int) std::lround(mb); p(l2, "%s:%02d%c%02d", ab, v, o < 0 ? '-' : '+', std::min(99, std::abs(o))); }
					else p(l2, "%s: %02d", tag, v);
				};
				switch (right) {
				case F_COMBO: p(l2, "jn: %s", COMBO_NAMES[set.comboB ? comboNow : set.combo]); break;
				case F_TILT: bm("tilt", "ti", set.tilt, set.tiltB); break;
				case F_DRIVE: bm(" drv", "dr", set.drive, set.driveB); break;
				case F_ECHO: bm("FX", "fx", set.echo, set.echoB); break;
				case F_DETUNE: bm("detu", "dt", set.detune, set.detuneB); break;
				case F_DECAY: bm("decy", "dy", set.decay, set.decayB); break;
				}
			}
			if (msgTime > 0) p(l2, "%s", msg);
	#undef p
		}

	};
	Display display;
	std::atomic_flag displayBusy = ATOMIC_FLAG_INIT;
	unsigned displayCounter = 0;
	// Ningún hilo espera. Si coincide una lectura se conserva el último fotograma.
	void publishDisplay() {
		if (displayBusy.test_and_set(std::memory_order_acquire)) return;
		display.set = set;
		display.focus = focus;
		display.left = left;
		display.right = right;
		display.slot = slot;
		display.loadedSlot = loadedSlot; display.previewing = previewing;
		SoundState live; captureSound(live);
		display.presetEdited = modified(live);
		display.comparing = comparing();
		display.compareMessage = compareMessage;
		display.abActive = abActive;
		if(display.comparing) for (int i = 0; i<2; i++) {
			display.abReady[i] = i == abActive || abValid[i];
			const auto& state = i == abActive ? live:ab[i];
			display.abEdited[i] = display.abReady[i] && modified(state);
			const char* name=!display.abReady[i] ? "Empty":state.loadedSlot<0 ? "Init":presets[state.loadedSlot].name;
			// Keep all eight display characters and always terminate the name.
			auto& destination = display.abName[i];
			std::fill_n(destination, sizeof(destination), '\0');
			for (size_t j = 0; j + 1 < sizeof(destination) && name[j]; ++j)
				destination[j] = name[j];
		}
		display.stepMode = stepMode;
		display.stepBegin = stepBegin;
		display.stepEnd = stepEnd;
		display.stepDiv = stepDiv;
		display.comboNow = comboNow;
		display.presetMode = presetMode;
		display.morph = morph;
		display.saveYes = saveYes;
		display.morphT = morphT;
		display.modBNow = modBNow;
		display.msgTime = msgTime;
		std::memcpy(display.presetName, presets[slot].name, sizeof(display.presetName));
		std::memcpy(display.msg, msg, sizeof(display.msg));
		displayBusy.clear(std::memory_order_release);
	}
	void readDisplay(Display& snapshot) {
		if (displayBusy.test_and_set(std::memory_order_acquire)) return;
		snapshot = display;
		displayBusy.clear(std::memory_order_release);
	}

	// --------------------------------------------------------------- JSON
	json_t* settingsToJson(const Settings& s) {
		json_t* j = json_object();
		auto I = [&](const char* k, int v) { json_object_set_new(j, k, json_integer(v)); };
		I("bank1", s.bank[0]); I("bank2", s.bank[1]); I("multi1", s.multi[0]); I("multi2", s.multi[1]);
		I("sync", s.sync); I("pulse", s.pulse); I("modA", s.modA); I("combo", s.combo);
		I("tilt", s.tilt); I("drive", s.drive); I("echo", s.echo); I("chordType", s.chordType); I("detune", s.detune); I("decay", s.decay);
		I("comboB", s.comboB); I("tiltB", s.tiltB); I("driveB", s.driveB); I("echoB", s.echoB); I("detuneB", s.detuneB); I("decayB", s.decayB);
		I("quant", s.quant); I("intSync", s.intSync); I("chord", s.chord); I("perc", s.perc); I("lfo", s.lfo);
		// Optional fields keep the original Classic preset-bank representation.
		if (s.echoMode != ECHO_CLASSIC) I("echoMode", s.echoMode);
		if (s.echoTiming != ECHO_OSC2) I("echoTiming", s.echoTiming);
		if (s.echoFeedback != ECHO_FEEDBACK_DEFAULT) I("echoFeedback", s.echoFeedback);
		if (s.reverbSize != 50) I("reverbSize", s.reverbSize);
		if (s.reverbDecay != 50) I("reverbDecay", s.reverbDecay);
		if (s.reverbDamping != 50) I("reverbDamping", s.reverbDamping);
		if (s.reverbPredelay != 20) I("reverbPredelay", s.reverbPredelay);
		return j;
	}
	void settingsFromJson(json_t* j, Settings& s) {
		auto I = [&](const char* k, int& v, int lo, int hi) { json_t* x = json_object_get(j, k); if (x) v = clamp((int) json_integer_value(x), lo, hi); };
		auto B = [&](const char* k, bool& v) { json_t* x = json_object_get(j, k); if (x) v = json_integer_value(x) != 0; };
		I("bank1", s.bank[0], 0, NB); I("bank2", s.bank[1], 0, NB); I("multi1", s.multi[0], 0, 3); I("multi2", s.multi[1], 0, 3);
		I("sync", s.sync, 0, 7); I("pulse", s.pulse, 0, 7); I("modA", s.modA, 0, 3); I("combo", s.combo, 0, 15);
		I("tilt", s.tilt, 0, 99); I("drive", s.drive, 0, 99); I("echo", s.echo, 0, 99); I("chordType", s.chordType, 0, 95);
		I("detune", s.detune, 0, 99); I("decay", s.decay, 0, 99); I("lfo", s.lfo, 0, 3);
		B("comboB", s.comboB); B("tiltB", s.tiltB); B("driveB", s.driveB); B("echoB", s.echoB); B("detuneB", s.detuneB); B("decayB", s.decayB);
		B("quant", s.quant); B("intSync", s.intSync); B("chord", s.chord); B("perc", s.perc);
		// Old or malformed banks always get the compatible defaults.
		auto echoOption = [&](const char* key, int fallback, int hi) {
			auto* value = json_object_get(j, key);
			if (!json_is_integer(value)) return fallback;
			return int(std::max<json_int_t>(0, std::min<json_int_t>(json_integer_value(value), hi)));
		};
		s.echoMode = echoOption("echoMode", ECHO_CLASSIC, ECHO_MODES - 1);
		s.echoTiming = echoOption("echoTiming", ECHO_OSC2, ECHO_TIMINGS - 1);
		s.echoFeedback = echoOption("echoFeedback", ECHO_FEEDBACK_DEFAULT, ECHO_FEEDBACK_MAX);
		s.reverbPredelay = echoOption("reverbPredelay", 20, 200);
		s.reverbDamping = echoOption("reverbDamping", 50, 99);
		s.reverbDecay = echoOption("reverbDecay", 50, 99);
		s.reverbSize = echoOption("reverbSize", 50, 99);
	}
	json_t* dataToJson() override {
		json_t* root = json_object();
		json_object_set_new(root,"controlTooltips",json_boolean(controlTooltips.load()));
		json_object_set_new(root,"view",json_integer(viewMode.load())); json_object_set_new(root,"intro",json_integer(intro.load()));
		json_object_set_new(root,"light",json_integer(panelTheme.load() == 1)); json_object_set_new(root,"theme",json_integer(panelTheme.load())); json_object_set_new(root,"themeSchema",json_integer(THEME_SCHEMA)); json_object_set_new(root,"easy",json_integer(1)); json_object_set_new(root,"randomLocks",json_integer(randomLocks)); json_object_set_new(root,"brightness",json_integer(brightness.load()));
		if(samples.size() == 4096) {json_t* a = json_array(); for (float x:samples) json_array_append_new(a,json_real(x)); json_object_set_new(root,"wave",a);}
		json_object_set_new(root, "quality", json_integer(quality.load()));
		json_object_set_new(root,"randomAmount",json_integer(randomAmount));
		auto* recentJson = json_array(); for (int i:recent) if (i >= 0) json_array_append_new(recentJson,json_integer(i));
		json_object_set_new(root,"recentPresets",recentJson);
		json_object_set_new(root, "settings", settingsToJson(previewing ? previewOriginal.sound.s:set));
		json_object_set_new(root, "slot", json_integer(previewing ? previewOriginal.slot:slot));
		json_object_set_new(root, "loadedSlot", json_integer(previewing ? previewOriginal.loadedSlot:loadedSlot));
		json_object_set_new(root, "stepMode", json_integer(stepMode));
		json_object_set_new(root, "stepBegin", json_integer(stepBegin));
		json_object_set_new(root, "stepEnd", json_integer(stepEnd));
		json_object_set_new(root, "stepDiv", json_integer(stepDiv));
		json_object_set_new(root, "presets", bankToJson(presets));
		return root;
	}
	json_t* bankToJson(const std::vector<Preset>& bank) {
		json_t* arr = json_array();
		for (const auto& p : bank) {
			json_t* pj = json_object();
			json_object_set_new(pj,"favorite",json_boolean(p.favorite)); if (p.locked) json_object_set_new(pj,"locked",json_true()); json_object_set_new(pj,"category",json_integer(p.category)); json_object_set_new(pj, "name", json_string(p.name));
			json_t* kn = json_array();
			for (float v : p.knob) json_array_append_new(kn, json_real(v));
			json_object_set_new(pj, "knobs", kn);
			json_object_set_new(pj, "settings", settingsToJson(p.s));
			json_array_append_new(arr, pj);
		}
		return arr;
	}
	void fromJson(json_t* root) override {
		restoredFromJson = true;
		Module::fromJson(root);
	}
	void dataFromJson(json_t* root) override {
		editRead.store(editWrite.load(std::memory_order_acquire), std::memory_order_release);
		restoredFromJson = true;
		echoClock.reset();
		controlTooltips=!json_is_false(json_object_get(root,"controlTooltips"));
		auto option = [&](const char* key,int fallback,int lo,int hi) {auto j = json_object_get(root,key); return j ? clamp(int(json_integer_value(j)),lo,hi):fallback;};
		viewMode = option("view",0,0,2); intro = option("intro",1,0,1); brightness = option("brightness",100,10,100); panelTheme = readTheme(option("theme",option("light",0,0,1) ? 2:0,0,3),option("themeSchema",0,0,THEME_SCHEMA)); randomLocks = option("randomLocks",LOCK_PITCH,0,63); undoValid = redoValid = abValid[0] = abValid[1] = false; abActive = 0; msgTime = 0; compareMessage = false;
		previewing = false; previewSlot = -1; randomAmount = option("randomAmount",100,25,100);
		if(randomAmount%25) randomAmount = 100;
		recent.fill(-1);
		auto* history = json_object_get(root,"recentPresets");
		for(int k = std::min(int(json_array_size(history)),int(RECENT_COUNT))-1; k >= 0; k--) {
			auto* entry = json_array_get(history,k);
			if(json_is_integer(entry) && json_integer_value(entry) >= 0 && json_integer_value(entry)<PRESET_SLOTS) noteRecent(int(json_integer_value(entry)));
		}
		auto wav = json_object_get(root,"wave"); if (json_array_size(wav) == 4096) {std::vector<float> x(4096); for (int i = 0; i<4096; i++) x[i] = clamp(float(json_number_value(json_array_get(wav,i))),-32.f,32.f);
			std::unique_ptr<Tables> t(new Tables); t->build(x.data()); swapWave(t,x);}
		else {wave.reset(); samples.clear(); for (auto& v:voices) v.userTable = nullptr;}
		auto q = json_integer_value(json_object_get(root, "quality"));
		quality.store(q >= 0 && q <= 2 ? (int) q : 0);
		settingsFromJson(json_object_get(root, "settings"), set);
		auto I = [&](const char* k, int& v, int lo, int hi) { json_t* x = json_object_get(root, k); if (x) v = clamp((int) json_integer_value(x), lo, hi); };
		I("slot", slot, 0, PRESET_SLOTS-1);
		loadedSlot = option("loadedSlot",slot,-1,PRESET_SLOTS-1);
		I("stepMode", stepMode, 0, 5);
		I("stepBegin", stepBegin, 0, PRESET_SLOTS-1); I("stepEnd", stepEnd, 0, PRESET_SLOTS-1); I("stepDiv", stepDiv, 1, 8);
		std::copy(factory.begin(),factory.end(),presets.begin());
		loadBank(root);
		menuDirty = bankDirty = waveDirty = true;
		publishMenu();
	}
	void loadBank(json_t* root) { readBank(root, presets); }
	void readBank(json_t* root, std::vector<Preset>& bank) {
		if (json_t* arr = json_object_get(root, "presets")) {
			for (size_t i = 0; i < json_array_size(arr) && i < bank.size(); i++) {
				json_t* pj = json_array_get(arr, i);
				Preset& p = bank[i];
				p.favorite = json_is_true(json_object_get(pj,"favorite")); p.locked = json_is_true(json_object_get(pj,"locked")); auto n = json_object_get(pj,"name"); if (json_is_string(n)) std::snprintf(p.name, 9, "%s", json_string_value(n));
				auto cat = json_object_get(pj,"category"); p.category = json_is_integer(cat) ? clamp(int(json_integer_value(cat)),0,7):(std::strcmp(p.name,factory[i].name) == 0 ? factory[i].category:0);
				if (json_t* kn = json_object_get(pj, "knobs"))
					for (size_t k = 0; k < json_array_size(kn) && k < NKNOB; k++) p.knob[k] = clamp(float(json_number_value(json_array_get(kn, k))),k == 0 ? -4.f:(k == 1 || k == 7 ? -1.f:0.f),k == 0 ? 4.f:1.f);
				if (json_t* s = json_object_get(pj, "settings")) settingsFromJson(s, p.s);
			}
		}
	}
};

// ------------------------------------------------------------------ widgets
static std::string comp(const char* n) { return asset::plugin(pluginInstance, std::string("res/components/") + n); }

struct FKnob : app::SvgKnob {
	void touch() {if (auto* m = dynamic_cast<MetchaGemina*>(module)) m->touch(paramId);}
	void onDragStart(const DragStartEvent& e) override {app::SvgKnob::onDragStart(e); touch();}
	void onDragMove(const DragMoveEvent& e) override {app::SvgKnob::onDragMove(e); touch();}
	void onHoverScroll(const HoverScrollEvent& e) override {app::SvgKnob::onHoverScroll(e); touch();}
	void onDoubleClick(const DoubleClickEvent& e) override {app::SvgKnob::onDoubleClick(e); touch();}

	FKnob() { minAngle = -0.83f * M_PI; maxAngle = 0.83f * M_PI; setSvg(Svg::load(comp("Knob.svg"))); shadow->opacity = 0.f; }
};
struct FKnobBig : FKnob { FKnobBig() { setSvg(Svg::load(comp("KnobBig.svg"))); } };
struct FKnobModB : FKnob { FKnobModB() { setSvg(Svg::load(comp("KnobMacro.svg"))); } };
struct FTrim : FKnob { FTrim() { setSvg(Svg::load(comp("Trim.svg"))); } };
struct FJack : app::SvgPort { FJack() { setSvg(Svg::load(comp("Jack.svg"))); shadow->opacity = 0.f; } };
struct FButton : app::SvgSwitch {
	FButton() { momentary = true; addFrame(Svg::load(comp("Button_0.svg"))); addFrame(Svg::load(comp("Button_1.svg"))); shadow->opacity = 0.f; }
};
static NVGcolor themeLcdColor(int theme) {
	unsigned rgb = lcdRgb(theme);
	return nvgRGB((rgb>>16)&255,(rgb>>8)&255,rgb&255);
}
static NVGcolor themeLedColor(int theme) {
	unsigned rgb = THEME_LED_RGB[clampTheme(theme)];
	return nvgRGB((rgb>>16)&255,(rgb>>8)&255,rgb&255);
}
struct ThemeLed : GrayModuleLightWidget {
	ThemeLed() {box.size = mm2px(Vec(2.3f,2.3f)); bgColor = nvgRGBA(0,0,0,0); borderColor = nvgRGBA(0,0,0,0); addBaseColor(themeLedColor(0));}
	void step() override {
		auto* m = dynamic_cast<MetchaGemina*>(module);
		baseColors[0] = themeLedColor(m ? m->panelTheme.load():0);
		GrayModuleLightWidget::step();
	}
};

// encoder sin fin: arrastrar o rueda gira, clic pulsa (modo preset)
struct FEncoder : widget::OpaqueWidget {
	MetchaGemina* module = nullptr;
	widget::SvgWidget* sw;
	widget::TransformWidget* tw;
	widget::FramebufferWidget* fb;
	float acc = 0; bool dragged = false;
	int clicks = 0; // pasos girados: el encoder gira 18 grados por paso (20 por vuelta)
	FEncoder() {
		sw = new widget::SvgWidget; sw->setSvg(Svg::load(comp("Encoder.svg")));
		box.size = sw->box.size;
		fb = new widget::FramebufferWidget; fb->box.size = box.size;
		tw = new widget::TransformWidget; tw->box.size = box.size;
		tw->addChild(sw); fb->addChild(tw); addChild(fb);
	}
	void turn(int s) {
		if (!s) return;
		if (module) module->encDelta += s;
		clicks += s;
		Vec c = box.size.div(2);
		tw->identity(); tw->translate(c); tw->rotate(clicks * (float) M_PI / 10.f); tw->translate(c.neg());
		fb->setDirty();
	}
	void onButton(const ButtonEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT) {
			if (e.action == GLFW_PRESS) { dragged = false; e.consume(this); }
		}
		OpaqueWidget::onButton(e);
	}
	void onDragStart(const DragStartEvent& e) override { acc = 0; }
	void onDragMove(const DragMoveEvent& e) override {
		acc += (e.mouseDelta.x - e.mouseDelta.y) / 12.f;
		int s = (int) acc;
		if (s) { turn(s); acc -= s; dragged = true; }
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (!dragged && module) module->encPress++;
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		turn(e.scrollDelta.y > 0 ? 1 : -1);
		e.consume(this);
	}
};

static void openGeminaMenu(MetchaGemina* m);
struct FLcd : widget::OpaqueWidget {
	unsigned lastTouch = 0; double touchUntil = 0;
	void onButton(const ButtonEvent& e) override {
		if(module && e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) {openGeminaMenu(module); e.consume(this);}
		else widget::Widget::onButton(e);
	}

	MetchaGemina::Display snapshot;
	MetchaGemina* module = nullptr;
#include "Display.inc"
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer != 1) return;
		NVGcontext* vg = args.vg;
		struct DrawState {NVGcontext* vg; DrawState(NVGcontext* v):vg(v) {nvgSave(vg);}~DrawState() {nvgRestore(vg);}} drawState(vg);
		nvgBeginPath(vg); nvgRoundedRect(vg, 0, 0, box.size.x, box.size.y, 2.f);
		// Fondo negro con un tono leve del tema en el centro.
		NVGpaint bg = nvgRadialGradient(vg, box.size.x / 2, box.size.y / 2, box.size.y * 0.2f, box.size.x * 0.65f,
			nvgLerpRGBA(nvgRGB(5,5,5),accent(),.036f), nvgRGB(5,5,5));
		nvgFillPaint(vg, bg); nvgFill(vg);
		float pitch = std::min(box.size.x * 0.92f / 47.f, box.size.y * 0.86f / 16.f);
		float dot = pitch * 0.84f;
		float x0 = (box.size.x - 47 * pitch) / 2, y0 = (box.size.y - 15.5f * pitch) / 2;
		double t = system::getTime() - born;
		if(!module) {drawIntro(vg,1.8f,pitch,dot,x0,y0); return;}
		nvgGlobalAlpha(vg,module->brightness.load()/100.f);
		if (module->showStartupIntro(t)) { drawIntro(vg, (float) t, pitch, dot, x0, y0); return; }
		int mode = module->viewMode.load();
		module->readDisplay(snapshot);
		unsigned serial = module->contextSerial.load(std::memory_order_acquire);
		if(serial != lastTouch) {lastTouch = serial; touchUntil = system::getTime()+1.6;}
		if(snapshot.previewing) {drawPreview(vg); return;}
		if(snapshot.msgTime>0 && snapshot.comparing && snapshot.compareMessage) {
			drawCompare(vg); return;
		}
		if(system::getTime()<touchUntil && drawContext(vg)) return;
		if(!mode) {drawEasy(vg); return;}
		if(mode) {
			unsigned w = module->writePos.load(); std::vector<std::complex<double>> z(512);
			for(int i = 0; i<512; i++) z[i] = module->trace[(w+i)%512].load()*(mode == 2 ? (.5-.5*std::cos(2*M_PI*i/511)):1.);
			if(mode == 2) gemina::fft(z,false);
			nvgBeginPath(vg); int count = mode == 1 ? 512:128;
			for(int i = 0; i<count; i++) {float x = 2+(box.size.x-4)*i/(count-1);
				float h = mode == 1 ? .5f-float(z[i].real())/22.f:float(-std::log10(1e-6+std::abs(z[i+1])/640.)/4.);
				float y = 2+(box.size.y-4)*clamp(h,0.f,1.f);
				if(mode == 2) {nvgMoveTo(vg,x,box.size.y-2); nvgLineTo(vg,x,y);} else if (!i) nvgMoveTo(vg,x,y); else nvgLineTo(vg,x,y);}
			nvgStrokeWidth(vg,1.1f); nvgStrokeColor(vg,accent()); nvgStroke(vg); return;
		}

	}

	// Intro al añadir el módulo (unos 2,6 s): GEMINA cae letra a letra en la línea 1,
	// pasa un barrido de luz blanca y se apaga. Una sola línea, centrada en vertical.
	double born = system::getTime();
	void drawIntro(NVGcontext* vg, float t, float pitch, float dot, float x0, float y0) {
		static const char* L1 = " GEMINA ";
		float fade = t > 2.2f ? std::max(0.f, 1.f - (t - 2.2f) / 0.4f) : 1.f;
		float sweep = (t - 1.0f) / 0.55f * 60.f - 6.f; // columna del barrido (en puntos)
		// 3 capas: apagados, encendidos (tema) y destello (blanco)
		for (int pass = 0; pass < 3; pass++) {
			nvgBeginPath(vg);
			for (int ci = 0; ci < 8; ci++) {
				char ch = L1[ci];
				const uint8_t* g = LCD_FONT[ch - 32];
				// cada letra cae desde arriba con 0,11 s de retraso
				float lt = t - 0.08f - 0.11f * (ci - 1);
				bool vis = lt > 0;
				float drop = lt < 0.22f ? (1.f - lt / 0.22f) * -8.f : 0.f;
				for (int y = 0; y < 7; y++) for (int x = 0; x < 5; x++) {
					int col = ci * 6 + x;
					int yy = y + (int) std::round(drop);
					bool on = vis && (g[y] >> (4 - x) & 1) && yy >= -4;
					bool flash = std::fabs(col - sweep) < 1.6f;
					int lay = (on && flash) ? 2 : on ? 1 : 0;
					if (lay != pass) continue;
					int py = on ? yy : y;
					nvgRect(vg, x0 + col * pitch, y0 + (4.25f + py) * pitch, dot, dot);
				}
			}
			NVGcolor c = pass == 2 ? nvgLerpRGBA(accent(),nvgRGB(255,255,255),.85f) : accent();
			c.a = pass == 0 ? .08f : fade;
			nvgFillColor(vg, c); nvgFill(vg);
		}
	}
};

struct ScreenMenuLink : widget::OpaqueWidget {
	MetchaGemina* module = nullptr;
	void onButton(const ButtonEvent& e) override {
		if(module && e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) {openGeminaMenu(module); e.consume(this);}
		else widget::Widget::onButton(e);
	}
};
struct MetchaGeminaWidget : ModuleWidget {
#include "Menu.inc"

	MetchaGeminaWidget(MetchaGemina* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/MetchaGemina.svg")));

		using M = MetchaGemina;
		addParam(createParamCentered<FButton>(mm2px(L::TABLE_PARAM), module, M::TABLE_PARAM));
		addParam(createParamCentered<FButton>(mm2px(L::SYNC_PARAM), module, M::SYNC_PARAM));
		addParam(createParamCentered<FButton>(mm2px(L::JOIN_PARAM), module, M::JOIN_PARAM));
		addParam(createParamCentered<FButton>(mm2px(L::TILT_PARAM), module, M::TILT_PARAM));
		addParam(createParamCentered<FButton>(mm2px(L::AUX_PARAM), module, M::AUX_PARAM));
		addParam(createParamCentered<FButton>(mm2px(L::CYCLE_PARAM), module, M::CYCLE_PARAM));
		addParam(createParamCentered<FButton>(mm2px(L::ECHO_PARAM), module, M::ECHO_PARAM));
		addParam(createParamCentered<FButton>(mm2px(L::DETUNE_PARAM), module, M::DETUNE_PARAM));
		addParam(createParamCentered<FKnobBig>(mm2px(L::PITCH_PARAM), module, M::PITCH_PARAM));
		addParam(createParamCentered<FKnob>(mm2px(L::FINE_PARAM), module, M::FINE_PARAM));
		addParam(createParamCentered<FKnob>(mm2px(L::SHAPE1_PARAM), module, M::SHAPE1_PARAM));
		addParam(createParamCentered<FKnob>(mm2px(L::SHAPE2_PARAM), module, M::SHAPE2_PARAM));
		addParam(createParamCentered<FKnob>(mm2px(L::FOLD_PARAM), module, M::FOLD_PARAM));
		addParam(createParamCentered<FKnob>(mm2px(L::FM2_TO_1_PARAM), module, M::FM2_TO_1_PARAM));
		addParam(createParamCentered<FKnob>(mm2px(L::RATIO_PARAM), module, M::RATIO_PARAM));
		addParam(createParamCentered<FKnobModB>(mm2px(L::MACRO_PARAM), module, M::MACRO_PARAM));
		addParam(createParamCentered<FButton>(mm2px(L::CHORD_PARAM), module, M::CHORD_PARAM));
		addParam(createParamCentered<FButton>(mm2px(L::PERC_PARAM), module, M::PERC_PARAM));
		addParam(createParamCentered<FButton>(mm2px(L::LFO_PARAM), module, M::LFO_PARAM));
		addParam(createParamCentered<FButton>(mm2px(L::SYNC1_PARAM), module, M::SYNC1_PARAM));
		addParam(createParamCentered<FButton>(mm2px(L::QUANT_PARAM), module, M::QUANT_PARAM));
		addParam(createParamCentered<FTrim>(mm2px(L::SHAPE1_ATT_PARAM), module, M::SHAPE1_ATT_PARAM));
		addParam(createParamCentered<FTrim>(mm2px(L::SHAPE2_ATT_PARAM), module, M::SHAPE2_ATT_PARAM));
		addParam(createParamCentered<FTrim>(mm2px(L::FM2_TO_1_ATT_PARAM), module, M::FM2_TO_1_ATT_PARAM));
		addParam(createParamCentered<FTrim>(mm2px(L::FM_ATT_PARAM), module, M::FM_ATT_PARAM));
		addParam(createParamCentered<FTrim>(mm2px(L::FOLD_CV_ATT_PARAM), module, M::FOLD_CV_ATT_PARAM));
		addParam(createParamCentered<FTrim>(mm2px(L::AUX_ATT_PARAM), module, M::AUX_ATT_PARAM));
		addParam(createParamCentered<FTrim>(mm2px(L::RATIO_ATT_PARAM), module, M::RATIO_ATT_PARAM));
		addParam(createParamCentered<FTrim>(mm2px(L::MACRO_ATT_PARAM), module, M::MACRO_ATT_PARAM));
		addInput(createInputCentered<FJack>(mm2px(L::VOCT1_INPUT), module, M::VOCT1_INPUT));
		addInput(createInputCentered<FJack>(mm2px(L::SYNC_TRIG_INPUT), module, M::SYNC_TRIG_INPUT));
		addInput(createInputCentered<FJack>(mm2px(L::SHAPE1_INPUT), module, M::SHAPE1_INPUT));
		addInput(createInputCentered<FJack>(mm2px(L::SHAPE2_INPUT), module, M::SHAPE2_INPUT));
		addInput(createInputCentered<FJack>(mm2px(L::FM2_TO_1_INPUT), module, M::FM2_TO_1_INPUT));
		addInput(createInputCentered<FJack>(mm2px(L::VOCT2_INPUT), module, M::VOCT2_INPUT));
		addInput(createInputCentered<FJack>(mm2px(L::FM_INPUT), module, M::FM_INPUT));
		addInput(createInputCentered<FJack>(mm2px(L::FOLD_CV_INPUT), module, M::FOLD_CV_INPUT));
		addInput(createInputCentered<FJack>(mm2px(L::FOLD_IN_INPUT), module, M::FOLD_IN_INPUT));
		addInput(createInputCentered<FJack>(mm2px(L::AUX_INPUT), module, M::AUX_INPUT));
		addInput(createInputCentered<FJack>(mm2px(L::RATIO_INPUT), module, M::RATIO_INPUT));
		addInput(createInputCentered<FJack>(mm2px(L::MACRO_INPUT), module, M::MACRO_INPUT));
		addOutput(createOutputCentered<FJack>(mm2px(L::MAIN_OUTPUT), module, M::MAIN_OUTPUT));
		addOutput(createOutputCentered<FJack>(mm2px(L::OSC2_OUTPUT), module, M::OSC2_OUTPUT));
		addOutput(createOutputCentered<FJack>(mm2px(L::PULSE_OUTPUT), module, M::PULSE_OUTPUT));
		addOutput(createOutputCentered<FJack>(mm2px(L::FOLD_OUTPUT), module, M::FOLD_OUTPUT));
		addChild(createLightCentered<ThemeLed>(mm2px(L::PRESET_LIGHT), module, M::PRESET_LIGHT));
		addChild(createLightCentered<ThemeLed>(mm2px(L::CHORD_LIGHT), module, M::CHORD_LIGHT));
		addChild(createLightCentered<ThemeLed>(mm2px(L::PERC_LIGHT), module, M::PERC_LIGHT));
		addChild(createLightCentered<ThemeLed>(mm2px(L::LFO1_LIGHT), module, M::LFO1_LIGHT));
		addChild(createLightCentered<ThemeLed>(mm2px(L::LFO2_LIGHT), module, M::LFO2_LIGHT));
		addChild(createLightCentered<ThemeLed>(mm2px(L::SYNC1_LIGHT), module, M::SYNC1_LIGHT));
		addChild(createLightCentered<ThemeLed>(mm2px(L::QUANT_LIGHT), module, M::QUANT_LIGHT));
		addChild(createLightCentered<ThemeLed>(mm2px(L::MAIN_LIGHT), module, M::MAIN_LIGHT));
		addChild(createLightCentered<ThemeLed>(mm2px(L::PULSE_LIGHT), module, M::PULSE_LIGHT));

		FEncoder* enc = new FEncoder;
		enc->module = module;
		enc->box.pos = mm2px(L::PRESET_ENCODER) - enc->box.size.div(2);
		addChild(enc);
		FLcd* lcd = new FLcd;
		lcd->module = module;
		lcd->box.pos = mm2px(L::SCREEN.pos); lcd->box.size = mm2px(L::SCREEN.size);
		addChild(lcd);
		auto* menuLink = new ScreenMenuLink;
		menuLink->module = module;
		menuLink->box.pos = mm2px(L::SCREEN_MENU.pos); menuLink->box.size = mm2px(L::SCREEN_MENU.size);
		addChild(menuLink);
	}
	void appendContextMenu(Menu* menu) override {
		MetchaGemina* m = dynamic_cast<MetchaGemina*>(module);
		menu->addChild(new MenuSeparator);
		if (!m) return;
		quick(menu,m);
	}
};

static void openGeminaMenu(MetchaGemina* m) {
	auto* menu = createMenu(); MetchaGeminaWidget::quick(menu,m);
}
Model* modelMetchaGemina = createModel<MetchaGemina, MetchaGeminaWidget>("Gemina");
