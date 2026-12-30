// Incluido en MetchaGemina. El motor es el único propietario del estado de
// síntesis. La interfaz prepara ediciones y lee copias, nunca toca las voces.
struct MenuStatus {
	Settings set;
	int slot = 0, loadedSlot = 0, abActive = 0;
	unsigned randomLocks = 0;
	int randomAmount = 100;
	std::array<int, RECENT_COUNT> recent{};
	bool previewing = false;
	bool undoValid = false, redoValid = false, custom = false, comparing = false;
};
struct MenuView {
	std::atomic_flag busy = ATOMIC_FLAG_INIT;
	MenuStatus status;
	std::array<Preset, PRESET_SLOTS> bank;
	std::array<float, 4096> wave{}; // nivel 0, ocho formas normalizadas

	// Solo el lector de interfaz puede esperar. El escritor siempre hace un
	// único intento y aplaza exclusivamente la copia si está ocupada.
	struct Read {
		MenuView& view;
		explicit Read(MenuView& v) : view(v) {
			while (view.busy.test_and_set(std::memory_order_acquire))
				std::this_thread::yield();
		}
		~Read() {
			view.busy.clear(std::memory_order_release);
		}
		Read(const Read&) = delete;
		Read& operator=(const Read&) = delete;
	};
	MenuStatus get() {
		Read hold(*this);
		return status;
	}
	std::vector<Preset> copyBank(int* selected = nullptr, int* loaded = nullptr) {
		std::vector<Preset> copy(PRESET_SLOTS);
		Read hold(*this);
		std::copy(bank.begin(), bank.end(), copy.begin());
		if (selected) *selected = status.slot;
		if (loaded) *loaded = status.loadedSlot;
		return copy;
	}
	void copyOsc1(float* dest) {
		Read hold(*this);
		int b = status.set.bank[0];
		if (b == NB && status.custom) {
			std::copy(wave.begin(), wave.end(), dest);
			return;
		}
		const auto& t = tables();
		for (int i = 0; i < 8; ++i)
			std::copy_n(t.get(b == NB ? 0 : b, i, 0), 512, dest + i * 512);
	}
} menuView;

bool menuDirty = true, bankDirty = true, waveDirty = true;
void publishMenu() {
	if (menuView.busy.test_and_set(std::memory_order_acquire)) return;
	auto& s = menuView.status;
	s.set = set;
	s.slot = slot;
	s.loadedSlot = loadedSlot;
	s.comparing = comparing();
	s.undoValid = undoValid;
	s.redoValid = redoValid;
	s.abActive = abActive;
	s.randomLocks = randomLocks;
	s.randomAmount = randomAmount;
	s.recent = recent;
	s.previewing = previewing;
	s.custom = bool(wave);
	if (bankDirty)
		std::copy(presets.begin(), presets.end(), menuView.bank.begin());
	if (waveDirty && wave)
		for (int i = 0; i < 8; ++i)
			std::copy_n(wave->get(0, i, 0), 512, menuView.wave.begin() + i * 512);
	menuDirty = bankDirty = waveDirty = false;
	menuView.busy.clear(std::memory_order_release);
}

// Una cola SPSC. Solo la interfaz construye y libera las cargas de los
// comandos. Tras un cambio de onda, la anterior vuelve en la misma celda.
struct Edit {
	enum Kind {
		Load, Bank, Join, Chord, MacroRoute, Randomize, RandomLockBit,
		LoadWave, Import, Save, Rename, Category, Favorite, Undo, Redo,
		Compare, Factory, Initialize, StartCompare, Preview, AcceptPreview, CancelPreview, RandomAmount, LockPreset,
		EchoModeChoice, EchoTimingChoice, EchoFeedbackChoice,
		ReverbSizeChoice, ReverbDecayChoice, ReverbDampingChoice, ReverbPredelayChoice, FxMixChoice, FxFactorySound
	};
	Kind kind;
	int index, value;
	char name[9] = {};
	std::vector<Preset> bank;
	std::vector<float> samples;
	std::unique_ptr<Tables> custom;
	Edit(Kind k = Load, int i = 0, int v = 0) : kind(k), index(i), value(v) {}
};
static constexpr unsigned EDIT_COUNT = 32;
static_assert(ATOMIC_INT_LOCK_FREE == 2, "Menu indices must be lock-free");
std::array<Edit, EDIT_COUNT> edits;
std::atomic<unsigned> editRead{0}, editWrite{0};
unsigned reclaimed = 0;

