// Ejemplos de audio (WAV) con el motor de Plexa: un ritmo sintético, limpio y con efectos.
#include "../../src/plexa/Engine.hpp"
#include <cstdio>
#include <string>
#include <vector>
using namespace plexa;
static const int SR = 48000;
static uint32_t rs = 77;
static float noise() { rs = rs * 1664525u + 1013904223u; return (rs >> 8) / 8388608.f - 1; }
static void save(const std::string& path, const std::vector<float>& v) {
	FILE* f = std::fopen(path.c_str(), "wb");
	auto u32 = [&](uint32_t x) { std::fwrite(&x, 4, 1, f); }; auto u16 = [&](uint16_t x) { std::fwrite(&x, 2, 1, f); };
	uint32_t bytes = v.size() * 2;
	std::fputs("RIFF", f); u32(36 + bytes); std::fputs("WAVEfmt ", f); u32(16); u16(1); u16(2); u32(SR); u32(SR * 4); u16(4); u16(16); std::fputs("data", f); u32(bytes);
	for (float x : v) u16((uint16_t) (int16_t) std::lround(std::max(-1.f, std::min(1.f, x)) * 32767));
	std::fclose(f);
}
// Dos compases a 120 BPM: bombo, caja, platos y bajo. ±1 = ±5 V.
static void groove(std::vector<float>& l, std::vector<float>& r) {
	const int six = SR / 8, n = six * 32;
	l.assign(n * 2, 0); r = l;
	const char *kick = "1000001000100000", *snare = "0000100000001001", *hat = "1011101110111011";
	const int notes[] = {33, 0, 33, 45, 0, 33, 0, 36, 33, 0, 40, 0, 38, 0, 36, 31};
	for (int s = 0; s < 64; s++) {
		int k = s % 16, at = s * six;
		double p = 0, q = 0; float lp = 0, hp = 0;
		for (int i = 0; i < SR / 3 && at + i < (int) l.size(); i++) {
			float t = float(i) / SR, a = 0, b = 0;
			if (kick[k] == '1') { p += (48 + 140 * std::exp(-t * 32)) / SR; a += .85f * std::sin(2 * M_PI * p) * std::exp(-t * 9); }
			float z = noise(); hp += .35f * (z - hp);
			if (snare[k] == '1') a += (.33f * (z - hp * .5f) + .3f * std::sin(2 * M_PI * 190 * t)) * std::exp(-t * 17);
			if (hat[k] == '1') { float h = (z - hp) * .16f * std::exp(-t * (k % 4 == 2 ? 22 : 60)); a += h * .7f; b += h * .6f; }
			if (notes[k] && i < six * 1.6) { q += 440 * std::exp2((notes[k] - 69) / 12.) / SR; float saw = 2 * (q - std::floor(q)) - 1; lp += (.04f + .25f * std::exp(-t * 14)) * (saw - lp); a += .42f * lp * std::min(1.f, (six * 1.6f - i) / 500); }
			l[at + i] += a; r[at + i] += a - b;
		}
	}
}
struct Setup { int fx, path, mode; float p[3], depth, mix, rate; int target; const char* curve; const char* steps; };
static void render(const std::string& path, const Setup* s, const int* join, float swing = .5f) {
	Engine e; e.setSampleRate(SR); e.set.swing = swing;
	for (int i = 0; i < SLOTS; i++) {
		auto& t = e.slot[i].set; t.fx = s[i].fx; t.path = s[i].path; t.mode = s[i].mode; for (int k = 0; k < 3; k++) t.p[k] = s[i].p[k];
		t.depth = s[i].depth; t.mix = s[i].mix; t.rate = s[i].rate; t.target = s[i].target; t.on = s[i].steps[0] != '-';
		e.slot[i].fx.setType(t.fx); e.slot[i].shape.set(shapeNamed(s[i].curve));
		if (t.on) for (int k = 0; k < MAX_STEPS; k++) e.pattern.level[i][k] = s[i].steps[k % std::string(s[i].steps).size()] == '1' ? 100 : 0;
		if (i < 5) e.set.join[i] = join[i];
	}
	std::vector<float> l, r, out; groove(l, r);
	float top = 0; double sum = 0;
	for (size_t i = 0; i < l.size(); i++) { float a, b; e.process(l[i], r[i], all(0), false, false, &a, &b); a *= .7f; b *= .7f; out.push_back(a); out.push_back(b); top = std::max(top, std::max(std::fabs(a), std::fabs(b))); sum += a * a; }
	if (top > .97f) for (auto& x : out) x *= .97f / top;
	std::printf("%-34s pico %.2f  rms %.3f\n", path.c_str(), top, std::sqrt(sum / l.size()));
	save(path, out);
}
int main(int, char** argv) {
	std::string d = std::string(argv[1]) + "/";
	const float BAR = 3 / 16.f, HALF = 5 / 16.f, QUARTER = 8 / 16.f, EIGHTH = 11 / 16.f;
	const int straight[5] = {}, braid[5] = {0, 1, 0, 1, 0}, blend[5] = {0, 0, 2, 0, 0};
	const Setup off = {AMP, 2, 0, {.7071f, .5f, .5f}, 0, 1, .5f, 0, "Sine", "-"};
	{ Setup s[] = {off, off, off, off, off, off}; render(d + "0-dry-beat.wav", s, straight); }
	{ Setup s[] = {{FILTER, 2, SYNC, {.45f, .5f, 0}, .5f, 1, BAR, 0, "Sine", "1"}, {DRIVE, 0, TRIG, {.45f, .5f, .4f}, .25f, .7f, EIGHTH, 0, "Saw down", "10001000100010001000100010001010"},
		{CRUSH, 1, SYNC, {.6f, .5f, 0}, -.3f, .8f, HALF, 1, "Triangle", "00110000001100000011000000110011"}, {STUTTER, 2, TRIG, {3 / 11.f, .5f, 0}, 0, 1, HALF, 0, "Sine", "00000000000000110000000000001111"},
		{DELAY, 1, SYNC, {6 / 11.f, .5f, .4f}, 0, .5f, BAR, 0, "Sine", "00000010000000100000001000000010"}, {REVERB, 2, SYNC, {.5f, .45f, .4f}, 0, .3f, BAR, 0, "Sine", "1"}}; render(d + "1-factory-braid.wav", s, braid); }
	{ Setup s[] = {{STUTTER, 2, TRIG, {6 / 11.f, .5f, .3f}, -.45f, 1, HALF, 0, "Saw up", "00000000000011110000000011111111"}, {PITCH, 1, SYNC, {.5f, .4f, 0}, .25f, 1, HALF, 0, "Stairs up 4", "1"},
		{COMB, 1, SYNC, {.45f, .9f, .4f}, .2f, .5f, QUARTER, 0, "Zigzag 8", "0010001000100010"}, off, {DELAY, 1, SYNC, {3 / 11.f, .55f, .7f}, 0, .4f, BAR, 0, "Sine", "0001000000010010"}, {AMP, 2, SYNC, {.7071f, .5f, .5f}, .6f, 1, QUARTER, 1, "Triangle", "0010001000100010"}}; render(d + "2-stutter-and-pitch.wav", s, blend); }
	{ Setup s[] = {{FORMANT, 0, SYNC, {0, .5f, .6f}, 1, .9f, HALF, 0, "Triangle", "1"}, {DRIVE, 0, SYNC, {.55f, .45f, .6f}, 0, 1, BAR, 0, "Sine", "1"}, {PHASER, 1, SYNC, {.4f, .7f, .4f}, .3f, .6f, BAR, 0, "Sine", "1"},
		{AMP, 0, SYNC, {0, .5f, .7f}, .7f, 1, QUARTER, 0, "Sidechain", "1"}, off, {REVERB, 1, SYNC, {.7f, .6f, .3f}, 0, .4f, BAR, 0, "Sine", "0000100000001000"}}; render(d + "3-vowels-and-pump.wav", s, straight); }
}
