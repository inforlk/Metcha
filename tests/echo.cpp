#include "../src/GeminaEngine.hpp"
#include <cassert>
#include <cstdio>

using namespace gemina;

static bool near(float a, float b, float epsilon = 0.001f) {
	return std::fabs(a - b) < epsilon;
}

int main() {
	for (int rate : {44100, 48000, 96000, 192000}) {
		EchoClock clock;
		clock.setSampleRate(rate);
		const int interval = rate / 4;
		clock.tick(true, true);
		assert(clock.seconds == 0.f);
		for (int i = 1; i < interval; ++i) clock.tick(true, false);
		clock.tick(true, true);
		assert(near(clock.seconds, .25f));
		for (int i = 0; i <= 3 * interval; ++i) clock.tick(true, false);
		assert(clock.seconds == 0.f);
		clock.tick(true, true);
		for (int i = 1; i < interval; ++i) clock.tick(true, false);
		clock.tick(true, true);
		assert(near(clock.seconds, .25f));
		clock.tick(false, false);
		assert(!clock.seen && clock.seconds == 0.f);
		clock.tick(true, true);
		clock.tick(true, true);
		assert(clock.seconds == 0.f);

		Engine e;
		e.setSampleRate(rate);
		Settings s;
		Controls c;
		c.echoClockPeriod = 0.25f;
		for (int timing = ECHO_OSC2; timing < ECHO_TIMINGS; ++timing) {
			s.echoTiming = timing;
			const float expected = timing ? rate * .25f * ECHO_CLOCK_RATIOS[timing] : rate / 100.f;
			assert(near(e.echoTarget(100.f, c, s), expected));
		}
		c.echoClockPeriod = 8.f;
		assert(e.echoTarget(100.f, c, s) == float(e.dl.size())-3.f);
		c.echoClockPeriod = 0.f;
		assert(near(e.echoTarget(100.f, c, s), rate / 100.f));
	}

	// Impulse tests isolate the delay from oscillators and envelope.
	for (int mode : {ECHO_CLEAN, ECHO_AMBIENT}) {
		Engine e;
		Settings s;
		s.echoMode = mode;
		s.echoFeedback = 0;
		e.dTime = 240.f;
		e.resetModernEcho(mode);
		for (int i = 0; i < 10000; ++i) e.modernEcho(0.f, 99, s);
		for (int i = 0; i < 960; ++i) {
			float expected = 0.f;
			if (mode == ECHO_CLEAN && i == 240) expected = 1.f;
			if (mode == ECHO_AMBIENT) {
				if (i == 120) expected = .30f;
				if (i == 180) expected = .25f;
				if (i == 240) expected = .45f;
			}
			assert(near(e.modernEcho(i == 0 ? 1.f : 0.f, 99, s), expected));
		}
		// 0 amount is exact dry and preserves the ring's history.
		e.resetModernEcho(mode);
		for (int i = 0; i < 300; ++i) assert(e.modernEcho(.123f, 0, s) == .123f);
		assert(e.dl[(e.dw + int(e.dl.size()) - 1) % e.dl.size()] == .123f);
	}
	float repeat[2] = {};
	for (int index = 0; index < 2; ++index) {
		Engine e;
		Settings s;
		s.echoMode = ECHO_CLEAN;
		s.echoFeedback = index ? 85 : 25;
		e.dTime = 240.f;
		for (int i = 0; i < 12000; ++i) e.modernEcho(0.f, 99, s);
		for (int i = 0; i < 1000; ++i) {
			float x = e.modernEcho(i == 0 ? 1.f : 0.f, 99, s);
			if (i >= 480 && i < 500) repeat[index] += x*x;
		}
	}
	assert(repeat[1] > repeat[0] * 4.f);

	// Full synthesis, all oversampling modes, with and without CHORD.
	// Drive the feedback to its maximum and vary clock timing and echo
	// modes; all outputs must remain finite and within the existing rails.
	for (int q : {ECO, NORMAL, ULTRA}) for (bool chord : {false, true}) {
		Engine e;
		Settings s;
		Controls c;
		e.setQuality(q);
		s.chord = chord;
		s.perc = true;
		s.decay = 0;
		s.sync = SY_OFF;
		s.echo = 99;
		s.echoTiming = ECHO_CLOCK_ONE;
		s.echoFeedback = 95;
		c.echoClockPeriod = .12f;
		float tails[3] = {};
		for (int mode = ECHO_CLASSIC; mode < ECHO_MODES; ++mode) {
			e.setSampleRate(48000);
			s.echoMode = mode;
			for (int i = 0; i < 32000; ++i) {
				c.syncHigh = i >= 10000 && i < 10004;
				auto o = e.process(c, s);
				for (float x : {o.out1, o.out2, o.pulse, o.fold}) assert(std::isfinite(x) && std::fabs(x) <= 12.f);
				if (i >= 14500 && i < 28000) tails[mode] += o.out1 * o.out1;
			}
		}
		assert(tails[ECHO_CLEAN] > tails[ECHO_CLASSIC] + .001f);
		assert(tails[ECHO_AMBIENT] > tails[ECHO_CLASSIC] + .001f);
		const auto* ring = e.dl.data();
		for (int i = 0; i < 20000; ++i) {
			s.echoMode = i / 2000 % ECHO_MODES;
			s.echoTiming = i / 1000 % ECHO_TIMINGS;
			s.echo = i / 25 % 100;
			c.echoClockPeriod = i % 1000 < 500 ? .02f : 0.f;
			c.pitch2 = std::sin(i * .02f) * 4.f;
			auto o = e.process(c, s);
			assert(std::isfinite(o.out1) && std::fabs(o.out1) <= 7.81f);
		}
		assert(e.dl.data() == ring);
	}
	std::puts("PASS: ECHO impulse taps, feedback, dry bypass, clock acquisition/fallback, percussion tails, all qualities, CHORD, dynamic changes and buffer reuse");
}
