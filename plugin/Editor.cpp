#include "Editor.hpp"
#include "Patch.hpp"
#include "PatchLocation.hpp"
#include "PatchNavigation.hpp"
#include <string>
#include <complex>

namespace {
const auto ink=juce::Colour(0xff101819),panel=juce::Colour(0xff1a2729),mint=juce::Colour(0xffb9e7cb),amber=juce::Colour(0xffe8b879),white=juce::Colour(0xffe5eee8),muted=juce::Colour(0xff91a9a1);
struct Control{const char*id;const char*name;const char*unit;const char*help;};
const std::array<Control,8>voice{{
 {"detune","DETUNE","cents","Spacing between the two oscillators."},
 {"width","PULSE WIDTH","","Shape of oscillator 2. Range 0.10 to 0.90."},
 {"cutoff","CUTOFF","Hz","Sets the center frequency of the classic filter."},
 {"resonance","RESONANCE","Q","Emphasis and decay around the filter frequency."},
 {"profile","CLASSIC PROFILE","","Classic family only: high-pass through notch to low-pass."},
 {"drive","SHARED DRIVE","","Intentional saturation after voices mix. Zero bypasses. OUTPUT controls loudness."},
 {"depth","MEMORY","","How strongly recent signal energy affects the drive."},
 {"recovery","RECOVERY","ms","How long the output drive takes to recover."}
}};
const std::array<Control,8>expressionControls{{
 {"ampVelocity","AMP VELOCITY","","100% keeps the original velocity response. 0% gives all note velocities the same source level. Applies to oscillators and noise."},
 {"filterVelocity","FILTER ENV VEL","","Velocity scaling of the filter envelope. 100% is the original response; 0% uses the full ENV AMOUNT at any velocity. ENV AMOUNT must be nonzero."},
 {"keyTrack","KEY TRACK","","Cutoff follows note pitch around C4. 100% doubles cutoff each octave up; 0% keeps base cutoff fixed. Pitch bend does not move this reference."},
 {"mpePressureDepth","MPE PRESSURE","oct","Member-channel aftertouch to cutoff. Requires MPE PITCH on PARTS. Positive opens the filter; negative closes it."},
 {"pressure","PRESSURE","oct","Existing channel-pressure to cutoff route. Zero disables the route."},
 {"unisonSize","UNISON","voices","Stacks 1, 2 or 4 voices per note within this part's voice reservation. Changing the count silences this part."},
 {"unisonDetune","UNISON DETUNE","cents","Detunes stacked voices evenly around the note. The value is the distance to each outer voice."},
 {"stereoSpread","STEREO SPREAD","","Spreads voices across the stereo output for this part. Zero centers every voice. Adjusts held notes. Mono output stays centered."}
}};
const std::array<Control,8>motion{{
 {"lfoRate","LFO RATE","Hz","LFO speed in Hz when tempo sync is off. Timing options are on MOTION / CLOCK."},
 {"vibrato","VIBRATO","cents","Selected LFO pitch movement on both oscillators."},
 {"pwm","PULSE MOTION","","Selected LFO movement of pulse width."},
 {"filterLfo","FILTER MOTION","oct","Selected LFO movement of filter cutoff."},
 {"filterEnv","FILTER ENV","oct","Velocity-scaled envelope amount. Edit its stages on ENVELOPES / FILTER."},
 {"env3Lfo1Depth","ENV 3 FADE","","Lets ENV 3 shape every LFO 1 destination. 0% leaves LFO 1 at full depth. 100% follows ENV 3. Edit that contour on ENVELOPES / ENV 3."},
 {"lfoShape","LFO SHAPE","","Sine, triangle, rising saw or 50% pulse. Shared shape for pitch, pulse-width and cutoff routes. Saw/pulse have intentional jumps."},
 {"lfoAmp","AMP DEPTH","","Attenuation-only tremolo after the filter, before voice drive. Zero bypasses; negative reverses phase."}
}};
const std::array<Control,8>motionClock{{
 {"lfoSync","TEMPO SYNC","","On follows host BPM when valid, otherwise FALLBACK BPM. This controls speed, not song-position phase."},
 {"lfoDivision","DIVISION","","Length of one LFO cycle when TEMPO SYNC is on. T means triplet."},
 {"lfoRetrigger","NOTE RETRIGGER","","On: each note starts at phase zero. Off: all notes join a shared free-running phase, including after silence. Separate from oscillator phase reset."},
 {"lfoBpm","FALLBACK BPM","BPM","Used for synced LFO speed when the host supplies no valid tempo. Independent of the arpeggiator."},
 {"lfoRate","FREE RATE","Hz","LFO speed when TEMPO SYNC is off."},
 {"lfoShape","LFO SHAPE","","Sine, triangle, rising saw or 50% pulse."},
 {"filterLfo","FILTER MOTION","oct","Selected LFO depth on cutoff. Zero disables this route."},
 {"lfoUnipolar","POLARITY","","BIPOLAR: -1 to +1. UNIPOLAR: 0 to +1 for pitch, width and cutoff. AMP DEPTH keeps its full attenuation cycle in both modes. Switches smooth over 20 ms."}
}};
const std::array<Control,8>motion2{{
 {"lfo2Rate","LFO 2 RATE","Hz","Independent LFO 2 speed. Tempo/retrigger options are on CLOCK 2."},
 {"lfo2Pitch","LFO 2 PITCH","cents","LFO 2 pitch modulation on both oscillators, added to LFO 1. Zero disables this route."},
 {"lfo2Pwm","LFO 2 PULSE","","LFO 2 pulse-width modulation, added to LFO 1 before width clamps."},
 {"lfo2Cutoff","LFO 2 FILTER","oct","Independent LFO 2 cutoff modulation. Added in octaves to LFO 1, envelope, pressure and tracking."},
 {"lfo2Shape","LFO 2 SHAPE","","Independent sine, triangle, rising saw or pulse. Saw/pulse have intentional jumps."},
 {"cutoff","BASE CUTOFF","Hz","Base filter frequency before both LFOs, envelope, pressure and tracking."},
 {"resonance","RESONANCE","Q","Filter emphasis; keep moderate for a clean modulation comparison."},
 {"lfo2Amp","AMP DEPTH","","Attenuation-only tremolo after the filter, before voice drive. Zero bypasses; negative reverses phase."}
}};
const std::array<Control,8>motion2Clock{{
 {"lfo2Sync","TEMPO SYNC 2","","LFO 2 follows host BPM when valid, otherwise FALLBACK BPM 2. Speed sync, not song-position alignment."},
 {"lfo2Division","DIVISION 2","","Length of one LFO 2 cycle when TEMPO SYNC 2 is on."},
 {"lfo2Retrigger","RETRIGGER 2","","On: each note starts LFO 2 at phase zero. Off: notes join its independent free-running phase."},
 {"lfo2Bpm","FALLBACK BPM 2","BPM","LFO 2 fallback when the host has no valid BPM. Independent of LFO 1 and arp fallback."},
 {"lfo2Rate","FREE RATE 2","Hz","LFO 2 speed when tempo sync is off."},
 {"lfo2Shape","LFO 2 SHAPE","","Independent sine, triangle, rising saw or pulse."},
 {"lfo2Cutoff","LFO 2 FILTER","oct","LFO 2 cutoff depth. Zero disables this route."},
 {"lfo2Unipolar","POLARITY","","BIPOLAR: -1 to +1. UNIPOLAR: 0 to +1 for pitch, width and cutoff. AMP DEPTH keeps its full attenuation cycle in both modes. Switches smooth over 20 ms."}
}};
const std::array<Control,8>motion3{{
 {"lfo3Rate","LFO 3 RATE","Hz","Independent LFO 3 speed. Tempo/retrigger options are on CLOCK 3."},
 {"lfo3Pitch","LFO 3 PITCH","cents","LFO 3 pitch modulation on both oscillators, added to LFO 1. Zero disables this route."},
 {"lfo3Pwm","LFO 3 PULSE","","LFO 3 pulse-width modulation, added to LFO 1 before width clamps."},
 {"lfo3Cutoff","LFO 3 FILTER","oct","Independent LFO 3 cutoff modulation. Added in octaves to LFO 1, envelope, pressure and tracking."},
 {"lfo3Shape","LFO 3 SHAPE","","Independent sine, triangle, rising saw or pulse. Saw/pulse have intentional jumps."},
 {"cutoff","BASE CUTOFF","Hz","Base filter frequency before both LFOs, envelope, pressure and tracking."},
 {"resonance","RESONANCE","Q","Filter emphasis; keep moderate for a clean modulation comparison."},
 {"lfo3Amp","AMP DEPTH","","Attenuation-only tremolo after the filter, before voice drive. Zero bypasses; negative reverses phase."}
}};
const std::array<Control,8>motion3Clock{{
 {"lfo3Sync","TEMPO SYNC 3","","LFO 3 follows host BPM when valid, otherwise FALLBACK BPM 3. Speed sync, not song-position alignment."},
 {"lfo3Division","DIVISION 3","","Length of one LFO 3 cycle when TEMPO SYNC 3 is on."},
 {"lfo3Retrigger","RETRIGGER 3","","On: each note starts LFO 3 at phase zero. Off: notes join its independent free-running phase."},
 {"lfo3Bpm","FALLBACK BPM 3","BPM","LFO 3 fallback when the host has no valid BPM. Independent of LFO 1 and arp fallback."},
 {"lfo3Rate","FREE RATE 3","Hz","LFO 3 speed when tempo sync is off."},
 {"lfo3Shape","LFO 3 SHAPE","","Independent sine, triangle, rising saw or pulse."},
 {"lfo3Cutoff","LFO 3 FILTER","oct","LFO 3 cutoff depth. Zero disables this route."},
 {"lfo3Unipolar","POLARITY","","BIPOLAR: -1 to +1. UNIPOLAR: 0 to +1 for pitch, width and cutoff. AMP DEPTH keeps its full attenuation cycle in both modes. Switches smooth over 20 ms."}
}};
const std::array<Control,8>motion4{{
 {"lfo4Rate","LFO 4 RATE","Hz","Independent LFO 4 speed. Tempo/retrigger options are on CLOCK 4."},
 {"lfo4Pitch","LFO 4 PITCH","cents","LFO 4 pitch modulation on both oscillators, added to LFO 1. Zero disables this route."},
 {"lfo4Pwm","LFO 4 PULSE","","LFO 4 pulse-width modulation, added to LFO 1 before width clamps."},
 {"lfo4Cutoff","LFO 4 FILTER","oct","Independent LFO 4 cutoff modulation. Added in octaves to LFO 1, envelope, pressure and tracking."},
 {"lfo4Shape","LFO 4 SHAPE","","Independent sine, triangle, rising saw or pulse. Saw/pulse have intentional jumps."},
 {"cutoff","BASE CUTOFF","Hz","Base filter frequency before both LFOs, envelope, pressure and tracking."},
 {"resonance","RESONANCE","Q","Filter emphasis; keep moderate for a clean modulation comparison."},
 {"lfo4Amp","AMP DEPTH","","Attenuation-only tremolo after the filter, before voice drive. Zero bypasses; negative reverses phase."}
}};
const std::array<Control,8>motion4Clock{{
 {"lfo4Sync","TEMPO SYNC 4","","LFO 4 follows host BPM when valid, otherwise FALLBACK BPM 4. Speed sync, not song-position alignment."},
 {"lfo4Division","DIVISION 4","","Length of one LFO 4 cycle when TEMPO SYNC 4 is on."},
 {"lfo4Retrigger","RETRIGGER 4","","On: each note starts LFO 4 at phase zero. Off: notes join its independent free-running phase."},
 {"lfo4Bpm","FALLBACK BPM 4","BPM","LFO 4 fallback when the host has no valid BPM. Independent of LFO 1 and arp fallback."},
 {"lfo4Rate","FREE RATE 4","Hz","LFO 4 speed when tempo sync is off."},
 {"lfo4Shape","LFO 4 SHAPE","","Independent sine, triangle, rising saw or pulse."},
 {"lfo4Cutoff","LFO 4 FILTER","oct","LFO 4 cutoff depth. Zero disables this route."},
 {"lfo4Unipolar","POLARITY","","BIPOLAR: -1 to +1. UNIPOLAR: 0 to +1 for pitch, width and cutoff. AMP DEPTH keeps its full attenuation cycle in both modes. Switches smooth over 20 ms."}
}};
const std::array<Control,8> env3Controls{{
 {"env3Delay","DELAY","ms","Envelope 3 delay; stage settings apply to the next note."},
 {"env3Attack","ATTACK","ms","Envelope 3 attack; stage settings apply to the next note."},
 {"env3Hold","HOLD","ms","Envelope 3 hold; stage settings apply to the next note."},
 {"env3Decay","DECAY","ms","Envelope 3 decay; stage settings apply to the next note."},
 {"env3Sustain","SUSTAIN","","Envelope 3 sustain; stage settings apply to the next note."},
 {"env3Release","RELEASE","ms","Envelope 3 release; stage settings apply to the next note."},
 {"env3Curve","CURVE","","LEGACY keeps existing linear stages. CURVED uses a rising-target attack and curved decay/release. Applies on the next note; not a measured hardware match."},
 {"env3TimeScale","TIME SCALE","","Scale the displayed base stage times. Nonzero scaled stages clamp to 0.1 ms through 100 s; zero stages remain immediate. Applies on the next note. Routes remain on ROUTES; drive on DRIVE."}
}};
const std::array<Control,8> env4Controls{{
 {"env4Delay","DELAY","ms","Envelope 4 delay; stage settings apply to the next note."},
 {"env4Attack","ATTACK","ms","Envelope 4 attack; stage settings apply to the next note."},
 {"env4Hold","HOLD","ms","Envelope 4 hold; stage settings apply to the next note."},
 {"env4Decay","DECAY","ms","Envelope 4 decay; stage settings apply to the next note."},
 {"env4Sustain","SUSTAIN","","Envelope 4 sustain; stage settings apply to the next note."},
 {"env4Release","RELEASE","ms","Envelope 4 release; stage settings apply to the next note."},
 {"env4Curve","CURVE","","LEGACY keeps existing linear stages. CURVED uses a rising-target attack and curved decay/release. Applies on the next note; not a measured hardware match."},
 {"env4TimeScale","TIME SCALE","","Scale the displayed base stage times. Nonzero scaled stages clamp to 0.1 ms through 100 s; zero stages remain immediate. Applies on the next note. Routes remain on ROUTES; drive on DRIVE."}
}};
const std::array<Control,8>envelopeRoutes{{
 {"ampPitch","AMP ENV PITCH","cents","Additional envelope destination. Zero disables this route; source stages are edited on its envelope page."},
 {"fltPitch","FILTER ENV PITCH","cents","Additional envelope destination. Zero disables this route; source stages are edited on its envelope page."},
 {"env3Pwm","ENV 3 PULSE","","Additional envelope destination. Zero disables this route; source stages are edited on its envelope page."},
 {"env4Pwm","ENV 4 PULSE","","Additional envelope destination. Zero disables this route; source stages are edited on its envelope page."},
 {"env3Pitch","ENV 3 PITCH","cents","Additional envelope destination. Zero disables this route; source stages are edited on its envelope page."},
 {"env3Cutoff","ENV 3 FILTER","oct","Additional envelope destination. Zero disables this route; source stages are edited on its envelope page."},
 {"env4Pitch","ENV 4 PITCH","cents","Additional envelope destination. Zero disables this route; source stages are edited on its envelope page."},
 {"env4Cutoff","ENV 4 FILTER","oct","Additional envelope destination. Zero disables this route; source stages are edited on its envelope page."}
}};
const std::array<Control,8>ampControls{{
 {"ampDelay","DELAY","ms","Wait after key-down before amplitude starts. Applies on the next note."},
 {"ampAttack","ATTACK","ms","Rise from silence to peak level. Applies on the next note."},
 {"ampHold","HOLD","ms","Time at peak level before decay. Applies on the next note."},
 {"ampDecay","DECAY","ms","Fall from peak to the sustain level. Applies on the next note."},
 {"ampSustain","SUSTAIN","","Level held while the key or sustain pedal remains down."},
 {"ampRelease","RELEASE","ms","Fade from the current level after key/pedal release. Applies on the next note."},
 {"ampCurve","CURVE","","LEGACY keeps existing linear stages. CURVED uses a rising-target attack and curved decay/release. Applies on the next note; not a measured hardware match."},
 {"ampTimeScale","TIME SCALE","","Scale the displayed base stage times. Nonzero scaled stages clamp to 0.1 ms through 100 s; zero stages remain immediate. Applies on the next note. Routes remain on ROUTES; drive on DRIVE."}
}};
const std::array<Control,8>filterControls{{
 {"fltDelay","DELAY","ms","Wait after key-down before the filter envelope starts."},
 {"fltAttack","ATTACK","ms","Rise to peak filter modulation. Applies on the next note."},
 {"fltHold","HOLD","ms","Time at peak filter modulation before decay."},
 {"fltDecay","DECAY","ms","Fall to the sustained filter modulation level."},
 {"fltSustain","SUSTAIN","","Envelope level held while the key or sustain pedal remains down."},
 {"fltRelease","RELEASE","ms","Fade filter modulation after key/pedal release, while amplitude remains audible."},
 {"fltCurve","CURVE","","LEGACY keeps existing linear stages. CURVED uses a rising-target attack and curved decay/release. Applies on the next note; not a measured hardware match."},
 {"fltTimeScale","TIME SCALE","","Scale the displayed base stage times. Nonzero scaled stages clamp to 0.1 ms through 100 s; zero stages remain immediate. Applies on the next note. Routes remain on ROUTES; drive on DRIVE."}
}};
const std::array<Control,8>arpControls{{
 {"arpOn","GLOBAL ARP","","Controls parts set to Global. Open PART ARPS to set individual patterns. Re-press notes after switching."},
 {"arpSync","HOST TEMPO","","Use host BPM when available. Otherwise use INTERNAL BPM. First held note starts the pattern."},
 {"arpBpm","INTERNAL BPM","BPM","Tempo when HOST TEMPO is off or the host supplies no tempo."},
 {"arpRate","RATE","","Quarter, eighth, sixteenth, 32nd or triplet note spacing."},
 {"arpOrder","ORDER","","Up, Down or Up/Down through held pitches and octave layers."},
 {"arpOctaves","OCTAVES","","Repeat the held notes over one, two or three octave layers."},
 {"arpGate","GATE","%","Length of each generated MIDI note. Envelope release adds its own tail."},
 {"cutoff","BASE CUTOFF","Hz","Shape the sound while the arpeggio runs."}
}};
const std::array<Control,8>driveControls{{
 {"voiceDrive","VOICE DRIVE","dB","Intentional distortion: boosts each filtered voice into clipping. Zero bypasses. Use OUTPUT for loudness."},
 {"drive","SHARED DRIVE","","Independent saturation after voices mix. Zero bypasses. Both drives at zero bypass both drive effects."},
 {"depth","MEMORY","","Depth of the shared drive memory."},
 {"recovery","RECOVERY","ms","Recovery of the shared drive memory."},
 {"cutoff","CUTOFF","Hz","Filter frequency before voice drive."},
 {"resonance","RESONANCE","Q","Filter emphasis before clipping."},
 {"profile","CLASSIC PROFILE","","Classic family only: high-pass through notch to low-pass."},
 {"postFilterAmp","AMP POSITION","","Legacy applies amp envelope and velocity before the filter. Post-filter applies them before Voice Drive, after the filter. Changes apply on the next note."}
}};
const std::array<Control,8>osc1Pwm{{
 {"osc1PwmLfo1","LFO 1 PWM","","Signed LFO 1 depth on OSC 1 pulse. Zero disables the route."},
 {"osc1PwmLfo2","LFO 2 PWM","","Signed LFO 2 depth on OSC 1 pulse. Zero disables the route."},
 {"osc1PwmLfo3","LFO 3 PWM","","Signed LFO 3 depth on OSC 1 pulse. Zero disables the route."},
 {"osc1PwmLfo4","LFO 4 PWM","","Signed LFO 4 depth on OSC 1 pulse. Zero disables the route."},
 {"osc1PwmEnv3","ENV 3 PWM","","Signed ENV 3 depth on OSC 1 pulse. Zero disables the route."},
 {"osc1PwmEnv4","ENV 4 PWM","","Signed ENV 4 depth on OSC 1 pulse. Zero disables the route."},
 {"osc1Width","OSC 1 WIDTH","","Base width of OSC 1 pulse before modulation."},
 {"osc1PulseLevel","OSC 1 PULSE","","Raise OSC 1 pulse level to hear its width modulation."}
}};
const std::array<Control,8>sawControls{{
 {"sawLevel","SAW 1 LEVEL","","Oscillator 1 saw level. Choose S1 x7 or x9 below to hear the bank on new notes."},
 {"bank1Detune","S1 WIDTH","cents per side","Outer pair detune. 18 cents restores the original range. At zero the saw phases remain distinct."},
 {"bank1Balance","S1 CENTRE","-100 sides / 0 equal / +100 centre","Blend the detuned saws toward a single centre. Turn down the level before boosting the centre."},
 {"bank1Spacing","S1 SPACING","-100 outer / 0 even / +100 inner","Move the inner pairs toward the edges or centre while the outer pair stays put."},
 {"osc2SawLevel","SAW 2 LEVEL","","Oscillator 2 saw level. Choose S2 x7 or x9 below to hear the bank on new notes."},
 {"bank2Detune","S2 WIDTH","cents per side","Outer pair detune around oscillator 2. OSC tuning still sets the centre pitch."},
 {"bank2Balance","S2 CENTRE","-100 sides / 0 equal / +100 centre","Blend the detuned saws toward a single centre. Turn down the level before boosting the centre."},
 {"bank2Spacing","S2 SPACING","-100 outer / 0 even / +100 inner","Move the inner pairs toward the edges or centre while the outer pair stays put."}
}};
const std::array<Control,8>oscMix{{
 {"sawLevel","OSC 1 SAW","","Oscillator 1 saw level. Zero mutes this source."},
 {"osc1PulseLevel","OSC 1 PULSE","","Oscillator 1 pulse level, at the same pitch/phase core as OSC 1 saw. Zero bypasses."},
 {"osc2SawLevel","OSC 2 SAW","","Oscillator 2 saw follows OSC 2 INTERVAL and DETUNE. Zero bypasses."},
 {"pulseLevel","OSC 2 PULSE","","Existing oscillator 2 pulse level. Zero mutes this source."},
 {"osc1Width","OSC 1 WIDTH","","Static pulse width for oscillator 1. Existing PWM routes still affect oscillator 2 only."},
 {"width","OSC 2 WIDTH","","Base pulse width of oscillator 2 before LFO/envelope PWM."},
 {"noiseLevel","WHITE NOISE","","Per-voice white noise before the envelope/filter/drive chain."},
 {"volume","OUTPUT","","More active sources can raise level. Lower output as needed."}
}};
const std::array<Control,8>oscControls{{
 {"sawLevel","OSC 1 / SAW","","Level of oscillator 1 before the filter. Zero mutes this source."},
 {"pulseLevel","OSC 2 / PULSE","","Level of oscillator 2 before the filter. Zero mutes this source."},
 {"osc2Interval","OSC 2 INTERVAL","semitones","OSC 2 GLIDE sets how fast held notes slide to this interval."},
 {"detune","OSC 2 DETUNE","cents","Fine detune added to oscillator 2 interval. Original: +7 cents."},
 {"width","PULSE WIDTH","","Width of oscillator 2 pulse wave."},
 {"pwm","PULSE MOTION","","Depth of the per-voice LFO on pulse width."},
 {"cutoff","CUTOFF","Hz","Filter after the oscillator mix."},
 {"noiseLevel","WHITE NOISE","","Noise before the envelope and filter. Zero is off. Mute saw/pulse for noise alone."}
}};
const std::array<Control,8>familyControls{{
 {"filterFamily","FILTER FAMILY","","Classic keeps HP/notch/LP PROFILE. LP4 is steeper; BP4 is band-pass; BLEND mixes BP4 and LP2."},
 {"cutoff","CUTOFF","Hz","Frequency of the selected filter family."},
 {"resonance","RESONANCE","Q","Q for each section. Resonance and bandwidth interact."},
 {"profile","CLASSIC PROFILE","","HP/notch/LP only in CLASSIC. This control is inactive in the other families."},
 {"filterEnv","ENV AMOUNT","oct","Velocity-scaled filter envelope amount. Edit its stages under ENVELOPES / FILTER."},
 {"filterLfo","FILTER MOTION","oct","Per-voice sine LFO amount on filter cutoff."},
 {"voiceDrive","VOICE DRIVE","dB","Intentional distortion after the filter. Zero bypasses; separate from SHARED DRIVE."},
 {"noiseLevel","WHITE NOISE","","Noise joins the oscillators before the shared voice filter."}
}};
const std::array<Control,8>modernControls{{
 {"modernEnabled","MODERN ON","","Enable the continuous modern filter instead of the existing families. Off restores the selected family."},
 {"modernProfile","MODERN PROFILE","","Continuous BP4 / XF4 / LP2 / LP3 / LP4 sweep at 0 / .25 / .5 / .75 / 1."},
 {"modernBandwidth","BANDWIDTH","oct","BP4 corner separation. EXTENDED LP BW also shapes low-pass resonance. 1 oct is neutral for the low-pass response."},
 {"cutoff","BASE CUTOFF","Hz","Center frequency before note, envelope and LFO modulation."},
 {"resonance","RESONANCE","Q","Resonance of the modern filter. High settings can strongly boost a narrow band."},
 {"filterEnv","ENV AMOUNT","oct","Existing velocity-scaled filter envelope depth."},
 {"filterLfo","FILTER MOTION","oct","Existing LFO 1 cutoff route."},
 {"volume","OUTPUT","","Output level after shared drive. Lower it when resonance raises the level."}
}};
const std::array<Control,8>filterModControls{{
 {"filterModEnvProfile","ENV 3 PROFILE","","ENV 3 offset on the active Classic/Modern profile. Signed depth; result clamps to 0..1. ENV 3 settings are under ENVELOPES."},
 {"filterModLfoProfile","LFO 1 PROFILE","","LFO 1 offset on Classic/Modern profile. Polarity and clock follow LFO 1. Signed depth; result clamps to 0..1."},
 {"filterModEnvRes","ENV 3 RES","Q","ENV 3 adds to base resonance. Final Q clamps to 0.5..8. High Q can boost level; lower output if needed."},
 {"filterModLfoRes","LFO 1 RES","Q","LFO 1 adds to base resonance. Final Q clamps to 0.5..8. Source polarity follows CLOCK 1."},
 {"profile","CLASSIC BASE","","Base HP/notch/LP profile. Used with Modern OFF and Family CLASSIC. The graph shows base values, not per-voice modulation."},
 {"modernProfile","MODERN BASE","","Base modern profile when Modern is ON. Enable Modern on FILTER / MODERN. Graph shows base values."},
 {"mpeTimbreDepth","MPE TIMBRE","oct","Member-channel CC 74 to cutoff. Requires MPE PITCH on PARTS. CC 74 at 64 is neutral."},
 {"cutoff","BASE CUTOFF","Hz","Base cutoff; existing cutoff modulation remains independent."}
}};
class PanelLook final:public juce::LookAndFeel_V4 {
public:
 PanelLook(){setColour(juce::Slider::textBoxTextColourId,white);setColour(juce::Slider::textBoxBackgroundColourId,ink);setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);setColour(juce::TextButton::buttonColourId,panel);setColour(juce::TextButton::buttonOnColourId,mint);setColour(juce::TextButton::textColourOffId,white);setColour(juce::TextButton::textColourOnId,ink);setColour(juce::ToggleButton::textColourId,white);setColour(juce::ToggleButton::tickColourId,mint);}
 void drawRotarySlider(juce::Graphics&g,int x,int y,int width,int height,float position,float start,float end,juce::Slider&s)override{
  const auto r=juce::Rectangle<float>(float(x),float(y),float(width),float(height)).reduced(7);const float radius=juce::jmin(r.getWidth(),r.getHeight())*.5f;
  const auto center=r.getCentre();const float angle=start+position*(end-start);const bool selected=bool(s.getProperties()["selected"]);
  juce::Path ring;ring.addCentredArc(center.x,center.y,radius,radius,0,start,end,true);g.setColour(juce::Colour(0xff3a4b4a));g.strokePath(ring,juce::PathStrokeType(3));
  juce::Path arc;arc.addCentredArc(center.x,center.y,radius,radius,0,start,angle,true);g.setColour(selected?amber:mint);g.strokePath(arc,juce::PathStrokeType(3));
  const auto body=juce::Rectangle<float>(radius*1.55f,radius*1.55f).withCentre(center);
  g.setGradientFill(juce::ColourGradient(juce::Colour(0xff435352),center.x,body.getY(),juce::Colour(0xff192120),center.x,body.getBottom(),false));g.fillEllipse(body);
  g.setColour(juce::Colour(0xff53645e));g.drawEllipse(body,1);
  const auto tip=center+juce::Point<float>(std::sin(angle),-std::cos(angle))*radius*.59f;
  const auto base=center+juce::Point<float>(std::sin(angle),-std::cos(angle))*radius*.22f;
  g.setColour(selected?amber:white);g.drawLine({base,tip},2.5f);
 }
};
}

