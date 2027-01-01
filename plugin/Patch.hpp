#pragma once
#include "Processor.hpp"
#include <cstdlib>
#include <limits>
#include <set>

namespace memorylab::patch {
inline constexpr int schemaVersion=36;
inline bool isSawShape(const juce::String& id){
 const auto base=id.fromLastOccurrenceOf("__",false,false);
 return base.startsWith("bank1")||base.startsWith("bank2");
}
// Explicit user action on the message thread; never reset on editor creation.
inline void initialise(MemoryLabProcessor& processor){
 for(auto* p:processor.getParameters()){p->beginChangeGesture();p->setValueNotifyingHost(p->getDefaultValue());p->endChangeGesture();}
 for(auto& lane:processor.motionLanes)lane=0;
 for(auto& style:processor.motionStyles)style=0;
 for(auto& ms:processor.intervalGlideMs)ms=20;
 for(auto& word:processor.playingModes)word=MemoryLabProcessor::defaultPlaying;
 for(auto& bank:processor.sawBanks)bank=0;
 for(auto& arp:processor.partArps)arp=MemoryLabProcessor::defaultArp;
 for(auto& a:processor.patterns)a.store({});
 processor.disabledParts=0;
 processor.setPatchTitle("Init");
 processor.updateHostDisplay(juce::AudioProcessor::ChangeDetails{}.withNonParameterStateChanged(true));
}
inline juce::String encode(MemoryLabProcessor& processor){
 juce::XmlElement root("MemoryLabPatch");root.setAttribute("schemaVersion",schemaVersion);
 processor.writePartArps(root);
 processor.writeSawBanks(root);
 processor.writePlaying(root);
 processor.writeGlides(root);
 processor.writeMotionLanes(root);
 processor.writePartPlayback(root);
 for(auto* base:processor.getParameters())if(auto* p=dynamic_cast<juce::RangedAudioParameter*>(base)){
  auto* entry=root.createNewChildElement("PARAM");entry->setAttribute("id",p->paramID);
  entry->setAttribute("value",double(p->convertFrom0to1(p->getValue())));
 }
 return root.toString();
}

// Validate the complete patch before applying any value. File loading is a
// message-thread action; it is deliberately separate from host state migration.
inline juce::Result apply(MemoryLabProcessor& processor,const juce::String& text){
 auto root=juce::parseXML(text);
 const auto version=root?root->getIntAttribute("schemaVersion"):0;
 if(!root||!root->hasTagName("MemoryLabPatch")||version<1||version>schemaVersion||
    root->getStringAttribute("schemaVersion")!=juce::String(version))
  return juce::Result::fail("This is not a supported Memory Lab patch.");
 const bool legacy=root->getStringAttribute("schemaVersion")=="1";
 const bool oldOscillators=legacy||root->getStringAttribute("schemaVersion")=="2";
 const bool oldNoise=oldOscillators||root->getStringAttribute("schemaVersion")=="3";
 std::array<int,4> styles{};
 if(version>=36&&!MemoryLabProcessor::readMotionStyles(*root,styles))
  return juce::Result::fail("The patch contains invalid motion shape settings.");
 std::array<std::uint64_t,4> lanes{};
 std::array<int,4> times{{20,20,20,20}};
 std::array<int,4> modes{};
 std::array<int,4> banks{};
 std::array<int,4> local{};local.fill(MemoryLabProcessor::defaultArp);
 ArpPatterns rhythms;
 if(version>=34&&!MemoryLabProcessor::readPatterns(*root,rhythms))
  return juce::Result::fail("Invalid part rhythm.");
 if(version>=33&&!MemoryLabProcessor::readPartArps(*root,local))
  return juce::Result::fail("Invalid part arpeggiator settings.");
 if(version>=32&&!MemoryLabProcessor::readSawBanks(*root,banks))
  return juce::Result::fail("Invalid saw bank selection.");
 modes.fill(MemoryLabProcessor::defaultPlaying);
 if(version>=31&&!MemoryLabProcessor::readPlaying(*root,modes))
  return juce::Result::fail("Invalid keyboard playing mode.");
 if(version>=30&&!MemoryLabProcessor::readGlides(*root,times))
  return juce::Result::fail("Invalid OSC 2 Glide. Use 0 to 2000 ms.");
 if(version>=28&&!MemoryLabProcessor::readMotionLanes(*root,lanes))
  return juce::Result::fail("The patch contains an invalid motion lane.");
 unsigned disabled=0;
 if(version>=29&&!MemoryLabProcessor::readPartPlayback(*root,disabled))
  return juce::Result::fail("The patch contains an invalid part playback selection.");
 const bool oldExtended=version<27;
 const bool oldLfoFade=oldExtended&&root->getStringAttribute("schemaVersion")!="26";
 const bool oldMpeTimbre=oldLfoFade&&root->getStringAttribute("schemaVersion")!="25";
 const bool oldMpePressure=oldMpeTimbre&&root->getStringAttribute("schemaVersion")!="24";
 const bool oldMpe=oldMpePressure&&root->getStringAttribute("schemaVersion")!="23";
 const bool oldUnison=oldMpe&&root->getStringAttribute("schemaVersion")!="22";
 const bool oldStereo=oldUnison&&root->getStringAttribute("schemaVersion")!="21";
 const bool oldVoicePath=oldStereo&&root->getStringAttribute("schemaVersion")!="20";
 const bool oldOsc1Pwm=oldVoicePath&&root->getStringAttribute("schemaVersion")!="19";
 const bool oldFilterMod=oldOsc1Pwm&&root->getStringAttribute("schemaVersion")!="18";
 const bool oldEnvelopeOptions=oldFilterMod&&root->getStringAttribute("schemaVersion")!="17";
 const bool oldPolarity=oldEnvelopeOptions&&root->getStringAttribute("schemaVersion")!="16";
 const bool oldParts=oldPolarity&&root->getStringAttribute("schemaVersion")!="15";
 const bool oldModern=oldParts&&root->getStringAttribute("schemaVersion")!="14";
 const bool oldVcos=oldModern&&root->getStringAttribute("schemaVersion")!="13";
 const bool oldRoutes=oldVcos&&root->getStringAttribute("schemaVersion")!="12";
 const bool oldEnvelopes=oldRoutes&&root->getStringAttribute("schemaVersion")!="11";
 const bool oldMore=oldEnvelopes&&root->getStringAttribute("schemaVersion")!="10";
 const bool oldSecond=oldMore&&root->getStringAttribute("schemaVersion")!="9";
 const bool oldExpression=oldSecond&&root->getStringAttribute("schemaVersion")!="8";
 const bool oldClock=oldExpression&&root->getStringAttribute("schemaVersion")!="7";
 const bool oldShape=oldClock&&root->getStringAttribute("schemaVersion")!="6";
 const bool oldFamily=oldShape&&root->getStringAttribute("schemaVersion")!="5";
 std::set<juce::String> seen;
 std::vector<std::pair<juce::RangedAudioParameter*,float>> values;
 for(auto* entry:root->getChildIterator()){
  const auto id=entry->getStringAttribute("id");auto* p=processor.state.getParameter(id);
  if(!entry->hasTagName("PARAM")||!p||(version<35&&isSawShape(id))||(oldExtended&&id.endsWith("extendedLowPass"))||(oldLfoFade&&id.endsWith("env3Lfo1Depth"))||(oldMpeTimbre&&id.endsWith("mpeTimbreDepth"))||(oldMpePressure&&id.endsWith("mpePressureDepth"))||(oldMpe&&id=="mpePitch")||(oldUnison&&(id.endsWith("unisonSize")||id.endsWith("unisonDetune")))||(oldStereo&&id.endsWith("stereoSpread"))||(oldVoicePath&&id.endsWith("postFilterAmp"))||(oldOsc1Pwm&&id.contains("osc1Pwm"))||(oldFilterMod&&id.contains("filterMod"))||(oldEnvelopeOptions&&(id.endsWith("Curve")||id.endsWith("TimeScale")))||(oldPolarity&&id.endsWith("Unipolar"))||(oldParts&&(id.startsWith("part")||id=="splitNote"))||(oldModern&&(id=="modernEnabled"||id=="modernProfile"||id=="modernBandwidth"))||(oldVcos&&(id=="osc1PulseLevel"||id=="osc2SawLevel"||id=="osc1Width"))||(oldRoutes&&(id=="lfoAmp"||id=="lfo2Amp"||id=="lfo3Amp"||id=="lfo4Amp"||id=="ampPitch"||id=="fltPitch"||id=="env3Pwm"||id=="env4Pwm"))||(oldEnvelopes&&(id.startsWith("env3")||id.startsWith("env4")))||(oldMore&&(id.startsWith("lfo3")||id.startsWith("lfo4")))||(oldSecond&&id.startsWith("lfo2"))||(legacy&&id=="voiceDrive")||(oldOscillators&&(id=="sawLevel"||id=="pulseLevel"||id=="osc2Interval"))||(oldNoise&&id=="noiseLevel")||(oldExpression&&(id=="keyTrack"||id=="ampVelocity"||id=="filterVelocity"))||(oldClock&&(id=="lfoSync"||id=="lfoDivision"||id=="lfoRetrigger"||id=="lfoBpm"))||(oldShape&&id=="lfoShape")||(oldFamily&&id=="filterFamily")||!seen.insert(id).second)
   return juce::Result::fail("The patch contains an unknown or repeated control.");
  const auto raw=entry->getStringAttribute("value").trim();const auto* start=raw.toRawUTF8();char* end=nullptr;
  const double value=std::strtod(start,&end);
  const double minimum=p->convertFrom0to1(0),maximum=p->convertFrom0to1(1);
  // XML's decimal representation can round a float endpoint just outside its
  // exact double value. Admit only double-formatting error, not a float ULP
  // or parameter-step tolerance. Zero remains exact; all checks precede edits.
  const auto rounding=[](double bound){return 8*std::numeric_limits<double>::epsilon()*std::abs(bound);};
  if(end==start||*end!='\0'||!std::isfinite(value)||value<minimum-rounding(minimum)||value>maximum+rounding(maximum))
   return juce::Result::fail("The patch contains an invalid value for "+id+".");
  values.emplace_back(p,p->convertTo0to1(float(juce::jlimit(minimum,maximum,value))));
 }
 if(version<35)for(auto* control:processor.getParameters()){
  auto* p=dynamic_cast<juce::RangedAudioParameter*>(control);
  if(p&&isSawShape(p->paramID)&&(!oldParts||!p->paramID.startsWith("part")))
   values.emplace_back(p,p->getDefaultValue());
 }
 if(oldExtended)for(int part=0;part<4;++part)if(!oldParts||part==0)
  values.emplace_back(processor.state.getParameter(MemoryLabProcessor::partId(part,"extendedLowPass")),0.f);
 if(oldLfoFade)for(int part=0;part<4;++part)if(!oldParts||part==0)
  values.emplace_back(processor.state.getParameter(MemoryLabProcessor::partId(part,"env3Lfo1Depth")),0.f);
 if(oldMpeTimbre)for(int part=0;part<4;++part)if(!oldParts||part==0)
  values.emplace_back(processor.state.getParameter(MemoryLabProcessor::partId(part,"mpeTimbreDepth")),0.5f);
 if(oldMpePressure)for(int part=0;part<4;++part)if(!oldParts||part==0)
  values.emplace_back(processor.state.getParameter(MemoryLabProcessor::partId(part,"mpePressureDepth")),0.5f);
 if(oldMpe)values.emplace_back(processor.state.getParameter("mpePitch"),0.f);
 if(oldUnison)for(auto*base:processor.getParameters())if(auto*p=dynamic_cast<juce::RangedAudioParameter*>(base))if((p->paramID.endsWith("unisonSize")||p->paramID.endsWith("unisonDetune"))&&!(oldParts&&p->paramID.startsWith("part")))values.emplace_back(p,p->getDefaultValue());
 if(oldStereo)for(auto*base:processor.getParameters())if(auto*p=dynamic_cast<juce::RangedAudioParameter*>(base))if(p->paramID.endsWith("stereoSpread")&&!(oldParts&&p->paramID.startsWith("part")))values.emplace_back(p,p->getDefaultValue());
 if(oldVoicePath)for(auto*base:processor.getParameters())if(auto*p=dynamic_cast<juce::RangedAudioParameter*>(base))if(p->paramID.endsWith("postFilterAmp")&&!(oldParts&&p->paramID.startsWith("part")))values.emplace_back(p,p->getDefaultValue());
 if(oldOsc1Pwm)for(auto*base:processor.getParameters())if(auto*p=dynamic_cast<juce::RangedAudioParameter*>(base))if(p->paramID.contains("osc1Pwm")&&!(oldParts&&p->paramID.startsWith("part")))values.emplace_back(p,p->getDefaultValue());
 if(oldFilterMod)for(auto*base:processor.getParameters())if(auto*p=dynamic_cast<juce::RangedAudioParameter*>(base))if(p->paramID.contains("filterMod")&&!(oldParts&&p->paramID.startsWith("part")))values.emplace_back(p,p->getDefaultValue());
 if(oldEnvelopeOptions)for(auto*base:processor.getParameters())if(auto*p=dynamic_cast<juce::RangedAudioParameter*>(base))if((p->paramID.endsWith("Curve")||p->paramID.endsWith("TimeScale"))&&!(oldParts&&p->paramID.startsWith("part")))values.emplace_back(p,p->getDefaultValue());
 if(oldPolarity)for(auto*base:processor.getParameters())if(auto*p=dynamic_cast<juce::RangedAudioParameter*>(base))if(p->paramID.endsWith("Unipolar")&&!(oldParts&&p->paramID.startsWith("part")))values.emplace_back(p,p->getDefaultValue());
 if(oldParts)for(auto*base:processor.getParameters())if(auto*p=dynamic_cast<juce::RangedAudioParameter*>(base))if(p->paramID.startsWith("part")||p->paramID=="splitNote")values.emplace_back(p,p->getDefaultValue());
 if(oldModern)for(const char*id:{"modernEnabled","modernProfile","modernBandwidth"}){auto*p=processor.state.getParameter(id);values.emplace_back(p,p->getDefaultValue());}
 if(oldVcos)for(const char*id:{"osc1PulseLevel","osc2SawLevel","osc1Width"}){auto*p=processor.state.getParameter(id);values.emplace_back(p,p->getDefaultValue());}
 if(oldRoutes)for(const char*id:{"lfoAmp","lfo2Amp","lfo3Amp","lfo4Amp","ampPitch","fltPitch","env3Pwm","env4Pwm"}){auto*p=processor.state.getParameter(id);values.emplace_back(p,p->getDefaultValue());}
 if(oldEnvelopes)for(const char*id:{"env3Delay","env3Attack","env3Hold","env3Decay","env3Sustain","env3Release","env3Pitch","env3Cutoff","env4Delay","env4Attack","env4Hold","env4Decay","env4Sustain","env4Release","env4Pitch","env4Cutoff"}){auto*p=processor.state.getParameter(id);values.emplace_back(p,p->getDefaultValue());}
 if(oldMore)for(const char*id:{"lfo3Rate","lfo3Pitch","lfo3Pwm","lfo3Cutoff","lfo3Shape","lfo3Sync","lfo3Division","lfo3Retrigger","lfo3Bpm","lfo4Rate","lfo4Pitch","lfo4Pwm","lfo4Cutoff","lfo4Shape","lfo4Sync","lfo4Division","lfo4Retrigger","lfo4Bpm"}){auto*p=processor.state.getParameter(id);values.emplace_back(p,p->getDefaultValue());}
 if(oldSecond)for(const char*id:{"lfo2Rate","lfo2Pitch","lfo2Pwm","lfo2Cutoff","lfo2Shape","lfo2Sync","lfo2Division","lfo2Retrigger","lfo2Bpm"}){auto*p=processor.state.getParameter(id);values.emplace_back(p,p->getDefaultValue());}
 if(oldExpression)for(const char*id:{"keyTrack","ampVelocity","filterVelocity"}){auto*p=processor.state.getParameter(id);values.emplace_back(p,p->getDefaultValue());}
 if(oldClock)for(const char*id:{"lfoSync","lfoDivision","lfoRetrigger","lfoBpm"}){auto*p=processor.state.getParameter(id);values.emplace_back(p,p->getDefaultValue());}
 if(oldShape)values.emplace_back(processor.state.getParameter("lfoShape"),0.f);
 if(oldFamily)values.emplace_back(processor.state.getParameter("filterFamily"),0.f);
 if(legacy)values.emplace_back(processor.state.getParameter("voiceDrive"),0.f);
 if(oldNoise)values.emplace_back(processor.state.getParameter("noiseLevel"),0.f);
 if(oldOscillators)for(const char*id:{"sawLevel","pulseLevel","osc2Interval"}){auto*p=processor.state.getParameter(id);values.emplace_back(p,p->getDefaultValue());}
 if(values.size()!=std::size_t(processor.getParameters().size()))
  return juce::Result::fail("The patch does not contain every control.");
 for(const auto& value:values){auto* p=value.first;p->beginChangeGesture();p->setValueNotifyingHost(value.second);p->endChangeGesture();}
 for(int p=0;p<4;++p)processor.intervalGlideMs[p]=times[p];
 for(int part=0;part<4;++part){processor.motionLanes[part]=lanes[part];processor.motionStyles[part]=styles[part];}
 for(int p=0;p<4;++p)processor.patterns[p].store(rhythms[p]);
 for(int p=0;p<4;++p)processor.partArps[p]=local[p];
 for(int p=0;p<4;++p)processor.sawBanks[p]=banks[p];
 for(int p=0;p<4;++p)processor.playingModes[p]=modes[p];
 processor.disabledParts=disabled;
 processor.updateHostDisplay(juce::AudioProcessor::ChangeDetails{}.withNonParameterStateChanged(true));
 return juce::Result::ok();
}

inline void rememberFile(MemoryLabProcessor& processor,const juce::File& file){
 processor.navigation={file,{},{},{},processor.navigationGeneration.load(),{},0};
 const auto title=file.getFileNameWithoutExtension();
 processor.setPatchTitle(title);
 auto& h=processor.randomizerSession.history;
 if(!h.entries.empty()&&h.entries[std::size_t(h.cursor)].patch==encode(processor))
  h.entries[std::size_t(h.cursor)].title=title;
 processor.updateHostDisplay(juce::AudioProcessor::ChangeDetails{}.withNonParameterStateChanged(true));
}
inline juce::Result save(MemoryLabProcessor& processor,const juce::File& file){
 juce::TemporaryFile temporary(file);
 if(!temporary.getFile().replaceWithText(encode(processor))||!temporary.overwriteTargetFileWithTemporary())
  return juce::Result::fail("Could not save the patch. Check the folder and file permissions.");
 rememberFile(processor,file);
 return juce::Result::ok();
}
inline juce::Result applyFile(MemoryLabProcessor& processor,const juce::File& file){
 if(!file.existsAsFile()||file.getSize()<=0||file.getSize()>1024*1024)
  return juce::Result::fail("Choose a Memory Lab patch file smaller than 1 MB.");
 return apply(processor,file.loadFileAsString());
}
inline juce::Result load(MemoryLabProcessor& processor,const juce::File& file){
 auto result=applyFile(processor,file);
 if(result.wasOk())rememberFile(processor,file);
 return result;
}
}
