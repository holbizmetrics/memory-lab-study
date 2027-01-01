#pragma once
#include "Patch.hpp"

namespace memorylab::patch {
inline bool canBrowse(const MemoryLabProcessor& p){
 return p.navigation.generation==p.navigationGeneration.load()&&p.navigation.current!=juce::File{};
}

// Look for the closest neighbour and the wrap target in a single pass.
// Do this on clicks only, so additions and removals are visible immediately.
inline juce::File neighbour(const juce::File& current,bool forward){
 const auto name=current.getFileName();
 const auto precedes=[forward](const juce::String& a,const juce::String& b){
  const int order=a.compareNatural(b);
  const int total=order==0?a.compare(b):order;
  return forward?total<0:total>0;
 };
 juce::String nearest,wrap;
 const auto folder=current.getParentDirectory();
 for(const auto& entry:juce::RangedDirectoryIterator(folder,false,"*",juce::File::findFiles)){
  const auto file=entry.getFile();
  const auto candidate=file.getFileName();
  if(file==current||!candidate.endsWithIgnoreCase(".mlpatch"))continue;
  if(wrap.isEmpty()||precedes(candidate,wrap))wrap=candidate;
  if(precedes(name,candidate)&&(nearest.isEmpty()||precedes(candidate,nearest)))nearest=candidate;
 }
 if(wrap.isEmpty())return {};
 return folder.getChildFile(nearest.isEmpty()?wrap:nearest);
}

inline juce::Result navigate(MemoryLabProcessor& p,int direction){
 if(!canBrowse(p))return juce::Result::fail("Load or drop a patch to browse its folder.");
 auto& nav=p.navigation;
 const bool undo=direction==0;
 if(undo&&nav.before.isEmpty())return juce::Result::fail("No patch switch to undo.");
 // The loaded file stays the anchor for Undo. After an error, the next
 // click in the same direction can advance past that particular file.
 const auto& start=direction==nav.failedDirection&&!undo?nav.failedFile:nav.current;
 const auto file=undo?nav.previous:neighbour(start,direction>0);
 nav.failedFile=juce::File{};
 nav.failedDirection=0;
 if(!undo&&file==nav.current)
  return juce::Result::fail("Back at "+file.getFileName()+". Your edits are unchanged.");
 if(file==juce::File{})return juce::Result::fail("No other patches found in "+nav.current.getParentDirectory().getFileName()+".");
 const auto title=undo?nav.title:file.getFileNameWithoutExtension();
 // Capture unsaved edits, including non-parameter state. Avoid rememberFile
 // here because a browse must never rename the current Dice history entry.
 const auto before=undo?juce::String{}:encode(p);
 const auto beforeTitle=undo?juce::String{}:p.patchTitle();
 if(!canBrowse(p))return juce::Result::fail("Project changed. Load or drop a patch again.");
 const auto result=undo?apply(p,nav.before):applyFile(p,file);
 if(result.failed()){
  if(!undo){
   nav.failedFile=file;
   nav.failedDirection=direction;
  }
  return juce::Result::fail(file.getFileName()+" - "+result.getErrorMessage()
                           +(undo?"":" Click the same arrow to skip."));
 }
 nav.previous=undo?juce::File{}:nav.current;
 nav.current=file;
 nav.before=before;
 nav.title=beforeTitle;
 p.setPatchTitle(title);
 p.updateHostDisplay(juce::AudioProcessor::ChangeDetails{}.withNonParameterStateChanged(true));
 return juce::Result::ok();
}
}
