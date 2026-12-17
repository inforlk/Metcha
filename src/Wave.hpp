#pragma once
#include <stdexcept>
#include <vector>
#include <cmath>
#include <cstring>
#include <cstdint>
namespace wave230 {
using Bytes=std::vector<uint8_t>;
inline void require(bool ok){if(!ok)throw std::runtime_error("Invalid wavetable or preset file");}
inline uint32_t get(const Bytes& d,size_t p,int n){require(p+n<=d.size());uint32_t a=0;for(int i=0;i<n;i++)a|=uint32_t(d[p+i])<<(8*i);return a;}
inline Bytes encode(const float* x){
 Bytes d;auto put=[&](uint32_t a,int n){while(n--){d.push_back(a&255);a>>=8;}};
 auto tag=[&](const char* t){d.insert(d.end(),t,t+4);};
 tag("RIFF");put(36+8192,4);tag("WAVE");tag("fmt ");put(16,4);put(1,2);put(1,2);put(48000,4);put(96000,4);put(2,2);put(16,2);tag("data");put(8192,4);
 for(int i=0;i<4096;i++)put(int(std::round(std::fmax(-1.,std::fmin(1.,x[i]))*32767)),2);
 return d;
}
inline std::vector<float> decode(const Bytes& d,int frame){
 require(d.size()>=44&&d.size()<=33554432&&!memcmp(d.data(),"RIFF",4)&&!memcmp(d.data()+8,"WAVE",4));
 size_t pos=0,len=0;int fmt=0,ch=0,bits=0;
 for(size_t p=12;p+8<=d.size();){
  size_t n=get(d,p+4,4);require(n<=d.size()-p-8);
  if(!memcmp(&d[p],"fmt ",4)){require(n>=16);fmt=get(d,p+8,2);ch=get(d,p+10,2);bits=get(d,p+22,2);}
  if(!memcmp(&d[p],"data",4)){pos=p+8;len=n;}
  p+=8+n+(n&1);
 }
 require((ch==1||ch==2)&&((fmt==1&&(bits==16||bits==24||bits==32))||(fmt==3&&bits==32)));
 int size=bits/8, stride=size*ch;int count=int(len/stride);if(!frame)frame=count;
 require(frame>=16&&frame<=65536&&count>=frame&&count%frame==0&&len%stride==0);
 std::vector<float> out(4096);
 auto read=[&](int i){double a=0;for(int c=0;c<ch;c++){uint32_t u=get(d,pos+i*stride+c*size,size);float v;if(fmt==3)memcpy(&v,&u,4);else v=int32_t(u<<(32-bits))/2147483648.f;require(std::isfinite(v)&&std::fabs(v)<=32);a+=v;}return a/ch;};
 for(int w=0;w<8;w++){int off=int(std::round((count/frame-1)*w/7.))*frame;
 for(int i=0;i<512;i++){double x=i*frame/512.;int j=int(x);out[w*512+i]=read(off+j)*(1-x+j)+read(off+(j+1)%frame)*(x-j);}}
 return out;
}
}
