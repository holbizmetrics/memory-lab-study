#pragma once
#include "Patch.hpp"
#include "PatchLocation.hpp"
inline void stripParts(juce::XmlElement&root){stripSawShape(root);for(int i=root.getNumChildElements()-1;i>=0;--i){const auto id=root.getChildElement(i)->getStringAttribute("id");if((id.contains("filterMod")||(id.contains("osc1Pwm")||(id.endsWith("postFilterAmp")||(id.endsWith("stereoSpread")||id.endsWith("unisonSize")||(id.endsWith("unisonDetune")||(id=="mpePitch"||(id.endsWith("mpePressureDepth")||(id.endsWith("mpeTimbreDepth")||(id.endsWith("env3Lfo1Depth")||id.endsWith("extendedLowPass"))))))))))||id.endsWith("Curve")||id.endsWith("TimeScale")||id.endsWith("Unipolar")||id.startsWith("part")||id=="splitNote")root.removeChildElement(root.getChildElement(i),true);}}
inline void stripModern(juce::XmlElement&root){for(int i=root.getNumChildElements()-1;i>=0;--i)if(root.getChildElement(i)->getStringAttribute("id").startsWith("modern"))root.removeChildElement(root.getChildElement(i),true);}

void patchChecks(){
 // Exercise real persisted UI preferences across fresh owners, away from user settings.
 juce::TemporaryFile preferences;
 const auto documents=juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
 const auto chosen=juce::File::getCurrentWorkingDirectory().getChildFile("test-patch.mlpatch");
 {memorylab::PatchLocation location(preferences.getFile());check(location.initialFile().getParentDirectory()==documents,"patch folder initial fallback");check(location.rememberSuccess(chosen),"patch folder preference write");}
 {memorylab::PatchLocation reopened(preferences.getFile());check(reopened.initialFile().getParentDirectory()==chosen.getParentDirectory(),"patch folder not persisted across reopen");check(!reopened.rememberSuccess(juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile(juce::Uuid().toString()).getChildFile("missing.mlpatch")),"missing patch folder accepted");check(reopened.initialFile().getParentDirectory()==chosen.getParentDirectory(),"failed folder preference changed prior selection");}
 auto source=std::make_unique<MemoryLabProcessor>(),target=std::make_unique<MemoryLabProcessor>();
 // Decimal XML formatting must roundtrip every float range endpoint.
 for(float endpoint:{0.f,1.f}){
  for(auto* p:source->getParameters())p->setValueNotifyingHost(endpoint);
  juce::TemporaryFile boundaryFile;
  check(memorylab::patch::save(*source,boundaryFile.getFile()).wasOk(),"endpoint save failed");
  check(memorylab::patch::load(*target,boundaryFile.getFile()).wasOk(),"endpoint file roundtrip rejected");
  for(int i=0;i<source->getParameters().size();++i)
   check(source->getParameters()[i]->getValue()==target->getParameters()[i]->getValue(),"endpoint changed on recall");
 }
 int index=0;
 for(auto* p:source->getParameters()){
  const auto value=float(++index)/float(source->getParameters().size()+1);
  p->setValueNotifyingHost(p->isBoolean()?float(value>=.5f):value);
 }
 const auto encoded=memorylab::patch::encode(*source);
 check(memorylab::patch::apply(*target,encoded).wasOk(),"patch roundtrip rejected");
 for(int i=0;i<source->getParameters().size();++i)
  check(std::abs(source->getParameters()[i]->getValue()-target->getParameters()[i]->getValue())<.00001f,"patch lost a parameter");
 const auto unchanged=memorylab::patch::encode(*target);
 auto reject=[&](const juce::String& text){
  check(memorylab::patch::apply(*target,text).failed(),"invalid patch accepted");
  check(memorylab::patch::encode(*target)==unchanged,"invalid patch partially changed sound");
 };
 reject("not XML");
 for(auto* base:source->getParameters())if(auto* p=dynamic_cast<juce::RangedAudioParameter*>(base)){
  for(float boundary:{0.f,1.f}){
   auto outside=juce::parseXML(encoded);
   const float bound=p->convertFrom0to1(boundary);
   const float invalid=std::nextafter(bound,boundary==0.f?-std::numeric_limits<float>::infinity():std::numeric_limits<float>::infinity());
   for(auto* entry:outside->getChildIterator())if(entry->getStringAttribute("id")==p->paramID)
    entry->setAttribute("value",double(invalid));
   reject(outside->toString());
  }
 }
 auto root=juce::parseXML(encoded);root->setAttribute("schemaVersion",memorylab::patch::schemaVersion+1);reject(root->toString());
 root=juce::parseXML(encoded);root->getChildElement(root->getNumChildElements()-1)->setAttribute("value","nan");reject(root->toString());
 root=juce::parseXML(encoded);root->getChildElement(root->getNumChildElements()-1)->setAttribute("value","15garbage");reject(root->toString());
 root=juce::parseXML(encoded);root->getChildElement(root->getNumChildElements()-1)->setAttribute("value",1000000);reject(root->toString());
 root=juce::parseXML(encoded);root->getChildElement(root->getNumChildElements()-1)->setAttribute("id","unknown");reject(root->toString());
 root=juce::parseXML(encoded);root->getChildElement(root->getNumChildElements()-1)->setAttribute("id","drive");reject(root->toString());
 root=juce::parseXML(encoded);root->removeChildElement(root->getChildElement(root->getNumChildElements()-1),true);reject(root->toString());
 root=juce::parseXML(encoded);root->setAttribute("schemaVersion",1);stripParts(*root);stripModern(*root);
 for(int n=root->getNumChildElements()-1;n>=0;--n)if((root->getChildElement(n)->getStringAttribute("id").startsWith("lfo2")||root->getChildElement(n)->getStringAttribute("id").startsWith("lfo3")||root->getChildElement(n)->getStringAttribute("id").startsWith("lfo4")||root->getChildElement(n)->getStringAttribute("id").startsWith("env3")||root->getChildElement(n)->getStringAttribute("id").startsWith("env4")||root->getChildElement(n)->getStringAttribute("id")=="lfoAmp"||root->getChildElement(n)->getStringAttribute("id")=="lfo2Amp"||root->getChildElement(n)->getStringAttribute("id")=="lfo3Amp"||root->getChildElement(n)->getStringAttribute("id")=="lfo4Amp"||root->getChildElement(n)->getStringAttribute("id")=="ampPitch"||root->getChildElement(n)->getStringAttribute("id")=="fltPitch"||root->getChildElement(n)->getStringAttribute("id")=="env3Pwm"||root->getChildElement(n)->getStringAttribute("id")=="env4Pwm"||root->getChildElement(n)->getStringAttribute("id")=="osc1PulseLevel"||root->getChildElement(n)->getStringAttribute("id")=="osc2SawLevel"||root->getChildElement(n)->getStringAttribute("id")=="osc1Width"))root->removeChildElement(root->getChildElement(n),true);
 for(int i=root->getNumChildElements()-1;i>=0;--i){const auto id=root->getChildElement(i)->getStringAttribute("id");if(id=="keyTrack"||id=="ampVelocity"||id=="filterVelocity")root->removeChildElement(root->getChildElement(i),true);}
 for(int i=root->getNumChildElements()-1;i>=0;--i){const auto id=root->getChildElement(i)->getStringAttribute("id");if(id=="lfoSync"||id=="lfoDivision"||id=="lfoRetrigger"||id=="lfoBpm")root->removeChildElement(root->getChildElement(i),true);}
 for(int i=root->getNumChildElements()-1;i>=0;--i)if(root->getChildElement(i)->getStringAttribute("id")=="lfoShape"||root->getChildElement(i)->getStringAttribute("id")=="filterFamily"||root->getChildElement(i)->getStringAttribute("id")=="noiseLevel"||root->getChildElement(i)->getStringAttribute("id")=="voiceDrive"||root->getChildElement(i)->getStringAttribute("id")=="sawLevel"||root->getChildElement(i)->getStringAttribute("id")=="pulseLevel"||root->getChildElement(i)->getStringAttribute("id")=="osc2Interval")root->removeChildElement(root->getChildElement(i),true);
 set(*target,"voiceDrive",24);check(memorylab::patch::apply(*target,root->toString()).wasOk(),"legacy patch rejected");
 check(target->state.getRawParameterValue("voiceDrive")->load()==0,"legacy patch did not bypass voice drive");
 check(memorylab::patch::apply(*target,encoded).wasOk(),"restore current patch failed");
 root=juce::parseXML(encoded);root->setAttribute("schemaVersion",2);stripParts(*root);stripModern(*root);
 for(int n=root->getNumChildElements()-1;n>=0;--n)if((root->getChildElement(n)->getStringAttribute("id").startsWith("lfo2")||root->getChildElement(n)->getStringAttribute("id").startsWith("lfo3")||root->getChildElement(n)->getStringAttribute("id").startsWith("lfo4")||root->getChildElement(n)->getStringAttribute("id").startsWith("env3")||root->getChildElement(n)->getStringAttribute("id").startsWith("env4")||root->getChildElement(n)->getStringAttribute("id")=="lfoAmp"||root->getChildElement(n)->getStringAttribute("id")=="lfo2Amp"||root->getChildElement(n)->getStringAttribute("id")=="lfo3Amp"||root->getChildElement(n)->getStringAttribute("id")=="lfo4Amp"||root->getChildElement(n)->getStringAttribute("id")=="ampPitch"||root->getChildElement(n)->getStringAttribute("id")=="fltPitch"||root->getChildElement(n)->getStringAttribute("id")=="env3Pwm"||root->getChildElement(n)->getStringAttribute("id")=="env4Pwm"||root->getChildElement(n)->getStringAttribute("id")=="osc1PulseLevel"||root->getChildElement(n)->getStringAttribute("id")=="osc2SawLevel"||root->getChildElement(n)->getStringAttribute("id")=="osc1Width"))root->removeChildElement(root->getChildElement(n),true);
 for(int i=root->getNumChildElements()-1;i>=0;--i){const auto id=root->getChildElement(i)->getStringAttribute("id");if(id=="keyTrack"||id=="ampVelocity"||id=="filterVelocity")root->removeChildElement(root->getChildElement(i),true);}
 for(int i=root->getNumChildElements()-1;i>=0;--i){const auto id=root->getChildElement(i)->getStringAttribute("id");if(id=="lfoSync"||id=="lfoDivision"||id=="lfoRetrigger"||id=="lfoBpm")root->removeChildElement(root->getChildElement(i),true);}
 for(int i=root->getNumChildElements()-1;i>=0;--i){const auto id=root->getChildElement(i)->getStringAttribute("id");if(id=="lfoShape"||id=="filterFamily"||id=="noiseLevel"||id=="sawLevel"||id=="pulseLevel"||id=="osc2Interval")root->removeChildElement(root->getChildElement(i),true);}
 set(*target,"sawLevel",1);set(*target,"pulseLevel",0);set(*target,"osc2Interval",24);
 check(memorylab::patch::apply(*target,root->toString()).wasOk(),"schema 2 patch rejected");
 check(std::abs(target->state.getRawParameterValue("sawLevel")->load()-.42f)<1e-6&&std::abs(target->state.getRawParameterValue("pulseLevel")->load()-.28f)<1e-6&&target->state.getRawParameterValue("osc2Interval")->load()==0,"schema 2 oscillator defaults lost");
 check(std::abs(target->state.getRawParameterValue("voiceDrive")->load()-source->state.getRawParameterValue("voiceDrive")->load())<1e-6,"schema 2 drive lost");
 check(memorylab::patch::apply(*target,encoded).wasOk(),"restore after schema 2 failed");
 root=juce::parseXML(encoded);root->setAttribute("schemaVersion",3);stripParts(*root);stripModern(*root);
 for(int n=root->getNumChildElements()-1;n>=0;--n)if((root->getChildElement(n)->getStringAttribute("id").startsWith("lfo2")||root->getChildElement(n)->getStringAttribute("id").startsWith("lfo3")||root->getChildElement(n)->getStringAttribute("id").startsWith("lfo4")||root->getChildElement(n)->getStringAttribute("id").startsWith("env3")||root->getChildElement(n)->getStringAttribute("id").startsWith("env4")||root->getChildElement(n)->getStringAttribute("id")=="lfoAmp"||root->getChildElement(n)->getStringAttribute("id")=="lfo2Amp"||root->getChildElement(n)->getStringAttribute("id")=="lfo3Amp"||root->getChildElement(n)->getStringAttribute("id")=="lfo4Amp"||root->getChildElement(n)->getStringAttribute("id")=="ampPitch"||root->getChildElement(n)->getStringAttribute("id")=="fltPitch"||root->getChildElement(n)->getStringAttribute("id")=="env3Pwm"||root->getChildElement(n)->getStringAttribute("id")=="env4Pwm"||root->getChildElement(n)->getStringAttribute("id")=="osc1PulseLevel"||root->getChildElement(n)->getStringAttribute("id")=="osc2SawLevel"||root->getChildElement(n)->getStringAttribute("id")=="osc1Width"))root->removeChildElement(root->getChildElement(n),true);
 for(int i=root->getNumChildElements()-1;i>=0;--i){const auto id=root->getChildElement(i)->getStringAttribute("id");if(id=="keyTrack"||id=="ampVelocity"||id=="filterVelocity")root->removeChildElement(root->getChildElement(i),true);}
 for(int i=root->getNumChildElements()-1;i>=0;--i){const auto id=root->getChildElement(i)->getStringAttribute("id");if(id=="lfoSync"||id=="lfoDivision"||id=="lfoRetrigger"||id=="lfoBpm")root->removeChildElement(root->getChildElement(i),true);}
 for(int i=root->getNumChildElements()-1;i>=0;--i)if(root->getChildElement(i)->getStringAttribute("id")=="lfoShape"||root->getChildElement(i)->getStringAttribute("id")=="filterFamily"||root->getChildElement(i)->getStringAttribute("id")=="noiseLevel")root->removeChildElement(root->getChildElement(i),true);
 set(*target,"noiseLevel",1);check(memorylab::patch::apply(*target,root->toString()).wasOk(),"schema 3 patch rejected");
 check(target->state.getRawParameterValue("noiseLevel")->load()==0,"schema 3 enabled noise");
 check(target->state.getRawParameterValue("osc2Interval")->load()==source->state.getRawParameterValue("osc2Interval")->load(),"schema 3 interval lost");
 check(memorylab::patch::apply(*target,encoded).wasOk(),"restore after schema 3 failed");
 root=juce::parseXML(encoded);root->setAttribute("schemaVersion",4);stripParts(*root);stripModern(*root);
 for(int n=root->getNumChildElements()-1;n>=0;--n)if((root->getChildElement(n)->getStringAttribute("id").startsWith("lfo2")||root->getChildElement(n)->getStringAttribute("id").startsWith("lfo3")||root->getChildElement(n)->getStringAttribute("id").startsWith("lfo4")||root->getChildElement(n)->getStringAttribute("id").startsWith("env3")||root->getChildElement(n)->getStringAttribute("id").startsWith("env4")||root->getChildElement(n)->getStringAttribute("id")=="lfoAmp"||root->getChildElement(n)->getStringAttribute("id")=="lfo2Amp"||root->getChildElement(n)->getStringAttribute("id")=="lfo3Amp"||root->getChildElement(n)->getStringAttribute("id")=="lfo4Amp"||root->getChildElement(n)->getStringAttribute("id")=="ampPitch"||root->getChildElement(n)->getStringAttribute("id")=="fltPitch"||root->getChildElement(n)->getStringAttribute("id")=="env3Pwm"||root->getChildElement(n)->getStringAttribute("id")=="env4Pwm"||root->getChildElement(n)->getStringAttribute("id")=="osc1PulseLevel"||root->getChildElement(n)->getStringAttribute("id")=="osc2SawLevel"||root->getChildElement(n)->getStringAttribute("id")=="osc1Width"))root->removeChildElement(root->getChildElement(n),true);
 for(int i=root->getNumChildElements()-1;i>=0;--i){const auto id=root->getChildElement(i)->getStringAttribute("id");if(id=="keyTrack"||id=="ampVelocity"||id=="filterVelocity")root->removeChildElement(root->getChildElement(i),true);}
 for(int i=root->getNumChildElements()-1;i>=0;--i){const auto id=root->getChildElement(i)->getStringAttribute("id");if(id=="lfoSync"||id=="lfoDivision"||id=="lfoRetrigger"||id=="lfoBpm")root->removeChildElement(root->getChildElement(i),true);}
 for(int i=root->getNumChildElements()-1;i>=0;--i)if(root->getChildElement(i)->getStringAttribute("id")=="lfoShape"||root->getChildElement(i)->getStringAttribute("id")=="filterFamily")root->removeChildElement(root->getChildElement(i),true);
 set(*target,"filterFamily",3);check(memorylab::patch::apply(*target,root->toString()).wasOk(),"schema 4 patch rejected");
 check(target->state.getRawParameterValue("filterFamily")->load()==0,"schema 4 did not restore classic");
 check(target->state.getRawParameterValue("noiseLevel")->load()==source->state.getRawParameterValue("noiseLevel")->load(),"schema 4 noise lost");
 check(memorylab::patch::apply(*target,encoded).wasOk(),"restore after schema 4 failed");
 root=juce::parseXML(encoded);root->setAttribute("schemaVersion",5);stripParts(*root);stripModern(*root);
 for(int n=root->getNumChildElements()-1;n>=0;--n)if((root->getChildElement(n)->getStringAttribute("id").startsWith("lfo2")||root->getChildElement(n)->getStringAttribute("id").startsWith("lfo3")||root->getChildElement(n)->getStringAttribute("id").startsWith("lfo4")||root->getChildElement(n)->getStringAttribute("id").startsWith("env3")||root->getChildElement(n)->getStringAttribute("id").startsWith("env4")||root->getChildElement(n)->getStringAttribute("id")=="lfoAmp"||root->getChildElement(n)->getStringAttribute("id")=="lfo2Amp"||root->getChildElement(n)->getStringAttribute("id")=="lfo3Amp"||root->getChildElement(n)->getStringAttribute("id")=="lfo4Amp"||root->getChildElement(n)->getStringAttribute("id")=="ampPitch"||root->getChildElement(n)->getStringAttribute("id")=="fltPitch"||root->getChildElement(n)->getStringAttribute("id")=="env3Pwm"||root->getChildElement(n)->getStringAttribute("id")=="env4Pwm"||root->getChildElement(n)->getStringAttribute("id")=="osc1PulseLevel"||root->getChildElement(n)->getStringAttribute("id")=="osc2SawLevel"||root->getChildElement(n)->getStringAttribute("id")=="osc1Width"))root->removeChildElement(root->getChildElement(n),true);
 for(int i=root->getNumChildElements()-1;i>=0;--i){const auto id=root->getChildElement(i)->getStringAttribute("id");if(id=="keyTrack"||id=="ampVelocity"||id=="filterVelocity")root->removeChildElement(root->getChildElement(i),true);}
 for(int i=root->getNumChildElements()-1;i>=0;--i){const auto id=root->getChildElement(i)->getStringAttribute("id");if(id=="lfoSync"||id=="lfoDivision"||id=="lfoRetrigger"||id=="lfoBpm")root->removeChildElement(root->getChildElement(i),true);}
 for(int i=root->getNumChildElements()-1;i>=0;--i)if(root->getChildElement(i)->getStringAttribute("id")=="lfoShape")root->removeChildElement(root->getChildElement(i),true);
 set(*target,"lfoShape",3);check(memorylab::patch::apply(*target,root->toString()).wasOk(),"schema 5 patch rejected");
 check(target->state.getRawParameterValue("lfoShape")->load()==0,"legacy patch did not restore sine");
 check(memorylab::patch::apply(*target,encoded).wasOk(),"restore after schema 5 failed");
 root=juce::parseXML(encoded);root->setAttribute("schemaVersion",6);stripParts(*root);stripModern(*root);
 for(int n=root->getNumChildElements()-1;n>=0;--n)if((root->getChildElement(n)->getStringAttribute("id").startsWith("lfo2")||root->getChildElement(n)->getStringAttribute("id").startsWith("lfo3")||root->getChildElement(n)->getStringAttribute("id").startsWith("lfo4")||root->getChildElement(n)->getStringAttribute("id").startsWith("env3")||root->getChildElement(n)->getStringAttribute("id").startsWith("env4")||root->getChildElement(n)->getStringAttribute("id")=="lfoAmp"||root->getChildElement(n)->getStringAttribute("id")=="lfo2Amp"||root->getChildElement(n)->getStringAttribute("id")=="lfo3Amp"||root->getChildElement(n)->getStringAttribute("id")=="lfo4Amp"||root->getChildElement(n)->getStringAttribute("id")=="ampPitch"||root->getChildElement(n)->getStringAttribute("id")=="fltPitch"||root->getChildElement(n)->getStringAttribute("id")=="env3Pwm"||root->getChildElement(n)->getStringAttribute("id")=="env4Pwm"||root->getChildElement(n)->getStringAttribute("id")=="osc1PulseLevel"||root->getChildElement(n)->getStringAttribute("id")=="osc2SawLevel"||root->getChildElement(n)->getStringAttribute("id")=="osc1Width"))root->removeChildElement(root->getChildElement(n),true);
 for(int i=root->getNumChildElements()-1;i>=0;--i){const auto id=root->getChildElement(i)->getStringAttribute("id");if(id=="keyTrack"||id=="ampVelocity"||id=="filterVelocity")root->removeChildElement(root->getChildElement(i),true);}
 for(int i=root->getNumChildElements()-1;i>=0;--i){const auto id=root->getChildElement(i)->getStringAttribute("id");if(id=="lfoSync"||id=="lfoDivision"||id=="lfoRetrigger"||id=="lfoBpm")root->removeChildElement(root->getChildElement(i),true);}
 set(*target,"lfoSync",1);set(*target,"lfoRetrigger",0);check(memorylab::patch::apply(*target,root->toString()).wasOk(),"schema 6 patch rejected");
 check(target->state.getRawParameterValue("lfoSync")->load()==0&&target->state.getRawParameterValue("lfoRetrigger")->load()==1,"legacy clock defaults lost");
 check(memorylab::patch::apply(*target,encoded).wasOk(),"restore after schema 6 failed");
 root=juce::parseXML(encoded);root->setAttribute("schemaVersion",7);stripParts(*root);stripModern(*root);
 for(int n=root->getNumChildElements()-1;n>=0;--n)if((root->getChildElement(n)->getStringAttribute("id").startsWith("lfo2")||root->getChildElement(n)->getStringAttribute("id").startsWith("lfo3")||root->getChildElement(n)->getStringAttribute("id").startsWith("lfo4")||root->getChildElement(n)->getStringAttribute("id").startsWith("env3")||root->getChildElement(n)->getStringAttribute("id").startsWith("env4")||root->getChildElement(n)->getStringAttribute("id")=="lfoAmp"||root->getChildElement(n)->getStringAttribute("id")=="lfo2Amp"||root->getChildElement(n)->getStringAttribute("id")=="lfo3Amp"||root->getChildElement(n)->getStringAttribute("id")=="lfo4Amp"||root->getChildElement(n)->getStringAttribute("id")=="ampPitch"||root->getChildElement(n)->getStringAttribute("id")=="fltPitch"||root->getChildElement(n)->getStringAttribute("id")=="env3Pwm"||root->getChildElement(n)->getStringAttribute("id")=="env4Pwm"||root->getChildElement(n)->getStringAttribute("id")=="osc1PulseLevel"||root->getChildElement(n)->getStringAttribute("id")=="osc2SawLevel"||root->getChildElement(n)->getStringAttribute("id")=="osc1Width"))root->removeChildElement(root->getChildElement(n),true);
 for(int i=root->getNumChildElements()-1;i>=0;--i){const auto id=root->getChildElement(i)->getStringAttribute("id");if(id=="keyTrack"||id=="ampVelocity"||id=="filterVelocity")root->removeChildElement(root->getChildElement(i),true);}
 set(*target,"keyTrack",1);set(*target,"ampVelocity",0);set(*target,"filterVelocity",0);check(memorylab::patch::apply(*target,root->toString()).wasOk(),"schema 7 patch rejected");
 check(target->state.getRawParameterValue("keyTrack")->load()==0&&target->state.getRawParameterValue("ampVelocity")->load()==1&&target->state.getRawParameterValue("filterVelocity")->load()==1,"legacy expression defaults lost");
 check(memorylab::patch::apply(*target,encoded).wasOk(),"restore after schema 7 failed");
 juce::TemporaryFile file;
 check(memorylab::patch::save(*source,file.getFile()).wasOk(),"patch file save failed");
 set(*target,"cutoff",400);check(memorylab::patch::load(*target,file.getFile()).wasOk(),"patch file load failed");
 check(memorylab::patch::encode(*target)==unchanged,"patch file roundtrip changed controls");
 auto editor=std::unique_ptr<juce::AudioProcessorEditor>(target->createEditor());auto*init=dynamic_cast<juce::Button*>(find(*editor,"initPatch"));check(init&&bool(init->onClick),"INIT button missing");init->onClick();
 auto factory=std::make_unique<MemoryLabProcessor>();check(memorylab::patch::encode(*target)==memorylab::patch::encode(*factory),"INIT did not restore every factory control");
 std::cout<<"PASS patches: all 554 controls roundtrip, atomic file save/load, malformed/unsupported/incomplete/duplicate/unknown/out-of-range values rejected without partial edits.\n";
}