bool enqueue(Edit edit) {
	const unsigned w = editWrite.load(std::memory_order_relaxed);
	const unsigned r = editRead.load(std::memory_order_acquire);
	// La liberación queda siempre en el hilo que creó la edición.
	while (reclaimed != r) {
		edits[reclaimed % EDIT_COUNT] = Edit();
		++reclaimed;
	}
	if (w - r >= EDIT_COUNT) return false;
	edits[w % EDIT_COUNT] = std::move(edit);
	editWrite.store(w + 1, std::memory_order_release);
	return true;
}

void swapWave(std::unique_ptr<Tables>& prepared, std::vector<float>& original) {
	wave.swap(prepared);
	samples.swap(original);
	for (auto& v : voices) {
		v.userTable = wave.get();
		v.smoothChange();
	}
	waveDirty = menuDirty = true;
}

void applyEdit(Edit& e) {
	const int i = e.index;
	menuDirty = true;
	if (e.kind != Edit::Preview && e.kind != Edit::AcceptPreview && e.kind != Edit::CancelPreview) cancelPreview();
	switch (e.kind) {
	case Edit::Load:
		loadPreset(i);
		break;
	case Edit::Bank:
		if (e.value == NB && !wave) break;
		remember();
		set.bank[i] = e.value;
		presetMode = morph = false;
		left = focus = normalFocus = i ? F_BANK2 : F_BANK1;
		break;
	case Edit::Join:
		remember();
		set.combo = i;
		presetMode = morph = false;
		right = focus = normalFocus = F_COMBO;
		break;
	case Edit::Chord:
		remember();
		set.chordType = i;
		set.chord = true;
		presetMode = morph = false;
		left = focus = normalFocus = F_CHORDTYPE;
		break;
	case Edit::EchoModeChoice:
	case Edit::EchoTimingChoice:
	case Edit::EchoFeedbackChoice:
	case Edit::ReverbSizeChoice:
	case Edit::ReverbDecayChoice:
	case Edit::ReverbDampingChoice:
	case Edit::ReverbPredelayChoice:
	case Edit::FxMixChoice: {
		int* setting = e.kind == Edit::EchoModeChoice ? &set.echoMode :
			e.kind == Edit::EchoTimingChoice ? &set.echoTiming :
			e.kind == Edit::EchoFeedbackChoice ? &set.echoFeedback :
			e.kind == Edit::ReverbSizeChoice ? &set.reverbSize :
			e.kind == Edit::ReverbDecayChoice ? &set.reverbDecay :
			e.kind == Edit::ReverbDampingChoice ? &set.reverbDamping :
			e.kind == Edit::ReverbPredelayChoice ? &set.reverbPredelay : &set.echo;
		const int maxValue = e.kind == Edit::EchoModeChoice ? ECHO_MODES - 1 :
			e.kind == Edit::EchoTimingChoice ? ECHO_TIMINGS - 1 :
			e.kind == Edit::EchoFeedbackChoice ? ECHO_FEEDBACK_MAX :
			e.kind == Edit::ReverbPredelayChoice ? 200 : 99;
		if (i < 0 || i > maxValue || *setting == i) break;
		remember();
		*setting = i;
		presetMode = morph = false;
		right = focus = normalFocus = F_ECHO;
		break;
	}
	case Edit::MacroRoute: {
		bool* flags[] = {&set.comboB, &set.tiltB, &set.driveB, &set.echoB, &set.detuneB, &set.decayB};
		*flags[i] = !*flags[i];
		break;
	}
	case Edit::Randomize: smart(); break;
	case Edit::RandomLockBit: randomLocks ^= 1u << i; break;
	case Edit::LoadWave:
		swapWave(e.custom, e.samples);
		set.bank[0] = NB;
		left = F_BANK1;
		break;
	case Edit::Import:
		// 64, 128 o 384. Respetar las memorias que no forman parte del banco.
		for (size_t k = 0; k<e.bank.size() && k<presets.size(); k++) if (!presets[k].locked) presets[k] = e.bank[k];
		bankDirty = true;
		break;
	case Edit::Save:
		savePreset(i);
		break;
	case Edit::Rename:
		std::memcpy(presets[i].name, e.name, sizeof(e.name));
		bankDirty = true;
		break;
	case Edit::Category: presets[i].category = e.value; bankDirty = true; break;
	case Edit::Favorite: presets[i].favorite = !presets[i].favorite; bankDirty = true; break;
	case Edit::Undo: undo(); break;
	case Edit::Redo: redo(); break;
	case Edit::Compare: switchAB(); break;
	case Edit::StartCompare: startAB(); break;
	case Edit::Initialize: initializeSound(); break;
	case Edit::FxFactorySound:
		if (i >= 0 && i < 12) {
			remember();
			Preset p = fxFactorySound(i);
			apply(p);
			loadedSlot = -1;
			presetMode = morph = false;
			focus = normalFocus = F_ECHO;
			message(p.name);
		}
		break;
	case Edit::Factory: resetBank(); break;
	case Edit::Preview: previewPreset(i); break;
	case Edit::AcceptPreview: acceptPreview(); break;
	case Edit::CancelPreview: cancelPreview(); break;
	case Edit::RandomAmount:
		if (i == 25 || i == 50 || i == 75 || i == 100) randomAmount = i;
		break;
	case Edit::LockPreset:
		if (i >= 0 && i < PRESET_SLOTS) {
			presets[i].locked = !presets[i].locked;
			bankDirty = true;
		}
		break;
	}
}

