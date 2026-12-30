// Pantalla CURVE: la curva de la ranura seleccionada, dibujable con el ratón.
#pragma once
#include "Display.hpp"

namespace plexa {

static Shape clipboard;
static bool clipboardFull = false;

struct CurveScreen : Display {
	static constexpr float LEFT = 6, TOP = 17, BOTTOM = 5, HEADER = 13;
	enum Field { NO_FIELD, NUMBER, RATE, MODE, TARGET, THIRD, SHAPE };
	enum Grab { NOTHING, POINT, HANDLE, PAINT };
	struct Hit { Grab kind; int i; };
	Hit grab{NOTHING, -1}, hover{NOTHING, -1};
	bool gesture = false;
	int slot = 0; // ranura en la que empezó el gesto
	int lastCell = 0;
	float lastY = 0;
	int shapeAt = -1;
	Shape preview = defaultShape(3);

	const Shape& shape() const { return module ? module->activeShape(selected()) : preview; }
	int grid() const { return module ? module->grid[selected()] : 8; }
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

	// ---- cambios
	void change(const std::string& name, std::function<bool(Shape&)> f) {
		Shape s = shape();
		if (!f(s)) {
			say("TOO MANY POINTS");
			return;
		}
		edit(name, [&]() { module->setShape(selected(), s); });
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
	void paintSteps() {
		int n = grid();
		float y = clamp(uy(cursor.y), 0.f, 1.f);
		if (snapping()) y = std::round(y * 8) / 8;
		int cell = clamp(int(std::floor(ux(cursor.x) * n)), 0, n - 1);
		Shape s = module->activeShape(slot);
		int dir = cell >= lastCell ? 1 : -1, count = std::abs(cell - lastCell);
		// Con un gesto rápido se rellenan también las casillas intermedias.
		for (int k = count ? 1 : 0; k <= count; k++) {
			int c = lastCell + dir * k;
			float v = count ? lastY + (y - lastY) * k / count : y;
			if (!s.paintStep(float(c) / n, float(c + 1) / n, v)) say("TOO MANY POINTS");
		}
		lastCell = cell;
		lastY = y;
		module->setShape(slot, s);
	}

	// ---- ratón
	void onHover(const HoverEvent& e) override {
		Display::onHover(e);
		if (module && grab.kind == NOTHING && !field) hover = hoverField ? Hit{NOTHING, -1} : find(e.pos);
	}
	void onLeave(const LeaveEvent& e) override {
		Display::onLeave(e);
		hover = {NOTHING, -1};
	}
	void onButton(const ButtonEvent& e) override {
		if (!module) return;
		if (e.action != GLFW_PRESS) {
			OpaqueWidget::onButton(e);
			return;
		}
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT) {
			e.consume(this);
			fieldMenu(createMenu(), fieldAt(e.pos), e.pos);
			return;
		}
		if (e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		e.consume(this);
		press = cursor = e.pos;
		grab = {NOTHING, -1};
		gesture = false;
		shapeAt = -1;
		if (pressField(e.pos)) return;
		begin();
		gesture = true;
		slot = selected();
		if ((e.mods & RACK_MOD_MASK) == GLFW_MOD_SHIFT) {
			grab = {PAINT, 0};
			lastCell = clamp(int(std::floor(ux(e.pos.x) * grid())), 0, grid() - 1);
			lastY = uy(e.pos.y);
			paintSteps();
			return;
		}
		take(find(e.pos));
	}
	// Coge un punto o un tramo sin que dé un salto hacia el ratón.
	void take(Hit h) {
		grab = hover = h;
		const Shape& s = shape();
		if (h.kind == POINT) cursor = Vec(px(s.p[h.i].x), py(s.p[h.i].y));
		if (h.kind == HANDLE) cursor = handle(s, h.i);
	}
	void onDoubleClick(const DoubleClickEvent& e) override {
		if (!module || !gesture || grab.kind == PAINT) return;
		Shape s = shape();
		if (grab.kind == POINT) {
			s.erase(grab.i);
			grab = hover = {NOTHING, -1};
			module->setShape(slot, s);
		}
		else if (grab.kind == HANDLE) {
			s.p[grab.i].mid = .5f;
			module->setShape(slot, s);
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
			module->setShape(slot, s);
			take({POINT, i}); // se puede seguir arrastrando sin soltar
		}
	}
	void onDragMove(const DragMoveEvent& e) override {
		Display::onDragMove(e);
		if (!module || e.button != GLFW_MOUSE_BUTTON_LEFT || field || grab.kind == NOTHING) return;
		cursor = cursor.plus(e.mouseDelta.div(getAbsoluteZoom()));
		if (grab.kind == PAINT) {
			paintSteps();
			return;
		}
		Shape s = module->activeShape(slot);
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
		module->setShape(slot, s);
	}
	void onDragEnd(const DragEndEvent& e) override {
		Display::onDragEnd(e);
		if (e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		if (module && gesture) end("edit Plexa curve");
		gesture = false;
		grab = {NOTHING, -1};
	}

	// ---- cabecera
	int fieldAt(Vec pos) const override {
		float x = pos.x, w = box.size.x;
		if (pos.y > HEADER) return NO_FIELD;
		return x < 15 ? NUMBER : x < 45 ? RATE : x < 69 ? MODE : x < 108 ? TARGET : x < w - 34 ? THIRD : SHAPE;
	}
	void clickField(int f) override {
		int i = selected();
		if (f == NUMBER) edit("switch Plexa slot", [=]() { set(Plexa::ON_PARAM + i, value(Plexa::ON_PARAM + i) < .5f); });
		else if (f == MODE) cycle(Plexa::MODE_PARAM + i, CURVE_MODES);
		else if (f == TARGET) cycle(Plexa::TARGET_PARAM + i, TARGETS);
		else fieldMenu(createMenu(), f, Vec());
	}
	int thirdCount() const {
		int fx = module->fxOf(selected());
		return fx == FILTER ? 5 : fx == DRIVE ? 6 : 0;
	}
	void dragField(int f, float up) override {
		int i = selected();
		if (f == RATE) {
			if (int(value(Plexa::MODE_PARAM + i)) == FREE) dragAmount(Plexa::RATE_PARAM + i, .4f);
			else dragList(Plexa::RATE_PARAM + i, DIVISION_COUNT, 10);
		}
		else if (f == MODE) dragChoice(Plexa::MODE_PARAM + i);
		else if (f == TARGET) dragChoice(Plexa::TARGET_PARAM + i);
		else if (f == THIRD) {
			if (thirdCount()) dragList(Plexa::P3_PARAM + i, thirdCount());
			else dragAmount(Plexa::P3_PARAM + i);
		}
		else if (f == SHAPE) {
			int n = wholeSteps(10);
			if (n) stepShape(n);
		}
	}
	// Recorre los presets de fábrica y, a continuación, las curvas del usuario.
	void stepShape(int steps) {
		const auto& factory = factoryShapes();
		const auto& mine = library().entries;
		int f = factory.size(), n = f + mine.size();
		auto at = [&](int i) -> const Shape& { return i < f ? factory[i].shape : mine[i - f].shape; };
		if (shapeAt < 0) {
			for (int i = 0; i < n && shapeAt < 0; i++) if (at(i) == shape()) shapeAt = i;
			// Una curva dibujada a mano no está en la lista: se empieza por un extremo.
			if (shapeAt < 0) shapeAt = steps > 0 ? -1 : 0;
		}
		shapeAt = ((shapeAt + steps) % n + n) % n;
		module->setShape(selected(), at(shapeAt));
		say(shapeAt < f ? std::string(factory[shapeAt].name) : mine[shapeAt - f].name);
	}

	// ---- menús
	void fieldMenu(Menu* menu, int f, Vec pos) {
		int i = selected();
		if (f == NUMBER) slotMenu(menu, i);
		else if (f == RATE) rateItems(menu, i);
		else if (f == MODE) choiceItems(menu, Plexa::MODE_PARAM + i, {"SYNC: follows the clock", "TRIG: restarts when the slot opens", "ONE: plays once when the slot opens", "FREE: in Hz"});
		else if (f == TARGET) choiceItems(menu, Plexa::TARGET_PARAM + i, targetNames(i, false));
		else if (f == THIRD) {
			int param = Plexa::P3_PARAM + i, fx = module->fxOf(i);
			menu->addChild(createMenuLabel(FX[fx].label[2]));
			if (thirdCount()) {
				std::vector<std::string> names;
				for (int k = 0; k < thirdCount(); k++) names.push_back(valueText(fx, 2, float(k) / (thirdCount() - 1), false));
				listItems(menu, param, names);
			}
			else for (float v : {0.f, .25f, .5f, .75f, 1.f}) menu->addChild(createMenuItem(valueText(fx, 2, v, false), "",
				[=]() { edit("change Plexa setting", [=]() { set(param, v); }); }));
		}
		else {
			if (f == NO_FIELD) pointMenu(menu, find(pos), pos);
			shapeMenu(menu);
		}
	}
	void gridItems(Menu* menu) {
		int i = selected();
		for (int g : GRIDS) menu->addChild(createCheckMenuItem(string::f("%d", g), "",
			[=]() { return module->grid[i] == g; }, [=]() { module->grid[i] = g; }));
		menu->addChild(new MenuSeparator);
		menu->addChild(createBoolPtrMenuItem("Snap to grid (Ctrl inverts it)", "", &module->snap));
	}
	void pointMenu(Menu* menu, Hit h, Vec pos) {
		if (h.kind == POINT) {
			bool edge = h.i == 0 || h.i == (int) shape().p.size() - 1;
			menu->addChild(createMenuItem("Delete point", "Double click", [=]() { change("delete Plexa point", [=](Shape& s) { s.erase(h.i); return true; }); }, edge));
		}
		else menu->addChild(createMenuItem("Add point here", "Double click", [=]() {
			change("add Plexa point", [=](Shape& s) { return s.insert(clamp(ux(pos.x), 0.f, 1.f), uy(pos.y)) >= 0; });
		}));
		int i = h.kind == HANDLE ? h.i : shape().segmentAt(clamp(ux(pos.x), 0.f, 1.f));
		if (h.kind != POINT) menu->addChild(createSubmenuItem("Segment type", "", [=](Menu* sub) {
			const char* names[] = {"Curve", "Smooth (S)", "Parabola"};
			for (int t = 0; t < SEGMENT_TYPES; t++) sub->addChild(createCheckMenuItem(names[t], "",
				[=]() { return i < (int) shape().p.size() && shape().p[i].type == t; },
				[=]() { change("change Plexa segment", [=](Shape& s) {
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
		CurveScreen* screen;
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
		menu->addChild(createMenuLabel(string::f("Slot %d curve", selected() + 1)));
		std::string last;
		for (const auto& f : factoryShapes()) {
			if (last == f.category) continue;
			last = f.category;
			std::string category = last;
			menu->addChild(createSubmenuItem(category, "", [=](Menu* sub) {
				for (const auto& g : factoryShapes()) if (category == g.category) {
					const ShapePreset* preset = &g;
					sub->addChild(createMenuItem(g.name, "", [=]() { replace("load Plexa curve", preset->shape); }));
				}
				if (category == "Steps") for (int n : {8, 16})
					sub->addChild(createMenuItem(string::f("Random %d", n), "", [=]() { replace("random Plexa steps", randomSteps(n)); }));
			}));
		}
		menu->addChild(createSubmenuItem("My curves", "", [=](Menu* sub) {
			for (const auto& entry : library().entries) {
				Shape s = entry.shape;
				sub->addChild(createMenuItem(entry.name, "", [=]() { replace("load Plexa curve", s); }));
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
			auto* f = new NameField;
			f->screen = this;
			f->box.size.x = 190;
			f->placeholder = "Name";
			sub->addChild(f);
		}));
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuItem("Copy curve", "", [=]() { clipboard = shape(); clipboardFull = true; }));
		menu->addChild(createMenuItem("Paste curve", "", [=]() { replace("paste Plexa curve", clipboard); }, !clipboardFull));
		menu->addChild(createMenuItem("Flip horizontally", "", [=]() { change("flip Plexa curve", [](Shape& s) { s.flipHorizontal(); return true; }); }));
		menu->addChild(createMenuItem("Flip vertically", "", [=]() { change("flip Plexa curve", [](Shape& s) { s.flipVertical(); return true; }); }));
		menu->addChild(createMenuItem("Repeat twice", "", [=]() { change("repeat Plexa curve", [](Shape& s) { return s.duplicate(); }); }));
		menu->addChild(new MenuSeparator);
		menu->addChild(createSubmenuItem("Grid", string::f("%d", grid()), [=](Menu* sub) { gridItems(sub); }));
		menu->addChild(createMenuLabel("Shift + drag: paint steps on the grid"));
	}

	// ---- dibujo
	void trace(NVGcontext* vg, const Shape& s) {
		nvgBeginPath(vg);
		nvgMoveTo(vg, px(0), py(s.p[0].y));
		for (size_t i = 0; i + 1 < s.p.size(); i++) {
			const Point &a = s.p[i], &b = s.p[i + 1];
			bool straight = a.y == b.y || a.x == b.x || (a.type != SMOOTH && a.mid == .5f);
			int n = straight ? 1 : clamp(int((px(b.x) - px(a.x)) / 2) + 6, 6, 60);
			for (int k = 1; k <= n; k++) {
				float x = k == n ? b.x : a.x + (b.x - a.x) * k / n;
				nvgLineTo(vg, px(x), py(k == n ? b.y : segmentValue(a, b, x)));
			}
		}
	}
	void noteState() override {
		note(int(grab.kind));
		note(grab.i);
		note(int(hover.kind));
		note(hover.i);
		note(grid());
		for (const auto& p : shape().p) {
			note(p.x);
			note(p.y);
			note(p.mid);
			note(p.type);
		}
	}
	// Posición actual.
	void motion(NVGcontext* vg) override {
		int sel = selected();
		if (module && value(Plexa::ON_PARAM + sel) < .5f) return;
		float x = module ? clamp(module->shownPhase[sel].load(), 0.f, 1.f) : .17f;
		Vec at(px(x), py(shape().eval(x)));
		nvgBeginPath(vg);
		nvgMoveTo(vg, at.x, py(1));
		nvgLineTo(vg, at.x, py(0));
		nvgStrokeWidth(vg, .8f);
		nvgStrokeColor(vg, nvgRGBA(255, 255, 255, 110));
		nvgStroke(vg);
		dot(vg, at, 5, tone(.25f));
		dot(vg, at, 2.6f, nvgRGB(255, 255, 255));
	}
	void paint(NVGcontext* vg) override {
		background(vg);
		int sel = selected();
		bool off = module && value(Plexa::ON_PARAM + sel) < .5f;
		float dim = off ? .45f : 1;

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
		nvgFillColor(vg, tone(.13f * dim));
		nvgFill(vg);
		trace(vg, s);
		nvgLineJoin(vg, NVG_ROUND);
		nvgStrokeWidth(vg, 1.3f);
		nvgStrokeColor(vg, tone(dim));
		nvgStroke(vg);
		Hit active = grab.kind != NOTHING ? grab : hover;
		for (int i = 0; i + 1 < (int) s.p.size(); i++) if (hasHandle(s, i)) {
			bool on = active.kind == HANDLE && active.i == i;
			Vec at = handle(s, i);
			dot(vg, at, on ? 2.8f : 1.9f, tone(on ? 1 : .75f * dim));
			dot(vg, at, on ? 1.7f : 1.1f, nvgRGB(5, 5, 5));
		}
		for (int i = 0; i < (int) s.p.size(); i++) {
			bool on = active.kind == POINT && active.i == i;
			Vec at(px(s.p[i].x), py(s.p[i].y));
			if (on) dot(vg, at, 5, tone(.25f));
			dot(vg, at, on ? 2.7f : s.p.size() > 40 ? 1.4f : 2.1f, tone(on ? 1 : dim));
		}

		// Cabecera
		const float y = 7.4f, w = box.size.x;
		int fx = module ? module->fxOf(sel) : int(STUTTER), lit = field ? field : hoverField;
		auto shade = [&](int f, float a) { return tone(lit == f ? 1 : a); };
		box_(vg, 4, 2.6f, 9, 9, 1.5f, tone(off ? .45f : 1));
		text(vg, 8.5f, y, string::f("%d", sel + 1), NVG_ALIGN_CENTER, nvgRGB(8, 9, 10));
		text(vg, 17, y, module ? module->rateText(sel) : "1/4", NVG_ALIGN_LEFT, tone(1), 27);
		text(vg, 46, y, MODE_NAMES[module ? int(value(Plexa::MODE_PARAM + sel)) : 0], NVG_ALIGN_LEFT, shade(MODE, .6f), 22);
		std::string message;
		if (grab.kind == POINT && grab.i < (int) s.p.size()) message = string::f("%.0f / %.0f%%", s.p[grab.i].x * 100, s.p[grab.i].y * 100);
		else if (noticing()) message = notice;
		if (!message.empty()) text(vg, 71, y, message, NVG_ALIGN_LEFT, tone(1), w - 109);
		else {
			int t = module ? int(value(Plexa::TARGET_PARAM + sel)) : 0;
			text(vg, 70, y, std::string("→ ") + (t < 3 ? FX[fx].label[t] : "MIX"), NVG_ALIGN_LEFT, shade(TARGET, .95f), 38);
			float p = module ? value(Plexa::P3_PARAM + sel) : .4f;
			std::string v = valueText(fx, 2, p, false);
			if (!v.empty() && v.back() == '%') v.pop_back();
			text(vg, 111, y, fx == FILTER || fx == DRIVE ? v : std::string(FX[fx].label[2]) + " " + v, NVG_ALIGN_LEFT, shade(THIRD, .65f), w - 111 - 37);
		}
		text(vg, w - 6, y, "SHAPE", NVG_ALIGN_RIGHT, shade(SHAPE, .95f), 28);
	}
};

} // namespace plexa