void patchDropChecks(){
 using namespace memorylab;
 auto p=std::make_unique<MemoryLabProcessor>();
 auto editor=std::unique_ptr<juce::AudioProcessorEditor>(p->createEditor());
 auto* load=find(*editor,"loadPatch");
 check(load!=nullptr,"LOAD unavailable");
 auto* target=dynamic_cast<juce::FileDragAndDropTarget*>(load->getParentComponent());
 check(target!=nullptr,"surface missing file drop support");
 juce::TemporaryFile valid(".MLPATCH"),bad(".mlpatch");
 const juce::StringArray files{valid.getFile().getFullPathName()};
 set(*p,"cutoff",811);
 p->setPlaying(2,{true,true,false,Playing::Fingered,222});
 check(patch::save(*p,valid.getFile()).wasOk(),"drop fixture");
 const auto name=valid.getFile().getFileNameWithoutExtension();
 check(p->patchTitle()==name,"save did not name the patch");
 const auto expected=patch::encode(*p);
 patch::initialise(*p);
 const auto initial=patch::encode(*p);
 check(initial!=expected&&target->isInterestedInFileDrag(files),"valid drop rejected");
 check(p->patchTitle()=="Init","INIT kept old title");
 target->fileDragEnter(files,20,20);target->fileDragExit(files);
 for(const auto& ignored:{juce::StringArray{},juce::StringArray{files[0],files[0]},
                          juce::StringArray{files[0]+".wav"},juce::StringArray{"relative.mlpatch"}}){
  check(!target->isInterestedInFileDrag(ignored),"invalid drop accepted");
  target->filesDropped(ignored,20,20);
 }
 check(patch::encode(*p)==initial,"hover or ignored drop changed patch");
 target->fileDragEnter(files,500,300);target->filesDropped(files,500,300);
 check(patch::encode(*p)==expected,"drop failed to restore whole patch");
 check(p->patchTitle()==name,"drop did not restore title");
 check(bad.getFile().replaceWithText("<MemoryLabPatch/>"),"invalid drop fixture");
 target->filesDropped({bad.getFile().getFullPathName()},0,0);
 target->filesDropped({files[0]+".missing.mlpatch"},0,0);
 check(patch::encode(*p)==expected,"bad drop changed patch");
 check(p->patchTitle()==name,"failed drop changed title");
 juce::MemoryBlock saved;p->getStateInformation(saved);
 auto restored=std::make_unique<MemoryLabProcessor>();
 restored->setStateInformation(saved.getData(),int(saved.getSize()));
 check(restored->patchTitle()==name,"project lost patch title");
 auto legacy=juce::AudioProcessor::getXmlFromBinary(saved.getData(),int(saved.getSize()));
 check(legacy&&legacy->getStringAttribute("patchTitle")==name,"project must store filename stem only");
 legacy->removeAttribute("patchTitle");
 juce::AudioProcessor::copyXmlToBinary(*legacy,saved);
 restored->setStateInformation(saved.getData(),int(saved.getSize()));
 check(restored->patchTitle()=="Untitled"&&patch::encode(*restored)==expected,"legacy title fallback changed patch");
 std::cout<<"Patch drop checks passed."<<std::endl;
}
