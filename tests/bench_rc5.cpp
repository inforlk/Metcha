#include "GeminaEngine.hpp"
#include <chrono>
#include <ctime>
#include <cstdio>
#include <random>
#include <cassert>
using namespace gemina;
using Clock=std::chrono::steady_clock;
int main(int argc,char**argv){
  auto t=Clock::now(); auto& tb=tables();
  printf("startup %.6f s\n",std::chrono::duration<double>(Clock::now()-t).count());
  if(argc>1){
    FILE* f=fopen(argv[1],"wb");
    fwrite(tb.data.data(),sizeof(float),tb.data.size(),f);
    fclose(f);
  }
  for(int q=0;q<3;q++) for(int m=0;m<5;m++){
    Engine e; e.setQuality(q); Settings s; Controls c;
    c.shape1=.37f;c.shape2=.72f;
    if(m==1)s.chord=true;
    if(m==2){s.combo=CB_RING;c.intfm=.35f;}
    if(m==3)c.fold=.7f;
    if(m==4){s.modA=MA_VOCODER;c.modA=.4f;}

    float sum=0;
    for(int i=0;i<20000;i++)e.process(c,s);
    auto cpu=std::clock();
    for(int i=0;i<200000;i++){
      if(m==2||m==4){c.pitch1=float(i%500)/500;c.pitch2=c.pitch1;}
      auto a=e.process(c,s);
      sum+=a.out1+a.pulse;
      if(m==3)sum+=a.fold+a.out2;
    }
    printf("bench %d %d %.6f %g\n",q,m,double(std::clock()-cpu)/CLOCKS_PER_SEC,sum);
  }
}
