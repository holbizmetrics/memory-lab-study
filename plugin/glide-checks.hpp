#pragma once
void glideChecks(){
 using namespace memorylab;
 for(int rate:{44100,48000,96000,192000}){
  auto synth=std::make_unique<Synth>();
  check(synth->prepare(rate),"glide prepare");
  std::vector<float> audio(rate/10);
  synth->dispatch({0,EventKind::NoteOn,60,.8});
  double last=0;
  for(int ms:{20,100,2000,0}){
   const double target=last>0?-12.:12.;
   synth->dispatch({0,EventKind::Parameter,0,target,0,Param::Osc2Interval});
   synth->setIntervalGlide(ms);
   check(synth->render(audio.data(),audio.size()),"glide render");
   const double expected=ms?target+(last-target)*std::exp(-100./ms):target;
   check(std::abs(synth->soundingInterval()-expected)<1e-8,"held glide timing");
   last=expected;
  }
  synth->dispatch({0,EventKind::AllSoundOff});
  synth->dispatch({0,EventKind::Parameter,0,7,0,Param::Osc2Interval});
  synth->setIntervalGlide(500);
  check(synth->soundingInterval()==7,"idle interval lag");
 }
 // Same Dice rolls and held key on two processors. Only the glide time differs.
 auto slow=std::make_unique<MemoryLabProcessor>();
 auto fast=std::make_unique<MemoryLabProcessor>();
 slow->setIntervalGlide(0,350);
 fast->setIntervalGlide(0,0);
 juce::AudioBuffer<float> a(2,512),b(2,512);
 for(auto* proc:{slow.get(),fast.get()}){
  proc->randomizerSession.locked={false,true,true,true};
  proc->prepareToPlay(48000,512);
  juce::MidiBuffer midi;
  midi.addEvent(juce::MidiMessage::noteOn(1,60,juce::uint8(100)),0);
  proc->processBlock(a,midi);
 }
 for(unsigned seed=1;seed<=50;++seed){
  randomizer::roll(*slow,seed);
  randomizer::roll(*fast,seed);
  if(slow->state.getRawParameterValue("osc2Interval")->load()!=0)break;
 }
 check(slow->intervalGlideMs[0]==350&&fast->intervalGlideMs[0]==0,"Dice changed glide");
 juce::MidiBuffer empty;
 slow->processBlock(a,empty);
 fast->processBlock(b,empty);
 a.addFrom(0,0,b,0,0,512,-1.f);
 check(a.getMagnitude(0,0,512)>1.e-6f,"glide inaudible on held Dice transition");
 auto p=std::make_unique<MemoryLabProcessor>();
 auto editor=std::unique_ptr<juce::AudioProcessorEditor>(p->createEditor());
 auto* tab=dynamic_cast<juce::Button*>(find(*editor,"oscPage"));
 auto* slider=dynamic_cast<juce::Slider*>(find(*editor,"osc2Glide"));
 check(tab&&slider&&!slider->isVisible(),"glide visibility");
 tab->onClick();
 check(slider->isVisible()&&slider->getValue()==20&&slider->getWidth()>0,"glide default");
 slider->setValue(350,juce::sendNotificationSync);
 check(p->intervalGlideMs[0]==350&&p->intervalGlideMs[1]==20,"glide editing");
 p->copyPart(0,2);
 p->setIntervalGlide(1,0);
 p->setIntervalGlide(3,2000);
 auto verify=[&]{check(p->intervalGlideMs[0]==350&&p->intervalGlideMs[1]==0&&
                        p->intervalGlideMs[2]==350&&p->intervalGlideMs[3]==2000,"glide recall");};
 verify();
 auto saved=patch::encode(*p);
 juce::MemoryBlock state;
 p->getStateInformation(state);
 patch::initialise(*p);
 for(auto& ms:p->intervalGlideMs)check(ms==20,"glide init");
 p->setStateInformation(state.getData(),int(state.getSize()));
 verify();
 check(patch::apply(*p,presets::encode(*p,0)).wasOk(),"factory glide preset");
 check(p->intervalGlideMs[0]==20&&p->intervalGlideMs[2]==350,"preset glide scope");
 patch::initialise(*p);
 check(patch::apply(*p,saved).wasOk(),"glide patch");
 verify();
 auto xml=juce::parseXML(saved);
 xml->setAttribute("osc2GlideMs2","250ms");
 check(patch::apply(*p,xml->toString()).failed(),"invalid glide accepted");
 verify();
 xml->setAttribute("schemaVersion",29);stripSawShape(*xml);
 check(patch::apply(*p,xml->toString()).wasOk(),"legacy glide patch");
 for(auto& ms:p->intervalGlideMs)check(ms==20,"legacy glide default");
 std::cout<<"OSC 2 glide timing, editor, part copy, patch and host checks passed."<<std::endl;
}
