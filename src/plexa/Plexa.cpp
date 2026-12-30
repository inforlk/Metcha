// Metcha Plexa: seis efectos entrelazados en dos caminos, con curvas y pasos.
#include "CurveScreen.hpp"
#include "StepScreen.hpp"
#include "RouteScreen.hpp"

using namespace plexa;

static std::string component(const char* n) { return asset::plugin(pluginInstance, std::string("res/Plexa/components/") + n); }

struct PlexaKnob : app::SvgKnob {
	PlexaKnob() {
		minAngle = -.83f * M_PI;
		maxAngle = .83f * M_PI;
		setSvg(Svg::load(component("Knob.svg")));
		shadow->opacity = 0;
	}
	// Tocar un mando de una ranura la selecciona: su curva aparece en pantalla.
	void onDragStart(const DragStartEvent& e) override {
		auto* m = dynamic_cast<Plexa*>(module);
		if (m && paramId < Plexa::FX_PARAM) m->selected = paramId % SLOTS;
		SvgKnob::onDragStart(e);
	}
};
struct PlexaJack : app::SvgPort {
	PlexaJack() {
		setSvg(Svg::load(component("Jack.svg")));
		shadow->opacity = 0;
	}
};
struct LevelSlider : ui::Slider {
	LevelSlider(Quantity* q) {
		quantity = q;
		box.size.x = 200;
	}
};

struct PlexaWidget : ModuleWidget {
	int shownTheme = -1;
	static std::string themePath(int t) { return asset::plugin(pluginInstance, string::f("res/Plexa/%s.svg", THEME_NAMES[t])); }
	template <class T> void addScreen(Plexa* module, math::Rect r) {
		auto* s = new T;
		s->module = module;
		s->box.pos = mm2px(r.pos);
		s->setSize(mm2px(r.size));
		addChild(s);
	}

	PlexaWidget(Plexa* module) {
		typedef Plexa Q;
		setModule(module);
		shownTheme = module ? module->theme : library().defaultTheme;
		setPanel(createPanel(themePath(shownTheme)));
		addScreen<CurveScreen>(module, L::CURVE);
		addScreen<StepScreen>(module, L::STEPS);
		addScreen<RouteScreen>(module, L::ROUTE);
		for (int i = 0; i < SLOTS; i++) {
			addParam(createParamCentered<PlexaKnob>(mm2px(L::P1[i]), module, Q::P1_PARAM + i));
			addParam(createParamCentered<PlexaKnob>(mm2px(L::P2[i]), module, Q::P2_PARAM + i));
			addParam(createParamCentered<PlexaKnob>(mm2px(L::DEPTH[i]), module, Q::DEPTH_PARAM + i));
			addParam(createParamCentered<PlexaKnob>(mm2px(L::MIX[i]), module, Q::MIX_PARAM + i));
			addInput(createInputCentered<PlexaJack>(mm2px(L::CV[i]), module, Q::CV_INPUT + i));
			addInput(createInputCentered<PlexaJack>(mm2px(L::GATE[i]), module, Q::GATE_INPUT + i));
		}
		addParam(createParamCentered<PlexaKnob>(mm2px(L::M_MIX), module, Q::MASTER_MIX_PARAM));
		addInput(createInputCentered<PlexaJack>(mm2px(L::M_IN_L), module, Q::LEFT_INPUT));
		addInput(createInputCentered<PlexaJack>(mm2px(L::M_IN_R), module, Q::RIGHT_INPUT));
		addInput(createInputCentered<PlexaJack>(mm2px(L::M_CLOCK), module, Q::CLOCK_INPUT));
		addInput(createInputCentered<PlexaJack>(mm2px(L::M_RESET), module, Q::RESET_INPUT));
		addInput(createInputCentered<PlexaJack>(mm2px(L::M_VARY), module, Q::VARY_INPUT));
		addInput(createInputCentered<PlexaJack>(mm2px(L::M_SCENE), module, Q::SCENE_INPUT));
		addInput(createInputCentered<PlexaJack>(mm2px(L::M_MIX_CV), module, Q::MIX_INPUT));
		addInput(createInputCentered<PlexaJack>(mm2px(L::M_RTN), module, Q::RETURN_INPUT));
		addOutput(createOutputCentered<PlexaJack>(mm2px(L::M_SEND), module, Q::SEND_OUTPUT));
		addOutput(createOutputCentered<PlexaJack>(mm2px(L::M_CURVES), module, Q::CURVES_OUTPUT));
		addOutput(createOutputCentered<PlexaJack>(mm2px(L::M_OUT_L), module, Q::LEFT_OUTPUT));
		addOutput(createOutputCentered<PlexaJack>(mm2px(L::M_OUT_R), module, Q::RIGHT_OUTPUT));
	}
	void step() override {
		auto* m = static_cast<Plexa*>(module);
		int theme = m ? m->theme : library().defaultTheme;
		if (theme != shownTheme) {
			shownTheme = theme;
			setPanel(createPanel(themePath(theme)));
		}
		if (m) m->sendPending();
		ModuleWidget::step();
	}
	void appendContextMenu(Menu* menu) override {
		auto* m = static_cast<Plexa*>(module);
		if (!m) return;
		menu->addChild(new MenuSeparator);
		menu->addChild(new LevelSlider(m->paramQuantities[Plexa::LEVEL_PARAM]));
		menu->addChild(createSubmenuItem("Panel theme", THEME_NAMES[m->theme], [=](Menu* sub) {
			for (int t = 0; t < 3; t++) sub->addChild(createCheckMenuItem(THEME_NAMES[t], "", [=]() { return m->theme == t; }, [=]() { m->theme = t; }));
			sub->addChild(new MenuSeparator);
			sub->addChild(createMenuItem("Use for new modules", "", [=]() {
				library().defaultTheme = m->theme;
				library().write();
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
		menu->addChild(createMenuItem("Start from a clean chain", "", [=]() {
			ParamSnapshot params;
			PatternChange* h = new PatternChange;
			params.take(m);
			h->moduleId = m->id;
			h->before.take(m);
			m->cleanChain();
			h->after.take(m);
			auto* all = params.diff(m, "clean Plexa chain");
			all->push(h);
			APP->history->push(all);
		}));
	}
};

Model* modelPlexa = createModel<Plexa, PlexaWidget>("Plexa");
