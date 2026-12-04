#pragma once
#include <array>
#include <cmath>
#include <cstdint>

namespace memorylab {
enum class MotionDestination { cutoff, profile, resonance };

// One atomic word publishes a complete lane to the audio thread.
struct MotionLane {
 static constexpr int steps=8;
 std::array<int,steps> points{}; // bipolar, -63 to +63
 MotionDestination destination=MotionDestination::cutoff;
 int lengthIndex=2; // four quarter-note beats
 bool enabled=false;
 bool restartOnNote=false;

 int beats()const{return 1<<lengthIndex;}

 std::uint64_t encode()const{
  std::uint64_t word=0;
  for(int i=0;i<steps;++i)word|=std::uint64_t(points[i]&127)<<(7*i);
  word|=std::uint64_t(destination)<<56;
  word|=std::uint64_t(lengthIndex^2)<<58;
  word|=std::uint64_t(enabled)<<61;
  word|=std::uint64_t(restartOnNote)<<62;
  return word;
 }

 static MotionLane decode(std::uint64_t word){
  MotionLane lane;
  for(int i=0;i<steps;++i){
   const int raw=int((word>>(7*i))&127);
   lane.points[i]=raw<64?raw:raw-128;
  }
  lane.destination=MotionDestination((word>>56)&3);
  lane.lengthIndex=int((word>>58)&7)^2;
  lane.enabled=((word>>61)&1)!=0;
  lane.restartOnNote=((word>>62)&1)!=0;
  return lane;
 }

 static bool valid(std::uint64_t word){
  const auto lane=decode(word);
  if((word>>63)!=0||lane.lengthIndex>5||lane.destination>MotionDestination::resonance)return false;
  for(int value:lane.points)if(value==-64)return false;
  return true;
 }

 double sample(double phase)const{
  const double position=phase*steps;
  const int step=int(position);
  const int first=points[step],second=points[(step+1)%steps];
  return (first+(second-first)*(position-step))/63.;
 }
};
}