#include "DicePanel.hpp"
#include "PresetPanel.hpp"
#include "PartPanel.hpp"
#include "MotionLanePanel.hpp"
#include "PartArpPanel.hpp"
#include "LinkedKnobs.hpp"

class MemoryLabEditor::Surface final:public juce::Component,public juce::FileDragAndDropTarget,private juce::Timer {
 MemoryLabProcessor&processor;PanelLook look;DicePanel dicePanel;PresetPanel presetPanel;PartPanel partPanel;
 PartArpPanel partArpPanel;
 juce::TextButton partArpPage{"PART ARPS"};
 MotionLanePanel motionLanePanel;
 juce::TextButton motionLanePage{"SEQUENCE"};
 memorylab::LinkStrip linkStrip{processor};
 std::array<juce::TextButton,4> editTabs;
 void bindPart(int destination){
  linkStrip.finish();
  outputAttachment.reset();
  phaseAttachment.reset();
  outputAttachment=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.state,processor.editId("volume"),output);
  phaseAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.state,processor.editId("phaseReset"),phase);
  page(destination);
 }
 juce::String partStatus()const{
  const int part=processor.editingPart.load();
  juce::String status;
  if(!MemoryLabProcessor::reservedPartVoices(processor.partAllocation(),part))status="INACTIVE   /   ";
  else if(processor.disabledParts.load()&(1u<<part))status="PLAY OFF   /   ";
  if(pageIndex==9){
   const auto targets=dicePanel.targetList();
   return status+"Dice targets"+(targets.isEmpty()?juce::String("   None"):targets);
  }
  if(pageIndex==4)return status+"Global ARP   /   shared controls";
  if(pageIndex==27)return status+"Part ARPs   /   use each row's EDIT for rhythm";
  if(pageIndex==26)return status+"Sequence for P"+juce::String(part+1);
  if(pageIndex==11)return status+"Sound for P"+juce::String(part+1);
  return status+linkStrip.editStatus();
 }
 struct Knob{juce::Label label;memorylab::LinkedSlider slider;std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>attachment;};
 std::array<Knob,8>knobs;
 juce::Slider output;juce::ToggleButton phase{"RESET OSC PHASE"};
 juce::TextButton savePatch{"SAVE"},loadPatch{"LOAD"},initPatch{"INIT"},dicePage{"DICE"},presetPage{"SOUNDS"},partsPage{"PARTS"};
 std::unique_ptr<juce::FileChooser> patchChooser;
 memorylab::PatchLocation patchLocation;
 juce::File patchFile{patchLocation.initialFile()};
 struct PatchArrow final : juce::TextButton {
  const bool forward;
  explicit PatchArrow(bool next):forward(next){
   setComponentID(next?"nextPatch":"previousPatch");
   setName(next?"Next patch":"Previous patch");
   setTooltip(getName()+" in this folder. Load or drop a .mlpatch first.");
  }
  void paintButton(juce::Graphics& g,bool over,bool down)override{
   const auto box=getLocalBounds().toFloat().reduced(.5f);
   const auto c=isEnabled()?(over?mint:white):muted.withAlpha(.48f);
   g.setColour(down?mint:panel);
   g.fillRoundedRectangle(box,5);
   g.setColour(down?ink:c);
   g.drawRoundedRectangle(box,5,1);
   const float x=box.getCentreX(),y=box.getCentreY(),dx=forward?2.5f:-2.5f;
   g.drawLine(x-dx,y-5,x+dx,y,2);
   g.drawLine(x+dx,y,x-dx,y+5,2);
  }
 } previousPatch{false},nextPatch{true};
 juce::TextButton undoPatch{"UNDO"};
 juce::Label patchName;
 void refreshNavigation(){
  const bool ready=!patchChooser&&memorylab::patch::canBrowse(processor);
  previousPatch.setEnabled(ready);
  nextPatch.setEnabled(ready);
  undoPatch.setEnabled(ready&&processor.navigation.before.isNotEmpty());
  const auto title=processor.patchTitle();
  if(title!=patchName.getText()){
   patchName.setText(title,juce::dontSendNotification);
   patchName.setTooltip(title);
  }
 }
 void stepPatch(int direction){
  if(patchChooser)return;
  linkStrip.finish();
  const auto result=memorylab::patch::navigate(processor,direction);
  dropFailed=result.failed();
  dropMessage=result.getErrorMessage();
  dropUntil=dropFailed?juce::Time::getMillisecondCounterHiRes()+6500.:0.;
  refreshNavigation();
  refreshSawBanks();
  refreshProfileState();
  repaint();
 }
 bool patchHover=false,dropFailed=false;
 juce::String dropMessage;
 double dropUntil=0;
 bool isInterestedInFileDrag(const juce::StringArray& files)override{
  return !patchChooser&&files.size()==1&&files[0].endsWithIgnoreCase(".mlpatch")
      &&juce::File::isAbsolutePath(files[0]);
 }
 void fileDragEnter(const juce::StringArray& files,int,int)override{
  patchHover=isInterestedInFileDrag(files);repaint();
 }
 void fileDragExit(const juce::StringArray&)override{patchHover=false;repaint();}
 void filesDropped(const juce::StringArray& files,int,int)override{
  patchHover=false;repaint();
  if(!isInterestedInFileDrag(files))return;
  // Audition without redirecting the user's next SAVE into the drop folder.
  const juce::File file(files[0]);
  const auto result=memorylab::patch::load(processor,file);
  refreshNavigation();
  dropFailed=result.failed();
  dropMessage=dropFailed?file.getFileName()+" - "+result.getErrorMessage():"Loaded "+file.getFileName();
  dropUntil=juce::Time::getMillisecondCounterHiRes()+(dropFailed?6500.:3500.);
  repaint();
 }
 void paintOverChildren(juce::Graphics&g)override{
  if(!patchHover&&juce::Time::getMillisecondCounterHiRes()>=dropUntil)return;
  const auto colour=patchHover||!dropFailed?mint:amber;
  g.setColour(colour);
  if(patchHover)g.drawRect(getLocalBounds(),3);
  g.setColour(juce::Colour(0xff101818));g.fillRoundedRectangle(36,563,848,27,4);
  g.setColour(colour);g.setFont(juce::Font(juce::FontOptions(15.f)));
  g.drawText(patchHover?"Drop to replace the whole patch (all parts)":dropMessage,
             42,563,836,27,juce::Justification::centredLeft,true);
 }
 void choosePatch(bool saving){
  if(patchChooser)return;
  const auto remembered=patchLocation.initialFile().getParentDirectory();
  if(remembered!=patchFile.getParentDirectory())patchFile=remembered.getChildFile(patchFile.getFileName());
  patchChooser=std::make_unique<juce::FileChooser>(saving?"Save Memory Lab patch":"Load Memory Lab patch",patchFile,"*.mlpatch",true,false,this);
  const auto chooserFlags=saving?(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::warnAboutOverwriting):(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles);
  patchChooser->launchAsync(chooserFlags,[safe=juce::Component::SafePointer<Surface>(this),saving](const juce::FileChooser& chooser){
   if(!safe)return;auto file=chooser.getResult();
   if(file!=juce::File{}){
    const auto result=saving?memorylab::patch::save(safe->processor,file):memorylab::patch::load(safe->processor,file);
    if(result.wasOk()){safe->patchFile=file;safe->patchLocation.rememberSuccess(file);}
    else juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"Memory Lab patch",result.getErrorMessage());
   }
   safe->patchChooser.reset();
   safe->refreshNavigation();
  });
 }
 juce::TextButton filterFamiliesPage{"FAMILIES"},modernFilterPage{"MODERN"},filterModRoutesPage{"MOD ROUTES"};
 juce::TextButton oscTuningPage{"TUNING"},oscMixPage{"MIX"},osc1PwmPage{"OSC 1 PWM"};
 juce::TextButton envelopeRoutesPage{"ROUTES"};
 juce::TextButton env3Page{"ENV 3"},env4Page{"ENV 4"};
 juce::TextButton voicePage{"VOICE"},oscPage{"OSC"},familyPage{"FILTER"},motionPage{"MOTION"},envelopePage{"ENVELOPES"},arpPage{"ARP"},drivePage{"DRIVE"},ampPage{"AMPLITUDE"},filterPage{"FILTER"},motionControlsPage{"LFO 1"},motionClockPage{"CLOCK 1"},motion2Page{"LFO 2"},motion2ClockPage{"CLOCK 2"},motion3Page{"LFO 3"},motion3ClockPage{"CLOCK 3"},motion4Page{"LFO 4"},motion4ClockPage{"CLOCK 4"},voiceSoundPage{"SOUND"},expressionPage{"EXPRESSION"};
 juce::MidiKeyboardComponent keys;
 std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>outputAttachment;
 std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>phaseAttachment,extendedLowPassAttachment;
 juce::ToggleButton extendedLowPass{"EXTENDED LP BW"};
 bool isMotion=false,isEnvelope=false,binding=false;int pageIndex=0,selected=2;float meter=0;
 const auto&controls()const{return pageIndex==28?sawControls:pageIndex==25?osc1Pwm:pageIndex==24?filterModControls:pageIndex==22?modernControls:pageIndex==21?oscMix:pageIndex==20?envelopeRoutes:pageIndex==18?env3Controls:pageIndex==19?env4Controls:pageIndex==14?motion3:pageIndex==15?motion3Clock:pageIndex==16?motion4:pageIndex==17?motion4Clock:pageIndex==12?motion2:pageIndex==13?motion2Clock:pageIndex==10?expressionControls:pageIndex==0?voice:pageIndex==8?motionClock:pageIndex==1?motion:pageIndex==2?ampControls:pageIndex==3?filterControls:pageIndex==4?arpControls:pageIndex==5?driveControls:pageIndex==6?oscControls:familyControls;}
 float value(const char*id)const{return processor.state.getRawParameterValue(processor.editId(id))->load();}
 void select(int index){
  selected=index;
  linkStrip.showKnob(pageIndex==23?juce::String():juce::String(controls()[std::size_t(index)].id));
  for(int i=0;i<8;++i){knobs[std::size_t(i)].slider.getProperties().set("selected",i==selected);knobs[std::size_t(i)].slider.repaint();}
  repaint();
 }
 juce::TextButton sawButtons[2],sawPage{"SAW BANKS"};
 void refreshSawBanks(){
  if(!sawButtons[0].isVisible())return;
  const int word=processor.sawBanks[processor.editingPart.load()].load();
  for(int i=0;i<2;++i){
   const int digit=i?word/3:word%3;
   sawButtons[i].setButtonText("S"+juce::String(i+1)+" x"+juce::String(digit==0?1:digit==1?7:9));
  }
 }
 juce::Slider glide;
 void refreshGlide(){
  if(glide.isVisible()&&!glide.isMouseButtonDown())
   glide.setValue(processor.intervalGlideMs[processor.editingPart.load()].load(),juce::dontSendNotification);
 }
 void page(int next){
  for(int i=0;i<4;++i)editTabs[i].setToggleState(i==processor.editingPart.load(),juce::dontSendNotification);
  if(next==23)partPanel.refresh();
  if(next==9)dicePanel.refresh();
  linkStrip.finish();
  linkStrip.setVisible(next!=9&&next!=11&&next!=26&&next!=27);
  const bool oscSection=next==6||next==21||next==25||next==28;
  sawPage.setVisible(oscSection);
  sawPage.setToggleState(next==28,juce::dontSendNotification);
  for(auto& b:sawButtons)b.setVisible(next==21||next==28);
  refreshSawBanks();
  glide.setVisible(next==6);
  refreshGlide();
  partArpPanel.setVisible(next==27);partArpPage.setVisible(next==4||next==27);
  partArpPage.setButtonText(next==27?"GLOBAL ARP":"PART ARPS");
  if(next==27)partArpPanel.refresh();
  motionLanePanel.setVisible(next==26);motionLanePage.setVisible(next==23||next==26);
  motionLanePage.setToggleState(next==26,juce::dontSendNotification);
  if(next==26)motionLanePanel.refresh();
  extendedLowPassAttachment.reset();
  extendedLowPass.setVisible(next==22);
  if(next==22)extendedLowPassAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.state,processor.editId("extendedLowPass"),extendedLowPass);
  pageIndex=next;filterModRoutesPage.setVisible(next==7||next==22||next==24);filterModRoutesPage.setToggleState(next==24,juce::dontSendNotification);partPanel.setVisible(next==23);partsPage.setToggleState(next==23,juce::dontSendNotification);filterFamiliesPage.setVisible(next==7||next==22||next==24);modernFilterPage.setVisible(next==7||next==22||next==24);filterFamiliesPage.setToggleState(next==7,juce::dontSendNotification);modernFilterPage.setToggleState(next==22,juce::dontSendNotification);oscTuningPage.setVisible(oscSection);oscMixPage.setVisible(oscSection);oscTuningPage.setToggleState(next==6,juce::dontSendNotification);oscMixPage.setToggleState(next==21,juce::dontSendNotification);osc1PwmPage.setVisible(oscSection);osc1PwmPage.setToggleState(next==25,juce::dontSendNotification);presetPanel.setVisible(next==11);presetPage.setToggleState(next==11,juce::dontSendNotification);dicePanel.setVisible(next==9);dicePage.setToggleState(next==9,juce::dontSendNotification);isMotion=next==1||next==8||(next>=12&&next<=17);isEnvelope=next==2||next==3||next==18||next==19||next==20;envelopeRoutesPage.setVisible(isEnvelope);envelopeRoutesPage.setToggleState(next==20,juce::dontSendNotification);env3Page.setVisible(isEnvelope);env4Page.setVisible(isEnvelope);env3Page.setToggleState(next==18,juce::dontSendNotification);env4Page.setToggleState(next==19,juce::dontSendNotification);binding=true;voicePage.setToggleState(next==0||next==10,juce::dontSendNotification);motionPage.setToggleState(isMotion,juce::dontSendNotification);envelopePage.setToggleState(isEnvelope,juce::dontSendNotification);arpPage.setToggleState(next==4||next==27,juce::dontSendNotification);drivePage.setToggleState(next==5,juce::dontSendNotification);oscPage.setToggleState(oscSection,juce::dontSendNotification);familyPage.setToggleState(next==7||next==22||next==24,juce::dontSendNotification);ampPage.setToggleState(next==2,juce::dontSendNotification);filterPage.setToggleState(next==3,juce::dontSendNotification);ampPage.setVisible(isEnvelope);filterPage.setVisible(isEnvelope);motion2Page.setVisible(isMotion);motion2ClockPage.setVisible(isMotion);motion2Page.setToggleState(next==12,juce::dontSendNotification);motion2ClockPage.setToggleState(next==13,juce::dontSendNotification);motion3Page.setVisible(isMotion);motion3ClockPage.setVisible(isMotion);motion3Page.setToggleState(next==14,juce::dontSendNotification);motion3ClockPage.setToggleState(next==15,juce::dontSendNotification);motion4Page.setVisible(isMotion);motion4ClockPage.setVisible(isMotion);motion4Page.setToggleState(next==16,juce::dontSendNotification);motion4ClockPage.setToggleState(next==17,juce::dontSendNotification);motionControlsPage.setVisible(isMotion);motionClockPage.setVisible(isMotion);motionControlsPage.setToggleState(next==1,juce::dontSendNotification);motionClockPage.setToggleState(next==8,juce::dontSendNotification);voiceSoundPage.setVisible(next==0||next==10);expressionPage.setVisible(next==0||next==10);voiceSoundPage.setToggleState(next==0,juce::dontSendNotification);expressionPage.setToggleState(next==10,juce::dontSendNotification);
  for(int i=0;i<8;++i){auto&k=knobs[std::size_t(i)];const auto&c=controls()[std::size_t(i)];k.attachment.reset();k.slider.setVisible(next!=9&&next!=11&&next!=23&&next!=26&&next!=27);k.label.setVisible(next!=9&&next!=11&&next!=23&&next!=26&&next!=27);k.label.setText(c.name,juce::dontSendNotification);k.slider.setName(c.name);k.slider.setTooltip(c.help);
   k.slider.setComponentID(processor.editId(c.id));k.attachment=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.state,processor.editId(c.id),k.slider);
   k.slider.setDoubleClickReturnValue(true,processor.state.getParameter(processor.editId(c.id))->convertFrom0to1(processor.state.getParameter(processor.editId(c.id))->getDefaultValue()));
  }binding=false;refreshProfileState();select(pageIndex>=5?0:isEnvelope?1:isMotion?0:2);
 }
 void refreshProfileState(){
  const bool modern=value("modernEnabled")>=.5f;
  const bool extended=value("extendedLowPass")>=.5f;
  extendedLowPass.setEnabled(modern);
  for(int i=0;i<8;++i){auto&k=knobs[std::size_t(i)];const auto&c=controls()[std::size_t(i)];
   const int banks=processor.sawBanks[processor.editingPart.load()].load();
   const bool singleSaw=pageIndex==28&&i%4!=0&&(i<4?banks%3:banks/3)==0;
   const std::string id(c.id);const bool inactive=singleSaw||((id=="filterModEnvProfile"||id=="filterModLfoProfile")&&value("modernEnabled")<.5f&&std::round(value("filterFamily"))!=0)||(id=="lfo2Rate"&&value("lfo2Sync")>=.5f)||(id=="lfo2Division"&&value("lfo2Sync")<.5f)||(id=="lfo3Rate"&&value("lfo3Sync")>=.5f)||(id=="lfo3Division"&&value("lfo3Sync")<.5f)||(id=="lfo4Rate"&&value("lfo4Sync")>=.5f)||(id=="lfo4Division"&&value("lfo4Sync")<.5f)||(id=="profile"&&(std::round(value("filterFamily"))!=0||value("modernEnabled")>=.5f))||(id=="filterFamily"&&value("modernEnabled")>=.5f)||((id=="modernProfile"||id=="modernBandwidth")&&value("modernEnabled")<.5f)||(id=="modernBandwidth"&&!extended&&value("modernProfile")>=.5f)||(id=="lfoRate"&&value("lfoSync")>=.5f)||(id=="lfoDivision"&&value("lfoSync")<.5f);
   k.slider.setEnabled(!inactive);k.slider.setAlpha(inactive?.35f:1.f);k.label.setAlpha(inactive?.45f:1.f);
   k.slider.setTooltip(singleSaw?"Choose x7 or x9 below. Play a new note to hear the stack.":inactive?((id=="filterModEnvProfile"||id=="filterModLfoProfile")?"Profile routes need CLASSIC family or MODERN enabled. Resonance routes work in all families.":id=="modernBandwidth"?"Enable MODERN. Select a profile below LP2 or turn on EXTENDED LP BW.":id=="modernProfile"?"Enable MODERN to edit its profile.":id=="filterFamily"?"Turn MODERN OFF to use FAMILIES.":id=="profile"?"Turn MODERN OFF and select CLASSIC to edit profile.":(id=="lfoRate"||id=="lfo2Rate"||id=="lfo3Rate"||id=="lfo4Rate")?"TEMPO SYNC uses DIVISION instead of FREE RATE.":"Enable TEMPO SYNC to use DIVISION."):c.help);
  }
 }
 void timerCallback()override{refreshNavigation();refreshSawBanks();refreshGlide();meter=juce::jmax(meter*.8f,processor.outputPeak.load());refreshProfileState();if(dicePanel.isVisible())dicePanel.refresh();if(presetPanel.isVisible())presetPanel.refresh();if(partPanel.isVisible())partPanel.refresh();if(motionLanePanel.isVisible())motionLanePanel.refresh();if(partArpPanel.isVisible())partArpPanel.refresh();repaint();}
 void filterGraph(juce::Graphics&g,juce::Rectangle<float> area){
  const double q=value("resonance"),p=value("profile");juce::Path curve;
  g.setColour(juce::Colour(0xff263b38));for(int i=0;i<=4;++i){float x=area.getX()+area.getWidth()*i/4;g.drawVerticalLine(int(x),area.getY(),area.getBottom());}for(int i=0;i<=3;++i){float y=area.getY()+area.getHeight()*i/3;g.drawHorizontalLine(int(y),area.getX(),area.getRight());}
  const double sr=processor.getSampleRate()>=44100?processor.getSampleRate():48000;
  const double cutoff=juce::jlimit(30.,std::min(18000.,sr*.4),double(value("cutoff")));
  const double tangent=std::tan(memorylab::pi*cutoff/sr);
  for(int i=0;i<=400;++i){const double frequency=30*std::pow(18000./30,i/400.);const double w=std::tan(memorylab::pi*std::min(frequency,sr*.49)/sr)/tangent;
   const double hi=p<=.5?1:2-2*p,lo=p<=.5?2*p:1;
   double magnitude=std::abs(lo-hi*w*w)/std::sqrt((1-w*w)*(1-w*w)+w*w/(q*q));
   const int family=int(std::round(value("filterFamily")));if(family){const std::complex<double>den(1-w*w,w/q),lp=1./den,bp=std::complex<double>(0,w/q)/den;magnitude=std::abs(family==1?lp*lp:family==2?bp*bp:.5*(bp*bp+lp));}
   if(value("modernEnabled")>=.5f)magnitude=std::abs(memorylab::ModernFilter::response(sr,cutoff,q,value("modernBandwidth"),value("modernProfile"),frequency,value("extendedLowPass")));
   const double db=juce::jlimit(-42.,18.,20*std::log10(std::max(1e-8,magnitude)));
   const float x=area.getX()+area.getWidth()*i/400.f,y=area.getBottom()-float((db+42)/60)*area.getHeight();
   if(i==0)curve.startNewSubPath(x,y);else curve.lineTo(x,y);
  }g.setColour(mint);g.strokePath(curve,juce::PathStrokeType(2));
 }
 void envelopeGraph(juce::Graphics&g,juce::Rectangle<float>area){
  const bool amp=pageIndex==2||(pageIndex==20&&selected==0);const std::string prefix=pageIndex==20?(selected==0?"amp":selected==1?"flt":(selected==2||selected==4||selected==5)?"env3":"env4"):pageIndex==18?"env3":pageIndex==19?"env4":amp?"amp":"flt";
  auto get=[&](const char*s){return double(value((prefix+s).c_str()));};
  memorylab::EnvelopeSettings shape{get("Delay")/1000.,get("Attack")/1000.,get("Hold")/1000.,get("Decay")/1000.,get("Sustain"),get("Release")/1000.};
  shape.curve=int(get("Curve")>=.5);shape.timeScale=get("TimeScale");shape=memorylab::effectiveEnvelopeSettings(shape);
  const double releaseTime=shape.delay+shape.attack+shape.hold+shape.decay+.5,total=std::max(.1,releaseTime+shape.release);juce::Path curve;
  for(int i=0;i<=400;++i){const double t=total*i/400.;const double level=t<releaseTime?memorylab::envelopeLevel(t,shape):memorylab::envelopeReleaseLevel(shape.sustain,t-releaseTime,shape);
   const float x=area.getX()+area.getWidth()*i/400.f,y=area.getBottom()-16-float(level)*(area.getHeight()-20);if(i==0)curve.startNewSubPath(x,y);else curve.lineTo(x,y);
  }g.setColour(amber);g.strokePath(curve,juce::PathStrokeType(2));g.setColour(muted);g.setFont(juce::Font(juce::FontOptions(11.f)));g.drawText(pageIndex==3&&value("filterEnv")==0?"ENV AMOUNT is zero / route off":(juce::String(get("Curve")>=.5?"CURVED":"LEGACY")+" / x"+juce::String(get("TimeScale"),3)+" timing / next note"),int(area.getX()),int(area.getBottom()-12),280,15,juce::Justification::centredLeft);g.drawText(juce::String(total,2)+" s",int(area.getRight()-100),int(area.getBottom()-12),100,15,juce::Justification::centredRight);
 }
 void motionGraph(juce::Graphics&g,juce::Rectangle<float>area){
  const int source=pageIndex>=12?2+(pageIndex-12)/2:1;
  const auto prefix=source==1?juce::String("lfo"):"lfo"+juce::String(source);
  auto v=[&](const char*suffix){const auto id=prefix+suffix;return value(id.toRawUTF8());};
  const bool sync=v("Sync")>=.5f;
  const double bpm=source==1?processor.lfoTempo.load():source==2?processor.lfo2Tempo.load():source==3?processor.lfo3Tempo.load():processor.lfo4Tempo.load();
  const double hz=sync?memorylab::syncedLfoHz(bpm,int(std::round(v("Division")))):v("Rate");
  const int shape=int(std::round(v("Shape")));juce::Path curve;
  for(int i=0;i<=400;++i){const double y=.5+.42*memorylab::lfoPolarity(memorylab::lfoSample(hz*i/400.,shape),v("Unipolar"));const float x=area.getX()+area.getWidth()*i/400.f,py=area.getBottom()-float(y)*area.getHeight();if(i==0)curve.startNewSubPath(x,py);else curve.lineTo(x,py);}
  g.setColour(amber);g.strokePath(curve,juce::PathStrokeType(2));g.setColour(muted);g.setFont(juce::Font(juce::FontOptions(11.f)));
  const bool host=source==1?processor.lfoHasHostTempo.load():source==2?processor.lfo2HasHostTempo.load():source==3?processor.lfo3HasHostTempo.load():processor.lfo4HasHostTempo.load();
  g.drawText(juce::String(hz,2)+" Hz / "+(v("Unipolar")>=.5f?"UNI / ":"BI / ")+(sync?(host?"HOST BPM":"FALLBACK BPM"):"FREE RATE")+" / "+(v("Retrigger")>=.5f?"NOTE RESET":"FREE RUN"),int(area.getX()),int(area.getBottom()+3),int(area.getWidth()),18,juce::Justification::centredLeft);
 }
 void expressionGraph(juce::Graphics&g,juce::Rectangle<float>area){
  const bool tracking=std::string(controls()[std::size_t(selected)].id)=="keyTrack";
  auto curve=[&](const juce::Colour colour,double sensitivity){juce::Path path;for(int i=0;i<=400;++i){const double t=i/400.;double y;
   if(tracking){const double sr=processor.getSampleRate()>=44100?processor.getSampleRate():48000.;const double hz=juce::jlimit(30.,std::min(18000.,sr*.4),double(value("cutoff"))*std::exp2(value("keyTrack")*(36+60*t-60)/12.));y=std::log(hz/30)/std::log(18000./30);}
   else {const double velocity=(1+126*t)/127.;y=1-sensitivity+sensitivity*velocity;}
   const float x=area.getX()+float(t)*area.getWidth(),py=area.getBottom()-float(y)*area.getHeight();if(i==0)path.startNewSubPath(x,py);else path.lineTo(x,py);
  }g.setColour(colour);g.strokePath(path,juce::PathStrokeType(2));};
  curve(mint,value("ampVelocity"));if(!tracking)curve(amber,value("filterVelocity"));
  g.setColour(muted);g.setFont(juce::Font(juce::FontOptions(11.f)));g.drawText(tracking?"C2 to C7 / C4 reference / cutoff limited to audio range":"Velocity 1 to 127 / mint: amplitude / amber: filter envelope",int(area.getX()),int(area.getBottom()+3),int(area.getWidth()),18,juce::Justification::centredLeft);
 }
 void sawGraph(juce::Graphics& g){
  const auto word=processor.sawBanks[processor.editingPart.load()].load();
  for(int osc=0;osc<2;++osc){
   const int code=(osc?word/3:word%3),pairs=code==1?3:code==2?4:0;
   const int base=osc*4,y=176+osc*65;
   auto get=[&](int n){return double(value(sawControls[base+n].id));};
   const memorylab::SawShape shape{get(1),get(2)*.01,get(3)*.01};
   const auto colour=osc?amber:mint;
   g.setColour(colour);
   g.drawText("S"+juce::String(osc+1)+"  x"+juce::String(2*pairs+1),376,y-32,65,32,juce::Justification::centredLeft);
   if(!pairs||get(0)==0){
    g.setColour(muted);
    g.drawText(!pairs?"Single saw. Choose x7 or x9 for new notes.":"Raise the saw level to hear this bank.",450,y-32,402,32,juce::Justification::centredLeft);
    continue;
   }
   g.setColour(juce::Colour(0xff344943));
   g.drawHorizontalLine(y,450,850);
   for(int i=-2;i<=2;++i)g.drawVerticalLine(650+i*100,float(y-36),float(y+4));
   // Heights show relative gains within a bank, independent of its level.
   const double middle=shape.balance>=0?1+2*pairs*shape.balance:1+shape.balance;
   const double side=shape.balance>=0?1-shape.balance:1-shape.balance/(2*pairs);
   for(int i=-pairs;i<=pairs;++i){
    const double cents=i==0?0:shape.cents(std::abs(i),pairs)*(i<0?-1:1);
    const float x=float(650+200*cents/48);
    const float h=float(34*(i?side:middle)/std::max(middle,side));
    g.setColour(i?colour:white);
    if(h>0)g.fillRect(x-1.5f,float(y)-h,3.f,h);
   }
  }
  g.setColour(muted);
  g.drawText("-48",430,250,40,20,juce::Justification::centred);
  g.drawText("0 cents",610,250,80,20,juce::Justification::centred);
  g.drawText("+48",830,250,40,20,juce::Justification::centred);
  g.drawText("Count changes on new notes. Shape changes live.",376,273,488,21,juce::Justification::centredLeft);
 }
 void oscillatorGraph(juce::Graphics&g,juce::Rectangle<float>area){
  const char*labels[]{"OSC 1 / SAW","OSC 1 / PULSE","OSC 2 / SAW","OSC 2 / PULSE","WHITE NOISE"};
  int row=0;for(const char*id:{"sawLevel","osc1PulseLevel","osc2SawLevel","pulseLevel","noiseLevel"}){const float y=area.getY()+row*21;
   g.setColour(muted);g.drawText(labels[row],int(area.getX()),int(y),120,22,juce::Justification::centredLeft);
   g.setColour(panel);g.fillRoundedRectangle(area.getX()+130,y+3,area.getWidth()-130,15,3);
   g.setColour(row<2?mint:row<4?amber:muted);g.fillRoundedRectangle(area.getX()+130,y+3,(area.getWidth()-130)*value(id),15,3);++row;
  }
  g.setColour(muted);g.drawText("OSC 2: "+juce::String(value("osc2Interval"),0)+" semitones / "+juce::String(value("detune"),1)+" cents",int(area.getX()),int(area.getBottom()-24),int(area.getWidth()),24,juce::Justification::centredLeft);
 }
 void driveGraph(juce::Graphics&g,juce::Rectangle<float>area){
  juce::Path curve;const double db=value("voiceDrive"),mix=std::min(1.,db),gain=std::pow(10.,db/20.);
  g.setColour(muted.withAlpha(.3f));g.drawLine(area.getX(),area.getCentreY(),area.getRight(),area.getCentreY());g.drawLine(area.getCentreX(),area.getY(),area.getCentreX(),area.getBottom());
  for(int i=0;i<=400;++i){const double x=i/200.-1,y=x+(std::clamp(x*gain,-1.,1.)-x)*mix;const float px=area.getX()+area.getWidth()*i/400.f,py=area.getCentreY()-float(y)*area.getHeight()*.45f;if(i==0)curve.startNewSubPath(px,py);else curve.lineTo(px,py);}
  g.setColour(amber);g.strokePath(curve,juce::PathStrokeType(2));
 }
 void arpGraph(juce::Graphics&g,juce::Rectangle<float>area){
  const float width=area.getWidth()/16,gate=value("arpGate")*.01f;
  const bool enabled=value("arpOn")>=.5f;
  for(int i=0;i<16;++i){const float x=area.getX()+i*width;
   g.setColour(juce::Colour(0xff263b38));g.drawVerticalLine(int(x),area.getY()+10,area.getBottom()-25);
   g.setColour(!enabled?muted.withAlpha(.35f):processor.arpStep.load()%16==i?amber:mint);
   g.fillRoundedRectangle(x+1,area.getY()+28,width*gate,48,2);
  }
  g.setColour(muted);g.setFont(juce::Font(juce::FontOptions(11.f)));
  const auto tempo=processor.arpTempo.load();
  g.drawText(juce::String(tempo,1)+" BPM / "+(processor.arpHasHostTempo.load()?"HOST":"INTERNAL")+" / "+(enabled?"HOLD NOTES TO PLAY":"ARP OFF"),int(area.getX()),int(area.getBottom()-16),int(area.getWidth()),18,juce::Justification::centredLeft);
 }
