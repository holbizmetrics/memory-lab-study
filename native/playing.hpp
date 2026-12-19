#pragma once
#include <array>
#include <cstdint>
namespace memorylab {
struct Playing {
 enum Glide {Off,Always,Fingered};
 bool mono=false,legato=false,rate=false;
 Glide glide=Off;
 int ms=120; // Duration or milliseconds per octave.
 constexpr int encode()const{return (ms<<5)|(int(glide)<<3)|(rate?4:0)|(legato?2:0)|(mono?1:0);}
 static Playing decode(int word){
  return {bool(word&1),bool(word&2),bool(word&4),Glide((word>>3)&3),word>>5};
 }
 static bool valid(int word){
  return word>=32&&word<(2001<<5)&&((word>>3)&3)<=2&&(!(word&2)||(word&1));
 }
};
// Distinct physical keys in last-down order. Repeated attacks replace a key.
// MIDI channels are part of the identity, including MPE member channels.
struct MonoKeys {
 struct Key {int id;float velocity;};
 std::array<Key,16*128> keys{};
 int count=0;
 void push(int id,double velocity){
  remove(id,false);keys[count++]={id,float(velocity)};
 }
 bool remove(int id,bool channel){
  bool top=false;
  for(int i=count-1;i>=0;--i){
   if((channel?keys[i].id/128:keys[i].id)==id){
    top|=i==count-1;
    for(int j=i+1;j<count;++j)keys[j-1]=keys[j];
    --count;
    if(!channel)break;
   }
  }
  return top;
 }
};
}
