// Render de prueba del motor (sin Rack): WAVs + medida de CPU
#include "../src/GeminaEngine.hpp"
#include <chrono>
#include <cstdio>
#include <string>
using namespace gemina;
static void wav(const std::string& fn, const std::vector<float>& d, int sr) {
	FILE* f = fopen(fn.c_str(), "wb"); int n = d.size(), bytes = n * 2;
	auto w32 = [&](int v) { fwrite(&v, 4, 1, f); }; auto w16 = [&](short v) { fwrite(&v, 2, 1, f); };
	fwrite("RIFF", 1, 4, f); w32(36 + bytes); fwrite("WAVEfmt ", 1, 8, f); w32(16); w16(1); w16(1); w32(sr); w32(sr * 2); w16(2); w16(16);
	fwrite("data", 1, 4, f); w32(bytes);
	for (float x : d) { float y = std::max(-1.f, std::min(1.f, x / 8.f)); w16((short) (y * 32767)); }
	fclose(f);
}
int main(int argc, char** argv) {
	std::string dir = argc > 1 ? argv[1] : ".";
	const int sr = 48000;
	struct Demo { const char* name; Settings s; Controls c; int outSel; float modBRate; float shapeRate; };
	std::vector<Demo> demos;
	auto add = [&](const char* n, Settings s, Controls c, int outSel = 0, float mbr = 0, float shr = 0.1f) { demos.push_back({n, s, c, outSel, mbr, shr}); };
	{ Settings s; Controls c; c.coarse = -1; s.bank[0] = 0; add("1-basic-morph", s, c, 0, 0, 0.25f); }
	{ Settings s; Controls c; c.coarse = -1; s.bank[0] = 16; s.bank[1] = 4; c.intfm = 0.35f; c.ratio = 0.5f + 1 / 6.f; add("2-internal-fm", s, c); }
	{ Settings s; Controls c; c.coarse = -1; s.combo = CB_RING; s.bank[0] = 4; s.bank[1] = 20; c.ratio = 0.62f; add("3-mult", s, c); }
	{ Settings s; Controls c; c.coarse = -1; s.combo = CB_XOR; s.bank[0] = 0; s.bank[1] = 0; c.ratio = 0.53f; add("4-xor", s, c); }
	{ Settings s; Controls c; c.coarse = -2; s.chord = true; s.chordType = 25; s.detune = 35; s.drive = 40; s.bank[0] = 8; add("5-chord-maj7", s, c); }
	{ Settings s; Controls c; c.coarse = -1; s.intSync = true; s.sync = SY_HARD; s.bank[1] = 20; c.ratio = 0.7f; s.combo = CB_OSC1; add("6-osc2-sync", s, c, 1, 0, 0.1f); }
	{ Settings s; Controls c; c.coarse = -1; s.combo = CB_PONG; s.echo = 70; s.bank[0] = 28; s.bank[1] = 44; c.ratio = 0.58f; add("7-flip-echo", s, c); }
	{ Settings s; Controls c; c.coarse = -1; c.fold = 0.6f; s.bank[0] = 0; add("8-fold", s, c, 2); }
	{ Settings s; Controls c; c.coarse = -1; s.tilt = 70; s.bank[0] = 0; add("9-tilt", s, c); }
	{ Settings s; Controls c; c.coarse = -1; s.combo = CB_GLCH; s.bank[0] = 32; s.bank[1] = 36; c.ratio = 0.55f; add("10-bits", s, c); }
	{ Settings s; Controls c; c.coarse = -1.3f; s.bank[0] = 64; s.multi[0] = 0; add("11-strings", s, c, 0, 0, 0.12f); }
	{ Settings s; Controls c; c.coarse = -1; s.perc = true; s.decay = 62; s.bank[0] = 44; s.bank[1] = 16; s.combo = CB_RING; c.ratio = 0.62f; add("12-percussion", s, c); }
	{ Settings s; Controls c; c.coarse = -2; s.chord = true; s.chordType = 18; s.detune = 20; s.drive = 30; s.bank[0] = 64; add("13-string-chord", s, c, 0, 0, 0.08f); }
	{ Settings s; Controls c; c.coarse = -1; s.combo = CB_MIN; s.bank[0] = 0; s.bank[1] = 68; s.lfo = LFO_OSC2; c.ratio = 0.6f; add("14-low-waves", s, c, 0, 0, 0.15f); }
	for (auto& d : demos) {
		Engine e; e.setSampleRate(sr);
		std::vector<float> buf; int N = sr * 4;
		auto t0 = std::chrono::high_resolution_clock::now();
		for (int i = 0; i < N; i++) {
			Controls c = d.c; float t = (float) i / sr;
			c.shape1 = 0.5f - 0.5f * std::cos(2 * M_PI * d.shapeRate * t);
			c.shape2 = c.shape1;
			c.modB = d.modBRate > 0 ? std::sin(2 * M_PI * d.modBRate * t) : 0;
			// melodía simple
			static const float notes[8] = {0, 3 / 12.f, 7 / 12.f, 10 / 12.f, 12 / 12.f, 7 / 12.f, 5 / 12.f, 3 / 12.f};
			c.pitch1 = c.pitch2 = notes[(i / (sr / 2)) % 8];
			c.syncHigh = d.s.perc && (i % (sr / 4)) < 200;   // disparos a corcheas
			Out o = e.process(c, d.s);
			buf.push_back(d.outSel == 0 ? o.out1 : d.outSel == 1 ? o.out2 : o.fold);
		}
		double sec = std::chrono::duration<double>(std::chrono::high_resolution_clock::now() - t0).count();
		printf("%-16s cpu %.2f%% de tiempo real\n", d.name, sec / 4 * 100);
		wav(dir + "/" + d.name + ".wav", buf, sr);
	}
}
