#pragma once
#include "Recipes.hpp"

// Clipboard actions stay on the message thread. The editor owns one undo.
class RecipePanel final:public juce::Component {
 MemoryLabProcessor& processor;
 memorylab::recipes::Session session;
 juce::TextButton back{"BACK"},copy{"COPY PART"},paste{"PASTE"},preview{"PREVIEW"},apply{"APPLY"},undo{"UNDO"},cancel{"CANCEL"};
 juce::TextEditor input,diff;
 juce::TextButton capture{"CAPTURE"},changes{"COPY CHANGES"},relativeCopy{"COPY RELATIVE"};
 juce::Slider strength;
 juce::String status,validated;
 void clearPreview(){
  strength.setEnabled(false);
  session.cancel();validated.clear();diff.clear();apply.setEnabled(false);
 }
 void finish(bool reverting){
  if(!reverting&&input.getText()!=validated){clearPreview();status="Text changed. Preview again.";repaint();return;}
  const auto applied=session.summary;
  const bool ok=session.commit(reverting);
  clearPreview();
  if(ok){
   status=reverting?"Recipe undone.":"Applied. Adjust STRENGTH while playing. UNDO restores the starting sound.";
   if(!reverting){
    validated=input.getText();
    strength.setValue(100,juce::dontSendNotification);
    strength.setEnabled(true);
    diff.setText(applied,false);diff.setCaretPosition(0);
   }
   processor.presetSession.beforeLoad.clear();processor.presetSession.afterLoad.clear();
   processor.randomizerSession.beforeRoll.clear();processor.randomizerSession.afterRoll.clear();
  }else status="A target changed. Preview again before applying.";
  undo.setEnabled(!session.history.empty());repaint();
 }
public:
 explicit RecipePanel(MemoryLabProcessor& p):processor(p){
  setOpaque(true);
  for(auto* button:{&back,&copy,&paste,&preview,&apply,&undo,&cancel,&capture,&changes,&relativeCopy}){
   addAndMakeVisible(button);button->setComponentID("recipe"+button->getButtonText().removeCharacters(" "));
  }
  addAndMakeVisible(strength);
  strength.setComponentID("recipeStrength");strength.setName("Recipe strength");
  strength.setSliderStyle(juce::Slider::LinearHorizontal);
  strength.setTextBoxStyle(juce::Slider::TextBoxRight,false,64,24);
  strength.setRange(0,100,1);strength.setTextValueSuffix(" %");
  strength.setValue(100,juce::dontSendNotification);strength.setEnabled(false);
  strength.setTooltip("Apply first. 0% restores the starting values. Choices switch at 50%. 100% gives the full recipe.");
  strength.onValueChange=[this]{
   if(!strength.isEnabled())return;
   if(input.getText()!=validated||!session.strength(juce::roundToInt(strength.getValue()))){
    clearPreview();undo.setEnabled(!session.history.empty());
    status="Recipe or targets changed. Preview again.";repaint();return;
   }
   diff.setText(session.summary,false);diff.setCaretPosition(0);
   status="Live changes. Choices switch at 50%. SAVE keeps the current sound.";repaint();
  };
  for(auto* box:{&input,&diff}){
   addAndMakeVisible(box);box->setMultiLine(true,true);box->setReturnKeyStartsNewLine(true);
   box->setColour(juce::TextEditor::backgroundColourId,juce::Colour(0xff101819));
   box->setColour(juce::TextEditor::textColourId,white);
   box->setFont(juce::Font(juce::FontOptions(15.f)));
  }
  input.setComponentID("recipeInput");diff.setComponentID("recipeDiff");
  input.setName("Recipe text");diff.setName("Pending changes");diff.setReadOnly(true);
  input.setText("Memory Lab tweak v1\nPart 1 / Cutoff = 900 Hz\nPart 1 / Amp / Attack = 50 ms",false);
  input.onTextChange=[this]{if(validated.isNotEmpty()&&input.getText()!=validated){clearPreview();status="Text changed. Preview again.";repaint();}};
  back.onClick=[this]{clearPreview();setVisible(false);};
  capture.setTooltip("Remember all four parts as the reference. Capture again to replace it.");
  changes.setTooltip("Copy only settings that differ from the reference, across all four parts.");
  changes.setEnabled(!processor.recipeReference.isEmpty());
  relativeCopy.setEnabled(changes.isEnabled());
  relativeCopy.setTooltip("Copy edits since CAPTURE as v2 ratios and differences. Choices stay fixed.");
  capture.onClick=[this]{
   if(memorylab::recipes::capture(processor)){
    changes.setEnabled(true);relativeCopy.setEnabled(true);
    status="Captured all four parts. Edit sounds, then COPY CHANGES for fixed values or COPY RELATIVE for v2.";
   }else status="Capture failed. Reference unchanged.";
   repaint();
  };
  auto exportEdits=[this](bool asRelative){
   int n=memorylab::recipes::copyChanges(processor,[](const juce::String& text){
    juce::SystemClipboard::copyTextToClipboard(text);
   },asRelative);
   if(n<0)status="Reference unavailable. Capture again.";
   else if(n==0)status="No changes since capture. Clipboard unchanged.";
   else status="Copied "+juce::String(n)+(n==1?" change.":" changes.")+" PASTE to inspect the settings.";
   repaint();
  };
  changes.onClick=[exportEdits]{exportEdits(false);};
  relativeCopy.onClick=[exportEdits]{exportEdits(true);};
  copy.onClick=[this]{
   const int part=processor.editingPart.load();
   auto text=memorylab::recipes::copy(processor,part);
   if(text.isNotEmpty())juce::SystemClipboard::copyTextToClipboard(text);
   status=text.isEmpty()?"Copy failed.":"Copied Part "+juce::String(part+1)+" settings. PASTE to inspect or edit.";
   repaint();
  };
  paste.onClick=[this]{
   clearPreview();
   auto text=juce::SystemClipboard::getTextFromClipboard();
   if(text.length()>65536||text.trim().isEmpty())status="Clipboard is empty or exceeds 64K.";
   else{input.setText(text,false);input.setCaretPosition(0);status="Check the part numbers, then preview.";}
   repaint();
  };
  preview.onClick=[this]{
   clearPreview();
   auto text=input.getText();
   status=session.preview(processor,text);
   if(status.isEmpty()){
    validated=text;diff.setText(session.summary,false);diff.setCaretPosition(0);
    status=juce::String(int(session.pending.size()))+" changes ready. Review the target parts before applying.";
    apply.setEnabled(true);
   }
   repaint();
  };
  apply.onClick=[this]{finish(false);};undo.onClick=[this]{finish(true);};
  cancel.onClick=[this]{clearPreview();status="Preview and strength control cleared. Current sound kept.";repaint();};
  undo.setEnabled(false);apply.setEnabled(false);
 }
 void visibilityChanged()override{
  clearPreview();status="Memory Lab tweak v2 supports relative edits. Try Part 1 / Cutoff -= 1 oct or Part 1 / Amp / Attack += 80 ms";
 }
 void resized()override{
  capture.setBounds(325,18,98,34);changes.setBounds(431,18,147,34);relativeCopy.setBounds(586,18,150,34);
  back.setBounds(745,18,96,34);copy.setBounds(25,66,144,34);paste.setBounds(179,66,98,34);
  preview.setBounds(287,66,118,34);
  input.setBounds(25,112,380,202);diff.setBounds(421,112,420,202);
  strength.setBounds(132,321,709,32);
  apply.setBounds(421,66,113,34);cancel.setBounds(544,66,112,34);undo.setBounds(726,66,115,34);
 }
 void paint(juce::Graphics& g)override{
  g.fillAll(panel);g.setColour(white);g.setFont(juce::Font(juce::FontOptions(19.f,juce::Font::bold)));
  g.drawText("SOUND RECIPES / PART "+juce::String(processor.editingPart.load()+1),25,15,294,36,juce::Justification::centredLeft);
  g.setColour(mint);g.setFont(juce::Font(juce::FontOptions(15.f)));
  g.drawText("STRENGTH",25,321,104,32,juce::Justification::centredLeft);
  g.drawFittedText(status,25,354,816,38,juce::Justification::centredLeft,2);
  g.setColour(muted);g.setFont(juce::Font(juce::FontOptions(13.f)));
  g.drawText("Part numbers in the recipe set the targets. Check PLAY and allocation on PARTS to hear them.",25,394,816,22,juce::Justification::centredLeft);
 }
};
