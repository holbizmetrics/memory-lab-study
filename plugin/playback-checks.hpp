#pragma once
// Regression cases for the interaction of input ownership, timing and startup.
namespace playbackChecks {
using namespace memorylab;
inline void overlaps(){
 PartAllocator a;
 check(a.configure({{{4},{4},{},{}}})&&a.setUnisonSize(0,4),"layer setup");
 a.noteOn(60,0,.5);
 a.noteOn(60,0,.8,1);
 a.pedal(0,true,1);
 a.noteOff(60,0);
 for(const auto& slot:a.state())if(slot.active)
  check(slot.keyDown==(slot.part==0)&&slot.gate==slot.keyDown,"per-part overlap ownership");
 a.noteOff(60,0,1);
 check(!a.state()[0].keyDown&&a.state()[0].gate,"sustain after final release");
 a.pedal(0,false);
 check(!a.state()[0].gate,"pedal retained duplicate");
 a.noteOn(60,0,1);a.noteOn(60,0,1);a.allNotesOff(0);
 a.noteOn(60,0,1);a.noteOff(60,0);
 check(!a.state()[0].gate,"channel panic left stale presses");
 // One stack still owns the key after stealing and retriggering it.
 a.noteOn(60,0,.9,1);a.noteOn(62,0,.9,1);a.noteOn(60,0,.9,1);
 a.noteOff(60,0);check(a.state()[0].gate,"stolen release cut a new press");
 a.noteOff(60,0);check(!a.state()[0].gate,"new press failed to release");
 for(bool mono:{false,true}){
  auto s=std::make_unique<PartSynth>();
  check(s->prepare(48000),"overlap prepare");
  s->setPlaying(0,{mono,mono,false,Playing::Off,120});
  s->parameter(0,Param::AmpRelease,5);
  std::vector<float> audio(4800);
  auto run=[&]{check(s->render(audio.data(),audio.size()),"overlap render");};
  s->dispatch({0,EventKind::NoteOn,60,.8,0});run();
  s->dispatch({0,EventKind::NoteOn,60,.7,0});
  s->dispatch({0,EventKind::NoteOff,60,0,0});run();
  check(s->activeVoices()==1&&s->sounding(0,60,0),"overlap cut early");
  s->dispatch({0,EventKind::NoteOn,60,0,0});run();
  check(s->activeVoices()==0,"zero velocity left note on");
 }
}

inline void grid(){
 for(int block:{1,257,4096})for(int cancel:{0,1,2}){
  Arpeggiator arp;
  ArpPattern pattern;
  ArpStep cell;cell.repeats=4;pattern.steps[0]=cell.encode();
  int cursor=0;
  std::vector<int> attacks;
  auto emit=[&](EventKind kind,int,double,int){if(kind==EventKind::NoteOn)attacks.push_back(cursor);};
  auto playTo=[&](int end){
   while(cursor<end)arp.render(std::min(block,end-cursor),48000,120,2,0,1,.5,emit,
    [&](int,int count){cursor+=count;},pattern);
  };
  arp.note(0,48,.6,emit);arp.note(0,48,.8,emit);arp.note(1,55,.7,emit);
  arp.note(0,48,0,emit);check(arp.heldCount()==2,"arp duplicate key released early");
  playTo(1000);
  if(cancel==1)arp.clearChannel(0,emit);
  else{
   if(cancel==2)arp.sustain(0,true,emit);
   arp.note(0,48,0,emit);
   if(cancel==2)arp.sustain(0,false,emit);
  }
  playTo(18500);
  check(attacks==std::vector<int>({0,6000,12000,18000}),"cancelled repeats shifted the clock");
  arp.note(1,55,0,emit);
  check(arp.heldCount()==0,"arp retained final key");
 }
}

inline void startup(){
 for(int rate:{44100,48000,96000}){
  auto attack=[&](int silentBlocks){
   auto p=std::make_unique<MemoryLabProcessor>();
   p->setPlayConfigDetails(0,2,rate,256);
   set(*p,"drive",0);set(*p,"cutoff",200);
   p->prepareToPlay(rate,256);
   juce::AudioBuffer<float> audio(2,256);
   juce::MidiBuffer midi;
   for(int i=0;i<silentBlocks;++i)p->processBlock(audio,midi);
   midi.addEvent(juce::MidiMessage::noteOn(1,48,(juce::uint8)108),0);
   std::vector<float> result;
   for(int i=0;i<10;++i){
    p->processBlock(audio,midi);
    result.insert(result.end(),audio.getReadPointer(0),audio.getReadPointer(0)+256);
   }
   check(power(audio)>1e-8,"startup silence");
   return result;
  };
  check(attack(0)==attack(rate/512),"first attack depends on silent preroll");
 }
}
inline void run(){
 overlaps();grid();startup();
 std::cout<<"PASS overlapping keys, ratchet release grid and first-block parameter priming\n";
}
}
