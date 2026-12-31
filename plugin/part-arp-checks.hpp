#pragma once

// The same four sounds can be auditioned from an exported .mlpatch in FL.
inline void fourPartArpExample(MemoryLabProcessor& p){
 using namespace memorylab;
 patch::initialise(p);
 const int sounds[]{2,1,4,3};
 const float gains[]{.14f,.18f,.13f,.115f};
 for(int i=0;i<4;++i){
  p.editingPart=i;
  check(patch::apply(p,presets::encode(p,sounds[i])).wasOk(),"example voice");
  set(p,p.editId("volume").toRawUTF8(),gains[i]);
 }
 p.editingPart=0;
 // Put the bass one octave below the played keys with oscillator 2.
 set(p,"part2__sawLevel",0);set(p,"part2__osc2SawLevel",.32f);
 set(p,"part2__osc2Interval",-12);set(p,"part4__stereoSpread",.65f);
 set(p,"partMode",3);set(p,"arpOn",1);set(p,"arpBpm",130);
 set(p,"arpOrder",1);set(p,"arpRate",2);set(p,"arpOctaves",2);set(p,"arpGate",19);
 p.setPartArp(1,PartArp{PartArp::Independent,1,0,1,55}.encode());
 p.setPartArp(2,PartArp{PartArp::Independent,4,2,2,31}.encode());
 p.setPartArp(3,PartArp{PartArp::Off}.encode());
}

#include "pattern-checks.hpp"

// Offline preview only. One held chord, no external effects or sequencer.
inline void renderArpExample(const juce::File& folder,bool rhythm=false){
 auto p=std::make_unique<MemoryLabProcessor>();
 if(rhythm)crosswindExample(*p);else fourPartArpExample(*p);
 const juce::String name=rhythm?"Crosswind":"Four Part Flight";
 check(memorylab::patch::save(*p,folder.getChildFile(name+".mlpatch")).wasOk(),"arp example export");
 juce::TemporaryFile temp(folder.getChildFile(name+".wav"));
 std::unique_ptr<juce::OutputStream> stream=temp.getFile().createOutputStream();
 check(bool(stream),"arp preview stream");
 auto writer=juce::WavAudioFormat{}.createWriterFor(stream,
  juce::AudioFormatWriterOptions{}.withSampleRate(48000).withNumChannels(2).withBitsPerSample(24));
 check(bool(writer),"arp preview writer");
 p->prepareToPlay(48000,256);
 const int release=int(std::round((rhythm?32:16)*60.*48000/130));
 juce::AudioBuffer<float> audio(2,256);
 juce::MidiBuffer midi;
 float peak=0;
 for(int i=0;i<release+3*48000;i+=256){
  for(int key:{52,55,59}){
   if(i==0)midi.addEvent(juce::MidiMessage::noteOn(1,key,(juce::uint8)100),0);
   if(i<=release&&i+256>release)midi.addEvent(juce::MidiMessage::noteOff(1,key),release-i);
  }
  p->processBlock(audio,midi);
  peak=std::max(peak,audio.getMagnitude(0,256));
  check(writer->writeFromAudioSampleBuffer(audio,0,256),"arp preview write");
 }
 writer.reset();
 check(peak>.01f&&peak<1.f&&audio.getMagnitude(0,256)<.0001f,"arp example level or release");
 check(temp.overwriteTargetFileWithTemporary(),"publish arp preview");
}

