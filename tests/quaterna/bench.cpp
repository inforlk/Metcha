// CPU de Quaterna::process, en % de un núcleo a 44,1/48/96 kHz. Se enlaza con libRack.
#include "../../src/quaterna/Quaterna.cpp"
using namespace metcha_quaterna;
using namespace quaterna;
#include <chrono>
Plugin* pluginInstance = nullptr;
int main() {
	for (int sampleRate : {44100, 48000, 96000}) for (int scene = 0; scene < 6; scene++) {
		Quaterna m;
		for (int i = 0; i < 4; i++) {
			m.params[Quaterna::RATE_PARAM + i].setValue(.6f);
			m.lfo[i].shape.set(scene == 0 ? factoryShapes()[0].shape : defaultShape(i));
			if (scene >= 2) {
				m.params[Quaterna::SYNC_PARAM + i].setValue(1);
				m.params[Quaterna::SMOOTH_PARAM + i].setValue(.4f);
				m.params[Quaterna::RISE_PARAM + i].setValue(.4f);
			}
			if (scene == 3) m.lfo[i].shape.set(factoryShapes()[22].shape);
			if (scene >= 4) {
				std::vector<Point> points;
				for (int k = 0; k < MAX_POINTS; k++)
					points.emplace_back(float(k) / (MAX_POINTS - 1), float(k & 1), .35f, SMOOTH);
				m.lfo[i].shape.set(Shape(points));
				if (scene == 5) m.bypassed[i] = true;
			}
		}
		for (auto& o : m.outputs) o.channels = 1;
		if (scene >= 2) for (auto& in : m.inputs) in.channels = 1;
		Module::ProcessArgs a;
		a.sampleRate = sampleRate;
		a.sampleTime = 1.f / sampleRate;
		a.frame = 0;
		const int n = sampleRate * 5;
		float sink = 0;
		double best = 1e9;
		for (int r = 0; r < 3; r++) {
			auto t = std::chrono::steady_clock::now();
			for (int k = 0; k < n; k++) {
				if (scene >= 2) {
					for (int i = 0; i < 4; i++) {
						m.inputs[Quaterna::RATE_INPUT + i].setVoltage((k & 1023) * .001f);
						m.inputs[Quaterna::PHASE_INPUT + i].setVoltage((k & 4095) * .001f);
						m.inputs[Quaterna::DEPTH_INPUT + i].setVoltage(8);
					}
					m.inputs[Quaterna::ALL_DEPTH_INPUT].setVoltage(10);
					m.inputs[Quaterna::CLOCK_INPUT].setVoltage(k % (sampleRate / 2) < 100 ? 10 : 0);
				}
				m.process(a);
				sink += m.outputs[Quaterna::MIX_OUTPUT].getVoltage();
			}
			best = std::min(best, std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count());
		}
		std::printf("%d Hz escena %d: %.3f %% (%.0f ns/muestra) %g\n", sampleRate, scene, best / 5 * 100, best / n * 1e9, sink);
	}
}
