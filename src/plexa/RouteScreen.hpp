// Pantalla ROUTE: los dos caminos, las seis ranuras y los nombres de sus mandos.
#pragma once
#include "Display.hpp"
#include "layout.hpp"

namespace plexa {

struct RouteScreen : Display {
	static constexpr float Y_A = 22, Y_B = 41, HALF = 8, TALL = 6.5f;
	// Campos: 1-6 nombre, 11-16 nodo, 21-25 unión tras la ranura, 31-36 columna, 40 balance.
	enum { NAME = 1, NODE = 11, JOIN = 21, COLUMN = 31, BALANCE = 40 };
	float seen[SLOTS][2];
	double changed[SLOTS][2] = {};
	float nodeStart = 0;
	Vec nameTravel;
	int dragDirection = 0, dropSlot = -1; // 1 horizontal, 2 vertical

	RouteScreen() { for (auto& s : seen) s[0] = s[1] = NAN; }
	float cx(int i) const { return mm2px(L::COLUMN[i]); }
	float spread() const { return mm2px(L::KNOB_SPREAD); }
	float half() const { return (cx(1) - cx(0)) / 2; }
	int columnAt(float x) const { return clamp(int(std::floor((x - cx(0)) / (cx(1) - cx(0)) + .5f)), 0, SLOTS - 1); }

	int fieldAt(Vec pos) const override {
		if (pos.x > box.size.x - 14 && pos.y > 14 && pos.y < 50) return BALANCE;
		int c = columnAt(pos.x);
		float dx = pos.x - cx(c);
		if (pos.y < 14) return NAME + c;
		if (pos.y > 50) return COLUMN + c;
		if (std::fabs(dx) < HALF + 3) return NODE + c;
		int j = dx > 0 ? c : c - 1;
		return j >= 0 && j < SLOTS - 1 ? JOIN + j : COLUMN + c;
	}
	void clickField(int f) override {
		if (f == BALANCE) edit("center Plexa balance", [=]() { set(Plexa::BALANCE_PARAM, .5f); });
		else if (f >= COLUMN) module->selected = f - COLUMN;
		else if (f >= JOIN) cycle(Plexa::JOIN_PARAM + f - JOIN, 3);
		else if (f >= NODE) {
			int i = f - NODE;
			module->selected = i;
			edit("switch Plexa slot", [=]() { set(Plexa::ON_PARAM + i, value(Plexa::ON_PARAM + i) < .5f); });
		}
		else {
			module->selected = f - NAME;
			auto* menu = createMenu();
			menu->addChild(createMenuLabel(string::f("Slot %d effect", f - NAME + 1)));
			fxItems(menu, f - NAME);
		}
	}
	void dragField(int f, float up) override {
		if (f == BALANCE) {
			// Arriba suena A; abajo, B.
			set(Plexa::BALANCE_PARAM, value(Plexa::BALANCE_PARAM) - fieldTravel * .012f);
			fieldTravel = 0;
		}
		else if (f >= COLUMN) module->selected = f - COLUMN;
		else if (f >= JOIN) dragChoice(Plexa::JOIN_PARAM + f - JOIN);
		else if (f >= NODE) {
			int i = f - NODE, n = wholeSteps(14);
			module->selected = i;
			// De arriba abajo: A, los dos, B.
			static const int order[] = {PATH_A, PATH_BOTH, PATH_B};
			int at = 0;
			while (order[at] != int(value(Plexa::PATH_PARAM + i))) at++;
			if (n) set(Plexa::PATH_PARAM + i, order[clamp(at - n, 0, 2)]);
		}
		else {
			int i = f - NAME, n = wholeSteps(12);
			module->selected = i;
			if (n) module->loadFx(i, ((module->fxOf(i) + n) % FX_COUNT + FX_COUNT) % FX_COUNT);
		}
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
			auto* menu = createMenu();
			if (f == BALANCE) for (int b : {0, 25, 50, 75, 100}) menu->addChild(createMenuItem(b == 0 ? "Only A" : b == 100 ? "Only B" : string::f("A %d%% / B %d%%", 100 - b, b), "",
				[=]() { edit("change Plexa balance", [=]() { set(Plexa::BALANCE_PARAM, b / 100.f); }); }));
			else if (f >= JOIN && f < COLUMN) choiceItems(menu, Plexa::JOIN_PARAM + f - JOIN, {"Straight", "Cross A and B", "Mix A and B"});
			else {
				int i = columnAt(e.pos.x);
				module->selected = i;
				slotMenu(menu, i);
			}
			return;
		}
		if (e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		e.consume(this);
		press = e.pos;
		nameTravel = Vec(0, 0);
		dragDirection = 0;
		dropSlot = -1;
		pressField(e.pos);
	}
	void onDragMove(const DragMoveEvent& e) override {
		if (!module || e.button != GLFW_MOUSE_BUTTON_LEFT || field < NAME || field >= NAME + SLOTS) {
			Display::onDragMove(e);
			return;
		}
		nameTravel = nameTravel.plus(e.mouseDelta);
		if (!dragDirection) {
			if (std::max(std::fabs(nameTravel.x), std::fabs(nameTravel.y)) < 4) return;
			dragDirection = std::fabs(nameTravel.x) > std::fabs(nameTravel.y) ? 1 : 2;
			if (dragDirection == 2) {
				fieldTravel = -nameTravel.y;
				fieldMoved = true;
				dragField(field, fieldTravel);
				return;
			}
		}
		if (dragDirection == 1) {
			fieldMoved = true;
			dropSlot = columnAt(press.x + nameTravel.x);
		}
		else Display::onDragMove(e);
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (module && e.button == GLFW_MOUSE_BUTTON_LEFT && dragDirection == 1 && field >= NAME && field < NAME + SLOTS) {
			int from = field - NAME, to = dropSlot;
			field = 0;
			dragDirection = 0;
			dropSlot = -1;
			if (to >= 0 && to != from) {
				module->moveSlot(from, to);
				end("Move Plexa effect", true);
			}
			return;
		}
		Display::onDragEnd(e);
		dragDirection = 0;
		dropSlot = -1;
	}
	void motion(NVGcontext* vg) override {
		if (dropSlot < 0 || dragDirection != 1) return;
		float x = cx(dropSlot);
		frame(vg, x - half() + 2, 1, 2 * half() - 4, box.size.y - 2, 2, accent(), 1.8f);
		box_(vg, x - half() + 3, 1, 2 * half() - 6, 14, 2, nvgRGB(15, 20, 24));
		text(vg, x, 8, string::f("MOVE TO %d", dropSlot + 1), NVG_ALIGN_CENTER, accent(), 2 * half() - 7, 8.f);
	}

