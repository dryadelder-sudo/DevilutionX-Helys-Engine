from pathlib import Path
import numpy as np
from scipy import signal
from scipy.io import wavfile
import zipfile, wave

SR=48000
ROOT=Path(__file__).parent
NAMES=['Conventional','SonoLaser','SonoPlasma','SonoResonance','Gravity']
DUR=[(.56,.36,.55),(.43,.39,.55),(.57,.53,.73),(.70,.65,.82),(.85,.78,.95)]
PEAK=[.82,.64,.65]

def env(t,atk,dec):
    return (-np.expm1(-t/max(atk,1e-6)))*np.exp(-t/dec)
def noise(rng,t,lo,hi):
    x=signal.sosfilt(signal.butter(2,[lo,hi],fs=SR,btype='bandpass',output='sos'),rng.standard_normal(len(t)))
    return x/(np.std(x)+1e-8)
def osc(t,f0,f1,sweep=.055,phase=0):
    # Exponential instantaneous-frequency transition, phase continuous.
    p=2*np.pi*(f1*t+(f0-f1)*sweep*(-np.expm1(-t/sweep)))+phase
    return np.sin(p)
def transient(t,rng,lo,hi,atk,dec,amp):
    return amp*noise(rng,t,lo,hi)*env(t,atk,dec)
def add_at(a,b,seconds,gain=1):
    i=round(seconds*SR)
    n=min(len(a)-i,len(b))
    if n>0:a[i:i+n]+=gain*b[:n]

def synth(tier,kind):
    t=np.arange(round(SR*DUR[tier][kind]))/SR
    rng=np.random.default_rng(2026122600+tier*31+kind)
    n=lambda lo,hi:noise(rng,t,lo,hi)
    e=lambda a,d:env(t,a,d)
    o=lambda f0,f1,s=.055,p=0:osc(t,f0,f1,s,p)
    tr=lambda lo,hi,a,d,g:transient(t,rng,lo,hi,a,d,g)
    if kind==0:
        if tier==0:
            # layered short broadband concussion and mechanical closure
            x=tr(700,11000,.0004,.012,.82)+tr(120,2500,.001,.038,.93)+tr(44,280,.0015,.095,.64)
            x+=.68*o(164,69,.037)*e(.0016,.079)
            x+=.12*tr(1600,6500,.0007,.021,1)*np.sin(2*np.pi*71*t)**2
            add_at(x,tr(700,5600,.0005,.010,.21),.075)
        elif tier==1:
            # electric arc with a falling, modulated coil discharge
            x=tr(1800,12000,.00035,.009,.64)+tr(300,5200,.0008,.044,.46)
            phase=2*np.pi*(190*t+680*.035*(-np.expm1(-t/.035)))
            x+=.61*np.sin(phase+1.5*np.sin(2.07*phase))*e(.0012,.055)
            x+=.46*o(170,76,.049)*e(.0015,.064)+tr(70,420,.001,.054,.36)
        elif tier==2:
            # plasma: pressure burst with turbulent ionized tail
            x=tr(600,9300,.0007,.020,.49)+tr(170,3200,.002,.087,.60)
            phase=2*np.pi*(116*t+310*.06*(-np.expm1(-t/.06)))
            x+=.65*np.sin(phase+1.3*np.sin(phase*1.83))*e(.0015,.116)
            x+=.70*o(100,48,.065)*e(.003,.128)
            x+=.25*n(700,5500)*e(.012,.091)*(1+.45*np.sin(2*np.pi*38*t))
        elif tier==3:
            # compressed sonic pulse, broad inharmonic resonance, damped modulation
            x=tr(240,6500,.0008,.017,.50)+tr(90,1450,.002,.091,.54)
            for i,(f,g,d) in enumerate([(258,.47,.12),(401,.26,.115),(617,.18,.085),(99,.60,.155)]):
                x+=g*o(f*1.45,f,.033)*e(.0025,d)*(0.77+.23*np.cos(2*np.pi*(21+i*4)*t))
            x+=.18*n(250,2800)*e(.012,.15)
        else:
            # gravitational pressure collapse: audible upper bass over a low impact
            x=tr(280,4800,.0009,.025,.42)+tr(65,950,.004,.105,.69)
            x+=.82*o(135,41,.12)*e(.005,.175)+.38*o(287,83,.09)*e(.004,.133)
            x+=.21*o(420,151,.14)*e(.014,.15)*(1+.25*np.sin(2*np.pi*18*t))
            x+=.18*n(150,1600)*e(.018,.19)
    else:
        wall=kind==2
        if wall:
            x=tr(450,11000,.0005,.014,.61)+tr(110,1800,.001,.052,.28)
        else:
            x=tr(100,1350,.001,.043,.59)+tr(550,5000,.0012,.025,.33)
            x+=.48*o(170,70,.035)*e(.0015,.067)
        if tier==0:
            if wall:
                # hard masonry debris, dry ricochet that drops in pitch
                for f,g,d in [(1063,.18,.039),(2387,.12,.028),(3951,.075,.016)]:
                    x+=g*o(f,f*.90,.038)*e(.0008,d)
                z=.26*o(2600,640,.043)*e(.001,.060)+tr(1300,7000,.001,.041,.14)
                add_at(x,z,.026)
                for delay in [.039,.069,.112]:
                    add_at(x,tr(700,4800,.0008,.010,.11),delay)
            else:
                x+=tr(250,2000,.004,.060,.24)
        if tier==1:
            x+=tr(1400,9500,.001,.027,.41)
            x+=.30*o(780,220,.038)*e(.001,.065)
            x+=.18*np.sin(2*np.pi*1370*t+.8*np.sin(2*np.pi*114*t))*e(.002,.035)
            if wall:
                add_at(x,.25*o(2100,390,.054)*e(.001,.085)+tr(1700,8500,.001,.039,.21),.021)
            else:
                x+=tr(200,1900,.003,.085,.20)
        if tier==2:
            x+=.60*o(190,73,.06)*e(.002,.115)+tr(360,5800,.002,.083,.46)
            x+=.27*n(650,6300)*e(.006,.093)*(1+.46*np.sin(2*np.pi*39*t))
            if wall:
                add_at(x,.24*o(1110,245,.075)*e(.004,.13)+tr(750,6500,.002,.075,.21),.032)
            else:
                x+=tr(140,1600,.006,.103,.25)
        if tier==3:
            for i,(f,g,d) in enumerate([(127,.45,.16),(271,.34,.15),(419,.21,.115),(683,.10,.08)]):
                x+=g*o(f*1.18,f,.028)*e(.002,d)*(0.75+.25*np.sin(2*np.pi*(16+i*7)*t))
            if wall:
                add_at(x,.21*o(719,365,.084)*e(.006,.15)+.15*o(466,228,.10)*e(.004,.15),.041)
            else:
                x+=tr(130,1000,.006,.13,.23)
        if tier==4:
            x+=.68*o(128,43,.12)*e(.003,.19)+.32*o(262,81,.16)*e(.006,.17)
            x+=tr(75,1300,.008,.14,.42)
            # sound of pressure folding back inward; no music or repeated shot
            x+=.24*o(105,330,.18)*e(.023,.16)
            if wall:
                add_at(x,.31*o(210,66,.14)*e(.009,.17)+tr(260,2400,.006,.10,.23),.060)
            else:
                x+=tr(90,790,.008,.13,.23)
    # Very short diffuse local reflections, not a long room baked into the game source.
    tail=x.copy()
    for delay,gain in ((.013,.09),(.027,-.045),(.049,.04)):
        add_at(x,tail,delay,gain)
    x=signal.sosfilt(signal.butter(2,35,fs=SR,btype='highpass',output='sos'),x)
    x=signal.sosfilt(signal.butter(2,11800,fs=SR,btype='lowpass',output='sos'),x)
    x=np.tanh(x*1.15)
    x*=np.minimum(1,t/.001)*np.clip((len(t)-1-np.arange(len(t)))/(SR*.035),0,1)**2
    x*=PEAK[kind]/(np.max(np.abs(x))+1e-12)
    return np.rint(x*32767).astype('<i2')

