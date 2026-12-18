#include "../src/GeminaEngine.hpp"
#include <chrono>
#include <cstdio>
using namespace gemina;

// One second per case after warm-up. Optional raw float output for FFT analysis.
int main(int argc, char** argv) {
	tables();
	for (int mode = 0; mode < 4; ++mode) for (int q = 0; q < 3; ++q) {
		Engine e;
		e.setQuality(q);
		Settings s;
		Controls c;
		s.bank[1] = 0;
		c.pitch1 = c.pitch2 = std::log2(379.f/C4);
		c.shape1 = 3.f/7;
		if (mode == 0) { c.ratio = 1; c.intfm = .65f; }
		if (mode == 1) { s.intSync = true; c.ratio = .77f; s.bank[1] = 20; }
		if (mode == 2) c.fold = .82f;
		if (mode == 3) s.chord = true;
		for (int i = 0; i < 48000; ++i) e.process(c,s);
		std::vector<float> audio(48000);
		auto start = std::chrono::steady_clock::now();
		for (float& sample : audio) {
			auto o = e.process(c,s);
			sample = mode == 1 ? o.out2 : mode == 2 ? o.fold : o.out1;
		}
		double sec = std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
		std::printf("%d %dx %.3f%% %.4f\n",mode,2<<q,100*sec,audio.back());
		if (argc == 2) {
			std::string name = std::string(argv[1]) + std::to_string(mode) + std::to_string(q) + ".raw";
			FILE* f = std::fopen(name.c_str(),"wb");
			if (!f) return 1;
			std::fwrite(audio.data(),sizeof(float),audio.size(),f);
			std::fclose(f);
		}
	}
}