	// ---- dibujo
	void strand(NVGcontext* vg, float x1, float y1, float x2, float y2, NVGcolor c, float width) {
		nvgBeginPath(vg);
		nvgMoveTo(vg, x1, y1);
		if (y1 == y2) nvgLineTo(vg, x2, y2);
		else nvgBezierTo(vg, (x1 + x2) / 2, y1, (x1 + x2) / 2, y2, x2, y2);
		nvgStrokeColor(vg, c);
		nvgStrokeWidth(vg, width);
		nvgLineCap(vg, NVG_BUTT);
		nvgStroke(vg);
	}
	// Separación en el cruce: solo la parte central, donde un hilo pasa por encima del otro.
	void halo(NVGcontext* vg, float x1, float y1, float x2, float y2, NVGcolor c) {
		nvgBeginPath(vg);
		for (int i = 0; i <= 12; i++) {
			float t = .27f + .46f * i / 12, u = 1 - t;
			float x = u * u * u * x1 + 1.5f * u * t * (x1 + x2) + t * t * t * x2;
			float y = (u * u * u + 3 * u * u * t) * y1 + (3 * u * t * t + t * t * t) * y2;
			if (i) nvgLineTo(vg, x, y);
			else nvgMoveTo(vg, x, y);
		}
		nvgStrokeColor(vg, c);
		nvgStrokeWidth(vg, 5);
		nvgLineCap(vg, NVG_BUTT);
		nvgStroke(vg);
	}
	// Al mover un mando, su nombre deja paso al valor durante un momento.
	bool showing(int i, int k) const { return system::getTime() - changed[i][k] < 1.2; }
	void noteState() override {
		if (!module) return;
		double time = system::getTime();
		for (int i = 0; i < SLOTS; i++) {
			note(int(module->shownOpen[i].load()));
			for (int k = 0; k < 2; k++) {
				float v = value((k ? Plexa::P2_PARAM : Plexa::P1_PARAM) + i);
				if (v != seen[i][k]) {
					if (!std::isnan(seen[i][k])) changed[i][k] = time;
					seen[i][k] = v;
				}
				note(int(showing(i, k)));
			}
		}
	}
	void paint(NVGcontext* vg) override {
		background(vg);
		const float w = box.size.x, h = box.size.y;
		int sel = selected(), lit = field ? field : hoverField;
		NVGcolor black = nvgRGB(5, 5, 5), bright = accent(), dark = nvgLerpRGBA(black, accent(), .42f);
		float from = std::max(1.2f, cx(sel) - half() + 1), to = std::min(w - 1.2f, cx(sel) + half() - 1);
		box_(vg, from, 1.2f, to - from, h - 2.4f, 2.2f, tone(.10f));
		frame(vg, from, 1.2f, to - from, h - 2.4f, 2.2f, tone(.8f), .9f);

		// Los hilos: cada señal conserva su brillo aunque cambie de altura.
		text(vg, 4, Y_A, "A", NVG_ALIGN_LEFT, bright, 10, 8.2f);
		text(vg, 4, Y_B, "B", NVG_ALIGN_LEFT, tone(.6f), 10, 8.2f);
		NVGcolor top = bright, low = dark;
		strand(vg, 12, Y_A, cx(0), Y_A, top, 2);
		strand(vg, 12, Y_B, cx(0), Y_B, low, 2);
		for (int j = 0; j < SLOTS - 1; j++) {
			float a = cx(j), b = cx(j + 1), m = (a + b) / 2;
			int kind = module ? int(value(Plexa::JOIN_PARAM + j)) : JOIN_DEFAULTS[j];
			if (lit == JOIN + j) box_(vg, a + HALF + 3, Y_A - 5, b - a - 2 * HALF - 6, Y_B - Y_A + 10, 2, tone(.13f));
			if (kind == CROSS) {
				float s = a + HALF - 1, t = b - HALF + 1;
				strand(vg, a, Y_A, s + .3f, Y_A, top, 2);
				strand(vg, a, Y_B, s + .3f, Y_B, low, 2);
				strand(vg, s, Y_B, t, Y_A, low, 2);
				halo(vg, s, Y_A, t, Y_B, j == sel || j + 1 == sel ? nvgLerpRGBA(black, accent(), .06f) : black);
				strand(vg, s, Y_A, t, Y_B, top, 2);
				std::swap(top, low);
				strand(vg, t - .3f, Y_A, b, Y_A, top, 2);
				strand(vg, t - .3f, Y_B, b, Y_B, low, 2);
			}
			else {
				strand(vg, a, Y_A, b, Y_A, top, 2);
				strand(vg, a, Y_B, b, Y_B, low, 2);
			}
			if (kind == BLEND) {
				for (float y = Y_A + 4.6f; y < Y_B - 3; y += 3.3f) dot(vg, Vec(m, y), .9f, tone(.75f));
				for (float y : {Y_A, Y_B}) {
					dot(vg, Vec(m, y), 3, bright);
					dot(vg, Vec(m, y), 1.8f, black);
				}
			}
		}
		float end = w - 8, balance = module ? value(Plexa::BALANCE_PARAM) : .5f;
		strand(vg, cx(SLOTS - 1), Y_A, end, Y_A, top, 2);
		strand(vg, cx(SLOTS - 1), Y_B, end, Y_B, low, 2);
		strand(vg, end, Y_A - 1, end, Y_B + 1, tone(.8f), 2);
		box_(vg, end - 4, Y_A + (Y_B - Y_A) * balance - 2.2f, 8, 4.4f, 1, lit == BALANCE ? nvgRGB(255, 255, 255) : bright);

		for (int i = 0; i < SLOTS; i++) {
			int fx = module ? module->fxOf(i) : SLOT_DEFAULTS[i].fx, path = module ? int(value(Plexa::PATH_PARAM + i)) : SLOT_DEFAULTS[i].path;
			bool on = !module || value(Plexa::ON_PARAM + i) > .5f, open = module && module->shownOpen[i];
			float x = cx(i), y = (path == PATH_B ? Y_B : Y_A) - TALL, tall = path == PATH_BOTH ? Y_B - Y_A + 2 * TALL : 2 * TALL;
			float a = on ? 1 : .42f;
			box_(vg, x - HALF, y, 2 * HALF, tall, 2.5f, nvgRGB(16, 19, 22));
			// Relleno: el efecto está sonando ahora.
			if (open) box_(vg, x - HALF, y, 2 * HALF, tall, 2.5f, bright);
			frame(vg, x - HALF, y, 2 * HALF, tall, 2.5f, tone(lit == NODE + i ? 1 : a), lit == NODE + i ? 1.7f : 1.1f);
			text(vg, x, y + tall / 2, string::f("%d", i + 1), NVG_ALIGN_CENTER, open ? nvgRGB(8, 9, 10) : tone(a), 14, 9.6f);
			text(vg, x, 8, FX[fx].name, NVG_ALIGN_CENTER, tone(lit == NAME + i ? 1 : on ? .92f : .45f), 2 * half() - 8);
			for (int k = 0; k < 2; k++) {
				bool moved = module && showing(i, k);
				std::string label = moved ? valueText(fx, k, value((k ? Plexa::P2_PARAM : Plexa::P1_PARAM) + i), module->freeTime(i)) : FX[fx].label[k];
				text(vg, x + (k ? 1 : -1) * spread(), h - 7, label, NVG_ALIGN_CENTER, tone(moved ? 1 : on ? .8f : .42f), 2 * spread() - 2.5f, 7.6f);
			}
		}
	}
};

} // namespace plexa
