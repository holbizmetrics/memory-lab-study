#pragma once
#include "Recipes.hpp"

// Clipboard actions stay on the message thread. The editor owns one undo.
class RecipePanel final:public juce::Component {
 MemoryLabProcessor& processor;
 memorylab::recipes::Session session;
 juce::TextButton back{"BACK"},copy{"COPY PART"},paste{"PASTE"},preview{"PREVIEW"},apply{"APPLY"},undo{"UNDO"},cancel{"CANCEL"};
 juce::TextEditor input,diff;
 juce::TextButton capture{"CAPTURE"},changes{"COPY CHANGES"};
 juce::String status,validated;
 void clearPreview(){
  session.cancel();validated.clear();diff.clear();apply.setEnabled(false);
 }
 void finish(bool reverting){
  if(!reverting&&input.getText()!=validated){clearPreview();status="Text changed. Preview again.";repaint();return;}
  const bool ok=session.commit(reverting);
  clearPreview();
  if(ok){
   status=reverting?"Recipe undone.":"Applied. Play fresh notes. SAVE keeps the whole setup.";
   processor.presetSession.beforeLoad.clear();processor.presetSession.afterLoad.clear();
   processor.randomizerSession.beforeRoll.clear();processor.randomizerSession.afterRoll.clear();
  }else status="A target changed. Preview again before applying.";
  undo.setEnabled(!session.history.empty());repaint();
 }
public:
 explicit RecipePanel(MemoryLabProcessor& p):processor(p){
  setOpaque(true);
  for(auto* button:{&back,&copy,&paste,&preview,&apply,&undo,&cancel,&capture,&changes}){
   addAndMakeVisible(button);button->setComponentID("recipe"+button->getButtonText().removeCharacters(" "));
  }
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
  capture.onClick=[this]{
   if(memorylab::recipes::capture(processor)){
    changes.setEnabled(true);
    status="Captured all four parts. Edit sounds, then COPY CHANGES. CAPTURE replaces the reference.";
   }else status="Capture failed. Reference unchanged.";
   repaint();
  };
  changes.onClick=[this]{
   int n=memorylab::recipes::copyChanges(processor,[](const juce::String& text){
    juce::SystemClipboard::copyTextToClipboard(text);
   });
   if(n<0)status="Reference unavailable. Capture again.";
   else if(n==0)status="No changes since capture. Clipboard unchanged.";
   else status="Copied "+juce::String(n)+(n==1?" change.":" changes.")+" PASTE to inspect the settings.";
   repaint();
  };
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
  cancel.onClick=[this]{clearPreview();status="Preview cancelled. Sound unchanged.";repaint();};
  undo.setEnabled(false);apply.setEnabled(false);
 }
 void visibilityChanged()override{
  clearPreview();status="Memory Lab tweak v2 supports relative edits. Try Part 1 / Cutoff -= 1 oct or Part 1 / Amp / Attack += 80 ms";
 }
 void resized()override{
  capture.setBounds(438,18,118,34);changes.setBounds(566,18,168,34);
  back.setBounds(745,18,96,34);copy.setBounds(25,66,144,34);paste.setBounds(179,66,98,34);
  preview.setBounds(287,66,118,34);
  input.setBounds(25,112,380,236);diff.setBounds(421,112,420,236);
  apply.setBounds(421,66,113,34);cancel.setBounds(544,66,112,34);undo.setBounds(726,66,115,34);
 }
 void paint(juce::Graphics& g)override{
  g.fillAll(panel);g.setColour(white);g.setFont(juce::Font(juce::FontOptions(23.f,juce::Font::bold)));
  g.drawText("SOUND RECIPES   /   PART "+juce::String(processor.editingPart.load()+1),25,15,403,36,juce::Justification::centredLeft);
  g.setColour(mint);g.setFont(juce::Font(juce::FontOptions(15.f)));
  g.drawFittedText(status,25,354,816,38,juce::Justification::centredLeft,2);
  g.setColour(muted);g.setFont(juce::Font(juce::FontOptions(13.f)));
  g.drawText("Part numbers in the recipe set the targets. Check PLAY and allocation on PARTS to hear them.",25,394,816,22,juce::Justification::centredLeft);
 }
};
