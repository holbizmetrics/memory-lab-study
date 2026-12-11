// Isolated production oscillator bank; drive law mirrors voice.hpp's steady
// >=1 dB fully-wet clamp. This deliberately excludes filters and envelopes.
#include "voice.hpp"
#include <fstream>
#include <iostream>
int main(int argc,char**argv){
 if(argc!=5)return 1;
 const int sr=std::stoi(argv[2]);const double f=std::stod(argv[3]),pwm=std::stod(argv[4]);
 if((sr!=48000&&sr!=96000)||f<1000||f>6000||(pwm!=0&&pwm!=5))return 2;
 memorylab::OscillatorBank bank;bank.prepare();
 std::ofstream out(argv[1],std::ios::binary);
 for(int i=0;i<sr;++i){
  const double t=double(i)/sr,width=pwm? .5+.4*std::sin(2*memorylab::pi*pwm*t):.43;
  const double x=.28*bank.pulse(f*t,f/sr,width);
  const double row[]={x,std::clamp(x*std::pow(10.,12./20.),-1.,1.),std::clamp(x*std::pow(10.,24./20.),-1.,1.)};
  out.write(reinterpret_cast<const char*>(row),sizeof(row));
 }
 return out?0:3;
}
