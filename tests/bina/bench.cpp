// CPU de Bina::process, en % de un núcleo a 48 kHz. Se enlaza con libRack.
#include "../../src/bina/Bina.cpp"
using namespace metcha_bina;
using namespace bina;
#include <chrono>
Plugin* pluginInstance = nullptr;
int main() {
	for (int scene = 0; scene < 4; scene++) {
		Bina m;
		for (int i = 0; i < 2; i++) {
			m.params[Bina::RATE_PARAM + i].setValue(.6f);
			m.lfo[i].shape.set(scene == 0 ? factoryShapes()[0].shape : defaultShape(i));
			if (scene >= 2) {
				m.params[Bina::SYNC_PARAM + i].setValue(1);
				m.params[Bina::SMOOTH_PARAM + i].setValue(.4f);
				m.params[Bina::RISE_PARAM + i].setValue(.4f);
			}
			if (scene == 3) m.lfo[i].shape.set(factoryShapes()[22].shape);
		}
		for (auto& o : m.outputs) o.channels = 1;
		if (scene >= 2) for (auto& in : m.inputs) in.channels = 1;
		Module::ProcessArgs a;
		a.sampleRate = 48000;
		a.sampleTime = 1.f / 48000;
		a.frame = 0;
		const int n = 48000 * 20;
		float sink = 0;
		double best = 1e9;
		for (int r = 0; r < 3; r++) {
			auto t = std::chrono::steady_clock::now();
			for (int k = 0; k < n; k++) {
				if (scene >= 2) {
					for (int i = 0; i < 2; i++) {
						m.inputs[Bina::RATE_INPUT + i].setVoltage((k & 1023) * .001f);
						m.inputs[Bina::PHASE_INPUT + i].setVoltage((k & 4095) * .001f);
						m.inputs[Bina::DEPTH_INPUT + i].setVoltage(8);
					}
					m.inputs[Bina::ALL_DEPTH_INPUT].setVoltage(10);
					m.inputs[Bina::CLOCK_INPUT].setVoltage(k % 24000 < 100 ? 10 : 0);
				}
				m.process(a);
				sink += m.outputs[Bina::MIX_OUTPUT].getVoltage();
			}
			best = std::min(best, std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count());
		}
		std::printf("escena %d: %.3f %% (%.0f ns/muestra) %g\n", scene, best / 20 * 100, best / n * 1e9, sink);
	}
}
