#include "../src/GeminaEngine.hpp"
#include "../src/GeminaStep.hpp"
#include <cassert>
#include <cstdio>

using namespace gemina;

int main() {
	for (int lo = 0; lo < 64; ++lo) {
		for (int hi = lo; hi < 64; ++hi) {
			for (int initial : {-1, 1}) {
				int dir = initial, slot = lo;
				for (int i = 0; i < 130; ++i) {
					int next = bounceSlot(slot, lo, hi, dir);
					assert(next >= lo && next <= hi);
					assert(std::abs(next - slot) == (lo != hi));
					if (i == hi - lo - 1) assert(next == hi);
					slot = next;
				}
			}
		}
	}
	Engine e;
	Settings s;
	Controls c;
	s.echo = 80;
	for (int rate : {192000, 96000, 48000, 44100}) {
		e.dw = (int)e.dl.size() - 1;
		e.dTime = e.dw - 2;
		e.setSampleRate(rate);
		assert(e.dw == 0 && e.dTime < e.dl.size());
		for (int i = 0; i < 1024; ++i) assert(std::isfinite(e.process(c, s).out1));
	}
	s.quant = true;
	c.pitch2 = 2;
	for (int mode = 0; mode < 4; ++mode) {
		s.lfo = mode;
		for (int i = 0; i < 16; ++i) {
			c.ratio = i / 15.f;
			e.ph2 = 0;
			e.process(c, s);
			double frequency = e.ph2 * e.sr;
			double expected = C4 * 4 * QRATIO[i] / ((mode == LFO_OSC2 || mode == LFO_BOTH) ? 128 : 1);
			assert(std::fabs(frequency - expected) < 0.001);
		}
	}
	s = Settings();
	c = Controls();
	c.intfm = 1;
	c.ratio = 1;
	c.shape1 = 3.f / 7;
	c.pitch1 = c.pitch2 = 2;
	double power = 0;
	for (int i = 0; i < 44100; ++i) {
		float sample = e.process(c, s).out1;
		assert(std::isfinite(sample));
		if (i > 1000) power += sample * sample;
	}
	assert(power > 1);
	std::puts("PASS: bounce, sample rate, quantized pitch/LFO, high FM");
}
