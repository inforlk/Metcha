#include "../src/GeminaEngine.hpp"
#include "../src/quaterna/Engine.hpp"
#include "../src/bina/Engine.hpp"
#include <cassert>
#include <cstdio>

template<class Lfo, class Clock, class Shape, class Point>
void pingPong() {
	Lfo lfo;
	lfo.shape.set(Shape({Point(0,0), Point(1,1)}));
	typename Lfo::Controls c;
	c.pingPong = true;
	c.increment = .25;
	Clock clock;
	bool end = false;
	assert(std::abs(lfo.step(c,clock,1,false,true,end)) < 1e-6);
	assert(std::abs(lfo.step(c,clock,1,false,false,end)-.5f) < 1e-6);
	assert(std::abs(lfo.step(c,clock,1,false,false,end)-1.f) < 1e-6);
	assert(std::abs(lfo.step(c,clock,1,false,false,end)-.5f) < 1e-6);
	assert(std::abs(lfo.step(c,clock,1,false,false,end)) < 1e-6 && end);
	c.pingPong = false;
	lfo.step(c,clock,1,false,true,end);
	assert(std::abs(lfo.step(c,clock,1,false,false,end)-.25f) < 1e-6);
}
template<class Lfo, class Shape, class Point>
void reverseCurves() {
	std::vector<Point> pts;
	for (int i=0; i<80; ++i) {
		const float x=i/79.f;
		pts.push_back(Point(x,(i%7)/6.f));
		pts.push_back(Point(x,(i%5)/4.f));
	}
	Shape shape(pts);
	Lfo l; l.shape.set(shape);
	for (int i=0; i<=4096; ++i) {
		float x=i/4096.f;
		assert(std::abs(l.read(x)-shape.eval(x))<2e-5f);
	}
	for (int i=4096; i>=0; --i) {
		float x=i/4096.f;
		assert(std::abs(l.read(x)-shape.eval(x))<2e-5f);
	}
	for (int i=0; i<4096; ++i) {
		float x=((i*1597)%4096)/4096.f;
		assert(std::abs(l.read(x)-shape.eval(x))<2e-5f);
	}
}
int main() {
	using namespace gemina;
	for (float sr : {44100.f, 48000.f, 96000.f, 192000.f}) {
		for (int mode : {FX_ROOM, FX_HALL, FX_SHIMMER}) {
			Reverb r; r.init(sr);
			assert(r.process(.25f,0,mode,50,50,50,20)==.25f);
			for (int i=0; i<int(sr*.25f); ++i) r.process(0,99,mode,50,50,50,20);
			double tail = 0, late = 0;
			for (int i=0; i<int(sr*4); ++i) {
				float x = r.process(i==0?1.f:0.f,99,mode,99,99,25,20);
				assert(std::isfinite(x) && std::abs(x)<=8.f);
				if (i>int(sr*.05f)) tail+=x*x;
				if (i>int(sr*.5f)) late+=x*x;
			}
			assert(tail>1e-6 && late>1e-10);
			r.reset();
			assert(r.process(.2f,0,mode,50,50,50,0)==.2f);
		}
	}
	pingPong<quaterna::Lfo,quaterna::BeatClock,quaterna::Shape,quaterna::Point>();
	pingPong<bina::Lfo,bina::BeatClock,bina::Shape,bina::Point>();
	reverseCurves<quaterna::Lfo,quaterna::Shape,quaterna::Point>();
	reverseCurves<bina::Lfo,bina::Shape,bina::Point>();
	puts("PASS: dense forward/reverse/jump curves; Room/Hall/Shimmer impulse tails, finite outputs and bypass at 4 sample rates; Ping Pong both engines");
}
