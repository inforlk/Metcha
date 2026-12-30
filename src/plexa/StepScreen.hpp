// Pantalla STEPS: qué efecto suena en cada paso y con qué probabilidad.
#pragma once
#include "Display.hpp"

namespace plexa {

struct StepScreen : Display {
	static constexpr float LEFT = 18, RIGHT = 5, TOP = 16.5f, BOTTOM = 5, HEADER = 13;
	enum Field { NO_FIELD, COUNT, SIZE, SWING, VARY, LOCK };
	enum Drag { NO_DRAG, UNDECIDED, LEVEL, FILL };
	Drag drag = NO_DRAG;
	int row = 0, step = 0, hoverRow = -1, hoverStep = -1;
	int start = 0, last = 100; // valor al empezar; último valor distinto de cero usado
	int fillWith = 0;
	uint8_t copied[MAX_STEPS];
	bool hasCopy = false;

	float cellWidth() const { return (box.size.x - LEFT - RIGHT) / MAX_STEPS; }
	float rowHeight() const { return (box.size.y - TOP - BOTTOM) / SLOTS; }
	int rowAt(float y) const { return clamp(int((y - TOP) / rowHeight()), 0, SLOTS - 1); }
	int stepAtX(float x) const { return clamp(int((x - LEFT) / cellWidth()), 0, MAX_STEPS - 1); }
	Pattern& pattern() const { return module->engine.pattern; }

	int fieldAt(Vec pos) const override {
		float x = pos.x, w = box.size.x;
		if (pos.y > HEADER) return NO_FIELD;
		return x < 47 ? COUNT : x < 74 ? SIZE : x < 113 ? SWING : x < w - 34 ? VARY : LOCK;
	}
	void clickField(int f) override {
		if (f == LOCK) cycle(Plexa::LOCK_PARAM, 2);
		else if (f == VARY) vary();
		else fieldMenu(createMenu(), f);
	}
	void dragField(int f, float up) override {
		if (f == COUNT) dragChoice(Plexa::STEPS_PARAM, 7);
		else if (f == SIZE) dragChoice(Plexa::STEP_SIZE_PARAM);
		else if (f == SWING) dragAmount(Plexa::SWING_PARAM, .2f);
		else if (f == VARY) dragAmount(Plexa::VARY_PARAM, .7f);
		else if (f == LOCK) dragChoice(Plexa::LOCK_PARAM);
	}
	void vary() {
		if (value(Plexa::LOCK_PARAM) > .5f) {
			say("LOCKED");
			return;
		}
		edit("vary Plexa pattern", [=]() { pattern().vary(value(Plexa::VARY_PARAM), []() { return random::uniform(); }); });
	}

