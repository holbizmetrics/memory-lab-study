#define MEMORYLAB_QUALITY_PROBE 1
#include "voice.hpp"
#include <fstream>
#include <memory>
#include <string>
#include <vector>
using namespace memorylab;

// A single, coherent held saw. Disable detuning, modulation and noise so
// unexpected spectral lines are distinguishable from intentional sidebands.
int main(int argc,char** argv){
 if(argc!=8)return 1;
 const int sr=std::stoi(argv[2]),note=std::stoi(argv[3]),mode=std::stoi(argv[4]);
 const int drive=std::stoi(argv[5]),block=std::stoi(argv[6]);
 const std::string test=argv[7];
 if(sr<44100||sr>96000||block<1||block>2048)return 2;
 auto synth=std::make_unique<Synth>();
 if(!synth->prepare(sr))return 3;
 auto set=[&](Param id,double v){synth->dispatch({0,EventKind::Parameter,0,v,0,id});};
 set(Param::Drive,drive==1?5:0);set(Param::VoiceDrive,drive==2?24:0);
 set(Param::PulseLevel,0);set(Param::Detune,0);set(Param::AmpSustain,1);
 set(Param::Cutoff,test=="tone"?10000:200);
 set(Param::Q,.9);set(Param::ModernEnabled,mode);set(Param::ModernProfile,1);
 synth->primeParameters();
 synth->dispatch({0,EventKind::NoteOn,note,1});
 std::vector<float> audio(sr);
 if(!synth->render(audio.data(),sr)||!synth->render(audio.data(),sr))return 4;
 std::vector<double> base;
 for(int i=0;i<sr;i+=block){
  const int n=std::min(block,sr-i);
  if(test=="step"){
   if(i==0||i==sr/2)set(Param::Cutoff,i==0?12000:200);
  }else if(test=="sweep"||test=="scheduled"){
   const double phase=1-std::abs(2.*i/sr-1);
   set(Param::Cutoff,std::round(200*std::pow(60.,phase)));
  }else if(test!="tone")return 5;
  // Keep target timing identical, but divide the work into smaller calls.
  const int chunk=test=="scheduled"?37:n;
  for(int j=0;j<n;j+=chunk)
   if(!synth->render(audio.data()+i+j,std::min(n-j,chunk)))return 6;
  if(test!="tone")base.push_back(synth->studyBaseCutoff());
 }
 std::ofstream out(argv[1],std::ios::binary);
 out.write(reinterpret_cast<const char*>(audio.data()),sr*sizeof(float));
 if(!base.empty())out.write(reinterpret_cast<const char*>(base.data()),base.size()*sizeof(double));
 return out?0:7;
}
