// Base de las tres pantallas: texto, colores, campos que se arrastran y deshacer.
#pragma once
#include "Module.hpp"

namespace plexa {

static const char* const THEME_NAMES[] = {"Pure", "Mono", "Grid"};
static const unsigned THEME_LCD_RGB[] = {0xe9f0fa, 0xffe1aa, 0x62e6d5};
static const int GRIDS[] = {1, 2, 3, 4, 6, 8, 12, 16, 24, 32};
inline NVGcolor rgb(unsigned c) { return nvgRGB((c >> 16) & 255, (c >> 8) & 255, c & 255); }

struct PatternSnapshot {
	uint8_t level[SLOTS][MAX_STEPS];
	uint32_t flipped[SLOTS];
	bool locked[SLOTS];
	void take(Plexa* m) {
		for (int i = 0; i < SLOTS; i++) {
			for (int k = 0; k < MAX_STEPS; k++) level[i][k] = m->engine.pattern.level[i][k];
			flipped[i] = m->engine.pattern.flipped[i];
			locked[i] = m->engine.pattern.locked[i];
		}
	}
	void apply(Plexa* m) const {
		for (int i = 0; i < SLOTS; i++) {
			for (int k = 0; k < MAX_STEPS; k++) m->engine.pattern.level[i][k] = level[i][k];
			m->engine.pattern.flipped[i] = flipped[i];
			m->engine.pattern.locked[i] = locked[i];
		}
	}
	bool operator==(const PatternSnapshot& o) const {
		for (int i = 0; i < SLOTS; i++) {
			if (flipped[i] != o.flipped[i] || locked[i] != o.locked[i]) return false;
			for (int k = 0; k < MAX_STEPS; k++) if (level[i][k] != o.level[i][k]) return false;
		}
		return true;
	}
};
// A single history action restores parameters and the associated curve banks
// together, rather than replaying individual parameter changes in the wrong order.
struct EditSnapshot {
	std::array<float, Plexa::PARAMS_LEN> params;
	PatternSnapshot pattern;
	std::array<CurveBank, SLOTS> banks;
	std::array<int, SLOTS> grid;
	int selected = 0;
	void take(Plexa* m) {
		m->sendPending();
		for (int i = 0; i < Plexa::PARAMS_LEN; i++) params[i] = m->params[i].getValue();
		pattern.take(m);
		for (int i = 0; i < SLOTS; i++) {
			banks[i] = m->banks[i];
			grid[i] = m->grid[i];
		}
		selected = m->selected;
	}
	bool operator==(const EditSnapshot& o) const {
		return params == o.params && pattern == o.pattern && banks == o.banks && grid == o.grid;
	}
	void apply(Plexa* m, const EditSnapshot& other, bool reorder) const {
		m->sendPending();
		for (int i = 0; i < Plexa::PARAMS_LEN; i++)
			if (params[i] != other.params[i]) m->params[i].setValue(params[i]);
		for (int i = 0; i < SLOTS; i++) {
			bool changed = !(banks[i] == other.banks[i])
				|| params[Plexa::FX_PARAM+i] != other.params[Plexa::FX_PARAM+i]
				|| params[Plexa::TARGET_PARAM+i] != other.params[Plexa::TARGET_PARAM+i];
			if (changed) {
				m->banks[i] = banks[i];
				m->restoreCurves(i);
			}
			if (grid[i] != other.grid[i]) m->grid[i] = grid[i];
			for (int k = 0; k < MAX_STEPS; k++)
				if (pattern.level[i][k] != other.pattern.level[i][k]) m->engine.pattern.level[i][k] = pattern.level[i][k];
			if (pattern.flipped[i] != other.pattern.flipped[i]) m->engine.pattern.flipped[i] = pattern.flipped[i];
			if (pattern.locked[i] != other.pattern.locked[i]) m->engine.pattern.locked[i] = pattern.locked[i];
		}
		if (reorder) {
			m->selected = selected;
			m->reorderRevision.fetch_add(1, std::memory_order_release);
		}
	}
};
struct PlexaEdit : history::ModuleAction {
	EditSnapshot before, after;
	bool reorder = false;
	void apply(const EditSnapshot& s, const EditSnapshot& other) {
		auto* m = dynamic_cast<Plexa*>(APP->engine->getModule(moduleId));
		if (m) s.apply(m, other, reorder);
	}
	void undo() override { apply(before, after); }
	void redo() override { apply(after, before); }
};

struct Display : widget::OpaqueWidget {
	Plexa* module = nullptr;
	// Campos: un clic actúa; pulsar y arrastrar arriba o abajo cambia el valor.
	int field = 0, hoverField = 0;
	bool fieldMoved = false;
	float fieldTravel = 0; // píxeles de arrastre aún sin convertir en pasos
	Vec press, cursor;     // ratón, en píxeles del widget
	EditSnapshot before;
	std::string notice;
	double noticeUntil = 0;

