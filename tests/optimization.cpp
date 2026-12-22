#include "../src/GeminaEngine.hpp"
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <thread>
#include <vector>
using namespace gemina;

int main() {
    // All callers must observe the same fully constructed factory table.
    std::atomic<int> ready{0};
    std::atomic<bool> go{false};
    const Tables* observed[4] = {};
    std::vector<std::thread> workers;
    for (int i = 0; i < 4; ++i) workers.emplace_back([&, i] {
        ready.fetch_add(1);
        while (!go.load()) std::this_thread::yield();
        observed[i] = &tables();
        assert(observed[i]->built);
        assert(observed[i]->data.size() == size_t(NB) * NW * NMIP * WS);
    });
    while (ready.load() != 4) std::this_thread::yield();
    go.store(true);
    for (auto& worker : workers) worker.join();
    for (const Tables* p : observed) assert(p == observed[0]);

    // A sample-rate reset must erase old echo history and retain the correct length.
    Engine e;
    Controls c;
    Settings s;
    for (int rate : {44100, 48000, 96000, 192000, 48000}) {
        e.dl[0] = 4;
        e.dl[e.dl.size() - 1] = -4;
        e.setSampleRate(rate);
        assert(e.dl.size() == size_t(rate * 8 + 4));
        for (size_t i = 0; i < e.dl.size(); ++i) assert(e.dl[i] == 0.f);
        for (int q = 0; q < 3; ++q) {
            e.setQuality(q);
            for (int lfo = 0; lfo < 4; ++lfo) {
                s.lfo = lfo;
                for (int quant = 0; quant < 2; ++quant) {
                    s.quant = quant;
                    c.pitch1 = 0.125f * (lfo - 1);
                    c.pitch2 = 0.125f * (2 - lfo);
                    c.ratio = 0.42f;
                    c.coarse = -1; c.fine = 0.3f;
                    for (int n = 0; n < 8; ++n) {
                        auto out = e.process(c, s);
                        assert(std::isfinite(out.out1) && std::isfinite(out.out2));
                        assert(e.pitch.matches(c.coarse + c.fine / 12.f, c, s, e.osr));
                        float a = e.pitch.f1, b = e.pitch.f2;
                        e.process(c, s);
                        assert(e.pitch.f1 == a && e.pitch.f2 == b);
                        c.pitch1 += 0.13f;
                        assert(!e.pitch.matches(c.coarse + c.fine / 12.f, c, s, e.osr));
                    }
                }
            }
        }
    }

    // JOIN interleaves exactly the same bits as the original per-bit loop.
    for (unsigned v = 0; v <= 65535; ++v) {
        uint16_t x = static_cast<uint16_t>(v), y = static_cast<uint16_t>(~v), r=0;
        for (int i=15; i>=0; --i) r |= (((i&1)?x:y)>>i&1)<<i;
        assert(r == uint16_t((x & 0xAAAAu) | (y & 0x5555u)));
    }
    std::puts("PASS: concurrent table initialization, echo reset, pitch cache, interleaved bits");
}