public:
 explicit Surface(MemoryLabProcessor&p):processor(p),dicePanel(p),presetPanel(p),partPanel(p),partArpPanel(p),motionLanePanel(p),keys(p.keyboard,juce::MidiKeyboardComponent::horizontalKeyboard){
  setLookAndFeel(&look);setSize(1040,740);
  for(int i=0;i<2;++i){
   auto& button=sawButtons[i];
   addChildComponent(button);
   button.setComponentID("sawBank"+juce::String(i+1));
   button.setName("Oscillator "+juce::String(i+1)+" saw count");
   button.setTooltip("Click for 1, 7 or 9 saws on new notes. Raise this oscillator's saw level to hear it. More saws use more CPU.");
   button.onClick=[this,i]{
    const int p=processor.editingPart.load(),word=processor.sawBanks[p].load();
    const int step=i?3:1;
    processor.setSawBanks(p,word+((word/step)%3==2?-2:1)*step);
    refreshSawBanks();
    refreshProfileState();
   };
  }
  addChildComponent(glide);
  glide.setComponentID("osc2Glide");
  glide.setName("OSC 2 Glide");
  glide.setSliderStyle(juce::Slider::LinearBar);
  glide.setTextBoxStyle(juce::Slider::TextBoxLeft,false,92,30);
  glide.setRange(0,2000,1);
  glide.setSkewFactorFromMidPoint(200);
  glide.setTextValueSuffix(" ms");
  glide.setDoubleClickReturnValue(true,20);
  glide.setTooltip("Slide OSC 2 interval changes on sounding notes. About 95% in three times the value. 0 = instant, 20 ms = original.");
  glide.onValueChange=[this]{processor.setIntervalGlide(processor.editingPart.load(),int(glide.getValue()));};
  addAndMakeVisible(partPanel);addAndMakeVisible(partsPage);partsPage.setComponentID("partsPage");partsPage.onClick=[this]{page(23);};partPanel.onSelect=[this]{bindPart(pageIndex==26?26:0);};
  for(int i=0;i<4;++i){
   auto& tab=editTabs[i];
   const auto number=juce::String(i+1);
   addAndMakeVisible(tab);
   tab.setButtonText("P"+number);
   tab.setComponentID("editTab"+number);
   tab.setTitle("Edit part "+number);
   tab.setTooltip("Edit Part "+number+" here. Playback, Link group and Multi-Part Dice targets stay as set.");
   tab.onClick=[this,i]{
    if(processor.editingPart.load()==i)return;
    const int focus=selected;
    processor.editingPart=i;
    bindPart(pageIndex);
    select(focus);
   };
  }
  addChildComponent(partArpPanel);addChildComponent(partArpPage);
  partArpPage.setComponentID("partArpPage");
  partArpPage.onClick=[this]{page(pageIndex==27?4:27);};
  addChildComponent(motionLanePanel);addChildComponent(motionLanePage);
  motionLanePage.setComponentID("motionLanePage");motionLanePage.onClick=[this]{page(26);};
  motionLanePanel.onSelect=partPanel.onSelect;
  addAndMakeVisible(presetPanel);addAndMakeVisible(presetPage);presetPage.setComponentID("presetPage");presetPage.setTooltip("Browse original starting sounds; explicit load and one-step undo.");presetPage.onClick=[this]{page(11);};addAndMakeVisible(dicePanel);addAndMakeVisible(dicePage);dicePage.setComponentID("dicePage");dicePage.setTooltip("Roll sounds and browse the last 32 rolls.");dicePage.onClick=[this]{page(9);};
  addAndMakeVisible(previousPatch);addAndMakeVisible(nextPatch);addAndMakeVisible(undoPatch);
  previousPatch.onClick=[this]{stepPatch(-1);};
  nextPatch.onClick=[this]{stepPatch(1);};
  undoPatch.setComponentID("undoPatch");
  undoPatch.setName("Undo patch switch");
  undoPatch.setTooltip("Restore the patch and edits from before the last arrow click. Replaces current edits.");
  undoPatch.onClick=[this]{stepPatch(0);};
  addAndMakeVisible(patchName);patchName.setComponentID("patchName");
  patchName.setFont(juce::Font(juce::FontOptions(15.f)));
  patchName.setMinimumHorizontalScale(.85f);
  patchName.setColour(juce::Label::textColourId,mint);
  patchName.setBorderSize(juce::BorderSize<int>(0));
  refreshNavigation();
  addAndMakeVisible(savePatch);addAndMakeVisible(loadPatch);savePatch.setComponentID("savePatch");loadPatch.setComponentID("loadPatch");
  addAndMakeVisible(initPatch);initPatch.setComponentID("initPatch");initPatch.setTooltip("Restore factory sound controls and output, with Shared Drive at zero. Replaces current edits; save first to keep them. Play new notes afterwards. Does not change the patch folder.");initPatch.onClick=[this]{memorylab::patch::initialise(processor);processor.editingPart=0;if(partPanel.onSelect)partPanel.onSelect();};
  savePatch.setTooltip("Save all sound and arpeggiator controls as a patch.");loadPatch.setTooltip("Load or drop one .mlpatch anywhere here to replace all parts. Stop playback first. Automation can override controls.");
  savePatch.onClick=[this]{choosePatch(true);};loadPatch.onClick=[this]{choosePatch(false);};
  addAndMakeVisible(linkStrip);
  for(int i=0;i<8;++i){
   auto& k=knobs[std::size_t(i)];
   addAndMakeVisible(k.label);addAndMakeVisible(k.slider);
   k.label.setJustificationType(juce::Justification::centred);k.label.setColour(juce::Label::textColourId,muted);
   k.label.setFont(juce::Font(juce::FontOptions(12.f)));
   k.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
   k.slider.setTextBoxStyle(juce::Slider::TextBoxBelow,false,92,23);
   k.slider.onDragStart=[this,i]{
    select(i);
    linkStrip.begin(knobs[std::size_t(i)].slider,controls()[std::size_t(i)].id);
   };
   k.slider.beforeNotify=[this,i]{if(!binding)linkStrip.move(knobs[std::size_t(i)].slider);};
   k.slider.onDragEnd=[this]{linkStrip.finish();};
   k.slider.onValueChange=[this,i]{if(!binding)select(i);};
  }
  output.setComponentID("partOutput");phase.setComponentID("partPhaseReset");
  addAndMakeVisible(output);output.setSliderStyle(juce::Slider::LinearVertical);output.setTextBoxStyle(juce::Slider::TextBoxBelow,false,85,24);output.setName("OUTPUT GAIN");output.setColour(juce::Slider::thumbColourId,mint);output.setColour(juce::Slider::trackColourId,mint);output.setDoubleClickReturnValue(true,.25);outputAttachment=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.state,p.editId("volume"),output);
  addChildComponent(extendedLowPass);
  extendedLowPass.setComponentID("extendedLowPassToggle");
  extendedLowPass.setTooltip("Apply bandwidth to low-pass damping in the Modern filter. Off keeps the Legacy response.");
  addAndMakeVisible(phase);phaseAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state,p.editId("phaseReset"),phase);
  addAndMakeVisible(voiceSoundPage);addAndMakeVisible(expressionPage);voiceSoundPage.setComponentID("voiceSoundPage");expressionPage.setComponentID("expressionPage");voiceSoundPage.onClick=[this]{page(0);};expressionPage.onClick=[this]{page(10);};
  addAndMakeVisible(motion2Page);addAndMakeVisible(motion2ClockPage);motion2Page.setComponentID("motion2Page");motion2ClockPage.setComponentID("motion2ClockPage");motion2Page.onClick=[this]{page(12);};motion2ClockPage.onClick=[this]{page(13);};addAndMakeVisible(motion3Page);addAndMakeVisible(motion3ClockPage);motion3Page.setComponentID("motion3Page");motion3ClockPage.setComponentID("motion3ClockPage");motion3Page.onClick=[this]{page(14);};motion3ClockPage.onClick=[this]{page(15);};addAndMakeVisible(motion4Page);addAndMakeVisible(motion4ClockPage);motion4Page.setComponentID("motion4Page");motion4ClockPage.setComponentID("motion4ClockPage");motion4Page.onClick=[this]{page(16);};motion4ClockPage.onClick=[this]{page(17);};addAndMakeVisible(motionControlsPage);addAndMakeVisible(motionClockPage);motionControlsPage.setComponentID("motionControlsPage");motionClockPage.setComponentID("motionClockPage");motionControlsPage.onClick=[this]{page(1);};motionClockPage.onClick=[this]{page(8);};
  addAndMakeVisible(voicePage);addAndMakeVisible(motionPage);voicePage.setComponentID("voicePage");motionPage.setComponentID("motionPage");voicePage.onClick=[this]{page(false);};motionPage.onClick=[this]{page(true);};
  addAndMakeVisible(filterModRoutesPage);filterModRoutesPage.setComponentID("filterModRoutesPage");filterModRoutesPage.onClick=[this]{page(24);};addAndMakeVisible(filterFamiliesPage);addAndMakeVisible(modernFilterPage);filterFamiliesPage.setComponentID("filterFamiliesPage");modernFilterPage.setComponentID("modernFilterPage");filterFamiliesPage.onClick=[this]{page(7);};modernFilterPage.onClick=[this]{page(22);};
  addChildComponent(sawPage);sawPage.setComponentID("sawPage");
  sawPage.onClick=[this]{page(28);};
  addAndMakeVisible(oscTuningPage);addAndMakeVisible(oscMixPage);oscTuningPage.setComponentID("oscTuningPage");oscMixPage.setComponentID("oscMixPage");oscTuningPage.onClick=[this]{page(6);};oscMixPage.onClick=[this]{page(21);};addAndMakeVisible(osc1PwmPage);osc1PwmPage.setComponentID("osc1PwmPage");osc1PwmPage.onClick=[this]{page(25);};
  addAndMakeVisible(envelopeRoutesPage);envelopeRoutesPage.setComponentID("envelopeRoutesPage");envelopeRoutesPage.onClick=[this]{page(20);};
  addAndMakeVisible(env3Page);addAndMakeVisible(env4Page);env3Page.setComponentID("env3Page");env4Page.setComponentID("env4Page");env3Page.onClick=[this]{page(18);};env4Page.onClick=[this]{page(19);};
  addAndMakeVisible(envelopePage);addAndMakeVisible(ampPage);addAndMakeVisible(filterPage);envelopePage.setComponentID("envelopePage");ampPage.setComponentID("ampEnvelopePage");filterPage.setComponentID("filterEnvelopePage");envelopePage.onClick=[this]{page(2);};ampPage.onClick=[this]{page(2);};filterPage.onClick=[this]{page(3);};
  addAndMakeVisible(familyPage);familyPage.setComponentID("familyPage");familyPage.onClick=[this]{page(7);};addAndMakeVisible(oscPage);oscPage.setComponentID("oscPage");oscPage.onClick=[this]{page(6);};addAndMakeVisible(drivePage);drivePage.setComponentID("drivePage");drivePage.onClick=[this]{page(5);};addAndMakeVisible(arpPage);arpPage.setComponentID("arpPage");arpPage.onClick=[this]{page(4);};
  addAndMakeVisible(keys);keys.setAvailableRange(36,96);keys.setKeyWidth(980.f/36.f);keys.setLowestVisibleKey(36);keys.setOctaveForMiddleC(4);keys.setColour(juce::MidiKeyboardComponent::whiteNoteColourId,juce::Colour(0xffd8e0d7));keys.setColour(juce::MidiKeyboardComponent::blackNoteColourId,juce::Colour(0xff14201c));keys.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId,mint.withAlpha(.7f));
  page(false);startTimerHz(20);
 }
 ~Surface()override{stopTimer();linkStrip.finish();for(auto&k:knobs)k.attachment.reset();outputAttachment.reset();phaseAttachment.reset();extendedLowPassAttachment.reset();setLookAndFeel(nullptr);}
 void resized()override{
  previousPatch.setBounds(30,48,27,26);
  nextPatch.setBounds(61,48,27,26);
  patchName.setBounds(96,48,234,26);
  undoPatch.setBounds(269,13,59,26);
  savePatch.setBounds(912,10,47,32);loadPatch.setBounds(965,10,47,32);
  initPatch.setBounds(864,10,42,32);dicePage.setBounds(912,526,100,30);presetPage.setBounds(912,562,100,26);presetPanel.setBounds(28,82,866,426);dicePanel.setBounds(28,82,866,426);partPanel.setBounds(28,82,866,426);partsPage.setBounds(218,526,72,30);
  partArpPanel.setBounds(28,82,866,426);partArpPage.setBounds(300,526,124,30);
  motionLanePanel.setBounds(28,82,866,426);motionLanePage.setBounds(300,526,100,30);
  voicePage.setBounds(340,10,68,32);oscPage.setBounds(414,10,52,32);motionPage.setBounds(472,10,70,32);envelopePage.setBounds(548,10,94,32);familyPage.setBounds(648,10,70,32);arpPage.setBounds(724,10,52,32);drivePage.setBounds(782,10,76,32);ampPage.setBounds(300,526,130,30);filterPage.setBounds(440,526,130,30);
  extendedLowPass.setBounds(727,526,165,30);filterModRoutesPage.setBounds(580,526,130,30);filterFamiliesPage.setBounds(300,526,130,30);modernFilterPage.setBounds(440,526,130,30);
  for(int i=0;i<2;++i)sawButtons[i].setBounds(720+i*90,526,84,30);
  glide.setBounds(802,526,92,30);
  oscTuningPage.setBounds(300,526,92,30);oscMixPage.setBounds(400,526,76,30);
  osc1PwmPage.setBounds(484,526,106,30);sawPage.setBounds(598,526,112,30);
  envelopeRoutesPage.setBounds(780,526,110,30);
  env3Page.setBounds(580,526,90,30);env4Page.setBounds(680,526,90,30);
  voiceSoundPage.setBounds(300,526,130,30);expressionPage.setBounds(440,526,130,30);
  juce::TextButton* motionButtons[]{&motionControlsPage,&motionClockPage,&motion2Page,&motion2ClockPage,&motion3Page,&motion3ClockPage,&motion4Page,&motion4ClockPage};for(int i=0;i<8;++i)motionButtons[i]->setBounds(300+74*i,526,70,30);
  for(int i=0;i<8;++i){auto&k=knobs[std::size_t(i)];k.label.setBounds(28+i*108,344,106,22);k.slider.setBounds(32+i*108,372,98,126);}
  for(int i=0;i<4;++i)editTabs[i].setBounds(424+i*48,48,43,27);
  linkStrip.setBounds(40,560,854,30);
  output.setBounds(926,144,78,325);phase.setBounds(40,526,175,30);keys.setBounds(30,594,980,94);
 }
 void paint(juce::Graphics&g)override{
  g.fillAll(ink);g.setColour(white);g.setFont(juce::Font(juce::FontOptions(27.f,juce::Font::bold)));g.drawText("MEMORY LAB",30,8,190,36,juce::Justification::centredLeft);
  g.setColour(muted);g.setFont(juce::Font(juce::FontOptions(12.f)));
  g.drawText("0.46a1",213,17,54,20,juce::Justification::centredLeft);
  g.drawText("EDIT PART",340,48,80,27,juce::Justification::centredLeft);
  const bool linked=processor.links.mode!=MemoryLabProcessor::LinkSession::Off;
  if(linked){
   // A steady chain stays visible even on pages without the Link strip.
   const bool member=(processor.links.mask&(1u<<processor.editingPart.load()))!=0;
   const auto light=member?amber:muted;
   g.setColour(light.withAlpha(.09f));g.fillRoundedRectangle(628.f,49.f,32.f,25.f,8.f);
   g.setColour(light.withAlpha(.14f));g.fillRoundedRectangle(631.f,53.f,26.f,17.f,7.f);
   g.setColour(light);
   g.drawRoundedRectangle(634.f,57.f,12.f,9.f,4.f,1.6f);
   g.drawRoundedRectangle(642.f,57.f,12.f,9.f,4.f,1.6f);
   g.drawLine(640.f,61.5f,648.f,61.5f,1.6f);
  }
  g.setColour(linked&&linkStrip.isVisible()?amber:mint);
  g.setFont(juce::Font(juce::FontOptions(14.f)));
  g.drawFittedText(partStatus(),linked?666:630,48,linked?346:382,27,juce::Justification::centredLeft,1);
  g.setColour(panel);g.fillRoundedRectangle(28,82,866,236,12);g.fillRoundedRectangle(912,82,100,426,12);
  g.setColour(juce::Colour(0xff090f10));g.fillRoundedRectangle(40,94,842,212,7);
  const auto&c=controls()[std::size_t(selected)];g.setColour(isMotion?amber:mint);g.setFont(juce::Font(juce::FontOptions(14.f)));g.drawText(c.name,60,110,285,26,juce::Justification::centredLeft);
  auto*parameter=processor.state.getParameter(processor.editId(c.id));juce::String text=parameter->getText(parameter->getValue(),24);
  if(std::string(c.id)=="voiceDrive"&&value(c.id)==0)text="OFF";
  if(std::string(c.id)=="profile"){const float f=value(c.id);text=f<.01f?"HIGH-PASS":f>.99f?"LOW-PASS":std::abs(f-.5f)<.01f?"NOTCH":juce::String(f,2);}
  if(std::string(c.id)=="profile"&&(std::round(value("filterFamily"))!=0||value("modernEnabled")>=.5f))text="INACTIVE";
  if(std::string(c.id)=="arpOn"||std::string(c.id)=="arpSync")text=value(c.id)>=.5f?"ON":"OFF";
  if(std::string(c.id)=="arpRate"){const char*names[]{"1/4","1/8","1/16","1/32","1/8 TRIPLET","1/16 TRIPLET"};text=names[juce::jlimit(0,5,int(value(c.id)))];}
  if(std::string(c.id)=="arpOrder"){const char*names[]{"UP","DOWN","UP / DOWN"};text=names[juce::jlimit(0,2,int(value(c.id)))];}
  if((std::string(c.id)=="lfoShape"||std::string(c.id)=="lfo2Shape"||std::string(c.id)=="lfo3Shape"||std::string(c.id)=="lfo4Shape")){const char*names[]{"SINE","TRIANGLE","SAW","PULSE"};text=names[juce::jlimit(0,3,int(std::round(value(c.id))))];}
  g.setColour(white);g.setFont(juce::Font(juce::FontOptions(38.f,juce::Font::bold)));g.drawText(text,58,145,290,54,juce::Justification::centredLeft);
  g.setColour(muted);g.setFont(juce::Font(juce::FontOptions(13.f)));g.drawText(c.unit,61,197,260,20,juce::Justification::centredLeft);
  const bool profileInactive=std::string(c.id)=="profile"&&(std::round(value("filterFamily"))!=0||value("modernEnabled")>=.5f);
  g.drawFittedText(profileInactive?"Turn MODERN OFF and select CLASSIC to use high-pass / notch / low-pass profile.":c.help,60,229,285,61,juce::Justification::topLeft,3);
  const bool env=isEnvelope||(isMotion&&std::string(c.id)=="filterEnv");g.setColour(muted);g.drawText(pageIndex==28?"SAW BANKS / RELATIVE LEVEL BY DETUNE":pageIndex==10?(std::string(c.id)=="keyTrack"?"KEYBOARD TRACKING / STATIC CUTOFF":"VELOCITY RESPONSE / SOURCE AND FILTER ENV"):(pageIndex==6||pageIndex==21||pageIndex==25)?"OSCILLATOR MIX / SOURCE LEVELS":pageIndex==5?"PER-VOICE DRIVE / STATIC TRANSFER":pageIndex==4?"ARPEGGIATOR / 16-STEP RHYTHM PREVIEW":env?(pageIndex==20?"ENVELOPE ROUTES / SOURCE CONTOUR":pageIndex==18?"ENVELOPE 3 / NEXT NOTE":pageIndex==19?"ENVELOPE 4 / NEXT NOTE":pageIndex==2?"AMPLITUDE ENVELOPE / NEXT NOTE":"FILTER ENVELOPE / NEXT NOTE"):isMotion?(juce::String("PER-VOICE LFO ")+juce::String(pageIndex>=12?2+(pageIndex-12)/2:1)+" / 1 SECOND"):(pageIndex==24?"BASE RESPONSE / MODULATION NOT SHOWN":"STATIC FILTER RESPONSE / 30 Hz - 18 kHz"),376,110,480,22,juce::Justification::centredLeft);
  if(pageIndex==28)sawGraph(g);else if(pageIndex==10)expressionGraph(g,{376,147,476,134});else if(pageIndex==6||pageIndex==21||pageIndex==25)oscillatorGraph(g,{376,147,476,134});else if(pageIndex==5)driveGraph(g,{376,147,476,134});else if(pageIndex==4)arpGraph(g,{376,147,476,134});else if(env)envelopeGraph(g,{376,147,476,134});else if(isMotion)motionGraph(g,{376,147,476,134});else filterGraph(g,{376,147,476,134});
  g.setColour(muted);g.setFont(juce::Font(juce::FontOptions(12.f)));g.drawText("P"+juce::String(processor.editingPart.load()+1)+" OUTPUT",916,108,94,24,juce::Justification::centred);g.drawText("LEVEL",916,471,94,20,juce::Justification::centred);
  g.setColour(juce::Colour(0xff30443b));g.fillRoundedRectangle(924,495,76,4,2);g.setColour(meter>.95f?amber:mint);g.fillRoundedRectangle(924,495,76*juce::jlimit(0.f,1.f,meter),4,2);
  if(glide.isVisible()){g.setColour(mint);g.drawText("OSC 2 GLIDE",714,526,85,30,juce::Justification::centred);}
  if(!motionLanePage.isVisible()&&!partArpPage.isVisible()){
   g.setColour(muted);g.drawText(pageIndex==11?"SOUNDS / BROWSE / LOAD / UNDO":pageIndex==9?"DICE / Multi-Part targets are independent of LINK":(pageIndex==6||pageIndex==21||pageIndex==25||pageIndex==28||pageIndex==7||pageIndex==22||pageIndex==24)?"":pageIndex==5?"VOICE DRIVE / VOICE MIX / SHARED MEMORY DRIVE":pageIndex==4?"FIRST NOTE STARTS THE CLOCK / PEDAL HOLDS NOTES":isMotion?"":(pageIndex==0||pageIndex==10)?"Velocity / keyboard / pressure":isEnvelope?"":"SOURCES   /   FILTER   /   MEMORY DRIVE",(pageIndex==0||pageIndex==10)?600:(isEnvelope||isMotion)?780:320,531,(isEnvelope||isMotion||pageIndex==0||pageIndex==10)?290:570,22,juce::Justification::centredLeft);
  }
  if(!linkStrip.isVisible())g.drawText("Drag to edit    |    Double-click to restore a control    |    Click a value to type",40,567,850,20,juce::Justification::centredLeft);
  g.drawText(juce::String(processor.voiceCount.load())+" / 8 VOICES",34,704,180,20,juce::Justification::centredLeft);g.drawText("ORIGINAL SUBTRACTIVE INSTRUMENT STUDY",420,704,590,20,juce::Justification::centredRight);
 }
};

MemoryLabEditor::MemoryLabEditor(MemoryLabProcessor&p):AudioProcessorEditor(p),surface(std::make_unique<Surface>(p)){
 addAndMakeVisible(*surface);setResizable(true,true);setResizeLimits(832,592,1560,1110);if(auto*c=getConstrainer())c->setFixedAspectRatio(1040./740);setSize(1040,740);
}
MemoryLabEditor::~MemoryLabEditor()=default;
void MemoryLabEditor::resized(){const float scale=getWidth()/1040.f;surface->setTransform(juce::AffineTransform::scale(scale));surface->setBounds(0,0,1040,740);}
