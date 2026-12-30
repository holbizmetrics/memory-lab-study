#pragma once
#include <array>
#include <cstdint>

namespace memorylab {
// Track input ownership independently of voice stealing, unison and pedal hold.
// Callers validate the channel and pitch before indexing.
struct KeyPresses {
 std::array<std::array<std::uint16_t,128>,16> counts{};
 void press(int channel,int pitch){
  auto& count=counts[channel][pitch];
  if(count<65535)++count;
 }
 bool release(int channel,int pitch){
  auto& count=counts[channel][pitch];
  if(count)--count;
  return count==0;
 }
 bool held(int channel,int pitch)const{return counts[channel][pitch]!=0;}
 void clear(int channel=-1){
  if(channel<0)counts={};else counts[channel].fill(0);
 }
};
}
