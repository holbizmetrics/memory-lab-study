#pragma once
#include <array>
#include <atomic>
#include <cstdint>

namespace memorylab {
struct ArpStep {
 enum Kind { Hit, Rest, Tie, Accent };
 int kind=Hit, velocity=100, chance=100, repeats=1, transpose=0;
 constexpr int encode()const{
  return kind | velocity<<2 | chance<<10 | (repeats-1)<<17 | (transpose+24)<<19;
 }
 static constexpr ArpStep decode(int w){
  return {w&3,(w>>2)&255,(w>>10)&127,1+((w>>17)&3),((w>>19)&63)-24};
 }
 static constexpr bool valid(int w){
  if(w<0||w>=(1<<25))return false;
  auto s=decode(w);
  return s.velocity>=1&&s.velocity<=150&&s.chance<=100&&s.transpose<=24;
 }
 // Stable across block sizes and offline bounces. Each part has its own stream.
 bool fires(std::uint64_t step,unsigned part)const{
  if(chance==100)return true;
  auto x=std::uint32_t(step)+0x9e3779b9u*(part+1);
  x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;
  return int(x%100)<chance;
 }
};
struct ArpPattern {
 int length=16,swing=0;
 std::array<int,16> steps{};
 ArpPattern(){steps.fill(ArpStep{}.encode());}
 ArpStep at(std::uint64_t step)const{return ArpStep::decode(steps[step%length]);}
 bool operator==(const ArpPattern& b)const{return length==b.length&&swing==b.swing&&steps==b.steps;}
};
using ArpPatterns=std::array<ArpPattern,4>;

// Each cell is published in one write. Audio only reads at block boundaries.
class AtomicPattern {
 std::atomic<int> timing{16};
 std::array<std::atomic<int>,16> cells{};
public:
 AtomicPattern(){store({});}
 ArpPattern load()const{
  ArpPattern out;
  const int t=timing.load();
  out.length=t&31;out.swing=t>>5;
  for(int i=0;i<16;++i)out.steps[i]=cells[i].load();
  return out;
 }
 void store(const ArpPattern& pat){
  for(int i=0;i<16;++i)cells[i]=pat.steps[i];
  timing=pat.length|(pat.swing<<5);
 }
};
}
