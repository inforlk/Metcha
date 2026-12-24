// Módulo completo contra libRack: salidas, CV, reloj, guardado.
#include "../../src/quaterna/Quaterna.cpp"
using namespace metcha_quaterna;
using namespace quaterna;
Plugin* pluginInstance = nullptr;
typedef Quaterna Q;
#define CHECK(c) do { if (!(c)) { std::printf("FALLO linea %d: %s\n", __LINE__, #c); return 1; } } while (0)
struct Range { float lo = 1e9, hi = -1e9; };
static Range run(Q& m, int n, int out) {
	Module::ProcessArgs a;
	a.sampleRate = 48000; a.sampleTime = 1.f / 48000; a.frame = 0;
	Range r;
	for (int i = 0; i < n; i++) {
		m.process(a);
		float v = m.outputs[out].getVoltage();
		r.lo = std::min(r.lo, v); r.hi = std::max(r.hi, v);
	}
	return r;
}
static bool near(float a, float b, float e = .02f) { return std::fabs(a - b) < e; }
int main() {
	{ Q m; for (auto& o : m.outputs) o.channels = 1;
	  Range r = run(m, 48000, Q::OUT_OUTPUT); CHECK(near(r.lo, 0) && near(r.hi, 10));
	  m.bipolar[0] = true; r = run(m, 48000, Q::OUT_OUTPUT); CHECK(near(r.lo, -5) && near(r.hi, 5));
	  m.params[Q::DEPTH_PARAM].setValue(.5f); r = run(m, 48000, Q::OUT_OUTPUT); CHECK(near(r.lo, -2.5f) && near(r.hi, 2.5f));
	  m.bipolar[0] = false; m.params[Q::DEPTH_PARAM].setValue(-1); r = run(m, 48000, Q::OUT_OUTPUT); CHECK(near(r.lo, 0) && near(r.hi, 10));
	  m.params[Q::DEPTH_PARAM].setValue(1); m.inputs[Q::DEPTH_INPUT].channels = 1; m.inputs[Q::DEPTH_INPUT].setVoltage(2);
	  r = run(m, 48000, Q::OUT_OUTPUT); CHECK(near(r.lo, 0) && near(r.hi, 2));
	  CHECK(m.outputs[Q::POLY_OUTPUT].getChannels() == 4);
	  CHECK(near(m.outputs[Q::POLY_OUTPUT].getVoltage(2), m.outputs[Q::OUT_OUTPUT + 2].getVoltage(), 1e-6)); }
	// Bypass: 0 V y sin pulsos; MIX solo cuenta los activos. CV en RISE y SMOOTH.
	{ Q m; for (auto& o : m.outputs) o.channels = 1; m.bypassed[0] = true;
	  Range r = run(m, 96000, Q::OUT_OUTPUT); CHECK(r.lo == 0 && r.hi == 0); r = run(m, 96000, Q::END_OUTPUT); CHECK(r.hi == 0);
	  for (int i = 1; i < 4; i++) m.bypassed[i] = i != 2; run(m, 1000, 0);
	  CHECK(near(m.outputs[Q::MIX_OUTPUT].getVoltage(), m.outputs[Q::OUT_OUTPUT + 2].getVoltage(), 1e-5));
	  m.bypassed[2] = true; r = run(m, 1000, Q::MIX_OUTPUT); CHECK(r.lo == 0 && r.hi == 0);
	  m.inputs[Q::RISE_INPUT].channels = m.inputs[Q::SMOOTH_INPUT].channels = 1; m.inputs[Q::RISE_INPUT].setVoltage(10); m.inputs[Q::SMOOTH_INPUT].setVoltage(5);
	  run(m, 32, 0); CHECK(near(m.controls[0].riseStep * 480000, 1, .01f)); CHECK(m.controls[0].smooth < .01f && m.controls[1].smooth == 1); }
	// 1 V/oct dobla la frecuencia; END da un pulso por ciclo.
	{ Q m; for (auto& o : m.outputs) o.channels = 1; m.inputs[Q::RATE_INPUT].channels = 1; m.inputs[Q::RATE_INPUT].setVoltage(3);
	  Module::ProcessArgs a; a.sampleRate = 48000; a.sampleTime = 1.f / 48000; a.frame = 0; int ends = 0; float last = 0;
	  for (int i = 0; i < 96000 + 100; i++) { m.process(a); float v = m.outputs[Q::END_OUTPUT].getVoltage(); ends += v > last; last = v; }
	  CHECK(ends == 16); }
	// Connected RATE CV is refreshed in four samples, including between control updates.
	{ Q m; m.inputs[Q::RATE_INPUT].channels = 1; run(m, 1, 0);
	  m.inputs[Q::RATE_INPUT].setVoltage(1); run(m, 4, 0);
	  CHECK(near(m.shownHz[0], 2.f, .001f)); }
	// Bypassing during an END pulse must mute it immediately.
	{ Q m; for (auto& o : m.outputs) o.channels = 1;
	  m.endPulse[0].trigger(.001f); m.bypassed[0] = true; run(m, 1, 0);
	  CHECK(m.outputs[Q::END_OUTPUT].getVoltage() == 0.f);
	  m.bypassed[0] = false; run(m, 1, 0);
	  CHECK(m.outputs[Q::END_OUTPUT].getVoltage() == 0.f); }
	// Guardar y cargar conserva todo.
	{ Q m, k; for (int i = 0; i < 4; i++) { m.setShape(i, factoryShapes()[i * 7 + 1].shape); m.bipolar[i] = i & 1; m.bypassed[i] = i > 1; m.grid[i] = GRIDS[i + 3]; }
	  m.theme = 2; m.ppqn = 24; m.bpm = 133; m.snap = true;
	  json_t* j = m.dataToJson(); char* s = json_dumps(j, 0); json_decref(j); json_error_t e; j = json_loads(s, 0, &e); free(s); k.dataFromJson(j); json_decref(j);
	  for (int i = 0; i < 4; i++) { CHECK(k.shapes[i] == m.shapes[i]); CHECK(k.bipolar[i] == m.bipolar[i] && k.bypassed[i] == m.bypassed[i] && k.grid[i] == m.grid[i]); }
	  CHECK(k.theme == 2 && k.ppqn == 24 && k.bpm == 133 && k.snap);
	  run(k, 64, 0); CHECK(k.lfo[3].shape.n == (int) m.shapes[3].p.size()); }
	// Un patch dañado no rompe nada.
	for (const char* s : {"{}", "{\"lfos\":3}", "{\"lfos\":[{\"points\":[1,null,[2]]},{\"points\":[[0,\"a\"],[9,9,9,9]],\"grid\":-5}],\"theme\":77,\"bpm\":1e30}"}) {
		Q m; json_error_t e; json_t* j = json_loads(s, 0, &e); CHECK(j); m.dataFromJson(j); json_decref(j); Range r = run(m, 1000, 0); CHECK(std::isfinite(r.lo) && std::isfinite(r.hi)); }
	std::puts("Pruebas del módulo: OK");
}
