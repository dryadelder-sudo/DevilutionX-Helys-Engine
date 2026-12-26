import numpy as np
from scipy import signal
from scipy.io import wavfile
from pathlib import Path
out=Path(__file__).parent
sr=48000
T=8.0
t=np.arange(int(T*sr))/sr
def smooth(x):
    x=np.clip(x,0,1)
    return x*x*(3-2*x)
# Continuous rotor speed; start on button press, hold stable, release.
rpm=smooth((t-.10)/2.0)*(1-smooth((t-5.50)/2.25))
env=smooth((t-.08)/.22)*(1-smooth((t-7.55)/.4))
def filt(x,lo,hi):
    return signal.sosfilt(signal.butter(2,[lo,hi],btype='bandpass',fs=sr,output='sos'),x)
def norm(x): return x/(np.std(x)+1e-10)
params=[
  ('01_Conventional_Gatling_Motor.wav', 37, 7, .85, .22, .58, .36, 1),
  ('02_LaserMagnet_Gatling_Motor.wav', 46, 11,.40, .78, .23, .26, 2),
  ('03_SonoPlasma_Gatling_Motor.wav',31, 9,.58, .59, .39, .46, 3),
  ('04_SonoResonance_Gatling_Motor.wav',24, 5,.71, .31, .26, .64, 4),
  ('05_Gravity_Gatling_Motor.wav',19, 8,.86, .28, .22, .72, 5),
]
for name,rate,teeth,rum,whine,grit,res,seed in params:
    rng=np.random.default_rng(9071+seed)
    noise=rng.standard_normal(len(t))
    slow=norm(filt(noise,1,16))
    texture=norm(filt(noise,90,850))
    hiss=norm(filt(rng.standard_normal(len(t)),900,6200))
    air=norm(filt(rng.standard_normal(len(t)),250,2400))
    # Phase integration means no clicks or stepped pitch at startup/release.
    hz=3+(rate-3)*rpm
    phase=2*np.pi*np.cumsum(hz*(1+.004*slow))/sr
    # distributed drive torque, gear meshing, bearing texture, fan turbulence
    torque=(np.sin(2*phase)+.36*np.sin(4*phase+.3)+.21*np.sin(6*phase+1.1))
    gear=(np.sin(teeth*phase+.16*slow)+.35*np.sin(2*teeth*phase+.7)+.12*np.sin(3*teeth*phase))
    motor=rum*(.45+.55*rpm)*torque+whine*(.18+.82*rpm)*gear*.55
    rotor_mod=.52+.27*np.sin(6*phase)+.14*np.sin(12*phase+.4)
    mechanical=grit*(.23+.77*rpm)*(.65*texture*rotor_mod+.30*hiss*rpm)
    fan=.07*air*(rpm**1.45)*(1+.12*np.sin(phase*3))
    # A separate resonating enclosure for each fictional motor, no recorded samples.
    if seed==1:
        body=.25*np.sin(3*phase+.4)+.20*texture*(.7+.3*np.sin(phase))
    elif seed==2:
        body=.24*np.sin(17*phase+.45*np.sin(phase))+.12*np.sin(23*phase)
    elif seed==3:
        body=.30*np.sin(13*phase+.9*np.sin(2*phase))+.17*np.sin(3*phase)
    elif seed==4:
        body=(.43*np.sin(3*phase)+.20*np.sin(5*phase+.5))*(.72+.28*np.sin(.43*phase))
    else:
        body=.52*np.sin(3*phase+.55*np.sin(.5*phase))+.22*np.sin(5*phase)+.08*np.sin(14*phase)
    sound=(motor+mechanical+fan+res*body)*env*(.15+.85*np.sqrt(rpm))
    sound=np.tanh(sound*.85)
    # Remove subsonic DC, tame extreme treble, keep mono source spatialization-ready.
    sound=signal.sosfilt(signal.butter(2,32,btype='highpass',fs=sr,output='sos'),sound)
    sound=signal.sosfilt(signal.butter(2,8500,btype='lowpass',fs=sr,output='sos'),sound)
    sound*=smooth(t/.08)*smooth((T-t)/.10)
    sound*=.72/max(np.max(np.abs(sound)),1e-9)
    pcm=np.rint(sound*32767).astype('<i2')
    wavfile.write(out/name,sr,pcm)
    assert pcm[0]==0 and pcm[-1]==0
    print(name, f'peak={20*np.log10(np.max(np.abs(sound))):.2f} dBFS', f'run RMS={20*np.log10(np.std(sound[int(2.5*sr):int(5.3*sr)])):.2f} dBFS')
