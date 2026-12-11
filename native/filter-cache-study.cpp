// Isolated candidate: exact input comparisons, no parameter quantisation.
#include "modern-filter.hpp"
#include "../outputs/filter-cache-study/cached-modern.hpp"
#include <chrono>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <iomanip>
struct Frame {double input,sr,cutoff,q,bw,extended,profile;bool reset;};
volatile double sink=0;
std::vector<Frame> fixture(double sr,int mode){
 std::vector<Frame> data;data.reserve(131072);
 for(int i=0;i<131072;++i){
  const double phase=i*.00013;
  Frame f{.2*std::sin(i*.031)+.03*std::sin(i*.127),sr,1450,2.4,1.7,1,.5,false};
  if(mode>=1)f.cutoff=300+9000*(.5+.5*std::sin(phase));
  if(mode>=2){f.q=.5+7.5*(.5+.5*std::sin(phase*.7));f.bw=.25+3.75*(.5+.5*std::cos(phase*.3));f.extended=.5+.5*std::sin(phase*.2);}
  f.profile=.5+.5*std::sin(phase*.9);
  if(mode==3){ // Abrupt changes, clamps, rate changes and explicit resets.
   f.cutoff=(i%512<256)?2:sr;f.q=(i%71<35)?0:12;f.bw=(i%97<48)?0:8;
   f.sr=(i%4096<2048)?sr:sr*2;f.reset=i%997==0;
  }
  data.push_back(f);
 }return data;
}
void verify(const std::vector<Frame>& data){
 memorylab::ModernFilter a;memorylab::CachedModernFilter b;
 for(const auto&f:data){
  if(f.reset){a.reset();b.reset();}
  const auto x=a.tickAll(f.input,f.sr,f.cutoff,f.q,f.bw,f.extended);
  const auto y=b.tickAll(f.input,f.sr,f.cutoff,f.q,f.bw,f.extended);
  for(int k=0;k<5;++k)if(!std::isfinite(x[k])||!std::isfinite(y[k])||std::memcmp(&x[k],&y[k],sizeof(double)))throw std::runtime_error("filter anchor parity failed");
  const double u=memorylab::ModernFilter::blend(x,f.profile),v=memorylab::CachedModernFilter::blend(y,f.profile);
  if(std::memcmp(&u,&v,sizeof(double)))throw std::runtime_error("profile parity failed");
 }
}
template<class Filter> double measure(const std::vector<Frame>& data){
 Filter filter;double sum=0;
 auto begin=std::chrono::steady_clock::now();
 for(const auto&f:data){if(f.reset)filter.reset();sum+=filter.tick(f.input,f.sr,f.cutoff,f.q,f.bw,f.profile,f.extended);}
 auto end=std::chrono::steady_clock::now();sink=sum;
 return std::chrono::duration<double,std::nano>(end-begin).count()/data.size();
}
int main(){try{
 std::cout<<"sample_rate,mode,repeat,baseline_ns,candidate_ns,saving_percent\n"<<std::setprecision(10);
 for(double sr:{44100.,48000.,96000.,192000.})for(int mode=0;mode<4;++mode){
  auto data=fixture(sr,mode);verify(data);
  measure<memorylab::ModernFilter>(data);measure<memorylab::CachedModernFilter>(data);
  for(int repeat=0;repeat<5;++repeat){double a,b;
   if(repeat%2){b=measure<memorylab::CachedModernFilter>(data);a=measure<memorylab::ModernFilter>(data);}
   else{a=measure<memorylab::ModernFilter>(data);b=measure<memorylab::CachedModernFilter>(data);}
   std::cout<<sr<<','<<mode<<','<<repeat<<','<<a<<','<<b<<','<<(a-b)/a*100<<'\n';
  }
 }
 std::cerr<<"PASS: exact double-sample equality across 16 contexts, five anchors and blended profiles; 80 paired timings\n";
 return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
