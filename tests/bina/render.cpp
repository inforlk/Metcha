// Ejemplos de audio (sin Rack): las curvas de Bina moviendo una sierra, un filtro y un volumen.
#include "../../src/bina/Engine.hpp"
#include <cstdint>
#include <cstdio>
using namespace bina;

static bool wav(const std::string& name, const std::vector<float>& d, int sr) {
	FILE* f = std::fopen(name.c_str(), "wb");
	if (!f) return false;
	uint32_t bytes = d.size() * 2;
	auto w32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
	auto w16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
	std::fwrite("RIFF", 1, 4, f); w32(36 + bytes); std::fwrite("WAVEfmt ", 1, 8, f);
	w32(16); w16(1); w16(1); w32(sr); w32(sr * 2); w16(2); w16(16);
	std::fwrite("data", 1, 4, f); w32(bytes);
	for (float x : d) w16(uint16_t(int16_t(clampf(x, -1, 1) * 32767)));
	return std::fclose(f) == 0;
}
static Shape preset(const char* name) {
	for (const auto& s : factoryShapes()) if (std::string(s.name) == name) return s.shape;
	std::fprintf(stderr, "No existe la forma %s\n", name);
	std::exit(1);
}
// Una curva y su duración en negras.
struct Mod { const char* shape; double beats; float amount; };

int main(int argc, char** argv) {
	std::string dir = argc > 1 ? argv[1] : ".";
	const int sr = 48000;
	// El primer LFO mueve el filtro (o la afinación, con el filtro fijo) y el segundo, el volumen.
	struct Demo { const char* name; float hz; Mod first, level; float fixedCutoff; };
	const Demo demos[] = {
		{"1-double-pluck", 55, {"Double pluck", 2, 5.5f}, {"Pluck", 1, 1}, 0},
		{"2-zigzag-steps", 55, {"Zigzag 8", 4, 2}, {"ADSR", .5, 1}, 3.5f},
		{"3-bounce", 82.4f, {"Bounce", 4, 5}, {"Bounce", 4, 1}, 0},
		{"4-trance-gate", 110, {"Parabola", 16, 4.5f}, {"Trance gate", 4, 1}, 0},
		{"5-sidechain", 65.4f, {"Triangle", 8, 3}, {"Sidechain", 1, 1}, 0},
	};
	for (const auto& d : demos) {
		Lfo lfo[2];
		Lfo::Controls c[2];
		const Mod mods[] = {d.first, d.level};
		for (int i = 0; i < 2; i++) {
			lfo[i].shape.set(preset(mods[i].shape));
			c[i].sync = true;
			c[i].cycleBeats = mods[i].beats;
			c[i].smooth = 1 - std::exp(-1.f / (sr * .0015f));
		}
		BeatClock clock;
		std::vector<float> out(sr * 8);
		float phase = 0, low = 0, band = 0;
		for (size_t n = 0; n < out.size(); n++) {
			clock.step(1. / sr, false, false, 1, 120, false);
			float v[2];
			bool end;
			for (int i = 0; i < 2; i++) v[i] = lfo[i].step(c[i], clock, 1, false, false, end) * mods[i].amount;
			float pitch = d.fixedCutoff > 0 ? v[0] : 0, cutoff = d.fixedCutoff > 0 ? d.fixedCutoff : v[0];
			float dt = d.hz * std::round(std::exp2(pitch) * 1000) / 1000 / sr;
			phase += dt;
			if (phase >= 1) phase -= 1;
			// Sierra con polyBLEP y filtro de estado variable resonante.
			float saw = 2 * phase - 1;
			if (phase < dt) { float t = phase / dt; saw -= t + t - t * t - 1; }
			else if (phase > 1 - dt) { float t = (phase - 1) / dt; saw -= t * t + t + t + 1; }
			float g = std::tan(3.14159265f * std::min(100 * std::exp2(cutoff), 16000.f) / sr), k = .5f;
			float high = (saw - (k + g) * band - low) / (1 + g * (g + k));
			float b = band + g * high, l = low + g * b;
			band = b + g * high;
			low = l + g * b;
			float fade = std::min(1.f, (out.size() - n) / float(sr / 10));
			out[n] = .35f * l * v[1] * fade;
		}
		if (!wav(dir + "/" + d.name + ".wav", out, sr)) return 1;
		std::printf("%s.wav\n", d.name);
	}
}
