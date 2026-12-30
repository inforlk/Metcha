#include "plugin.hpp"
#include "Preferences.hpp"
Plugin* pluginInstance;
void init(Plugin* p) {
	pluginInstance = p;
	loadGeminaPreferences();
	p->addModel(modelMetchaGemina);
	p->addModel(modelQuaterna);
	p->addModel(modelBina);
	p->addModel(modelPlexa);
}