	// ---- menús
	void fieldMenu(Menu* menu, int f) {
		if (f == COUNT) for (int n : {4, 6, 8, 12, 16, 24, 32}) menu->addChild(createCheckMenuItem(string::f("%d steps", n), "",
			[=]() { return int(value(Plexa::STEPS_PARAM)) == n; }, [=]() { edit("change Plexa steps", [=]() { set(Plexa::STEPS_PARAM, n); }); }));
		if (f == SIZE) {
			std::vector<std::string> names;
			for (auto& s : STEP_SIZES) names.push_back(s.name);
			choiceItems(menu, Plexa::STEP_SIZE_PARAM, names);
		}
		if (f == SWING) for (int n : {50, 54, 58, 62, 66, 70, 75}) menu->addChild(createMenuItem(string::f("%d%%", n), "",
			[=]() { edit("change Plexa swing", [=]() { set(Plexa::SWING_PARAM, n / 100.f); }); }));
		if (f == VARY || f == LOCK) {
			menu->addChild(createMenuItem("New variation", "Click VARY", [=]() { vary(); }));
			menu->addChild(createMenuItem("Back to the original pattern", "", [=]() { edit("restore Plexa pattern", [=]() { for (auto& b : pattern().flipped) b = 0; }); }));
			menu->addChild(createMenuItem("Keep this variation", "", [=]() { edit("keep Plexa variation", [=]() { for (int i = 0; i < SLOTS; i++) pattern().bake(i); }); }));
			menu->addChild(createCheckMenuItem("Lock pattern", "", [=]() { return value(Plexa::LOCK_PARAM) > .5f; }, [=]() { cycle(Plexa::LOCK_PARAM, 2); }));
		}
	}
	void fill(int r, std::function<int(int)> f) {
		edit("fill Plexa row", [&]() {
			for (int k = 0; k < MAX_STEPS; k++) pattern().level[r][k] = f(k);
			pattern().flipped[r] = 0;
		});
	}
	void rowMenu(Menu* menu, int r) {
		menu->addChild(createMenuLabel(string::f("Row %d: %s", r + 1, FX[module->fxOf(r)].name)));
		menu->addChild(createMenuItem("All steps", "", [=]() { fill(r, [](int) { return 100; }); }));
		menu->addChild(createMenuItem("No steps", "", [=]() { fill(r, [](int) { return 0; }); }));
		menu->addChild(createSubmenuItem("Every...", "", [=](Menu* sub) {
			for (int n : {2, 3, 4, 8, 16}) sub->addChild(createMenuItem(string::f("%d steps", n), "", [=]() { fill(r, [=](int k) { return k % n ? 0 : 100; }); }));
			sub->addChild(createMenuItem("Offbeats", "", [=]() { fill(r, [](int k) { return k % 4 == 2 ? 100 : 0; }); }));
			sub->addChild(createMenuItem("Last beat", "", [=]() { fill(r, [](int k) { return k % 16 >= 12 ? 100 : 0; }); }));
		}));
		menu->addChild(createSubmenuItem("Euclidean over 16", "", [=](Menu* sub) {
			for (int n : {3, 5, 6, 7, 9, 11, 13}) sub->addChild(createMenuItem(string::f("%d hits", n), "", [=]() { fill(r, [=](int k) { return (k % 16) * n % 16 < n ? 100 : 0; }); }));
		}));
		menu->addChild(createSubmenuItem("Random", "", [=](Menu* sub) {
			for (int n : {15, 30, 50, 75}) sub->addChild(createMenuItem(string::f("%d%% of steps", n), "", [=]() { fill(r, [=](int) { return random::uniform() * 100 < n ? 100 : 0; }); }));
		}));
		menu->addChild(createSubmenuItem("Shift", "", [=](Menu* sub) {
			for (int by : {-1, 1}) sub->addChild(createMenuItem(by < 0 ? "Left" : "Right", "", [=]() {
				uint8_t old[MAX_STEPS];
				int n = int(value(Plexa::STEPS_PARAM));
				for (int k = 0; k < MAX_STEPS; k++) old[k] = pattern().chance(r, k);
				fill(r, [&](int k) { return k < n ? old[(k - by + n) % n] : old[k]; });
			}));
		}));
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuItem("Copy row", "", [=]() {
			for (int k = 0; k < MAX_STEPS; k++) copied[k] = pattern().chance(r, k);
			hasCopy = true;
		}));
		menu->addChild(createMenuItem("Paste row", "", [=]() { fill(r, [=](int k) { return copied[k]; }); }, !hasCopy));
		menu->addChild(createCheckMenuItem("Keep out of variations", "", [=]() { return pattern().locked[r].load(); },
			[=]() { edit("lock Plexa row", [=]() { pattern().locked[r] = !pattern().locked[r]; }); }));
	}

