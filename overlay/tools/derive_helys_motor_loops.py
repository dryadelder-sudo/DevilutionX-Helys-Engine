"""Generate three loop pitch bands from each approved motor WAV; output is game asset folder."""
import sys
from pathlib import Path
import numpy as np
from scipy.io import wavfile
from scipy.signal import resample
src,out=map(Path,sys.argv[1:]);out.mkdir(parents=True,exist_ok=True)
for i in range(5):
    sr,s=wavfile.read(next(src.glob(f'{i+1:02d}_*.wav')))
    raw=s[int(3*sr):int(3.48*sr)].astype(float);n=int(.04*sr)
    f=np.linspace(0,1,n);raw[:n]=raw[-n:]*(1-f)+raw[:n]*f;raw=raw[:-n]
    for j,ratio in enumerate([.38,.68,1.0]):
        v=resample(raw,round(len(raw)/ratio/2))
        wavfile.write(out/f'{i}_motor{j}.wav',24000,np.rint(np.clip(v,-32767,32767)).astype('<i2'))
