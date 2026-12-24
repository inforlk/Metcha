	NVGcolor accent() const {
		return themeLcdColor(module ? module->panelTheme.load():0);
	}
	NVGcolor secondary() const {
		return nvgLerpRGBA(accent(), nvgRGB(255, 255, 255), .40f);
	}
	NVGcolor muted() const {
		return nvgLerpRGBA(secondary(), nvgRGB(5, 5, 5), .25f);
	}
	NVGcolor dimAccent() const {
		auto c = accent();
		c.a = .18f;
		return c;
	}
	void text(NVGcontext* vg, float x, float y, float size, NVGcolor color, const std::string& t, int align = NVG_ALIGN_LEFT, float maxWidth = 0) {
		nvgFontFaceId(vg, APP->window->uiFont->handle);
		nvgFontSize(vg, size*1.10f);
		nvgTextAlign(vg, align|NVG_ALIGN_MIDDLE);
		float width = nvgTextBounds(vg, 0, 0, t.c_str(), nullptr, nullptr);
		float available = maxWidth>0 ? maxWidth:box.size.x-12;
		if (width>available) nvgFontSize(vg, size*1.10f*available/width);
		nvgFillColor(vg, color);
		nvgText(vg, x, y, t.c_str(), nullptr);
	}
	void waveform(NVGcontext* vg, int osc, float top, float bottom) {
		int bank = snapshot.set.bank[osc];
		float shape = clamp(module->params[osc ? MetchaGemina::SHAPE2_PARAM:MetchaGemina::SHAPE1_PARAM].getValue(), 0.f, 1.f)*7;
		int i = int(shape), j = std::min(i+1, 7);
		float frac = shape-i;
		float x[96] = {};
		const float* a = nullptr;
		const float* b = nullptr;
		auto interpolate = [&]() {
			for (int n = 0; n<96; n++) {
				int k = n*512/96;
				x[n] = clamp(a[k]+(b[k]-a[k])*frac, -1.25f, 1.25f);
			}
		};
		if (bank == NB) {
			MetchaGemina::MenuView::Read hold(module->menuView);
			if (!module->menuView.status.custom) return;
			a = module->menuView.wave.data()+512*i;
			b = module->menuView.wave.data()+512*j;
			interpolate();
		} else {
			a = tables().get(clamp(bank, 0, NB-1), i, 0);
			b = tables().get(clamp(bank, 0, NB-1), j, 0);
			interpolate();
		}
		nvgBeginPath(vg);
		nvgMoveTo(vg, 6, (top+bottom)/2);
		nvgLineTo(vg, box.size.x-6, (top+bottom)/2);
		nvgStrokeColor(vg, dimAccent());
		nvgStrokeWidth(vg, .6f);
		nvgStroke(vg);
		nvgBeginPath(vg);
		for (int n = 0; n<96; n++) {
			float xx = 6+(box.size.x-12)*n/95, yy = (top+bottom)/2-x[n]*(bottom-top)/2.5f;
			if (n) nvgLineTo(vg, xx, yy); else nvgMoveTo(vg, xx, yy);
		}
		nvgStrokeColor(vg, accent());
		nvgStrokeWidth(vg, 1.2f);
		nvgStroke(vg);
	}
	void header(NVGcontext* vg, const std::string& label, const std::string& right = "MENU") {
		std::string status = right;
		if (right == "MENU") {
			if (snapshot.comparing) status = std::string(snapshot.abActive ? "B":"A")+(snapshot.presetEdited ? "*":"")+" / MENU";
			else if (snapshot.presetEdited) status = "* / MENU";
		}
		float width = box.size.x-12;
		text(vg, 6, 8, 9, secondary(), label, NVG_ALIGN_LEFT, width*.62f);
		text(vg, box.size.x-6, 8, 8, muted(), status, NVG_ALIGN_RIGHT, width*.35f);
	}
	void valueBar(NVGcontext* vg, float value, float lo, float hi, float y) {
		float x = 8, w = box.size.x-16;
		const int count = 32;
		float pos = clamp((value-lo)/(hi-lo), 0.f, 1.f);
		float zero = lo<0?-lo/(hi-lo):0.f;
		for (int i = 0; i<count; i++) {
			float center = (i+.5f)/count;
			bool on = center >= std::min(pos, zero) && center <= std::max(pos, zero);
			nvgBeginPath(vg);
			nvgRect(vg, x+i*w/count, y, w/count-1, 4);
			nvgFillColor(vg, on ? accent():dimAccent());
			nvgFill(vg);
		}
		if (lo<0) {
			nvgBeginPath(vg);
			nvgMoveTo(vg, x+w*zero, y-1);
			nvgLineTo(vg, x+w*zero, y+5);
			nvgStrokeWidth(vg, .8f);
			nvgStrokeColor(vg, secondary());
			nvgStroke(vg);
		}
	}
	void drawCompare(NVGcontext* vg) {
		header(vg, "COMPARE A/B", "MENU");
		float width = (box.size.x-18)*.5f, y = 16, h = box.size.y-y-5;
		for (int i = 0; i<2; i++) {
			float x = 6+i*(width+6);
			bool active = snapshot.abActive == i;
			nvgBeginPath(vg);
			nvgRoundedRect(vg, x, y, width, h, 2);
			nvgFillColor(vg, active ? accent():dimAccent());
			nvgFill(vg);
			auto fg = active ? nvgRGB(8, 10, 12):accent();
			text(vg, x+5, y+h*.28f, 9, fg, std::string(i ? "B":"A")+(active ? "  ACTIVE":""), NVG_ALIGN_LEFT, width-10);
			std::string name = snapshot.abName[i];
			if (snapshot.abEdited[i]) name += " *";
			text(vg, x+5, y+h*.72f, 13, fg, name, NVG_ALIGN_LEFT, width-10);
		}
	}
	bool drawContext(NVGcontext* vg) {
		using M = MetchaGemina;
		int id = module->contextParam.load();
		const char* name = nullptr;
		switch (id) {
		case M::PITCH_PARAM: name = "PITCH"; break;
		case M::FINE_PARAM: name = "FINE"; break;
		case M::FM2_TO_1_PARAM: name = "FM 2 > 1"; break;
		case M::RATIO_PARAM: name = "OSC 2 RATIO"; break;
		case M::SHAPE1_PARAM: name = "OSC 1 SHAPE"; break;
		case M::SHAPE2_PARAM: name = "OSC 2 SHAPE"; break;
		case M::FOLD_PARAM: name = "FOLD"; break;
		case M::MACRO_PARAM: name = "MACRO"; break;
		case M::RATIO_ATT_PARAM: name = "RATIO CV"; break;
		case M::FM2_TO_1_ATT_PARAM: name = "FM 2 > 1 CV"; break;
		case M::FM_ATT_PARAM: name = "FM 1 CV"; break;
		case M::FOLD_CV_ATT_PARAM: name = "FOLD CV"; break;
		case M::AUX_ATT_PARAM: name = "AUX CV"; break;
		case M::SHAPE1_ATT_PARAM: name = "SHAPE 1 CV"; break;
		case M::SHAPE2_ATT_PARAM: name = "SHAPE 2 CV"; break;
		case M::MACRO_ATT_PARAM: name = "MACRO CV"; break;
		default: return false;
		}
		float v = module->params[id].getValue();
		char value[40];
		if (id == M::PITCH_PARAM) std::snprintf(value, sizeof(value), "%+.2f oct", v);
		else if (id == M::FINE_PARAM) std::snprintf(value, sizeof(value), "%+.2f st", v);
		else if (id == M::RATIO_PARAM) std::snprintf(value, sizeof(value), "%.3g : 1", snapshot.set.quant ? QRATIO[clamp(int(std::lround(v*15)), 0, 15)]:std::exp2((v-.5f)*6.f));
		else std::snprintf(value, sizeof(value), "%d%%", int(std::lround(v*100)));
		header(vg, name, value);
		if (id == M::SHAPE1_PARAM || id == M::SHAPE2_PARAM) {
			waveform(vg, id == M::SHAPE2_PARAM, 16, box.size.y-4);
			return true;
		}
		if (id == M::MACRO_PARAM) {
			const auto& s = snapshot.set;
			std::string targets;
			const bool flags[] = {s.comboB, s.tiltB, s.driveB, s.echoB, s.detuneB, s.decayB};
			const char* labels[] = {"JOIN", "TILT", "DRIVE", "ECHO", "DETUNE", "DECAY"};
			for (int i = 0; i<6; i++) if (flags[i]) {
				if (!targets.empty()) targets += " ";
				targets += labels[i];
			}
			size_t split = targets.size()>26 ? targets.rfind(' ', 26):std::string::npos;
			std::string line1 = split == std::string::npos ? targets:targets.substr(0, split);
			text(vg, 6, box.size.y*.40f, 11, accent(), snapshot.morph ? "Preset morph":targets.empty() ? "No routed targets":line1);
			if (!snapshot.morph && split != std::string::npos) text(vg, 6, box.size.y*.61f, 10, accent(), targets.substr(split+1));
			valueBar(vg, v, -1, 1, box.size.y*.84f);
			return true;
		}
		text(vg, box.size.x/2, box.size.y*.46f, 21, accent(), value, NVG_ALIGN_CENTER);
		float lo = id == M::PITCH_PARAM ? -4.f:id == M::FINE_PARAM ? -1.f:0.f;
		float hi = id == M::PITCH_PARAM ? 4.f:1.f;
		valueBar(vg, v, lo, hi, box.size.y*.82f);
		return true;
	}
	void drawPreview(NVGcontext* vg) {
		char title[24];
		std::snprintf(title, sizeof(title), "PREVIEW %03d", snapshot.slot+1);
		header(vg, title, "AUDITION");
		text(vg, 6, box.size.y*.46f, 18, accent(), snapshot.presetName);
		text(vg, 6, box.size.y*.82f, 10, secondary(), "LOAD: keep / Encoder: cancel");
	}
	void drawEasy(NVGcontext* vg) {
		if (snapshot.msgTime>0) {
			header(vg, "GEMINA");
			text(vg, box.size.x/2, box.size.y*.58f, 19, accent(), snapshot.msg, NVG_ALIGN_CENTER);
			return;
		}
		if (snapshot.presetMode) {
			char a[24];
			std::snprintf(a, sizeof(a), snapshot.slot == snapshot.loadedSlot ? "PRESET %03d":"SELECT %03d", snapshot.slot+1);
			header(vg, a);
			char l1[9] = {}, l2[9] = {};
			snapshot.lcd(l1, l2);
			text(vg, 6, box.size.y*.45f, 18, accent(), l1);
			text(vg, 6, box.size.y*.80f, 10, accent(), l2);
			return;}
		if (snapshot.focus == MetchaGemina::F_BANK1 || snapshot.focus == MetchaGemina::F_BANK2) {
			int o = snapshot.focus == MetchaGemina::F_BANK2;
			int b = snapshot.set.bank[o];
			header(vg, std::string(o ? "OSC 2 / ":"OSC 1 / ")+(b == NB ? "CUSTOM":tables().names[clamp(b, 0, NB-1)]));
			waveform(vg, o, 15, box.size.y-3);
			return;
		}
		if (snapshot.focus == MetchaGemina::F_COMBO) {
			header(vg, std::string("JOIN")+(snapshot.set.comboB ? " + MACRO":""));
			text(vg, 6, box.size.y*.47f, 19, accent(), JOIN_SHORT[clamp(snapshot.set.comboB ? snapshot.comboNow:snapshot.set.combo, 0, 15)]);
			std::string banks = std::string("1: ")+(snapshot.set.bank[0] == NB ? "Custom":tables().names[clamp(snapshot.set.bank[0], 0, NB-1)])+"   2: "+(snapshot.set.bank[1] == NB ? "Custom":tables().names[clamp(snapshot.set.bank[1], 0, NB-1)]);
			text(vg, 6, box.size.y*.82f, 10, secondary(), banks);
			return;
		}
		if (snapshot.focus == MetchaGemina::F_CHORDTYPE) {
			header(vg, "CHORD");
			text(vg, 6, box.size.y*.54f, 20, accent(), CHORD_BASE[snapshot.set.chordType].name);
			return;
		}
		char l1[9] = {}, l2[9] = {};
		snapshot.lcd(l1, l2);
		header(vg, snapshot.lcdCursor() == 0 ? "OSC / EDIT":"MOD / EDIT");
		text(vg, 6, box.size.y*.48f, 17, accent(), snapshot.lcdCursor() == 0 ? l1:l2);
		text(vg, 6, box.size.y*.82f, 10, secondary(), snapshot.lcdCursor() == 0 ? l2:l1);
	}
