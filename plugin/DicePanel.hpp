#pragma once
#include "Randomizer.hpp"

// Included after the editor palette; this is UI-only session state and actions.
class DicePanel final:public juce::Component {
 MemoryLabProcessor&processor;
 std::array<juce::ToggleButton,4>locks;
 std::array<juce::ToggleButton,4>partButtons;
 juce::ToggleButton multiPart{"MULTI-PART"};
 juce::ToggleButton bypassDrives{"BYPASS DRIVES"};
 juce::TextButton selectAll{"SELECT ALL"},invert{"INVERT"};
 juce::TextButton roll{"ROLL NEW SOUND"},undo{"UNDO ROLL"};
 juce::TextButton start{"START"},previous{"PREV"},next{"NEXT"},latest{"LATEST"};
 juce::Random rng;
 juce::String status{"Release held notes after a roll. SAVE a sound you want to keep."};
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
  roll.setTooltip("Replace unlocked sound sections. Output, arp and fallback BPM stay unchanged. Drives stay unchanged unless BYPASS DRIVES is checked. SAVE first to keep edits.");
  undo.setTooltip("Restore the entire patch from before the last roll. Available until other sound edits, INIT, load or automation change it.");
  roll.onClick=[this]{
   if(memorylab::randomizer::roll(processor,std::uint32_t(rng.nextInt())))
    status="Roll applied. Play fresh notes. SAVE to keep it or UNDO ROLL to restore the previous sounds.";
   refresh();
  };
  undo.onClick=[this]{if(memorylab::randomizer::undo(processor))status="Previous sounds restored.";refresh();};refresh();
 }
 void refresh(){
  const auto& session=processor.randomizerSession;
  for(std::size_t part=0;part<partButtons.size();++part){
   partButtons[part].setEnabled(session.multiPart);
   partButtons[part].setToggleState(session.selectedParts[part],juce::dontSendNotification);
  }
  selectAll.setEnabled(session.multiPart);
  invert.setEnabled(session.multiPart);
  roll.setButtonText(needsPartSelection()?"CHOOSE PARTS TO ROLL":session.multiPart?"ROLL SELECTED PARTS":"ROLL NEW SOUND");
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
  g.setColour(muted);g.setFont(juce::Font(juce::FontOptions(14.f)));g.drawFittedText("Vary unlocked sound sections. Output, arpeggiator, oscillator phase reset and fallback BPM stay as set. Drives stay as set unless BYPASS DRIVES is on.",40,68,680,55,juce::Justification::topLeft,3);
  const char*descriptions[]{"Source mix, noise, pulse width, detune and interval.","Family, cutoff, moderate resonance and Classic profile.","Amplitude and filter stages, plus filter-envelope amount.","LFO 1 shape, rate, clock and depths. LFO 2-4 stay as set."};
  g.setFont(juce::Font(juce::FontOptions(13.f)));for(int i=0;i<4;++i)g.drawFittedText(descriptions[i],40+196*i,146,180,58,juce::Justification::topLeft,4);
  const auto& history=processor.randomizerSession.history;
  g.setColour(muted);g.drawHorizontalLine(298,40,810);
  g.drawText("HISTORY",40,308,90,32,juce::Justification::centredLeft);
  g.setColour(amber);g.setFont(juce::Font(juce::FontOptions(16.f,juce::Font::bold)));
  g.drawText(history.label(),134,308,156,32,juce::Justification::centredLeft);
  g.setColour(muted);g.setFont(juce::Font(juce::FontOptions(13.f)));
  if(!history.entries.empty())g.drawText(juce::String(history.cursor+1)+" / "+juce::String(history.last()+1),290,308,88,32,juce::Justification::centredRight);
  g.setColour(amber);g.drawRoundedRectangle(762,26,62,62,10,2);
  for(auto point:{juce::Point<float>{778,42},{808,42},{793,57},{778,72},{808,72}})g.fillEllipse(point.x-3,point.y-3,6,6);
  g.setColour(white);g.drawFittedText(needsPartSelection()?"Check a part above or click SELECT ALL.":status,40,360,785,32,juce::Justification::topLeft,2);
  g.setColour(muted);g.setFont(juce::Font(juce::FontOptions(12.f)));g.drawText("Last 32 rolls and 32 edits in this instance. Recall replaces all parts and levels. SAVE to keep a patch.",40,393,790,20,juce::Justification::centredLeft);
 }
};
