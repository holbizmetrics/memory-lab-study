#pragma once

inline void arpDiceChecks(){
 using namespace memorylab;
 using S=RandomizerSession;
 auto processor=std::make_unique<MemoryLabProcessor>();
 auto& p=*processor;
 auto& s=p.randomizerSession;
 crosswindExample(p);
 set(p,"drive",7);
 p.setPatchTitle("Crosswind");
 const auto original=patch::encode(p);
 s.arpPage=true;
 s.bypassDrives=true;
 const auto ref=PartArp::decode(p.partArps[0]);
 const auto lead=p.patterns[0].load();
 for(unsigned mask=0;mask<64;++mask){
  for(unsigned i=0;i<s.arpLocked.size();++i)s.arpLocked[i]=(mask&(1u<<i))!=0;
  const auto& locked=s.arpLocked;
  const bool enabled=mask!=63;
  check(randomizer::canRoll(p)==enabled,"ARP availability");
  check(randomizer::roll(p,100+mask)==enabled,"ARP roll ignored locks");
  const auto arp=PartArp::decode(p.partArps[0]);
  const auto pat=p.patterns[0].load();
  check(PartArp::valid(arp.encode())&&arp.mode==ref.mode,"ARP settings invalid");
  check((arp.order==ref.order)==locked[S::order]&&(arp.rate==ref.rate)==locked[S::division]&&
        (arp.octaves==ref.octaves)==locked[S::octaves]&&(arp.gate==ref.gate)==locked[S::gate],"ARP control isolation");
  check(pat.length==lead.length&&(pat.swing==lead.swing)==locked[S::rhythm],"ARP loop or swing");
  if(!locked[S::rhythm])check(pat.at(0).chance==100&&(pat.at(0).kind==ArpStep::Hit||pat.at(0).kind==ArpStep::Accent),"missing downbeat");
  for(int i=0;i<pat.length;++i){
   const auto a=lead.at(i),b=pat.at(i);
   check(ArpStep::valid(b.encode())&&a.transpose==b.transpose,"ARP step invalid or pitch changed");
   if(locked[S::rhythm]){
    check(a.chance==b.chance&&a.repeats==b.repeats&&(a.kind==ArpStep::Rest)==(b.kind==ArpStep::Rest)&&
          (a.kind==ArpStep::Tie)==(b.kind==ArpStep::Tie),"ARP rhythm lock");
   }
   if(locked[S::velocity])check(a.velocity==b.velocity&&(a.kind==ArpStep::Accent)==(b.kind==ArpStep::Accent),"ARP accent lock");
   else if(b.kind==ArpStep::Hit||b.kind==ArpStep::Accent)check(a.velocity!=b.velocity,"ARP velocity unchanged");
  }
  // Remove only the two permitted fields and compare the entire patch.
  p.setPartArp(0,ref.encode());p.setPattern(0,lead);
  check(patch::encode(p)==original,"ARP Dice touched another part, sound, drive or clock");
 }
 check(s.history.rolls==63,"empty roll consumed history");
 s.arpLocked.fill(false);
 s.multiPart=true;
 s.selectedParts.fill(true);
 fourPartArpExample(p);
 const auto before=patch::encode(p);
 const auto bass=p.partArps[1].load(),pluck=p.partArps[2].load();
 check(randomizer::roll(p,47)&&p.partArps[1]!=bass&&p.partArps[2]!=pluck,"Flight independent parts missed");
 check(PartArp::decode(p.partArps[0]).mode==PartArp::Global&&p.patterns[0].load()==ArpPattern{}&&
       PartArp::decode(p.partArps[3]).mode==PartArp::Off&&p.patterns[3].load()==ArpPattern{},"Global or Off changed");
 check(randomizer::undo(p)&&patch::encode(p)==before,"multipart ARP undo");
 s.selectedParts={true,false,false,true};
 check(!randomizer::roll(p,999)&&patch::encode(p)==before,"Global/Off roll");
 s.selectedParts.fill(false);
 check(!randomizer::roll(p,999),"empty target roll");
 s.selectedParts[1]=true;
 ArpPattern shortLoop;
 shortLoop.length=1;
 shortLoop.steps[0]=ArpStep{ArpStep::Rest}.encode();
 shortLoop.steps[1]=ArpStep{ArpStep::Accent,77,56,3,-7}.encode();
 p.setPattern(1,shortLoop);
 s.arpLocked.fill(true);s.arpLocked[S::velocity]=false;
 check(!randomizer::roll(p,72),"velocity roll on rests");
 s.arpLocked[S::rhythm]=false;
 check(randomizer::roll(p,72)&&p.patterns[1].load().steps[1]==shortLoop.steps[1],"hidden steps changed");

 // Exercise the actual shared controls, including mixed history and editor reopen.
 crosswindExample(p);
 p.setPatchTitle("Crosswind");
 s=RandomizerSession{};
 const auto base=patch::encode(p);
 auto view=std::unique_ptr<juce::AudioProcessorEditor>(p.createEditor());
 auto button=[&](const char* id){
  auto* b=dynamic_cast<juce::Button*>(find(*view,id));
  check(b&&bool(b->onClick),"missing Dice control");
  return b;
 };
 auto toggle=[&](const char* id){
  auto* b=button(id);
  b->setToggleState(!b->getToggleState(),juce::dontSendNotification);
  b->onClick();
 };
 button("dicePage")->onClick();
 toggle("lockMotion");
 button("diceArpTab")->onClick();
 toggle("lockArpRhythm");
 check(!button("lockMotion")->isVisible()&&button("lockArpRhythm")->isVisible()&&
       !button("diceBypassDrives")->isVisible()&&patch::encode(p)==base,"ARP tab leaked sound controls or changed patch");
 button("rollPatch")->onClick();
 const auto rolled=patch::encode(p);
 check(rolled!=base&&p.patchTitle()=="ARP Roll 1","ARP roll title");
 juce::MemoryBlock block;
 p.getStateInformation(block);
 auto restored=std::make_unique<MemoryLabProcessor>();
 restored->setStateInformation(block.getData(),int(block.getSize()));
 check(patch::encode(*restored)==rolled&&restored->patchTitle()=="ARP Roll 1","ARP project restore");
 view.reset();view.reset(p.createEditor());
 button("dicePage")->onClick();
 check(button("diceArpTab")->getToggleState()&&button("lockArpRhythm")->getToggleState(),"ARP choice lost");
 button("diceSoundTab")->onClick();
 check(button("lockMotion")->getToggleState()&&!button("lockArpRhythm")->isVisible(),"Sound lock lost");
 button("rollPatch")->onClick();
 const auto sound=patch::encode(p);
 check(sound!=rolled&&p.patchTitle()=="Dice Roll 2","Sound roll after ARP");
 button("diceArpTab")->onClick();button("undoRoll")->onClick();
 check(patch::encode(p)==rolled&&p.patchTitle()=="ARP Roll 1","cross-tab undo");
 button("diceStart")->onClick();
 check(patch::encode(p)==base&&p.patchTitle()=="Crosswind","ARP history start");
 button("diceLatest")->onClick();
 check(patch::encode(p)==sound&&p.patchTitle()=="Dice Roll 2","mixed history latest");
 std::cout<<"ARP Dice: 64 lock masks, part isolation, mixed history and editor/project restore passed\n";
}
