// Módulo completo contra libRack: audio, conectores, guardado y azar.
#include "../../src/plexa/Plexa.cpp"
Plugin* pluginInstance = nullptr;
typedef Plexa Q;
#define CHECK(c) do { if (!(c)) { std::printf("FALLO linea %d: %s\n", __LINE__, #c); return 1; } } while (0)
static long frameNow = 0;
static Module::ProcessArgs args() { Module::ProcessArgs a; a.sampleRate = 48000; a.sampleTime = 1.f / 48000; a.frame = frameNow++; return a; }
static float sawAt(long i) { return 10 * (i * 110 % 48000) / 48000.f - 5; }
static float top(Q& m, int n, bool input = true) {
	float t = 0;
	for (int i = 0; i < n; i++) {
		if (input) m.inputs[Q::LEFT_INPUT].setVoltage(sawAt(frameNow));
		m.process(args());
		t = std::max(t, std::max(std::fabs(m.outputs[Q::LEFT_OUTPUT].getVoltage()), std::fabs(m.outputs[Q::RIGHT_OUTPUT].getVoltage())));
	}
	return t;
}
static void plug(Q& m, int in, int channels = 1) { m.inputs[in].channels = channels; }
int main() {
	random::init();
	{ Q m; for (int i = 0; i < 6; i++) CHECK(m.params[Q::P1_PARAM + i].getValue() == FX[SLOT_DEFAULTS[i].fx].preset[0]); }
	{ Q m; for (auto& o : m.outputs) o.channels = 1; plug(m, Q::LEFT_INPUT);
	  float t = top(m, 48000 * 8); std::printf("pico de fábrica: %.1f V\n", t); CHECK(t > 2 && t < 14);
	  CHECK(m.outputs[Q::CURVES_OUTPUT].getChannels() == 6 && m.outputs[Q::SEND_OUTPUT].getChannels() == 2);
	  for (int i = 0; i < 6; i++) { float v = m.outputs[Q::CURVES_OUTPUT].getVoltage(i); CHECK(v >= -.01f && v <= 10.01f); } }
	// Cadena limpia: lo que entra sale, y una entrada mono llena los dos lados.
	{ Q m; for (auto& o : m.outputs) o.channels = 1; plug(m, Q::LEFT_INPUT); m.cleanChain(); top(m, 48000 * 6, false);
	  for (int i = 0; i < 4800; i++) { float v = sawAt(i); m.inputs[Q::LEFT_INPUT].setVoltage(v); m.process(args()); CHECK(std::fabs(m.outputs[Q::LEFT_OUTPUT].getVoltage() - v) < 1e-4f); CHECK(m.outputs[Q::LEFT_OUTPUT].getVoltage() == m.outputs[Q::RIGHT_OUTPUT].getVoltage()); }
	  plug(m, Q::LEFT_INPUT, 2); m.inputs[Q::LEFT_INPUT].setVoltage(1, 0); m.inputs[Q::LEFT_INPUT].setVoltage(-3, 1); m.process(args()); CHECK(std::fabs(m.outputs[Q::RIGHT_OUTPUT].getVoltage() + 3) < 1e-4f);
	  // La mezcla general a cero también deja pasar la señal.
	  m.params[Q::ON_PARAM].setValue(1); m.params[Q::MASTER_MIX_PARAM].setValue(0); top(m, 9600); CHECK(std::fabs(m.outputs[Q::LEFT_OUTPUT].getVoltage() - m.inputs[Q::LEFT_INPUT].getVoltage()) < 1e-3f); }
	// EXT: envía 2 canales, vuelve por RTN; sin cable en RTN deja pasar.
	{ Q m; for (auto& o : m.outputs) o.channels = 1; plug(m, Q::LEFT_INPUT); m.cleanChain(); m.loadFx(2, EXT); m.params[Q::ON_PARAM + 2].setValue(1);
	  for (int i = 0; i < 9600; i++) { m.inputs[Q::LEFT_INPUT].setVoltage(4); m.process(args()); }
	  CHECK(std::fabs(m.outputs[Q::SEND_OUTPUT].getVoltage(1) - 4) < .01f && std::fabs(m.outputs[Q::LEFT_OUTPUT].getVoltage() - 4) < .01f);
	  plug(m, Q::RETURN_INPUT, 2); m.inputs[Q::RETURN_INPUT].setVoltage(-2, 0); m.inputs[Q::RETURN_INPUT].setVoltage(1, 1);
	  for (int i = 0; i < 9600; i++) m.process(args());
	  CHECK(std::fabs(m.outputs[Q::LEFT_OUTPUT].getVoltage() + 2) < .01f && std::fabs(m.outputs[Q::RIGHT_OUTPUT].getVoltage() - 1) < .01f); }
	// GATE abre una ranura con los pasos vacíos; el CV mueve el destino elegido.
	{ Q m; for (auto& o : m.outputs) o.channels = 1; plug(m, Q::LEFT_INPUT); m.cleanChain(); m.loadFx(0, AMP); m.params[Q::P1_PARAM].setValue(0); m.params[Q::ON_PARAM].setValue(1); m.setRow(0, "00000000000000000000000000000000");
	  CHECK(top(m, 9600) > 4); plug(m, Q::GATE_INPUT); m.inputs[Q::GATE_INPUT].setVoltage(10); top(m, 4800); CHECK(top(m, 4800) < .01f);
	  plug(m, Q::CV_INPUT); m.inputs[Q::CV_INPUT].setVoltage(7.071f); top(m, 4800); float t = top(m, 4800); CHECK(t > 4.8f && t < 5.2f); }
	// VARY cambia el patrón, y con LOCK no.
	{ Q m; for (auto& o : m.outputs) o.channels = 1; m.params[Q::VARY_PARAM].setValue(.5f); plug(m, Q::VARY_INPUT); m.params[Q::LOCK_PARAM].setValue(1); auto fire = [&]() { m.inputs[Q::VARY_INPUT].setVoltage(0); m.process(args()); m.inputs[Q::VARY_INPUT].setVoltage(10); m.process(args()); };
	  fire(); CHECK(m.engine.pattern.flipped[0] == 0); m.params[Q::LOCK_PARAM].setValue(0); fire(); CHECK(m.engine.pattern.flipped[0] != 0); }
	// Guardar y cargar conserva todo.
	{ Q m, k; for (int i = 0; i < 6; i++) { m.setShape(i, factoryShapes()[i * 5 + 1].shape); m.grid[i] = 4 + i; m.engine.pattern.level[i][i * 5] = 35 + i; m.engine.pattern.flipped[i] = 0x80000001u + i; m.engine.pattern.locked[i] = i & 1; }
	  m.theme = 2; m.ppqn = 24; m.bpm = 133; m.snap = true; m.selected = 4;
	  json_t* j = m.dataToJson(); char* s = json_dumps(j, 0); json_decref(j); json_error_t e; j = json_loads(s, 0, &e); free(s); k.dataFromJson(j); json_decref(j);
	  for (int i = 0; i < 6; i++) { CHECK(k.activeShape(i) == m.activeShape(i) && k.grid[i] == m.grid[i]); for (int n = 0; n < 32; n++) CHECK(k.engine.pattern.level[i][n] == m.engine.pattern.level[i][n]); CHECK(k.engine.pattern.flipped[i] == m.engine.pattern.flipped[i] && k.engine.pattern.locked[i] == m.engine.pattern.locked[i]); }
	  CHECK(k.theme == 2 && k.ppqn == 24 && k.bpm == 133 && k.snap && k.selected == 4); }
	// Independent targets, effect recall, persistence, legacy migration and insertion.
	{ Q m;
	  Shape cutoff = shapeNamed("Saw up"), reso = shapeNamed("Triangle"), mix = shapeNamed("Square");
	  m.selectTarget(0, 0); m.setShape(0, cutoff); m.params[Q::DEPTH_PARAM].setValue(.65f);
	  m.selectTarget(0, 1); m.setShape(0, reso); m.params[Q::DEPTH_PARAM].setValue(-.4f);
	  m.selectTarget(0, 3); m.setShape(0, mix); m.params[Q::DEPTH_PARAM].setValue(.2f);
	  m.selectTarget(0, 0); CHECK(m.activeShape(0) == cutoff && m.params[Q::DEPTH_PARAM].getValue() == .65f);
	  m.loadFx(0, DRIVE); CHECK(m.params[Q::DEPTH_PARAM].getValue() == 0);
	  m.setShape(0, mix); m.params[Q::DEPTH_PARAM].setValue(.3f);
	  m.loadFx(0, FILTER); CHECK(m.activeShape(0) == cutoff && m.params[Q::DEPTH_PARAM].getValue() == .65f);
	  m.selectTarget(0, 1); CHECK(m.activeShape(0) == reso && m.params[Q::DEPTH_PARAM].getValue() == -.4f);
	  m.grid[0] = 12; m.engine.pattern.level[0][7] = 37; m.engine.pattern.locked[0] = true;
	  m.params[Q::JOIN_PARAM].setValue(CROSS);
	  EditSnapshot before, after; before.take(&m);
	  m.moveSlot(0, 5); after.take(&m);
	  CHECK(m.fxOf(5) == FILTER && m.fxOf(0) == DRIVE && m.selected == 5);
	  CHECK(m.activeShape(5) == reso && m.params[Q::DEPTH_PARAM + 5].getValue() == -.4f);
	  CHECK(m.grid[5] == 12 && m.engine.pattern.level[5][7] == 37 && m.engine.pattern.locked[5]);
	  CHECK(int(m.params[Q::JOIN_PARAM].getValue()) == CROSS);
	  before.apply(&m, after, true); CHECK(m.fxOf(0) == FILTER && m.banks[0] == before.banks[0]);
	  after.apply(&m, before, true); CHECK(m.fxOf(5) == FILTER && m.banks[5] == after.banks[5]);
	  Q restored;
	  for (int i = 0; i < Q::PARAMS_LEN; i++) restored.params[i].setValue(m.params[i].getValue());
	  json_t* j = m.dataToJson(); restored.dataFromJson(j);
	  CHECK(restored.banks[5] == m.banks[5]); restored.loadFx(5, DRIVE);
	  restored.selectTarget(5, 0); CHECK(restored.activeShape(5) == mix && restored.params[Q::DEPTH_PARAM+5].getValue() == .3f);
	  Q legacy;
	  for (int i = 0; i < Q::PARAMS_LEN; i++) legacy.params[i].setValue(m.params[i].getValue());
	  json_t* slots = json_object_get(j, "slots");
	  for (int i = 0; i < SLOTS; i++) json_object_del(json_array_get(slots, i), "curveBanks");
	  legacy.dataFromJson(j); json_decref(j);
	  CHECK(legacy.activeShape(5) == reso && legacy.params[Q::DEPTH_PARAM+5].getValue() == -.4f);
	  legacy.selectTarget(5, 0); CHECK(legacy.params[Q::DEPTH_PARAM+5].getValue() == 0);
	}
	// Un patch dañado no rompe nada.
	for (const char* s : {"{}", "{\"slots\":3}", "{\"slots\":[{\"points\":[1,null,[2]],\"steps\":[999,-4,\"x\"],\"variation\":-1},{\"grid\":-5}],\"theme\":77,\"bpm\":1e30,\"selected\":99}"}) {
		Q m; for (auto& o : m.outputs) o.channels = 1; json_error_t e; json_t* j = json_loads(s, 0, &e); CHECK(j); m.dataFromJson(j); json_decref(j); CHECK(std::isfinite(top(m, 4800)) && m.selected < 6); }
	// Cien módulos al azar: siempre suena algo y nunca se desboca.
	{ Q m; for (auto& o : m.outputs) o.channels = 1; plug(m, Q::LEFT_INPUT); float most = 0; int silent = 0, same = 0;
	  for (int k = 0; k < 100; k++) { Module::RandomizeEvent e; float mix = m.params[Q::MASTER_MIX_PARAM].getValue(); m.onRandomize(e); m.params[Q::MASTER_MIX_PARAM].setValue(mix); float t = top(m, 24000), change = 0; for (int i = 0; i < 24000; i++) { m.inputs[Q::LEFT_INPUT].setVoltage(sawAt(frameNow)); m.process(args()); change += std::fabs(m.outputs[Q::LEFT_OUTPUT].getVoltage() - m.inputs[Q::LEFT_INPUT].getVoltage()) / 24000; } same += change < .05f; most = std::max(most, t); silent += t < .3f; }
	  std::printf("azar: pico máximo %.1f V, mudos %d, sin cambio %d de 100\n", most, silent, same); CHECK(most < 60 && silent < 8 && same < 8); }
	// Los textos de los mandos.
	{ Q m; auto text = [&](int p) { return m.paramQuantities[p]->getString(); }; for (int fx = 0; fx < FX_COUNT; fx++) { m.loadFx(0, fx); std::printf("  %s | %s | %s\n", text(Q::P1_PARAM).c_str(), text(Q::P2_PARAM).c_str(), text(Q::P3_PARAM).c_str()); } }
	std::puts("Pruebas del módulo: OK");
}
