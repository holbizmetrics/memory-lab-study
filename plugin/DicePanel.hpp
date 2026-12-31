#pragma once
#include "Randomizer.hpp"

// Included after the editor palette; this is UI-only session state and actions.
class DicePanel final:public juce::Component {
 MemoryLabProcessor&processor;
 juce::TextButton soundTab{"SOUND"},arpTab{"ARP"};
 std::array<juce::ToggleButton,memorylab::RandomizerSession::arpLockCount> arpLocks;
 std::array<juce::ToggleButton,4>locks;
 std::array<juce::ToggleButton,4>partButtons;
 juce::ToggleButton multiPart{"MULTI-PART"};
 juce::ToggleButton bypassDrives{"BYPASS DRIVES"};
 juce::TextButton selectAll{"SELECT ALL"},invert{"INVERT"};
 juce::TextButton roll{"ROLL NEW SOUND"},undo{"UNDO ROLL"};
 juce::TextButton start{"START"},previous{"PREV"},next{"NEXT"},latest{"LATEST"};
 juce::Random rng;
 juce::String status{"Release held notes after a roll. SAVE a sound you want to keep."};
 void choosePage(bool arp){
  processor.randomizerSession.arpPage=arp;
  soundTab.setToggleState(!arp,juce::dontSendNotification);
  arpTab.setToggleState(arp,juce::dontSendNotification);
  for(auto& b:locks)b.setVisible(!arp);
  for(auto& b:arpLocks)b.setVisible(arp);
  bypassDrives.setVisible(!arp);
  roll.setTooltip(arp?"Vary unlocked ARP settings on Independent parts only. Sound and routing stay as set.":
   "Replace unlocked sound sections. Output, arp and fallback BPM stay unchanged. Drives stay unchanged unless BYPASS DRIVES is checked. SAVE first to keep edits.");
  status=arp?"Global and Off parts stay untouched. Choose Independent in ARP > PART ARPS to include a part.":
             "Release held notes after a roll. SAVE a sound you want to keep.";
  refresh();
 }
public:
 juce::String targetList()const{
  auto selected=memorylab::randomizer::targets(processor);
  juce::String list;
  for(int i=0;i<4;++i)if(selected[i]&&(!processor.randomizerSession.arpPage||memorylab::randomizer::canVaryArp(processor,i)))
   list<<"  P"<<i+1;
  return list;
 }
private:
 juce::String message()const{
  if(needsPartSelection())return "Check a part above or click SELECT ALL.";
  const auto& s=processor.randomizerSession;
  if(s.arpPage&&!roll.isEnabled()){
   if(std::all_of(s.arpLocked.begin(),s.arpLocked.end(),[](bool b){return b;}))
    return "Unlock at least one ARP setting to roll.";
   const auto selected=memorylab::randomizer::targets(processor);
   for(int i=0;i<4;++i)if(selected[i]&&memorylab::randomizer::independent(processor,i))
    return "No playable hits to vary. Unlock rhythm or choose a part with hits.";
   return "Choose Independent in ARP > PART ARPS for at least one target. Global and Off parts stay untouched.";
  }
  return status;
 }
 void recall(int index){
  const auto& history=processor.randomizerSession.history;
  const auto edits=history.edits;
  if(!memorylab::randomizer::recall(processor,index))status="Could not restore that sound.";
  else if(history.edits!=edits)status="Restored "+history.label()+". Your previous edits are at LATEST. Use SAVE to keep them.";
  else status="Restored "+history.label()+". Play fresh notes. SAVE keeps the whole patch.";
  refresh();
 }
 bool needsPartSelection()const{
  const auto& session=processor.randomizerSession;
  return session.multiPart&&std::none_of(session.selectedParts.begin(),session.selectedParts.end(),[](bool selected){return selected;});
 }
public:
 explicit DicePanel(MemoryLabProcessor&p):processor(p){
  setComponentID("dicePanel");
  addAndMakeVisible(soundTab);soundTab.setComponentID("diceSoundTab");
  addAndMakeVisible(arpTab);arpTab.setComponentID("diceArpTab");
  soundTab.onClick=[this]{choosePage(false);};
  arpTab.onClick=[this]{choosePage(true);};
  const char* arpNames[]{"LOCK NOTE ORDER","LOCK RHYTHM","LOCK GATE","LOCK VELOCITY","LOCK OCTAVES","LOCK DIVISION"};
  const char* arpIds[]{"lockArpOrder","lockArpRhythm","lockArpGate","lockArpVelocity","lockArpOctaves","lockArpDivision"};
  const char* tips[]{"Keep Up, Down or Up/Down.","Keep hits, rests, ties, chance, ratchets and swing. Loop length always stays fixed.",
   "Keep note duration as a percentage of each step.","Keep velocity values and accent positions.","Keep the octave range.",
   "Keep the clock division. Host tempo and fallback BPM always stay fixed."};
  for(std::size_t i=0;i<arpLocks.size();++i){
   auto& b=arpLocks[i];
   addChildComponent(b);b.setButtonText(arpNames[i]);b.setComponentID(arpIds[i]);b.setTooltip(tips[i]);
   b.setToggleState(p.randomizerSession.arpLocked[i],juce::dontSendNotification);
   b.onClick=[this,i]{processor.randomizerSession.arpLocked[i]=arpLocks[i].getToggleState();refresh();};
  }
  const char*names[]{"LOCK OSC","LOCK FILTER","LOCK ENVELOPES","LOCK MOTION"};
  const char*ids[]{"lockOscillators","lockFilter","lockEnvelopes","lockMotion"};
  for(int i=0;i<4;++i){auto&b=locks[std::size_t(i)];addAndMakeVisible(b);b.setButtonText(names[i]);b.setComponentID(ids[i]);b.setToggleState(p.randomizerSession.locked[std::size_t(i)],juce::dontSendNotification);b.onClick=[this,i]{processor.randomizerSession.locked[std::size_t(i)]=locks[std::size_t(i)].getToggleState();refresh();};}
  addAndMakeVisible(roll);addAndMakeVisible(undo);roll.setComponentID("rollPatch");undo.setComponentID("undoRoll");
  auto historyButton=[this](juce::TextButton& button,const char* id,const char* tip){
   addAndMakeVisible(button);
   button.setComponentID(id);
   button.setTooltip(tip);
  };
  historyButton(start,"diceStart","Recall the full patch from before your first roll.");
  historyButton(previous,"dicePrevious","Recall the previous full patch, including all parts and output levels.");
  historyButton(next,"diceNext","Recall the next full patch without rolling again.");
  historyButton(latest,"diceLatest","Recall the newest roll or edits. SAVE writes the current sound to disk.");
  start.onClick=[this]{recall(0);};
  previous.onClick=[this]{recall(processor.randomizerSession.history.cursor-1);};
  next.onClick=[this]{recall(processor.randomizerSession.history.cursor+1);};
  latest.onClick=[this]{recall(processor.randomizerSession.history.last());};
  addAndMakeVisible(multiPart);
  multiPart.setComponentID("diceMultiPart");
  multiPart.setToggleState(p.randomizerSession.multiPart,juce::dontSendNotification);
  multiPart.setTooltip("Roll the checked parts together. With no parts checked, turning this on starts with the part you are editing.");
  multiPart.onClick=[this]{
   auto& session=processor.randomizerSession;
   session.multiPart=multiPart.getToggleState();
   if(needsPartSelection())session.selectedParts[std::size_t(processor.editingPart.load())]=true;
   refresh();
  };
  for(int part=0;part<4;++part){
   auto& button=partButtons[std::size_t(part)];
   const auto name=juce::String(part+1);
   addAndMakeVisible(button);
   button.setButtonText("PART "+name);
   button.setComponentID("diceTargetPart"+name);
   button.setTooltip("Include Part "+name+" in the roll. You can prepare any of the four parts.");
   button.onClick=[this,part]{
    processor.randomizerSession.selectedParts[std::size_t(part)]=partButtons[std::size_t(part)].getToggleState();
    refresh();
   };
  }
  addAndMakeVisible(selectAll);
  addAndMakeVisible(invert);
  selectAll.setComponentID("diceSelectAll");
  invert.setComponentID("diceInvert");
  invert.setTooltip("Check unchecked parts and uncheck checked parts.");
  selectAll.onClick=[this]{processor.randomizerSession.selectedParts.fill(true);refresh();};
  invert.onClick=[this]{
   for(auto& selected:processor.randomizerSession.selectedParts)selected=!selected;
   refresh();
  };
  addAndMakeVisible(bypassDrives);bypassDrives.setComponentID("diceBypassDrives");bypassDrives.setToggleState(p.randomizerSession.bypassDrives,juce::dontSendNotification);
  bypassDrives.setTooltip("On the next roll, set VOICE DRIVE and SHARED DRIVE to zero. Checking alone does not change the sound. UNDO restores previous drive settings. Output and other settings can still clip.");
  bypassDrives.onClick=[this]{processor.randomizerSession.bypassDrives=bypassDrives.getToggleState();refresh();};
  undo.setTooltip("Restore the entire patch from before the last roll. Available until other sound edits, INIT, load or automation change it.");
  roll.onClick=[this]{
   if(memorylab::randomizer::roll(processor,std::uint32_t(rng.nextInt())))
    status=processor.randomizerSession.arpPage?"ARP rolled. Play fresh notes. SAVE keeps the full patch.":
      "Roll applied. Play fresh notes. SAVE to keep it or UNDO ROLL to restore the previous sounds.";
   refresh();
  };
  undo.onClick=[this]{if(memorylab::randomizer::undo(processor))status="Previous patch restored.";refresh();};
  choosePage(p.randomizerSession.arpPage);
 }
 void refresh(){
  const auto& session=processor.randomizerSession;
  for(std::size_t part=0;part<partButtons.size();++part){
   partButtons[part].setEnabled(session.multiPart);
   partButtons[part].setToggleState(session.selectedParts[part],juce::dontSendNotification);
  }
  selectAll.setEnabled(session.multiPart);
  invert.setEnabled(session.multiPart);
  roll.setButtonText(needsPartSelection()?"CHOOSE PARTS TO ROLL":session.arpPage?"ROLL ARP":session.multiPart?"ROLL SELECTED PARTS":"ROLL NEW SOUND");
  undo.setEnabled(memorylab::randomizer::canUndo(processor));
  const auto& history=session.history;
  start.setEnabled(!history.entries.empty());
  previous.setEnabled(history.cursor>0);
  next.setEnabled(history.cursor<history.last());
  latest.setEnabled(!history.entries.empty());
  roll.setEnabled(memorylab::randomizer::canRoll(processor));
  repaint();
 }
 void resized()override{
  soundTab.setBounds(242,23,98,34);arpTab.setBounds(347,23,82,34);
  for(int i=0;i<int(arpLocks.size());++i)arpLocks[i].setBounds(40+260*(i%3),106+42*(i/3),245,34);
  for(int i=0;i<4;++i)locks[std::size_t(i)].setBounds(40+196*i,111,190,32);
  multiPart.setBounds(40,207,150,32);
  for(int part=0;part<4;++part)partButtons[std::size_t(part)].setBounds(191+96*part,207,92,32);
  selectAll.setBounds(590,207,106,32);invert.setBounds(704,207,106,32);
  roll.setBounds(40,251,210,38);undo.setBounds(262,251,148,38);
  bypassDrives.setBounds(435,251,225,38);
  start.setBounds(398,308,94,32);previous.setBounds(502,308,94,32);
  next.setBounds(606,308,94,32);latest.setBounds(710,308,100,32);
 }
 void paint(juce::Graphics&g)override{
  g.setColour(panel);g.fillRoundedRectangle(getLocalBounds().toFloat(),12);
  g.setColour(white);g.setFont(juce::Font(juce::FontOptions(26.f,juce::Font::bold)));g.drawText("PATCH DICE",40,22,650,36,juce::Justification::centredLeft);
  g.setColour(muted);g.setFont(juce::Font(juce::FontOptions(14.f)));
  if(processor.randomizerSession.arpPage){
   g.drawFittedText("Vary Independent arpeggiators. Sound, routing, loop length and step pitches stay as set.",40,68,680,32,juce::Justification::topLeft,2);
   const auto parts=targetList();
   g.setColour(parts.isEmpty()?muted:amber);
   g.drawText(parts.isEmpty()?juce::String("NO ARP TARGETS"):"WILL ROLL"+parts,435,251,375,38,juce::Justification::centredLeft);
  }else{
  g.drawFittedText("Vary unlocked sound sections. Output, arpeggiator, oscillator phase reset and fallback BPM stay as set. Drives stay as set unless BYPASS DRIVES is on.",40,68,680,55,juce::Justification::topLeft,3);
  const char*descriptions[]{"Source mix, noise, pulse width, detune and interval.","Family, cutoff, moderate resonance and Classic profile.","Amplitude and filter stages, plus filter-envelope amount.","LFO 1 shape, rate, clock and depths. LFO 2-4 stay as set."};
  g.setFont(juce::Font(juce::FontOptions(13.f)));for(int i=0;i<4;++i)g.drawFittedText(descriptions[i],40+196*i,146,180,58,juce::Justification::topLeft,4);
  }
  const auto& history=processor.randomizerSession.history;
  g.setFont(juce::Font(juce::FontOptions(13.f)));
  g.setColour(muted);g.drawHorizontalLine(298,40,810);
  g.drawText("HISTORY",40,308,90,32,juce::Justification::centredLeft);
  g.setColour(amber);g.setFont(juce::Font(juce::FontOptions(16.f,juce::Font::bold)));
  g.drawText(history.label(),134,308,156,32,juce::Justification::centredLeft);
  g.setColour(muted);g.setFont(juce::Font(juce::FontOptions(13.f)));
  if(!history.entries.empty())g.drawText(juce::String(history.cursor+1)+" / "+juce::String(history.last()+1),290,308,88,32,juce::Justification::centredRight);
  g.setColour(amber);g.drawRoundedRectangle(762,26,62,62,10,2);
  for(auto point:{juce::Point<float>{778,42},{808,42},{793,57},{778,72},{808,72}})g.fillEllipse(point.x-3,point.y-3,6,6);
  g.setColour(white);g.drawFittedText(message(),40,360,785,32,juce::Justification::topLeft,2);
  g.setColour(muted);g.setFont(juce::Font(juce::FontOptions(12.f)));g.drawText("Last 32 rolls and 32 edits in this instance. Recall replaces all parts and levels. SAVE to keep a patch.",40,393,790,20,juce::Justification::centredLeft);
 }
};