	virtual int fieldAt(Vec pos) const = 0; // 0 = ninguno
	virtual void clickField(int f) = 0;
	virtual void dragField(int f, float up) = 0;

	int selected() const { return module ? module->selected : 3; }
	float value(int param) const { return module->params[param].getValue(); }
	void set(int param, float v) {
		if (param >= Plexa::TARGET_PARAM && param < Plexa::TARGET_PARAM + SLOTS) {
			module->selectTarget(param - Plexa::TARGET_PARAM, int(std::round(v)));
			return;
		}
		auto* q = module->paramQuantities[param];
		q->setImmediateValue(clamp(v, q->getMinValue(), q->getMaxValue()));
	}
	void say(const std::string& t) {
		notice = t;
		noticeUntil = system::getTime() + 1.6;
	}
	bool noticing() const { return system::getTime() < noticeUntil; }

	// ---- deshacer: se envuelve cualquier cambio entre begin() y end()
	void begin() { before.take(module); }
	void end(const std::string& name, bool reorder = false) {
		auto* h = new PlexaEdit;
		h->name = name;
		h->moduleId = module->id;
		h->before = before;
		h->after.take(module);
		h->reorder = reorder;
		if (h->before == h->after && !reorder) delete h;
		else APP->history->push(h);
	}
	void edit(const std::string& name, std::function<void()> f) {
		begin();
		f();
		end(name);
	}

	// ---- arrastre de campos
	bool pressField(Vec pos) {
		field = fieldAt(pos);
		fieldMoved = false;
		fieldTravel = 0;
		if (field) begin();
		return field;
	}
	void moveField(const DragMoveEvent& e) {
		fieldTravel -= e.mouseDelta.y;
		// Un pequeño temblor del ratón sigue siendo un clic.
		if (!fieldMoved && std::fabs(fieldTravel) < 4) return;
		fieldMoved = true;
		dragField(field, fieldTravel);
	}
	void releaseField() {
		int f = field;
		field = 0;
		if (!fieldMoved) clickField(f);
		else end("change Plexa setting");
	}
	// Convierte el arrastre en pasos enteros.
	int wholeSteps(float pixels) {
		int n = int(fieldTravel / pixels);
		fieldTravel -= n * pixels;
		return n;
	}
	void dragChoice(int param, float pixels = 12) {
		int n = wholeSteps(pixels);
		if (n) set(param, std::round(value(param)) + n);
	}
	void dragAmount(int param, float range = 1) {
		bool fine = (APP->window->getMods() & RACK_MOD_MASK) == RACK_MOD_CTRL;
		set(param, value(param) + fieldTravel * range * (fine ? .0005f : .005f));
		fieldTravel = 0;
	}
	// Mandos continuos que en realidad eligen de una lista.
	void dragList(int param, int count, float pixels = 12) {
		int n = wholeSteps(pixels);
		if (n) set(param, float(clamp(choice(value(param), count) + n, 0, count - 1)) / (count - 1));
	}
	void cycle(int param, int count) {
		edit("change Plexa setting", [=]() { set(param, (int(value(param) + .5f) + 1) % count); });
	}

	void onHover(const HoverEvent& e) override {
		OpaqueWidget::onHover(e);
		if (module && !field) hoverField = fieldAt(e.pos);
	}
	void onLeave(const LeaveEvent& e) override { hoverField = 0; }
	void onDragMove(const DragMoveEvent& e) override {
		if (module && field && e.button == GLFW_MOUSE_BUTTON_LEFT) moveField(e);
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (module && field && e.button == GLFW_MOUSE_BUTTON_LEFT) releaseField();
	}