clips=[]
for i,name in enumerate(NAMES):
    for j,event in enumerate(['Fire','HitEnemy','HitWall_Ricochet']):
        pcm=synth(i,j)
        f=ROOT/f'{i+1:02d}_{name}_{event}.wav'
        wavfile.write(f,SR,pcm)
        assert pcm[0]==0 and pcm[-1]==0 and np.abs(pcm.astype(int)).max()<32767
        clips.append((f,pcm))
        print(f.name, f'{len(pcm)/SR:.2f}s',f'peak={20*np.log10(np.max(np.abs(pcm.astype(float)))/32767):.1f} dBFS')
# 15 sounds, same order as ZIP: fire/enemy/wall, 1.2s slots, extra gap between tiers.
preview=[]
for i,(f,pcm) in enumerate(clips):
    preview.extend([pcm,np.zeros(max(0,int(SR*1.25)-len(pcm)),dtype='<i2')])
    if i%3==2 and i!=14:preview.append(np.zeros(int(SR*.5),dtype='<i2'))
wavfile.write(ROOT/'Helys_Combat_SFX_Preview.wav',SR,np.concatenate(preview))
readme='''Helys Engine — original procedural combat SFX, preview v1
15 WAV PCM 16-bit mono 48 kHz. No third-party recordings.
One Fire per tier, shared by pistol/sniper/Gatling; separate HitEnemy and HitWall_Ricochet.
All effects synthesized from seeded noise, decaying transients, oscillators and filters.
Wall ricochet is audio only; no gameplay or weapon functionality included.
Preview order: Conventional, SonoLaser, SonoPlasma, SonoResonance, Gravity.
Within each tier: Fire, HitEnemy, HitWall_Ricochet. Each starts 1.25 s apart;
an additional 0.5 s gap separates tiers. Preview WAV is delivered separately.
Technical checks: valid PCM, no clipping, smooth zero-valued starts and ends.
Subjective quality and rapid-fire mix still require listening/game QA.
'''
(ROOT/'README.txt').write_text(readme)
with zipfile.ZipFile(ROOT/'Helys_Combat_SFX_15_WAV.zip','w',zipfile.ZIP_DEFLATED) as z:
    for f,_ in clips:z.write(f,f.name)
    z.write(ROOT/'README.txt','README.txt')
with zipfile.ZipFile(ROOT/'Helys_Combat_SFX_15_WAV.zip') as z:
    assert z.testzip() is None
    assert len([n for n in z.namelist() if n.endswith('.wav')])==15
    for f,_ in clips:
        assert z.read(f.name)==f.read_bytes()
for f,_ in clips:
    with wave.open(str(f)) as w:assert (w.getframerate(),w.getsampwidth(),w.getnchannels())==(SR,2,1)
print('ZIP and PCM validation passed; total preview seconds',len(np.concatenate(preview))/SR)
