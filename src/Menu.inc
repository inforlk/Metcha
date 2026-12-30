	using M = MetchaGemina;
	using Edit = M::Edit;
	static void submit(M* m, Edit edit) {
		if (!m->enqueue(std::move(edit)))
			osdialog_message(OSDIALOG_WARNING, OSDIALOG_OK, "The edit queue is full. This change was not applied. Please retry when Rack resumes.");
	}
	int lastPanel = 0;
	void step() override {
		M* m = dynamic_cast<M*>(module);
		if (m && m->panelTheme.load() != lastPanel) {
			lastPanel = clampTheme(m->panelTheme.load());
			auto panel = dynamic_cast<app::SvgPanel*>(getPanel());
			if (panel) panel->setBackground(Svg::load(asset::plugin(pluginInstance, THEME_FILES[lastPanel])));
		}
		ModuleWidget::step();
	}
	// Search stays inside Rack's own menu; pages are small enough to use at normal zoom.
	struct SearchBox:ui::TextField {
		std::vector<Preset> copy;
		int selected = 0, loaded = 0, category = -1, page = 0, slotFilter = 0;
		bool favorites = false;
		static const int PAGE = 10;
		std::array<int, PAGE> indices{};
		std::array<ui::MenuItem*, PAGE> rows{};
		ui::MenuLabel* status = nullptr;
		ui::MenuItem* back = nullptr;
		ui::MenuItem* next = nullptr;
		ui::MenuItem* randomRow = nullptr;
		std::string lastQuery;
		int lastPage = -99;
		void step() override {
			ui::TextField::step();
			auto q = getText();
			if (q != lastQuery) {
				page = 0;
				lastQuery = q;
				lastPage = -99;
			}
			if (lastPage == page) return;
			auto matches = matchingPresets(copy, q, category, favorites, slotFilter);
			int count = int(matches.size()), pages = std::max(1, (count+PAGE-1)/PAGE);
			page = math::clamp(page, 0, pages-1);
			lastPage = page;
			status->text = std::to_string(count)+" results  |  Page "+std::to_string(page+1)+"/"+std::to_string(pages);
			back->disabled = page == 0;
			next->disabled = page+1 >= pages;
			randomRow->disabled = count == 0;
			for (int r = 0; r<PAGE; r++) {
				int k = page*PAGE+r;
				indices[r] = k<count ? matches[k]:-1;
				auto* item = rows[r];
				item->disabled = indices[r]<0;
				if (item->disabled) {
					item->text = "-";
					item->rightText = "";
				}
				else {
					int i = indices[r];
					item->text = string::f("%03d  %s%s", i+1, copy[i].name, copy[i].favorite ? "  *":"");
					if (copy[i].locked) item->text += " [L]";
					item->rightText = i == loaded ? "Loaded":i == selected ? "Selected":CATEGORIES[copy[i].category];
				}
			}
		}
	};
	struct PageItem:ui::MenuItem {
		SearchBox* field = nullptr;
		int delta = 0;
		void onAction(const ActionEvent& e) override {
			if (!disabled) field->page += delta;
			e.unconsume();
		}
	};
	static void presetBrowser(Menu* menu, M* m, int category = -1, bool favorites = false, int slotFilter = 0, bool preview = false) {
		auto* field = new SearchBox;
		field->copy = m->menuView.copyBank(&field->selected, &field->loaded);
		field->category = category;
		field->favorites = favorites;
		field->slotFilter = slotFilter;
		field->placeholder = "Search name, number, category";
		field->box.size = Vec(238, 22);
		field->indices.fill(-1);
		menu->addChild(field);
		field->status = createMenuLabel("Sounds");
		menu->addChild(field->status);
		field->randomRow = createMenuItem(preview ? "Preview random matching preset":"Random matching preset", "", [=]() {
			auto matches = matchingPresets(field->copy, field->getText(), field->category, field->favorites, field->slotFilter);
			int i = randomPresetSlot(std::move(matches), m->menuView.get().loadedSlot, random::u32());
			if (i >= 0) submit(m, {preview ? Edit::Preview:Edit::Load, i});
		});
		field->randomRow->disabled = true;
		menu->addChild(field->randomRow);
		for (int r = 0; r<SearchBox::PAGE; r++) {
			auto* row = createMenuItem("-", "", [=]() {
				int i = field->indices[r];
				if (i >= 0) submit(m, {preview ? Edit::Preview:Edit::Load, i});
			});
			row->disabled = true;
			field->rows[r] = row;
			menu->addChild(row);
		}
		for (int d:{
			-1, 1
		}) {
			auto* item = new PageItem;
			item->text = d<0 ? "Previous page":"Next page";
			item->field = field;
			item->delta = d;
			menu->addChild(item);
			if (d<0) field->back = item; else field->next = item;
		}
	}
	static void randomPresetsMenu(Menu* sub, M* m) {
		auto bank = m->menuView.copyBank();
		auto add = [&](const std::string& label, int category, bool favorites, int slotFilter) {
			int count = int(matchingPresets(bank, "", category, favorites, slotFilter).size());
			sub->addChild(createMenuItem(label, std::to_string(count), [=]() {
				auto matches = matchingPresets(m->menuView.copyBank(), "", category, favorites, slotFilter);
				int i = randomPresetSlot(std::move(matches), m->menuView.get().loadedSlot, random::u32());
				if (i >= 0) submit(m, {Edit::Load, i});
			}, count == 0));
		};
		add("Any factory sound", -1, false, 1);
		add("Favorites", -1, true, 0);
		sub->addChild(createMenuLabel("Sound categories"));
		for (int i = 1; i <= 7; i++) add(CATEGORIES[i], i, false, 0);
	}
	static void categoriesMenu(Menu* sub, M* m) {
		int counts[8] = {};
		for (const auto& p:m->menuView.copyBank())
			counts[clamp(p.category, 0, 7)]++;
		const int order[] = {4, 1, 7, 6, 2, 3, 5, 0};
		for (int i:order) sub->addChild(createSubmenuItem(CATEGORIES[i], std::to_string(counts[i]), [=](Menu* menu) {
			presetBrowser(menu, m, i);
		}));
	}
	struct WaveItem:ui::MenuItem {
		int bank = 0;
		M* module = nullptr;
		bool selected = false;
		std::function<void()> action;
		void step() override {
			ui::MenuItem::step();
			box.size.x = std::max(box.size.x, 145.f);
		}
		void draw(const DrawArgs& args) override {
			ui::MenuItem::draw(args);
			auto* a = tables().get(bank, 0, 0);
			float w = 52, x = box.size.x-w-6, cy = box.size.y/2;
			nvgBeginPath(args.vg);
			for (int i = 0; i<64; i++) {
				float yy = cy-clamp(a[i*8], -1.f, 1.f)*6.5f;
				if (i) nvgLineTo(args.vg, x+w*i/63, yy); else nvgMoveTo(args.vg, x, yy);
			}
			nvgStrokeWidth(args.vg, 1.1f);
			nvgStrokeColor(args.vg, themeLcdColor(module ? module->panelTheme.load():0));
			nvgStroke(args.vg);
		}
		void onAction(const ActionEvent& e) override {
			if (action) action();
			e.consume(this);
		}
	};
	static void chooseBank(M* m, int osc, int b) {
		submit(m, {Edit::Bank, osc, b});
	}
	static void banksMenu(Menu* sub, M* m, int osc) {
		const auto status = m->menuView.get();
		int current = status.set.bank[osc];
		bool custom = status.custom;
		const char* groups[] = {"Basic / synthesis", "Digital / acoustic", "Strings / analog", "Textures / hybrid"};
		for (int block = 0; block<4; block++) sub->addChild(createSubmenuItem(groups[block], "", [=](Menu* group) {
			for (int f = block*8; f<block*8+8; f++) group->addChild(createSubmenuItem(FAMILY[f], current/4 == f ? "Current":"", [=](Menu* child) {
				for (int b = f*4; b<f*4+4; b++) {
					auto* item = new WaveItem;
					item->bank = b;
					item->module = m;
					item->text = std::string(current == b ? "* ":"")+tables().names[b];
					item->action = [=]() {
						chooseBank(m, osc, b);
					};
					child->addChild(item);
				}
			}));
		}));
		if (custom) sub->addChild(createMenuItem("Custom WAV", current == NB ? "Selected":"", [=]() {
			chooseBank(m, osc, NB);
		}));
	}
	static void joinMenu(Menu* sub, M* m) {
		int current = m->menuView.get().set.combo;
		for (int i = 0; i<16; i++) sub->addChild(createMenuItem(JOIN_LABELS[i], current == i ? "Selected":"", [=]() {
			submit(m, {Edit::Join, i});
		}));
	}
	static void chordsMenu(Menu* sub, M* m) {
		struct Group{
			const char* name;
			int first, last;
		};
		static const Group groups[] = {{"Intervals / octaves", 0, 15}, {"Triads / inversions", 15, 25}, {"Major / dominant 7", 25, 33}, {"Minor / diminished 7", 33, 45}, {"Suspended 7 / ninths", 45, 61}, {"Elevenths / wide", 61, 64}, {"Added tones / altered", 64, 72}, {"Thirteenths / open", 72, 80}, {"Sixths / altered / sus", 80, 89}, {"Scales / wide", 89, 96}};
		int current = m->menuView.get().set.chordType;
		for (auto g:groups) sub->addChild(createSubmenuItem(g.name, current >= g.first && current<g.last ? "Current":"", [=](Menu* child) {
			for (int i = g.first; i<g.last; i++) {
				const auto& c = CHORD_BASE[i];
				std::string notes;
				for (int j = 0; j<c.n; j++) {
					if (j) notes += " ";
					notes += std::to_string(c.t[j]);
				}
				child->addChild(createMenuItem(std::string(current == i ? "* ":"")+c.name, notes, [=]() {
					submit(m, {Edit::Chord, i});
				}));
			}
		}));
	}
	static void macroMenu(Menu* sub, M* m) {
		const char* labels[] = {"JOIN", "Tilt", "Drive", "FX", "Detune", "Decay"};
		for (int i = 0; i<6; i++) sub->addChild(createCheckMenuItem(labels[i], "", [=]() {
			const auto s = m->menuView.get().set;
			const bool flags[] = {s.comboB, s.tiltB, s.driveB, s.echoB, s.detuneB, s.decayB};
			return flags[i];
		}, [=]() {
			submit(m, {Edit::MacroRoute, i});
		}));
	}
	static void randomMenu(Menu* sub, M* m) {
		sub->addChild(createMenuItem("Generate new sound", "", [=]() {
			submit(m, {Edit::Randomize});
		}));
		sub->addChild(createSubmenuItem("Randomize amount", std::to_string(m->menuView.get().randomAmount)+"%", [=](Menu* child) {
			for (int a:{
				25, 50, 75, 100
			}) child->addChild(createCheckMenuItem(std::to_string(a)+"%", "", [=]() {
				return m->menuView.get().randomAmount == a;
			}, [=]() {
				submit(m, {Edit::RandomAmount, a});
			}));
		}));
		sub->addChild(createMenuLabel("Keep these controls unchanged"));
		const char* labels[] = {"Pitch / Fine", "Wavetable banks / cycles", "JOIN / chord mode", "Shape 1 / 2", "FM / Ratio / Quant", "Fold / Macro / FX / AUX routing"};
		for (int i = 0; i<6; i++) sub->addChild(createCheckMenuItem(labels[i], "", [=]() {
			return bool(m->menuView.get().randomLocks&(1u<<i));
		}, [=]() {
			submit(m, {Edit::RandomLockBit, i});
		}));
	}
	static void appearance(Menu* sub, M* m) {
		for (int i = 0; i<THEME_COUNT; i++) sub->addChild(createCheckMenuItem(THEME_NAMES[i], "", [=]() {
			return m->panelTheme.load() == i;
		}, [=]() {
			m->panelTheme = i;
		}));
		sub->addChild(createMenuItem("Use this theme for new modules", "", [=]() {
			if (!saveGeminaPreferences(m->panelTheme.load())) osdialog_message(OSDIALOG_ERROR, OSDIALOG_OK, "Could not save global theme preference.");
		}));
	}
	static void interfaceMenu(Menu* sub, M* m) {
		const char* labels[] = {"Text", "Oscilloscope", "Spectrum"};
		for (int i = 0; i<3; i++) sub->addChild(createCheckMenuItem(labels[i], "", [=]() {
			return m->viewMode.load() == i;
		}, [=]() {
			m->viewMode = i;
		}));
		sub->addChild(createCheckMenuItem("Startup animation", "", [=]() {
			return m->intro.load() != 0;
		}, [=]() {
			m->intro=!m->intro.load();
		}));
		sub->addChild(createSubmenuItem("LCD brightness", "", [=](Menu* child) {
			for (int b:{
				25, 50, 75, 100
			}) child->addChild(createCheckMenuItem(std::to_string(b)+"%", "", [=]() {
				return m->brightness == b;
			}, [=]() {
				m->brightness = b;
			}));
		}));
		sub->addChild(createCheckMenuItem("Control tooltips", "", [=]() {
			return m->controlTooltips.load();
		}, [=]() {
			m->controlTooltips=!m->controlTooltips.load();
		}));
	}
	static void files(M* m, int op, int frame = 512) {
		bool save = op%2, wav = op<2;
		auto filters = osdialog_filters_parse(wav ? "WAV:wav":"Gemina:json");
		char* path = osdialog_file(save ? OSDIALOG_SAVE:OSDIALOG_OPEN, nullptr, save ? (wav ? "Gemina.wav":"Gemina.json"):nullptr, filters);
		osdialog_filters_free(filters);
		if (!path) return;
		std::string file(path);
		free(path);
		try {
			if (save && system::getExtension(file).empty()) file += wav ? ".wav":".json";
			if (op == 0) {
				auto samples = wave230::decode(system::readFile(file), frame);
				Edit e(Edit::LoadWave);
				e.samples = std::move(samples);
				e.custom.reset(new Tables);
				e.custom->build(e.samples.data());
				submit(m, std::move(e));
			}else if (op == 1) {
				std::vector<float> x(4096);
				m->menuView.copyOsc1(x.data());
				system::writeFile(file, wave230::encode(x.data()));
			}else if (op == 2) {
				auto d = system::readFile(file);
				wave230::require(d.size()<4194304);
				std::unique_ptr<json_t, decltype(&json_decref)> root(json_loadb((char*) d.data(), d.size(), JSON_REJECT_DUPLICATES, nullptr), json_decref);
				wave230::require(bool(root));
				auto a = json_object_get(root.get(), "presets");
				wave230::require(json_array_size(a) == PRESET_SLOTS || json_array_size(a) == LEGACY_PRESETS || json_array_size(a) == LEGACY_FACTORY);
				for (size_t i = 0; i<json_array_size(a); i++) {
					auto p = json_array_get(a, i);
					auto k = json_object_get(p, "knobs");
					auto n = json_object_get(p, "name");
					wave230::require(json_is_string(n) && json_string_length(n) <= 8 && json_array_size(k) == 8 && json_is_object(json_object_get(p, "settings")));
					for (int j = 0; j<8; j++) wave230::require(json_is_number(json_array_get(k, j)));
				}
				if (osdialog_message(OSDIALOG_WARNING, OSDIALOG_YES_NO, "Replace the corresponding unlocked preset slots? Locked slots are preserved.")) {
					Edit e(Edit::Import);
					e.bank = m->menuView.copyBank();
					e.bank.resize(json_array_size(a));
					m->readBank(root.get(), e.bank);
					submit(m, std::move(e));
				}
			}else {
				json_t* bank = json_object();
				json_object_set_new(bank, "presets", m->bankToJson(m->menuView.copyBank()));
				char* data = json_dumps(bank, JSON_COMPACT);
				json_decref(bank);
				wave230::require(data);
				wave230::Bytes bytes(data, data+strlen(data));
				free(data);
				system::writeFile(file, bytes);
			}
		}catch (...) {
			osdialog_message(OSDIALOG_ERROR, OSDIALOG_OK, "Gemina: could not read or write this file. Check the format and frame size.");
		}
	}
	static void managePresets(Menu* sub, M* m) {
		int id;
		std::string title;
		std::vector<Preset> copy;
		copy = m->menuView.copyBank(&id);
		title = copy[id].name;
		sub->addChild(createMenuLabel(std::to_string(id+1)+"  "+title));
		sub->addChild(createMenuItem("Save current sound to slot...", "", [=]() {
			char* value = osdialog_prompt(OSDIALOG_INFO, "Save sound to slot (1-384)", std::to_string(id+1).c_str());
			if (!value) return;
			std::string input(value);
			free(value);
			int chosen = 0;
			try {
				size_t consumed = 0;
				chosen = std::stoi(input, &consumed);
				if (consumed != input.size()) chosen = 0;
			}catch (...) {}
			if (chosen<1 || chosen>PRESET_SLOTS) {
				osdialog_message(OSDIALOG_WARNING, OSDIALOG_OK, "Enter a slot number from 1 to 384.");
				return;
			}
			auto target = m->menuView.copyBank()[chosen-1];
			if (target.locked) {
				osdialog_message(OSDIALOG_WARNING, OSDIALOG_OK, "This preset is locked. Unlock it before saving.");
				return;
			}
			std::string name = target.name;
			std::string question = "Overwrite slot "+std::to_string(chosen)+" ("+name+") with the current sound?";
			if (!osdialog_message(OSDIALOG_WARNING, OSDIALOG_YES_NO, question.c_str())) return;
			submit(m, {Edit::Save, chosen-1});
		}));
		sub->addChild(createMenuItem("Rename...", "", [=]() {
			char* text = osdialog_prompt(OSDIALOG_INFO, "Preset name (1-8 ASCII characters)", title.c_str());
			if (!text) return;
			std::string n(text);
			free(text);
			if (n.empty() || n.size()>8 || n.find_first_not_of(" ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_+-./") != std::string::npos) {
				osdialog_message(OSDIALOG_WARNING, OSDIALOG_OK, "Use 1-8 letters, digits, spaces or _+-./");
				return;
			}
			Edit e(Edit::Rename, id);
			std::snprintf(e.name, sizeof(e.name), "%s", n.c_str());
			submit(m, std::move(e));
		}));
		sub->addChild(createSubmenuItem("Set category", CATEGORIES[copy[id].category], [=](Menu* child) {
			for (int c = 0; c<8; c++) child->addChild(createMenuItem(CATEGORIES[c], copy[id].category == c ? "Selected":"", [=]() {
				submit(m, {Edit::Category, id, c});
			}));
		}));
		sub->addChild(createMenuItem(copy[id].locked ? "Unlock selected preset":"Lock selected preset", "", [=]() {
			submit(m, {Edit::LockPreset, id});
		}));
		sub->addChild(createMenuItem(copy[id].favorite ? "Remove favorite":"Add favorite", "", [=]() {
			submit(m, {Edit::Favorite, id});
		}));
		sub->addChild(new MenuSeparator);
		sub->addChild(createMenuItem("Import bank...", "", [=]() {
			files(m, 2);
		}));
		sub->addChild(createMenuItem("Export bank...", "", [=]() {
			files(m, 3);
		}));
		sub->addChild(new MenuSeparator);
		sub->addChild(createMenuItem("Reset presets to factory...", "", [=]() {
			if (osdialog_message(OSDIALOG_WARNING, OSDIALOG_YES_NO, "Reset all unlocked slots? Personal presets and edits in unlocked slots will be lost. Locked slots are preserved.")) submit(m, {Edit::Factory});
		}));
	}
	static void soundTools(Menu* menu, M* m) {
		menu->addChild(createSubmenuItem("Smart randomize", "", [=](Menu* sub) {
			randomMenu(sub, m);
		}));
		const auto status = m->menuView.get();
		bool canUndo = status.undoValid, canRedo = status.redoValid;
		int ab = status.abActive;
		menu->addChild(createMenuItem("Undo last quick sound change", "", [=]() {
			submit(m, {Edit::Undo});
		}, !canUndo));
		menu->addChild(createMenuItem("Redo quick sound change", "", [=]() {
			submit(m, {Edit::Redo});
		}, !canRedo));
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuItem(std::string("Compare A/B - switch to ")+(ab ? "A":"B"), status.comparing ? (ab ? "Current: B":"Current: A"):"Start", [=]() {
			submit(m, {Edit::Compare});
		}));
		menu->addChild(createMenuItem("Start new A/B comparison", "", [=]() {
			submit(m, {Edit::StartCompare});
		}));
	}
	static void wavMenu(Menu* sub, M* m) {
		sub->addChild(createMenuLabel("Load into OSC 1 (shared custom slot)"));
		for (int n:{
			0, 256, 512, 1024, 2048, 4096
		}) sub->addChild(createMenuItem(n ? std::to_string(n)+" samples per frame...":"Single cycle...", "", [=]() {
			files(m, 0, n);
		}));
		sub->addChild(createMenuItem("Export OSC 1 as WAV...", "", [=]() {
			files(m, 1);
		}));
	}
	static void echoMenu(Menu* sub, M* m) {
		const auto state = m->menuView.get().set;
		sub->addChild(createSubmenuItem("Mode", ECHO_MODE_NAMES[state.echoMode], [=](Menu* child) {
			for (int i = 0; i < ECHO_MODES; ++i)
				child->addChild(createCheckMenuItem(ECHO_MODE_NAMES[i], "", [=]() {
					return m->menuView.get().set.echoMode == i;
				}, [=]() { submit(m, {Edit::EchoModeChoice, i}); }));
		}));
		if (state.echoMode < FX_ROOM) {
		sub->addChild(createSubmenuItem("Time source", ECHO_TIMING_NAMES[state.echoTiming], [=](Menu* child) {
			for (int i = 0; i < ECHO_TIMINGS; ++i)
				child->addChild(createCheckMenuItem(ECHO_TIMING_NAMES[i], "", [=]() {
					return m->menuView.get().set.echoTiming == i;
				}, [=]() { submit(m, {Edit::EchoTimingChoice, i}); }));
			child->addChild(createMenuLabel("Clock: first SYNC/TRIG channel"));
			child->addChild(createMenuLabel("No valid clock: OSC 2 period"));
		}));
		sub->addChild(createSubmenuItem("Feedback (Clean / Ambient)", std::to_string(state.echoFeedback) + "%", [=](Menu* child) {
			for (int i : {0, 25, 50, 65, 75, 85, 95})
				child->addChild(createCheckMenuItem(std::to_string(i) + "%", "", [=]() {
					return m->menuView.get().set.echoFeedback == i;
				}, [=]() { submit(m, {Edit::EchoFeedbackChoice, i}); }));
		}));
		}
		auto amountMenu = [=](const char* label, int value, Edit::Kind kind, int Settings::*field, bool ms) {
			sub->addChild(createSubmenuItem(label, std::to_string(value) + (ms ? " ms" : ""), [=](Menu* child) {
				for (int i : (ms ? std::vector<int>{0, 10, 20, 40, 80, 120, 200} : std::vector<int>{0, 25, 50, 75, 99}))
					child->addChild(createCheckMenuItem(std::to_string(i) + (ms ? " ms" : ""), "", [=]() {
						return m->menuView.get().set.*field == i;
					}, [=]() { submit(m, {kind, i}); }));
			}));
		};
		amountMenu("Mix", state.echo, Edit::FxMixChoice, &Settings::echo, false);
		if (state.echoMode >= FX_ROOM) {
			amountMenu("Size", state.reverbSize, Edit::ReverbSizeChoice, &Settings::reverbSize, false);
			amountMenu("Decay", state.reverbDecay, Edit::ReverbDecayChoice, &Settings::reverbDecay, false);
			amountMenu("Damping", state.reverbDamping, Edit::ReverbDampingChoice, &Settings::reverbDamping, false);
			amountMenu("Pre-delay", state.reverbPredelay, Edit::ReverbPredelayChoice, &Settings::reverbPredelay, true);
		}
		sub->addChild(new MenuSeparator);
		sub->addChild(createMenuLabel("FX + encoder: wet amount"));
		sub->addChild(createMenuLabel("Classic: original behavior (99 = freeze)"));
	}
	static void qualityMenu(Menu* sub, M* m) {
		const char* modes[] = {"Eco (2x, linear)", "Normal (4x, cubic)", "Ultra (8x, cubic)"};
		for (int i = 0; i<3; i++) sub->addChild(createCheckMenuItem(modes[i], "", [=]() {
			return m->quality.load() == i;
		}, [=]() {
			m->quality = i;
		}));
	}
	static void allPresets(Menu* sub, M* m) {
		sub->addChild(createSubmenuItem("1 - Browse / Search", "", [=](Menu* child) {
			child->addChild(createSubmenuItem("All presets", "384", [=](Menu* menu) {
				presetBrowser(menu, m);
			}));
			child->addChild(createSubmenuItem("Factory presets", "256", [=](Menu* menu) {
				presetBrowser(menu, m, -1, false, 1);
			}));
			child->addChild(createSubmenuItem("FX factory sounds", "12", [=](Menu* menu) {
				for (int i = 0; i < 12; ++i)
					menu->addChild(createMenuItem(fxFactorySound(i).name, "", [=]() { submit(m, {Edit::FxFactorySound, i}); }));
			}));
			child->addChild(createSubmenuItem("User presets", "128", [=](Menu* menu) {
				presetBrowser(menu, m, -1, false, 2);
			}));
		}));
		sub->addChild(createSubmenuItem("2 - Categories", "", [=](Menu* child) {
			categoriesMenu(child, m);
		}));
		int fav = 0;
		for (const auto& p:m->menuView.copyBank()) if (p.favorite) fav++;
		sub->addChild(createSubmenuItem("3 - Favorites", std::to_string(fav), [=](Menu* child) {
			presetBrowser(child, m, -1, true);
		}));
		sub->addChild(createSubmenuItem("4 - Recent presets", "", [=](Menu* child) {
			auto bank = m->menuView.copyBank();
			auto state = m->menuView.get();
			bool any = false;
			for (int i:state.recent) if (i >= 0 && i<PRESET_SLOTS) {
				any = true;
				child->addChild(createMenuItem(string::f("%03d  %s", i+1, bank[i].name), i == state.loadedSlot ? "Loaded":"", [=]() {
					submit(m, {Edit::Load, i});
				}));
			}
			if (!any) child->addChild(createMenuLabel("No presets loaded yet"));
		}));
		sub->addChild(createSubmenuItem("5 - Preview presets", "", [=](Menu* child) {
			if (m->menuView.get().previewing) {
				child->addChild(createMenuItem("Keep previewed sound", "", [=]() {
					submit(m, {Edit::AcceptPreview});
				}));
				child->addChild(createMenuItem("Cancel preview - restore sound", "", [=]() {
					submit(m, {Edit::CancelPreview});
				}));
				child->addChild(new MenuSeparator);
			}
			presetBrowser(child, m, -1, false, 0, true);
		}));
		sub->addChild(createSubmenuItem("6 - Random preset", "", [=](Menu* child) {
			randomPresetsMenu(child, m);
		}));
		sub->addChild(new MenuSeparator);
		sub->addChild(createSubmenuItem("7 - Manage presets", "", [=](Menu* child) {
			managePresets(child, m);
		}));
		sub->addChild(createMenuItem("8 - Initialize sound (INIT)", "", [=]() {
			submit(m, {Edit::Initialize});
		}));
	}
	// Both the LCD and the Rack context menu use this same compact hierarchy.
	static void quick(Menu* menu, M* m) {
		menu->addChild(createMenuLabel(pluginInstance ? "Gemina " + pluginInstance->version : "Gemina"));
		for (int o = 0; o<2; o++) menu->addChild(createSubmenuItem(o ? "2 - OSC 2 Wavetable":"1 - OSC 1 Wavetable", "", [=](Menu* sub) {
			banksMenu(sub, m, o);
		}));
		menu->addChild(createSubmenuItem("3 - JOIN mode", "", [=](Menu* sub) {
			joinMenu(sub, m);
		}));
		menu->addChild(createSubmenuItem("4 - Chord type", "", [=](Menu* sub) {
			chordsMenu(sub, m);
		}));
		menu->addChild(createSubmenuItem("5 - MACRO destinations", "", [=](Menu* sub) {
			macroMenu(sub, m);
		}));
		menu->addChild(new MenuSeparator);
		menu->addChild(createSubmenuItem("6 - Presets", "", [=](Menu* sub) {
			allPresets(sub, m);
		}));
		menu->addChild(createSubmenuItem("7 - Sound tools", "", [=](Menu* sub) {
			soundTools(sub, m);
		}));
		menu->addChild(new MenuSeparator);
		menu->addChild(createSubmenuItem("8 - Panel Theme", THEME_NAMES[clampTheme(m->panelTheme.load())], [=](Menu* sub) {
			appearance(sub, m);
		}));
		menu->addChild(createSubmenuItem("9 - Display", "", [=](Menu* sub) {
			interfaceMenu(sub, m);
		}));
		const char* qualityNames[] = {"Eco", "Normal", "Ultra"};
		menu->addChild(createSubmenuItem("10 - Audio quality", qualityNames[clamp(m->quality.load(), 0, 2)], [=](Menu* sub) {
			qualityMenu(sub, m);
		}));
		menu->addChild(createSubmenuItem("11 - WAV import / export", "", [=](Menu* sub) {
			wavMenu(sub, m);
		}));
		menu->addChild(new MenuSeparator);
		menu->addChild(createSubmenuItem("12 - FX", ECHO_MODE_NAMES[m->menuView.get().set.echoMode], [=](Menu* sub) {
			echoMenu(sub, m);
		}));
		menu->addChild(createMenuItem("13 - Quick guide...", "", []() {
			osdialog_message(OSDIALOG_INFO, OSDIALOG_OK, "Click the LCD to open the numbered main menu. 1-5 select waveforms, JOIN, chords and MACRO routes. 6 browses, previews, randomly selects, initializes and manages presets. Preview: LOAD keeps the sound; press the encoder to cancel. Recent presets lists the last eight manual loads. An asterisk marks unsaved sound edits. 7 contains randomize, Undo/Redo and A/B. 8 changes the theme; 9 changes the display. 12 selects FX modes, delay and reverb settings. Turn/drag the encoder to edit the selected setting. Press the encoder for preset Save, Step, Morph and Load. Set MACRO routes from menu 5. A/B compares sounds, not cables or stored preset banks.");
		}));
	}
