#pragma once
void sawBankChecks(){
 using namespace memorylab;
 auto bank=std::make_unique<OscillatorBank>();
 bank->prepare();
 for(int rate:{44100,48000,96000,192000})for(int code:{0,1,2}){
  SawStack stack;
  double phase=.17;
  stack.start(code,phase);
  const int count=code==0?1:code==1?7:9;
  check(stack.extra+1==count,"saw count");
  auto phases=stack.phases;
  for(int i=0;i<8192;++i){
   // Steady, vibrato, then a wide bend crossing mip and frequency limits.
   const double pitch=i<2048?0:i<4096?.04*std::sin(i*.014):(i-4096)/640.;
   const double dt=std::min(.45,440*std::exp2(pitch)/rate);
   double y=bank->saw(phase,dt);
   for(int k=0;k<count-1;++k){
    const double cents=(k%2?18.:-18.)*(1+k/2)/(count/2);
    const double inc=std::min(.45,dt*std::exp2(cents/1200));
    y+=bank->saw(phases[k],inc);
    phases[k]+=inc;phases[k]-=std::floor(phases[k]);
   }
   check(std::abs(stack.sample(*bank,phase,dt)-y/count)<1e-10,"moving saw reference");
   phase+=dt;phase-=std::floor(phase);
  }
 }
 auto p=std::make_unique<MemoryLabProcessor>();
 auto editor=std::unique_ptr<juce::AudioProcessorEditor>(p->createEditor());
 auto click=[&](const char* id){
  auto* b=dynamic_cast<juce::Button*>(find(*editor,id));
  check(b&&b->isVisible()&&b->isEnabled(),"saw selector unavailable");
  b->onClick();
 };
 click("oscPage");click("oscMixPage");click("sawBank1");click("sawBank2");click("sawBank2");
 p->copyPart(0,3);
 auto verify=[&]{check(p->sawBanks[0]==7&&p->sawBanks[1]==0&&p->sawBanks[3]==7,"saw recall");};
 verify();
 const auto saved=patch::encode(*p);
 juce::MemoryBlock state;p->getStateInformation(state);
 patch::initialise(*p);
 check(p->sawBanks[0]==0&&p->sawBanks[3]==0,"saw init");
 p->setStateInformation(state.getData(),int(state.getSize()));verify();
 check(patch::apply(*p,presets::encode(*p,0)).wasOk(),"saw preset");
 check(p->sawBanks[0]==0&&p->sawBanks[3]==7,"saw preset scope");
 check(patch::apply(*p,saved).wasOk(),"saw patch");verify();
 auto xml=juce::parseXML(saved);
 for(auto bad:{"9","-1","1.2","junk"}){
  xml->setAttribute("sawBanks1",bad);
  check(patch::apply(*p,xml->toString()).failed(),"invalid saw selection");verify();
 }
 xml->setAttribute("schemaVersion",31);
 check(patch::apply(*p,xml->toString()).wasOk(),"legacy saw patch");
 for(auto& word:p->sawBanks)check(word==0,"legacy saw default");
 auto audio=[](int word,bool change){
  auto proc=std::make_unique<MemoryLabProcessor>();
  proc->prepareToPlay(48000,128);
  set(*proc,"osc2SawLevel",.35f);set(*proc,"vibrato",9);
  proc->setSawBanks(0,word);
  juce::AudioBuffer<float> block(2,128);
  juce::MidiBuffer midi;
  std::vector<float> result;
  for(int i=0;i<80;++i){
   midi.clear();block.clear();
   if(i==0)midi.addEvent(juce::MidiMessage::noteOn(1,60,juce::uint8(100)),0);
   if(i==12&&change)proc->setSawBanks(0,0);
   if(i==20)midi.addEvent(juce::MidiMessage::pitchWheel(1,11000),0);
   if(i==32)set(*proc,"osc2Interval",12);
   proc->processBlock(block,midi);
   for(int n=0;n<128;++n){
    auto x=block.getSample(0,n);
    check(std::isfinite(x)&&std::abs(x)<1,"saw audio range");
    result.push_back(x);
   }
  }
  return result;
 };
 const auto classic=audio(0,false);
 for(int word:{1,2,3,6,8}){
  auto x=audio(word,false);
  check(x!=classic&&x==audio(word,true),"saw routing or note latch");
 }
 std::cout<<"Saw banks passed."<<std::endl;
}
