#pragma once
#include <array>
#include <cmath>
#include <cstdint>

namespace memorylab {
enum class MotionDestination { cutoff, profile, resonance };
enum class MotionShape { drawn, triangle, sine, sawUp, sawDown, square };

// Kept separate from the original 64-bit lane so selecting a waveform never
// overwrites the user's eight points. The all-zero style is legacy playback.
struct MotionStyle {
 MotionShape shape=MotionShape::drawn;
 int depth=100;
 bool inverted=false,reversed=false,smooth=false;
 int encode()const{
  return int(shape)|(inverted?8:0)|(reversed?16:0)|(smooth?32:0)|((100-depth)<<6);
 }
 static bool valid(int word){
  return word>=0&&(word>>6)<=100&&(word&7)<=int(MotionShape::square);
 }
 static MotionStyle decode(int word){
  return {MotionShape(word&7),100-(word>>6),bool(word&8),bool(word&16),bool(word&32)};
 }
 bool hasEdges()const{return shape>=MotionShape::sawUp;}
};

struct MotionLane {
 static constexpr int steps=8;
 std::array<int,steps> points{}; // bipolar, -63 to +63
 MotionDestination destination=MotionDestination::cutoff;
 int lengthIndex=2; // four quarter-note beats
 bool enabled=false;
 bool restartOnNote=false;
 MotionStyle style{};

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

 double drawn(double phase)const{
  const double position=phase*steps;
  const int step=int(position);
  if(step==steps)return points[0]/63.; // Tiny reversed phases can round up to one.
  const int first=points[step],second=points[(step+1)%steps];
  return (first+(second-first)*(position-step))/63.;
 }

 // Blend only the short interval around a discontinuity. This is a phase
 // function, so seeking, retriggering and changing block size need no history.
 static double edge(double distance){
  const double t=distance*64.+.5;
  return t<=0?0:t>=1?1:t*t*(3.-2.*t);
 }
 double waveform(double phase)const{
  // The caller supplies a cycle in [0,1). Reverse discontinuous shapes
  // analytically so the first sample of a falling saw is its maximum.
  switch(style.shape){
   case MotionShape::drawn:return drawn(style.reversed&&phase>0?1.-phase:phase);
   case MotionShape::triangle:return 1.-4.*std::abs(phase-.5);
   case MotionShape::sine:{
    const double sine=std::sin(6.28318530717958647692*phase);
    return style.reversed?-sine:sine;
   }
   case MotionShape::sawUp:
   case MotionShape::sawDown:{
    double value=2.*phase-1.;
    if(style.smooth){
     const double d=phase<.5?phase:phase-1.;
     value=2.*d+1.-2.*edge(d);
    }
    return (style.shape==MotionShape::sawDown)!=style.reversed?-value:value;
   }
   case MotionShape::square:{
    double value=phase<.5?1.:-1.;
    if(style.smooth)value=phase<.25?2.*edge(phase)-1.:
                          phase<.75?1.-2.*edge(phase-.5):2.*edge(phase-1.)-1.;
    return style.reversed?-value:value;
   }
  }
  return 0;
 }
 double sample(double phase)const{
  if(phase<0||phase>=1)phase-=std::floor(phase);
  const auto value=waveform(phase);
  return (style.inverted?-value:value)*(style.depth*.01);
 }
};
}