	// ---- menús
	void choiceItems(Menu* menu, int param, std::vector<std::string> names) {
		for (int i = 0; i < (int) names.size(); i++) menu->addChild(createCheckMenuItem(names[i], "",
			[=]() { return int(value(param) + .5f) == i; },
			[=]() { edit("change Plexa setting", [=]() { set(param, i); }); }));
	}
	void listItems(Menu* menu, int param, std::vector<std::string> names) {
		int n = names.size();
		for (int i = 0; i < n; i++) menu->addChild(createCheckMenuItem(names[i], "",
			[=]() { return choice(value(param), n) == i; },
			[=]() { edit("change Plexa setting", [=]() { set(param, float(i) / (n - 1)); }); }));
	}
	std::vector<std::string> targetNames(int slot, bool cv) {
		std::vector<std::string> names;
		for (auto* l : FX[module->fxOf(slot)].label) names.push_back(l);
		names.push_back("MIX");
		if (cv) names.push_back("CURVE DEPTH");
		return names;
	}
	void rateItems(Menu* menu, int slot) {
		int param = Plexa::RATE_PARAM + slot;
		if (int(value(Plexa::MODE_PARAM + slot)) == FREE) {
			for (float hz : {.05f, .1f, .25f, .5f, 1.f, 2.f, 4.f, 8.f, 16.f, 32.f}) menu->addChild(createMenuItem(string::f("%g Hz", hz), "",
				[=]() { edit("change Plexa setting", [=]() { set(param, (std::log2(hz) + 7) / 13); }); }));
			return;
		}
		std::vector<std::string> names;
		for (auto& d : DIVISIONS) names.push_back(d.name);
		listItems(menu, param, names);
	}
	void fxItems(Menu* menu, int slot) {
		for (int f = 0; f < FX_COUNT; f++) menu->addChild(createCheckMenuItem(FX[f].name, f == EXT ? "SEND / RTN" : "",
			[=]() { return module->fxOf(slot) == f; },
			[=]() { edit("change Plexa effect", [=]() { module->loadFx(slot, f); }); }));
	}
	void slotMenu(Menu* menu, int slot) {
		menu->addChild(createMenuLabel(string::f("Slot %d: %s", slot + 1, FX[module->fxOf(slot)].name)));
		menu->addChild(createCheckMenuItem("Active", "Click the number", [=]() { return value(Plexa::ON_PARAM + slot) > .5f; },
			[=]() { edit("switch Plexa slot", [=]() { set(Plexa::ON_PARAM + slot, value(Plexa::ON_PARAM + slot) < .5f); }); }));
		menu->addChild(createSubmenuItem("Effect", FX[module->fxOf(slot)].name, [=](Menu* sub) { fxItems(sub, slot); }));
		menu->addChild(createSubmenuItem("Path", "", [=](Menu* sub) { choiceItems(sub, Plexa::PATH_PARAM + slot, {"A", "B", "A+B"}); }));
		menu->addChild(createSubmenuItem("CV input controls", targetNames(slot, true)[int(value(Plexa::CV_TARGET_PARAM + slot))],
			[=](Menu* sub) { choiceItems(sub, Plexa::CV_TARGET_PARAM + slot, targetNames(slot, true)); }));
		menu->addChild(createSubmenuItem("Curve controls", targetNames(slot, false)[int(value(Plexa::TARGET_PARAM + slot))],
			[=](Menu* sub) { choiceItems(sub, Plexa::TARGET_PARAM + slot, targetNames(slot, false)); }));
		menu->addChild(createSubmenuItem("Curve mode", "", [=](Menu* sub) {
			choiceItems(sub, Plexa::MODE_PARAM + slot, {"SYNC: follows the clock", "TRIG: restarts when the slot opens", "ONE: plays once when the slot opens", "FREE: in Hz"});
		}));
		menu->addChild(createSubmenuItem("Curve rate", module->rateText(slot), [=](Menu* sub) { rateItems(sub, slot); }));
		int fx = module->fxOf(slot);
		if (fx == DELAY || fx == STUTTER) menu->addChild(createSubmenuItem("Time in", "", [=](Menu* sub) {
			choiceItems(sub, Plexa::FREE_TIME_PARAM + slot, {"Clock divisions", "Milliseconds"});
		}));
		menu->addChild(createMenuItem("Reset effect settings", "", [=]() {
			edit("reset Plexa effect", [=]() { for (int k = 0; k < 3; k++) set(Plexa::P1_PARAM + 6 * k + slot, FX[module->fxOf(slot)].preset[k]); });
		}));
	}

