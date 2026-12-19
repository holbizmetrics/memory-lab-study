"""Compare production clipping and two offline oversampling candidates."""
from datetime import datetime
from itertools import product
import json, subprocess, wave
from pathlib import Path
import numpy as np

root=Path(__file__).resolve().parents[1]
out=root/'outputs'/datetime.now().strftime('drive-%Y%m%d-%H%M%S-%f')
out.mkdir()
print(out,flush=True)
raw=out/'bench.bin'
subprocess.run([str(root/'outputs/drive-probe.exe'),str(raw)],check=True)
rows=[]
def db(power):
    return float(10*np.log10(max(1e-30,power)))

with raw.open('rb') as f:
    for sr,modern,note,drive in product((44100,48000,96000),(0,1),(69,93,105),(12,24)):
        hz=440*2**((note-69)//12)
        timings=np.zeros((3,5))
        audio={}
        for rep,j in product(range(5),range(3)):
            m=(j+rep)%3
            timings[m,rep]=np.fromfile(f,'<f8',1)[0]
            if rep==0:
                audio[m]=np.fromfile(f,'<f4',sr).astype(float)
        times=np.median(timings,axis=1)
        for m in range(3):
            x=audio[m]
            if len(x)!=sr or not np.isfinite(x).all() or x.std()<1e-6:
                raise ValueError('Invalid render')
            p=abs(np.fft.rfft(x))**2
            p[0]=0
            total=p.sum()
            fundamental=p[hz]
            if not m:
                base=fundamental
                base_rms=x.std()
            p[::hz]=0
            rows.append(dict(sr=sr,modern=modern,hz=hz,drive=drive,factor=2**m,
                             off_db=db(p.sum()/total),fundamental_delta_db=db(fundamental/base),
                             rms_delta_db=db((x.std()/base_rms)**2),peak=float(max(abs(x))),
                             ms=float(times[m]*1000),cost_pct=float(100*(times[m]/times[0]-1))))
            if sr==48000 and not modern and drive==24:
                y=np.roll(x,-(0,16,24)[m])*.06/x.std()
                fade=np.linspace(0,1,480)
                y[:480]*=fade
                y[-480:]*=fade[::-1]
                if abs(y).max()>=1:
                    raise ValueError('Listening file clips')
                with wave.open(str(out/f'{hz}-{2**m}x.wav'),'wb') as w:
                    w.setparams((1,2,sr,0,'NONE','NONE'))
                    w.writeframes(np.round(y*32767).astype('<i2').tobytes())
    if f.read(1):
        raise ValueError('Unexpected trailing data')
(out/'report.json').write_text(json.dumps(rows,indent=2,allow_nan=False))
for m in range(3):
    group=rows[m::3]
    print(2**m,'x median CPU change %',round(float(np.median([r['cost_pct'] for r in group])),2),
          'max fundamental dB change',round(max(abs(r['fundamental_delta_db']) for r in group),3),
          'max RMS dB change',round(max(abs(r['rms_delta_db']) for r in group),3))
    for drive in (12,24):
        print(drive,'dB worst off-harmonic',max(r['off_db'] for r in group if r['drive']==drive))
    print('Classic 3520 Hz 24 dB',[(r['sr'],round(r['off_db'],2)) for r in group
                                  if r['drive']==24 and r['hz']==3520 and not r['modern']])

