// CPU de Plexa::process, en % de un núcleo a 48 kHz. Se enlaza con libRack.
#include "../../src/plexa/Plexa.cpp"
#include <chrono>
#include <xmmintrin.h>
Plugin* pluginInstance = nullptr;
static float measure(Plexa& m, int seconds = 4) {
	for (auto& o : m.outputs) o.channels = 1;
	m.inputs[Plexa::LEFT_INPUT].channels = m.inputs[Plexa::RIGHT_INPUT].channels = 1;
	Module::ProcessArgs a; a.sampleRate = 48000; a.sampleTime = 1.f / 48000; a.frame = 0;
	int n = 48000 * seconds; double best = 1e9;
	for (int r = 0; r < 3; r++) {
		auto t = std::chrono::steady_clock::now();
		for (int k = 0; k < n; k++) {
			m.inputs[Plexa::LEFT_INPUT].setVoltage((k * 110 % 48000) / 4800.f - 5); m.inputs[Plexa::RIGHT_INPUT].setVoltage((k * 111 % 48000) / 4800.f - 5);
			m.process(a);
		}
		best = std::min(best, std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count());
	}
	return best / seconds * 100;
}
int main() {
	_mm_setcsr(_mm_getcsr() | 0x8040);
	{ Plexa m; m.cleanChain(); measure(m, 8); std::printf("todo apagado   %.2f %%\n", measure(m)); }
	{ Plexa m; std::printf("de fábrica     %.2f %%\n", measure(m, 8)); }
	{ Plexa m; m.cleanChain(); measure(m, 8); float base = measure(m);
	  for (int f = 0; f < FX_COUNT; f++) { m.loadFx(0, f); m.params[Plexa::ON_PARAM].setValue(1); std::printf("  + %-8s %.2f %%\n", FX[f].name, measure(m, 2) - base); } }
	{ Plexa m; m.cleanChain(); int heavy[] = {REVERB, DRIVE, REVERB, DRIVE, PITCH, REVERB}; for (int i = 0; i < 6; i++) { m.loadFx(i, heavy[i]); m.params[Plexa::ON_PARAM + i].setValue(1); } std::printf("peor caso      %.2f %%\n", measure(m)); }
}
