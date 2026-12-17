#include "../src/GeminaEngine.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
using namespace gemina;

int main() {
	tables();
	Engine e;
	Settings s;
	Controls c;
	s.bank[1] = 0;
	for (int rate : {44100, 48000, 96000, 192000}) {
		e.setSampleRate(rate);
		for (int q : {0, 1, 2, 0}) {
			e.setQuality(q);
			assert(e.osr == rate * (2 << q));
			c.fold = 0.6f;
			float peak = 0;
			for (int i = 0; i < 2048; ++i) {
				Out o = e.process(c, s);
				assert(std::isfinite(o.fold) && std::isfinite(o.out1) && std::isfinite(o.out2));
				if (i > 1200) peak = std::max(peak, std::fabs(o.fold));
			}
			assert(peak > 1);
			double start = e.ph2;
			for (int i = 0; i < 100; ++i) e.process(c,s);
			assert(std::fabs(e.ph2 - std::fmod(start + 100.0*C4/rate, 1.0)) < 1e-5);
			Out before = e.previous;
			e.smoothChange();
			s.bank[0] = 1 - s.bank[0];
			Out after = e.process(c,s);
			assert(before.out1 == after.out1 && before.fold == after.fold);
			assert(e.banks[0].mix == 0.f);
			c.fold = 0;
			for (int i = 0; i < 1100; ++i) e.process(c,s);
			assert(e.previous.fold == 0 && e.banks[0].mix == 1.f);
		}
	}
	std::puts("PASS: quality switching, pitch, bank fades, preset ramp, fold tail");
}
