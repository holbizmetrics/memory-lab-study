"""Periodic same-bandwidth references separate PWM sidebands from foldback.
Not a full-patch or perceptual assessment. No changes to production DSP.
"""
import hashlib,json,subprocess,os
from datetime import datetime
from pathlib import Path
import numpy as np
from scipy.signal import resample
from scipy.io import wavfile
ROOT=Path(__file__).resolve().parents[1]
OUT=Path(os.environ.get('MEMORYLAB_REVIEW_DIR',ROOT/'outputs'/datetime.now().strftime('spectral-review-%Y%m%d-%H%M%S-%f')))
print('Spectral report:',OUT,flush=True)
OUT.mkdir(exist_ok=False)
EXE=ROOT/'outputs/spectral-review.exe'
def db_ratio(error,reference):
    return float(10*np.log10(max(float(np.mean(error**2)/np.mean(reference**2)),1e-30)))
def ideal(sr,f,pwm,factor):
    t=np.arange(sr*factor)/(sr*factor)
    width=.5+.4*np.sin(2*np.pi*pwm*t) if pwm else .43
    octave=np.log2(max(1,.45*sr/f));level=min(9,int(octave));blend=np.clip(octave-level,0,1)
    x=np.zeros(len(t))
    for h in range(1,2**level+1):
        weight=1 if level==0 or h<=2**(level-1) else blend
        x+=.28*weight*(-2/(np.pi*h))*(np.sin(2*np.pi*h*(f*t-width))-np.sin(2*np.pi*h*f*t))
    return x
contract=dict(rates=[48000,96000],frequencies=[1000,3000,6000],pwm_hz=[0,5],
    drives_db=[0,12,24],reference_factors=[8,16,32],seconds=1,
    scope='Actual OscillatorBank plus isolated steady voice-drive clamp law, pulse level .28; no voice filters/envelopes/smoothing/shared MemoryDrive.',
    method='Integer-Hz periodic tones/PWM; direct Fourier sum with SAME target-rate harmonic bank weights at every oversampling factor. FFT resample low-passes reference to target rate, including intended PWM sidebands. Error is residual to that reference, not a universal alias-power bound.',
    reference_convergence_limit_db=-60,
    hashes={p:hashlib.sha256((ROOT/p).read_bytes()).hexdigest() for p in ['native/voice.hpp','native/spectral-review.cpp','native/spectral-review.py','outputs/spectral-review.exe']})
(OUT/'contract.json').write_text(json.dumps(contract,indent=2))
# Instrument controls: a below-Nyquist sine survives; a 30 kHz tone folds to
# 18 kHz at 48 kHz but is removed from the properly low-passed reference.
t=np.arange(48000*8)/(48000*8)
assert np.max(np.abs(resample(np.sin(2*np.pi*1000*t),48000)-np.sin(2*np.pi*1000*np.arange(48000)/48000)))<1e-9
assert np.sqrt(np.mean(resample(np.sin(2*np.pi*30000*t),48000)**2))<1e-9
assert np.sqrt(np.mean(np.sin(2*np.pi*30000*np.arange(48000)/48000)**2))>.7
rows=[]
for sr in contract['rates']:
 for f in contract['frequencies']:
  for pwm in contract['pwm_hz']:
   stem=f'{sr}-{f}-{pwm}';raw=OUT/(stem+'.f64')
   subprocess.run([str(EXE),str(raw),str(sr),str(f),str(pwm)],check=True)
   actual=np.fromfile(raw,dtype='<f8').reshape(-1,3)
   assert actual.shape==(sr,3) and np.isfinite(actual).all()
   refs={}
   for factor in [8,16,32]:
    x=ideal(sr,f,pwm,factor)
    refs[factor]=[resample(x if drive==0 else np.clip(x*10**(drive/20),-1,1),sr) for drive in [0,12,24]]
   for col,drive in enumerate([0,12,24]):
    ref=refs[32][col];a=actual[:,col]
    row=dict(sr=sr,frequency=f,pwm=pwm,drive=drive,
        residual_db=db_ratio(a-ref,ref),convergence_16_32_db=db_ratio(refs[16][col]-ref,ref),
        convergence_8_16_db=db_ratio(refs[8][col]-refs[16][col],refs[16][col]),peak=float(np.max(abs(a))))
    row['reference_converged']=row['convergence_16_32_db']<-60
    rows.append(row)
    if sr==48000 and f==3000 and pwm==5:
     for label,y in [('actual',a),('reference',ref)]:
      y=y*(10**(-24/20)/np.sqrt(np.mean(y*y)))
      wavfile.write(OUT/f'{stem}-drive{drive}-{label}.wav',sr,y.astype(np.float32))
report=dict(cases=rows,controls='PASS',listening='UNASSESSED',all_references_converged=all(r['reference_converged'] for r in rows))
(OUT/'report.json').write_text(json.dumps(report,indent=2))
for drive in [0,12,24]:
 r=[x for x in rows if x['drive']==drive]
 print(json.dumps(dict(drive=drive,residual_db_range=[min(x['residual_db'] for x in r),max(x['residual_db'] for x in r)],worst_convergence_db=max(x['convergence_16_32_db'] for x in r))))
print('Reference convergence:',report['all_references_converged'])
if not report['all_references_converged']:
    raise SystemExit('Reference convergence failed')