inline void independentArpChecks(){
 using namespace memorylab;
 using A=PartArp;
 // Record clock output at exact sample offsets, before envelope release tails.
 struct Sink {
  PartAllocator::Layout zones{};
  int cursor=0;
  std::array<std::vector<int>,4> notes{},times{},offs{};
  std::array<int,4> resets{};
  const PartAllocator::Layout& layout()const{return zones;}
  void resetPartInput(int p){++resets[p];}
  void dispatch(const Event& e,unsigned mask,bool local=false){
   for(int i=0;i<4;++i)if(mask&(1u<<i)){
    if(e.kind==EventKind::NoteOn){
     if(cursor==0&&(i==1||i==2))check(local,"local arp routed as a shared note");
     notes[i].push_back(e.note);times[i].push_back(cursor);
    }else if(e.kind==EventKind::NoteOff)offs[i].push_back(cursor);
   }
  }
 } sink;
 for(auto& z:sink.zones)z.voices=2;
 const A lead{A::Global,2,1,2,19},bass{A::Independent,1,0,1,55},pluck{A::Independent,4,2,2,31};
 std::array<A,4> local{{{},bass,pluck,{A::Off}}};
 auto clocks=std::make_unique<PartArps>();
 clocks->configure(sink,true,lead,local);
 for(int key:{48,52,55})clocks->note(sink,0,key,.8);
 auto play=[&](int frames){
  const int start=sink.cursor;
  clocks->render(sink,frames,48000.,130.,[&](int offset,int n){
   check(sink.cursor==start+offset&&n>0,"overlap or gap between arp clocks");
   sink.cursor+=n;
  });
  check(sink.cursor==start+frames,"missing arp samples");
 };
 for(int i=0;i<250;++i)play(509);
 check(sink.notes[0][0]==67&&sink.notes[0][1]==64&&sink.notes[0][2]==60,"descending global");
 check(sink.notes[1][0]==48&&sink.notes[1][1]==52&&sink.notes[1][2]==55,"rising local");
 check(sink.notes[2][5]==67&&sink.notes[2][6]==64,"triplet up-down");
 check(sink.notes[3]==std::vector<int>({48,52,55})&&sink.offs[3].empty(),"pad retriggered");
 for(int i=0;i<3;++i){
  const double step=48000.*60/130*(i==0?.25:i==1?.5:1./3.);
  check(sink.times[i].size()==size_t(std::ceil(sink.cursor/step)),"clock step count");
  for(size_t j=0;j<sink.times[i].size();++j)
   check(sink.times[i][j]==int(std::ceil(j*step-1.e-8)),"clock drift");
  check(sink.offs[i].front()==int(std::ceil(step*(i==0?.19:i==1?.55:.31))),"wrong gate");
 }
 const auto resets=sink.resets;
 local[1].mode=A::Off;
 clocks->configure(sink,true,lead,local);
 check(sink.resets[1]==resets[1]+1&&sink.resets[0]==resets[0]&&sink.resets[2]==resets[2]&&sink.resets[3]==resets[3],"mode reset another part");
 const auto before=sink.notes[1].size();
 play(25000);
 check(before==sink.notes[1].size()&&sink.times[2].back()==int(std::ceil(20*48000.*60/130/3)),"mode interrupted triplet");
 clocks->configure(sink,false,lead,local);
 clocks->pedal(sink,0,true);
 for(int key:{48,52,55})clocks->note(sink,0,key,0);
 const auto triplets=sink.notes[2].size();
 play(8000);check(sink.notes[2].size()>triplets,"pedal or global off stopped independent");
 clocks->pedal(sink,0,false);
 const auto stopped=sink.notes[2].size();
 play(16000);check(sink.notes[2].size()==stopped,"stuck pedal");
 sink.zones[2]={2,60,69,3};
 clocks->note(sink,3,58,.8);clocks->note(sink,2,62,.8);play(10000);
 check(sink.notes[2].size()==stopped,"zone/channel leak");
 clocks->note(sink,3,62,.8);play(8000);
 check(sink.notes[2].size()==stopped+2&&sink.notes[2].back()==74,"local octave crossed into another part");
 clocks->clearChannel(sink,3);play(18000);
 check(sink.notes[2].size()==stopped+2,"channel panic");
 clocks->note(sink,3,62,.8);play(4200);
 clocks->transport(sink,true);play(1);
 check(sink.times[2].back()==sink.cursor-1,"transport restart");
 clocks->transport(sink,false);play(20000);
 check(sink.times[2].back()==sink.cursor-20001,"transport stop");

 // All four local clocks together with the shared switch off.
 sink=Sink{};
 for(auto& zone:sink.zones)zone.voices=2;
 clocks->reset();
 for(int p=0;p<4;++p)local[p]={A::Independent,p,0,1,50};
 clocks->configure(sink,false,lead,local);
 clocks->note(sink,0,55,.8);
 play(22000);
 for(int i=0;i<4;++i)check(sink.times[i].size()==(size_t(1)<<i),"four independent rates");
 // A gate for a generated pitch cannot release a pad on the same MIDI key.
 PartAllocator alloc;
 PartAllocator::Layout layout{{{4},{4},{},{}}};
 check(alloc.configure(layout),"layer layout");
 alloc.noteOn(60,0,.8);alloc.pedal(0,true,2);
 alloc.noteOff(60,0,1);
 check(!alloc.state()[0].gate&&alloc.state()[4].keyDown,"cross-part release");
 alloc.noteOff(60,0,2);check(alloc.state()[4].gate,"pad pedal lost");
 alloc.pedal(0,false,2);check(!alloc.state()[4].gate,"pad sustain stuck");

 auto p=std::make_unique<MemoryLabProcessor>();
 fourPartArpExample(*p);
 const auto saved=patch::encode(*p);
 p->swapParts(1,2);
 check(p->partArps[1]==pluck.encode()&&p->partArps[2]==bass.encode(),"swap arp");
 p->undoTransfer();check(patch::encode(*p)==saved,"undo arp");
 p->copyPart(2,0);check(p->partArps[0]==pluck.encode(),"copy arp");
 p->setPartArp(0,bass.encode());check(!p->canUndoTransfer(),"stale transfer after arp edit");
 check(patch::apply(*p,saved).wasOk()&&patch::encode(*p)==saved,"arp patch recall");
 auto xml=juce::parseXML(saved);
 for(auto bad:{"0","-1","00001","70000","25855","20000x"}){
  xml->setAttribute("partArp2",bad);
  check(patch::apply(*p,xml->toString()).failed()&&patch::encode(*p)==saved,"invalid arp word");
 }
 xml->setAttribute("schemaVersion",32);stripSawShape(*xml);
 check(patch::apply(*p,xml->toString()).wasOk(),"legacy patch");
 for(auto& word:p->partArps)check(word==A{}.encode(),"old patch kept local arp");
 fourPartArpExample(*p);
 juce::MemoryBlock host;
 p->getStateInformation(host);
 auto other=std::make_unique<MemoryLabProcessor>();
 other->setStateInformation(host.getData(),int(host.getSize()));
 check(patch::encode(*other)==saved,"host roundtrip");
 auto old=juce::AudioProcessor::getXmlFromBinary(host.getData(),int(host.getSize()));
 old->setAttribute("version",34);juce::AudioProcessor::copyXmlToBinary(*old,host);
 other->setStateInformation(host.getData(),int(host.getSize()));
 for(auto& word:other->partArps)check(word==A{}.encode(),"old host kept local arp");
 check(patch::apply(*other,saved).wasOk(),"restore demo");
 // Compare split MIDI blocks with a single render for the same input chord.
 auto render=[](MemoryLabProcessor& proc,int size){
  proc.prepareToPlay(48000,size);
  std::vector<float> out;
  for(int pos=0;pos<30000;pos+=size){
   juce::AudioBuffer<float> audio(2,std::min(size,30000-pos));
   juce::MidiBuffer events;
   if(!pos)for(int key:{48,55})events.addEvent(juce::MidiMessage::noteOn(1,key,(juce::uint8)98),17);
   proc.processBlock(audio,events);
   for(int ch=0;ch<2;++ch)for(int j=0;j<audio.getNumSamples();++j)
    out.push_back(audio.getSample(ch,j));
  }
  check(proc.arpStep==5&&proc.localSteps[1]==2&&proc.localSteps[2]==4,"processor step display");
  return out;
 };
 const auto whole=render(*p,30000);
 const auto chunks=render(*other,127);
 check(*std::max_element(whole.begin(),whole.end())>.001,"silent example");
 for(int i=0;i<30000;i+=127){
  const int n=std::min(127,30000-i);
  for(int j=0;j<n;++j)for(int ch=0;ch<2;++ch)
   check(whole[ch*30000+i+j]==chunks[i*2+ch*n+j],"block-dependent layered output");
 }
 auto editor=std::unique_ptr<juce::AudioProcessorEditor>(p->createEditor());
 for(auto id:{"arpPage","partArpPage"}){
  auto* b=dynamic_cast<juce::Button*>(find(*editor,id));
  check(b&&bool(b->onClick),"missing part arp page");b->onClick();
 }
 auto* mode=dynamic_cast<juce::ComboBox*>(find(*editor,"localArpMode4"));
 auto* gate=dynamic_cast<juce::Slider*>(find(*editor,"localArpGate4"));
 check(mode&&mode->getSelectedId()==3&&gate&&!gate->isVisible(),"pad page");
 mode->setSelectedId(2,juce::sendNotificationSync);
 check(gate->isVisible(),"gate hidden");
 gate->setValue(71,juce::sendNotificationSync);
 check(A::decode(p->partArps[3]).gate==71&&p->partArps[2]==pluck.encode(),"gate edit scope");
 patch::initialise(*p);
 for(auto& word:p->partArps)check(word==A{}.encode(),"init local arp");
 std::cout<<"PASS independent arps: fractional clocks, mixed routing, pedal, transport, state, panel, stereo block invariance\n";
}
