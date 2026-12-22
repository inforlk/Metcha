#include "GeminaEngine.hpp"
#include <chrono>
#include <cstdio>
#include <random>
#include <cassert>
using namespace gemina;
using Clock=std::chrono::steady_clock;
int main(int argc,char**argv){
  auto t=Clock::now(); auto& tb=tables();
  printf("startup %.6f s\n",std::chrono::duration<double>(Clock::now()-t).count());
  if(argc>1){
    FILE* f=fopen(argv[1],"wb"); assert(f);
    fwrite(tb.data.data(),sizeof(float),tb.data.size(),f);
    fclose(f);
  }
  std::mt19937 rnd(12345);
  auto unit=[&]{return float(rnd()%10001)/10000;};
  FILE* f=argc>2?fopen(argv[2],"wb"):nullptr;
  assert(argc<=2 || f);
  for(int q=0;q<3;q++)for(int combo=0;combo<16;combo++)for(int modA=0;modA<4;modA++)for(int variant=0;variant<4;variant++){
    Engine e; e.setQuality(q); e.setSampleRate(variant==3?96000:48000);
    Settings s; Controls c; s.combo=combo;s.modA=modA;s.pulse=(combo+variant)%8;
    s.bank[0]=rnd()%128; s.bank[1]=rnd()%128;
    s.sync=(combo+variant)%8; s.intSync=variant==1; s.chord=variant==2; s.chordType=rnd()%96;
    s.echo=variant==1?70:0;s.perc=variant==3;s.lfo=variant==3?LFO_BOTH:LFO_OFF;s.quant=variant==2;
    s.multi[0]=rnd()%4; s.multi[1]=rnd()%4;
    s.tilt=rnd()%100; s.comboB=variant==3;
    c.pitch1=unit()*6-3; c.pitch2=unit()*6-3; c.coarse=unit()*4-2; c.fine=unit()*2-1;
    c.ratio=unit(); c.shape1=unit(); c.shape2=unit(); c.intfm=(variant==1)?0.35f:0.f;
    c.fold=0.5f; c.foldInConn=variant==2;
    for(int i=0;i<4096;i++){
      if(i%257==0){s.bank[0]=rnd()%128;s.bank[1]=rnd()%128;}
      if(i%317==0){c.pitch1=unit()*6-3;c.pitch2=unit()*6-3;c.ratio=unit();}
      c.modA=std::sin(i*.055f); c.fm1=variant==1?.3f*c.modA:0.f;
      c.modB=std::sin(i*.0009f); c.foldIn=4*c.modA;
      c.syncHigh=i%1000<5;
      if(i==2048)e.smoothChange();
      auto a=e.process(c,s);
      float x[]={a.out1,a.out2,a.pulse,a.fold};
      for(float z:x)assert(std::isfinite(z));
      if(f)fwrite(x,sizeof(float),4,f);
    }
  }
  // Further cases: audio-rate pitch modulation, quality/rate changes,
  // user tables, and an echo tail. Compare the same cases across builds.
  std::vector<float> waves(NW * WN);
  for (int w=0; w<NW; ++w) for (int i=0; i<WN; ++i) {
    double ph = 2.0 * M_PI * i / WN;
    waves[w*WN+i] = float(std::sin(ph) + 0.3*std::sin((w+2)*ph));
  }
  Tables user; user.build(waves.data());
  if(argc>1) {
    FILE* custom=fopen((std::string(argv[1])+".custom").c_str(),"wb");
    assert(custom);
    fwrite(user.data.data(),sizeof(float),user.data.size(),custom);
    fclose(custom);
  }
  for(int q=0;q<3;q++) for(int v=0;v<6;v++){
    Engine e; Settings s; Controls c;
    e.setQuality(q); e.setSampleRate(v%2?44100:192000);
    e.userTable=&user; s.bank[0] = v==0 || v==1 ? NB : 13;
    s.bank[1] = v==0 || v==1 ? NB : 85;
    s.combo=v==2?CB_GLCH:v==3?CB_XOR:v==4?CB_PHASE:CB_RING;
    s.modA=v%4; s.pulse=v%8; s.sync=v%8;
    s.chord=v==2 || v==3; s.chordType=69; s.echo=75;
    c.shape1=.37f; c.shape2=.69f; c.fold=.55f; c.intfm=.2f;
    for (int i=0;i<16384;++i) {
      c.pitch1=std::sin(i*.1f)*1.5f; c.pitch2=std::cos(i*.13f);
      c.ratio=.5f+.45f*std::sin(i*.034f);
      c.modA=std::sin(i*.055f); c.fm1=.3f*c.modA;
      c.syncHigh=i%1000<5;
      if(i==4096){e.setQuality((q+1)%3);s.lfo=LFO_BOTH;s.quant=true;}
      if(i==8192){e.setSampleRate(48000);s.lfo=LFO_OFF;s.quant=false;e.smoothChange();}
      if(i==12288){s.bank[0]=NB;s.bank[1]=0;c.fold=0;}
      auto a=e.process(c,s);
      float x[]={a.out1,a.out2,a.pulse,a.fold};
      for(float z:x)assert(std::isfinite(z));
      if(f)fwrite(x,sizeof(float),4,f);
    }
  }
  if(f)fclose(f);
}