	// ---- dibujo
	NVGcolor accent() const { return rgb(THEME_LCD_RGB[module ? module->theme : library().defaultTheme]); }
	NVGcolor tone(float a) const { return nvgTransRGBAf(accent(), a); }
	// Escribe a la altura y; si no cabe en `room`, reduce la letra.
	void text(NVGcontext* vg, float x, float y, const std::string& t, int align, NVGcolor c, float room = 1e3f, float size = 8.8f) {
		nvgFontFaceId(vg, APP->window->uiFont->handle);
		nvgTextLetterSpacing(vg, 0);
		nvgTextAlign(vg, align | NVG_ALIGN_MIDDLE);
		nvgFontSize(vg, size);
		float w = nvgTextBounds(vg, 0, 0, t.c_str(), nullptr, nullptr);
		if (w > room) nvgFontSize(vg, size * room / w);
		nvgFillColor(vg, c);
		nvgText(vg, x, y, t.c_str(), nullptr);
	}
	void dot(NVGcontext* vg, Vec at, float r, NVGcolor c) {
		nvgBeginPath(vg);
		nvgCircle(vg, at.x, at.y, r);
		nvgFillColor(vg, c);
		nvgFill(vg);
	}
	void box_(NVGcontext* vg, float x, float y, float w, float h, float r, NVGcolor c) {
		nvgBeginPath(vg);
		nvgRoundedRect(vg, x, y, w, h, r);
		nvgFillColor(vg, c);
		nvgFill(vg);
	}
	void frame(NVGcontext* vg, float x, float y, float w, float h, float r, NVGcolor c, float width) {
		nvgBeginPath(vg);
		nvgRoundedRect(vg, x, y, w, h, r);
		nvgStrokeColor(vg, c);
		nvgStrokeWidth(vg, width);
		nvgStroke(vg);
	}
	void background(NVGcontext* vg) {
		float w = box.size.x, h = box.size.y;
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0, 0, w, h, 2);
		nvgFillPaint(vg, nvgRadialGradient(vg, w / 2, h / 2, h * .2f, w * .65f, nvgLerpRGBA(nvgRGB(5, 5, 5), accent(), .036f), nvgRGB(5, 5, 5)));
		nvgFill(vg);
	}
	// paint() dibuja lo que casi nunca cambia y se guarda como imagen; motion(), lo que se mueve en cada fotograma.
	virtual void paint(NVGcontext* vg) = 0;
	virtual void motion(NVGcontext* vg) {}
	// Lo que hay a la vista, resumido en un número: si no cambia, vale la imagen guardada.
	uint64_t seenState = 0;
	uint64_t mark = 0;
	void note(uint64_t v) { mark = (mark ^ v) * 0x100000001b3ull + (mark >> 29); }
	void note(float v) {
		uint32_t bits;
		std::memcpy(&bits, &v, 4);
		note((uint64_t) bits);
	}
	void note(int v) { note((uint64_t) (uint32_t) v); }
	void note(const std::string& s) { for (char c : s) note((int) c); }
	virtual void noteState() = 0;
	uint64_t state() {
		mark = 0xcbf29ce484222325ull;
		note(module ? module->theme : library().defaultTheme);
		note(field);
		note(hoverField);
		note(selected());
		note(int(noticing()));
		if (noticing()) note(notice);
		if (module) for (int i = 0; i < Plexa::PARAMS_LEN; i++) if (i / 6 != Plexa::DEPTH_PARAM / 6 && i / 6 != Plexa::MIX_PARAM / 6) note(value(i));
		noteState();
		return mark;
	}

	struct Still : widget::Widget {
		Display* display;
		void draw(const DrawArgs& args) override { display->paint(args.vg); }
	};
	widget::FramebufferWidget* still = new widget::FramebufferWidget;
	Display() {
		auto* s = new Still;
		s->display = this;
		still->addChild(s);
		addChild(still);
	}
	void setSize(Vec size) {
		box.size = still->box.size = still->children.front()->box.size = size;
	}
	void draw(const DrawArgs& args) override {} // todo va en la capa iluminada
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer != 1) return;
		uint64_t now = state();
		if (now != seenState) {
			seenState = now;
			still->setDirty();
		}
		still->draw(args);
		nvgSave(args.vg);
		nvgScissor(args.vg, RECT_ARGS(args.clipBox));
		motion(args.vg);
		nvgRestore(args.vg);
	}
};

} // namespace plexa