	// ---- ratón
	void onHover(const HoverEvent& e) override {
		Display::onHover(e);
		bool inside = e.pos.y > TOP && e.pos.x > LEFT;
		hoverRow = e.pos.y > TOP ? rowAt(e.pos.y) : -1;
		hoverStep = inside ? stepAtX(e.pos.x) : -1;
	}
	void onLeave(const LeaveEvent& e) override {
		Display::onLeave(e);
		hoverRow = hoverStep = -1;
	}
	void onButton(const ButtonEvent& e) override {
		if (!module) return;
		if (e.action != GLFW_PRESS) {
			OpaqueWidget::onButton(e);
			return;
		}
		int f = fieldAt(e.pos);
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT) {
			e.consume(this);
			if (f) fieldMenu(createMenu(), f);
			else rowMenu(createMenu(), rowAt(e.pos.y));
			return;
		}
		if (e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		e.consume(this);
		press = cursor = e.pos;
		drag = NO_DRAG;
		if (pressField(e.pos)) return;
		row = rowAt(e.pos.y);
		module->selected = row;
		if (e.pos.x < LEFT - 1) return; // el número solo selecciona la ranura
		begin();
		step = stepAtX(e.pos.x);
		start = pattern().chance(row, step);
		fillWith = start ? 0 : last;
		drag = UNDECIDED;
	}
	void write(int k, int v) {
		if (pattern().flipped[row]) pattern().bake(row); // dibujar encima de una variación la hace propia
		pattern().level[row][k] = clamp(v, 0, 100);
	}
	void onDragMove(const DragMoveEvent& e) override {
		Display::onDragMove(e);
		if (!module || drag == NO_DRAG || e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		cursor = cursor.plus(e.mouseDelta.div(getAbsoluteZoom()));
		Vec moved = cursor.minus(press);
		if (drag == UNDECIDED) {
			if (std::fabs(moved.y) > 3 && std::fabs(moved.y) > std::fabs(moved.x)) drag = LEVEL;
			else if (std::fabs(moved.x) > cellWidth() * .7f) {
				drag = FILL;
				write(step, fillWith);
			}
			else return;
		}
		if (drag == LEVEL) {
			// De 5 en 5: con el dedo es más fácil volver al mismo valor.
			int v = clamp(int(std::round((start - moved.y * 2.2f) / 5)) * 5, 0, 100);
			write(step, v);
			if (v) last = v;
			say(string::f("%d%%", v));
		}
		else {
			int to = stepAtX(cursor.x), dir = to >= step ? 1 : -1;
			while (step != to) write(step += dir, fillWith);
		}
	}
	void onDragEnd(const DragEndEvent& e) override {
		Display::onDragEnd(e);
		if (!module || drag == NO_DRAG || e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		if (drag == UNDECIDED) write(step, fillWith);
		if (drag != LEVEL && fillWith == 0 && start) last = start;
		drag = NO_DRAG;
		end("edit Plexa steps");
	}

	// ---- dibujo
	void noteState() override {
		note(hoverRow);
		note(hoverStep);
		if (!module) return;
		for (int r = 0; r < SLOTS; r++) {
			note((uint64_t) pattern().flipped[r].load());
			note(int(pattern().locked[r].load()));
			uint64_t bytes[MAX_STEPS / 8] = {};
			for (int k = 0; k < MAX_STEPS; k++) bytes[k / 8] = bytes[k / 8] << 8 | pattern().level[r][k].load(std::memory_order_relaxed);
			for (uint64_t b : bytes) note(b);
		}
	}
	int levelAt(int r, int k) const { return module ? pattern().chance(r, k) : SLOT_DEFAULTS[r].steps[k] == '1' ? 100 : 0; }
	// Paso que suena.
	void motion(NVGcontext* vg) override {
		const float cw = cellWidth(), rh = rowHeight();
		int now = module ? module->shownStep.load() : 13;
		for (int r = 0; r < SLOTS; r++) {
			int c = levelAt(r, now);
			if (!c || (module && value(Plexa::ON_PARAM + r) < .5f)) continue;
			float h = rh - 3.2f, part = std::max(1.2f, h * c / 100);
			box_(vg, LEFT + now * cw, TOP + r * rh + h - part, cw - 1.4f, part, .9f, tone(1));
		}
		frame(vg, LEFT + now * cw - 1.1f, TOP - 1.8f, cw + .8f, rh * SLOTS + .4f, 1.2f, nvgRGBA(255, 255, 255, 185), .9f);
	}
	void paint(NVGcontext* vg) override {
		background(vg);
		const float cw = cellWidth(), rh = rowHeight(), w = box.size.x, y = 7.4f;
		int count = module ? int(value(Plexa::STEPS_PARAM)) : 32, sel = selected();
		bool allLocked = module && value(Plexa::LOCK_PARAM) > .5f;
		for (int r = 0; r < SLOTS; r++) {
			float top = TOP + r * rh, h = rh - 3.2f;
			bool on = !module || value(Plexa::ON_PARAM + r) > .5f;
			if (r == sel) box_(vg, 2.5f, top - .9f, w - 5, rh - .5f, 1.5f, tone(.10f));
			bool locked = allLocked || (module && pattern().locked[r]);
			text(vg, 10, top + h / 2, string::f("%d", r + 1), NVG_ALIGN_CENTER, tone(r == sel ? 1 : r == hoverRow ? .85f : .6f), 12, 8.2f);
			if (locked) dot(vg, Vec(4.6f, top + h / 2), 1, tone(.9f));
			for (int k = 0; k < MAX_STEPS; k++) {
				float x = LEFT + k * cw, cell = cw - 1.4f;
				bool used = k < count, hot = r == hoverRow && k == hoverStep;
				box_(vg, x, top, cell, h, .9f, tone(!used ? .03f : hot ? .3f : k % 8 < 4 ? .13f : .07f));
				int c = levelAt(r, k);
				if (!c) continue;
				float part = std::max(1.2f, h * c / 100);
				box_(vg, x, top + h - part, cell, part, .9f, tone(!used ? .10f : !on ? .28f : .76f));
			}
		}

		int lit = field ? field : hoverField;
		auto shade = [&](int f, float a) { return tone(lit == f ? 1 : a); };
		text(vg, 6, y, string::f("STEPS %d", count), NVG_ALIGN_LEFT, tone(1), 40);
		text(vg, 50, y, STEP_SIZES[module ? int(value(Plexa::STEP_SIZE_PARAM)) : 3].name, NVG_ALIGN_LEFT, shade(SIZE, .65f), 24);
		if (noticing()) text(vg, 78, y, notice, NVG_ALIGN_LEFT, tone(1), 80);
		else {
			text(vg, 77, y, string::f("SW %.0f%%", (module ? value(Plexa::SWING_PARAM) : .5f) * 100), NVG_ALIGN_LEFT, shade(SWING, .65f), 34);
			text(vg, 116, y, string::f("VARY %.0f%%", (module ? value(Plexa::VARY_PARAM) : .2f) * 100), NVG_ALIGN_LEFT, shade(VARY, .65f), 44);
		}
		if (allLocked) {
			box_(vg, w - 31, 2.4f, 27, 9.6f, 1.5f, tone(1));
			text(vg, w - 17.5f, y, "LOCK", NVG_ALIGN_CENTER, nvgRGB(8, 9, 10), 24);
		}
		else text(vg, w - 6, y, "LOCK", NVG_ALIGN_RIGHT, shade(LOCK, .8f), 24);
	}
};

} // namespace plexa
