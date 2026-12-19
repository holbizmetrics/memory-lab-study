"""Run from native/check-quality.cmd. Requires NumPy and SciPy."""
from pathlib import Path
from datetime import datetime
import hashlib, json, os, subprocess, sys
import numpy as np
from scipy.io import wavfile

root = Path(__file__).resolve().parents[1]
out = root/'outputs'/datetime.now().strftime('quality-%Y%m%d-%H%M%S-%f')
out.mkdir()
exe = root/'outputs/quality-probe.exe'
raw = out/'render.bin'
print(out, flush=True)
rows, failures = [], []
def require(ok, what):
    if not ok:
        failures.append(what)

def db(ratio):
    return float(10*np.log10(max(float(ratio),1e-30)))

def spurs(x, frequency):
    # One second at an integer fundamental. Ignore DC and intended harmonics.
    spectrum = np.abs(np.fft.rfft(x))**2
    spectrum[0] = 0
    total = spectrum.sum()
    spectrum[::frequency] = 0
    return db(spectrum.sum()/total), int(spectrum.argmax())

def render(test, note=69, drive=0, block=1):
    subprocess.run([str(exe),str(raw),str(sr),str(note),str(mode),str(drive),
                    str(block),test],check=True)
    x = np.fromfile(raw,'<f4',count=sr).astype(float)
    curve = np.fromfile(raw,'<f8',offset=4*sr)
    if x.size!=sr or not np.isfinite(x).all() or np.std(x)<1e-6 or not np.isfinite(curve).all():
        raise RuntimeError(f'Bad render {sr} {mode} {test} {note} {drive} {block}')
    if sr==48000 and test!='scheduled' and (test!='tone' or note==105):
        wavfile.write(out/f'{mode}-{test}-{note}-{drive}-{block}.wav',sr,x.astype('f4'))
    return x,curve

for sr in (44100,48000,96000):
    t=np.arange(sr)/sr
    sine=np.sin(2*np.pi*440*t)
    require(spurs(sine,440)[0]<-160,'clean analysis control')
    contaminated=sine+.01*np.sin(2*np.pi*(sr-777)*t)
    level,peak=spurs(contaminated,440)
    require(abs(level+40)<.01 and peak==777,'folded analysis control')
    for mode,name in enumerate(('classic','modern')):
        for note,f in [(69,440),(93,1760),(105,3520)]:
            for drive,label in enumerate(('clean','shared5','voice24')):
                x,_=render('tone',note,drive,256)
                level,hz=spurs(x,f)
                rows.append(dict(test='tone',sr=sr,filter=name,hz=f,drive=label,
                                 off_harmonic_db=level,strongest_spur_hz=hz))
                if not drive:
                    require(level < -75,f'clean spectral regression {rows[-1]}')
                if drive==2 and note==105 and sr in (44100,48000):
                    # Report only. A future antialiasing change may remove this line.
                    folded=sr-11*f
                    power=np.abs(np.fft.rfft(x))**2
                    rows[-1].update(folded_11_hz=folded,folded_11_db=db(power[folded]/power[1:].sum()),
                                    strongest_matches_fold=bool(hz==folded))
        x,c=render('step')
        half=sr//2
        rise=np.exp(-np.arange(1,half+1)/(.02*sr))
        expected=np.r_[12000-11800*rise,200+11800*(1-rise[-1])*rise]
        error=float(np.max(np.abs(c-expected)))
        rows.append(dict(test='step',sr=sr,filter=name,max_error_hz=error,
                         peak=float(np.max(abs(x)))))
        require(error<1e-5 and np.all(np.diff(c[:half])>=0) and np.all(np.diff(c[half:])<=0),
                f'step response {rows[-1]}')
        ref,curve=render('sweep')
        for block in (64,256,1024):
            x,c=render('sweep',block=block)
            split,split_curve=render('scheduled',block=block)
            identical=np.array_equal(x,split) and np.array_equal(c,split_curve)
            require(identical,f'block partition changed output {sr} {name} {block}')
            ends=np.minimum(np.arange(block,sr+block,block),sr)-1
            # Each block's target is held. Predict its endpoint independently.
            starts=np.arange(0,sr,block)
            target=np.floor(200*60**(1-np.abs(2*starts/sr-1))+.5)
            predicted=target+(np.r_[200,c[:-1]]-target)*np.exp(-(ends-starts+1)/(.02*sr))
            error=float(np.max(abs(predicted-c)))
            rows.append(dict(test='sweep',sr=sr,filter=name,block=block,max_error_hz=error,partition_identical=identical,
                max_tracking_cents=float(np.max(abs(1200*np.log2(c/curve[ends])))),
                audio_delta_db=db(np.mean((x-ref)**2)/np.mean(ref**2))))
            require(error<1e-5,f'block smoothing {rows[-1]}')
raw.unlink()
for label in ('clean','shared5','voice24'):
    tones=[r for r in rows if r.get('drive')==label]
    print(label,'worst',max(tones,key=lambda r:r['off_harmonic_db']),flush=True)
files=[exe,*sorted((root/'native').glob('*.hpp')),Path(__file__),root/'native/quality-probe.cpp']
report=dict(cases=rows,failures=failures,hashes={str(f.relative_to(root)):hashlib.sha256(f.read_bytes()).hexdigest() for f in files})
(out/'report.json').write_text(json.dumps(report,indent=2,allow_nan=False))
if failures:
    print(*failures,sep='\n')
    raise SystemExit(1)
subprocess.run([sys.executable,str(root/'native/spectral-review.py')],check=True,
               env=dict(os.environ,MEMORYLAB_REVIEW_DIR=str(out/'isolated')))
isolated=json.loads((out/'isolated/report.json').read_text())
if any(r['drive']==0 and r['residual_db']>=-90 for r in isolated['cases']):
    raise SystemExit('Clean pulse/PWM regression')
print('PASS. Drive and sweep differences are diagnostic. Listening pending.')