// Una edición por muestra. En el guardado de Rack, que excluye process(),
// completar todas las ya publicadas antes de serializar los parámetros.
void consumeEdits(bool flush = false) {
	unsigned r = editRead.load(std::memory_order_relaxed);
	const unsigned end = editWrite.load(std::memory_order_acquire);
	while (r != end) {
		applyEdit(edits[r % EDIT_COUNT]);
		editRead.store(++r, std::memory_order_release);
		if (!flush) break;
	}
}
void flushEdits() {
	consumeEdits(true);
	if (menuDirty) publishMenu();
}
void processBypass(const ProcessArgs& args) override {
	consumeEdits();
	if (echoClock.seen) echoClock.reset();
	if (msgTime>0) msgTime -= args.sampleTime;
	if ((displayCounter++ & 255u) == 0) publishDisplay();
	if (menuDirty) publishMenu();
	Module::processBypass(args);
}
// Preserve the pre-audition knobs in Rack's serialized parameter array.
void serializePreviewOriginal(json_t* root) {
	if (!previewing) return;
	auto* list = json_object_get(root, "params");
	for (size_t n = 0; n<json_array_size(list); n++) {
		auto* entry = json_array_get(list, n);
		auto* id = json_object_get(entry, "id");
		if (!json_is_integer(id)) continue;
		for (int k = 0; k<NKNOB; k++) if (json_integer_value(id) == presetParam(k))
			json_object_set_new(entry, "value", json_real(previewOriginal.sound.knob[k]));
	}
}
json_t* toJson() override {
	flushEdits();
	// Rack autosaves periodically; serialize the original sound without
	// interrupting the audition or changing live parameters.
	json_t* root = Module::toJson();
	serializePreviewOriginal(root);
	return root;
}
