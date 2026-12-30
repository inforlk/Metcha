#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace gemina {
// Four orthogonal feedback delay lines. Storage is allocated on sample-rate
// changes only; a mode change invalidates history in constant time.
struct Reverb {
	struct Ring {
		std::vector<float> data;
		int pos = 0, filled = 0;
		void init(int n) { data.assign(n, 0.f); reset(); }
		void reset() { pos = filled = 0; }
		struct Tap { int distance = 1; float fraction = 0.f; };
		Tap prepareTap(float delay) const {
			Tap t;
			t.distance = std::max(1, std::min(int(data.size()) - 2, int(delay)));
			t.fraction = delay - int(delay);
			return t;
		}
		float tap(const Tap& t) const {
			int d = t.distance;
			if (d > filled) return 0.f;
			int a = pos - d; if (a < 0) a += data.size();
			int b = a ? a - 1 : int(data.size()) - 1;
			float next = d < filled ? data[b] : 0.f;
			return data[a] + (next - data[a]) * t.fraction;
		}
		float tap(float delay) const { return tap(prepareTap(delay)); }
		void push(float v) {
			data[pos] = v;
			if (++pos == int(data.size())) pos = 0;
			if (filled < int(data.size())) ++filled;
		}
	};
	std::array<Ring, 4> lines;
	Ring pre, pitch;
	Ring::Tap fixedTaps[4], preTap;
	float sr = 48000.f, slew = 0.f, mix = 0.f, phase = 0.f;
	float low[4] = {}, delays[4] = {}, gain[4] = {}, damp = 0.f, preDelay = 0.f;
	int lastMode = -1, lastSize = -1, lastDecay = -1, lastDamp = -1, lastPre = -1;
	void init(float rate) {
		sr = rate;
		for (auto& line : lines) line.init(int(sr * .2f) + 4);
		pre.init(int(sr * .21f) + 4);
		pitch.init(int(sr * .065f) + 4);
		slew = 1.f - std::exp(-1.f / (.012f * sr));
		reset();
	}
	void reset() {
		for (auto& line : lines) line.reset();
		pre.reset(); pitch.reset();
		for (float& x : low) x = 0.f;
		mix = phase = 0.f;
		lastMode = -1;
	}
	float process(float x, int amount, int mode, int size, int decay, int damping, int predelay) {
		mix += (amount / 99.f - mix) * slew;
		if (amount == 0 && mix < 1e-5f) {
			if (lastMode != -1) reset();
			return x;
		}
		if (mode != lastMode || size != lastSize || decay != lastDecay || damping != lastDamp || predelay != lastPre) {
			const float lengths[] = {.0297f, .0371f, .0411f, .0533f};
			const float scale = (mode == 3 ? .65f : 1.5f) * (.5f + size / 99.f);
			const float rt = (mode == 3 ? .25f : .65f) + decay / 99.f * (mode == 3 ? 2.5f : 8.f);
			for (int i = 0; i < 4; ++i) {
				delays[i] = std::max(2.f, sr * lengths[i] * scale);
				fixedTaps[i] = lines[i].prepareTap(delays[i]);
				gain[i] = std::min(.985f, std::exp(-6.907755f * delays[i] / (rt * sr)));
			}
			const float hz = 1500.f + (99 - damping) / 99.f * 10500.f;
			damp = 1.f - std::exp(-6.2831853f * std::min(hz, sr * .45f) / sr);
			preDelay = sr * predelay / 1000.f;
			preTap = pre.prepareTap(preDelay);
			lastMode = mode; lastSize = size; lastDecay = decay; lastDamp = damping; lastPre = predelay;
		}
		float input = preDelay >= 1.f ? pre.tap(preTap) : x;
		pre.push(x);
		float v[4], sum = 0.f;
		for (int i = 0; i < 4; ++i) {
			low[i] += (lines[i].tap(fixedTaps[i]) - low[i]) * damp;
			if (std::abs(low[i]) < 1e-20f) low[i] = 0.f;
			v[i] = low[i]; sum += v[i];
		}
		float shimmer = 0.f;
		if (mode == 5) {
			// Two crossfaded falling delay taps produce a +1 octave shift.
			const float window = sr * .05f;
			float p2 = phase + .5f; if (p2 >= 1.f) p2 -= 1.f;
			float w = 1.f - std::abs(2.f * phase - 1.f);
			float w2 = 1.f - std::abs(2.f * p2 - 1.f);
			shimmer = .14f * (pitch.tap(2.f + (1.f - phase) * window) * w +
				pitch.tap(2.f + (1.f - p2) * window) * w2);
			pitch.push(sum * .5f);
			phase += 1.f / window; if (phase >= 1.f) phase -= 1.f;
		}
		for (int i = 0; i < 4; ++i) {
			float feedback = (v[i] - .5f * sum) * gain[i] * (mode == 5 ? .80f : 1.f);
			float in = (.5f * input + shimmer) * (i % 2 ? -1.f : 1.f);
			lines[i].push(std::max(-8.f, std::min(8.f, in + feedback)));
		}
		float wet = (v[0] - v[1] + v[2] - v[3]) * .5f;
		return x * (1.f - mix) + wet * mix;
	}
};
}
