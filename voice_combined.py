"""OpenSHD single WAV edition. Run from OpenSHD with the voice-lab Python.
python voice_combined.py all
Reads firmware/.local/voice-lab/search/ISAC/ISAC-Train-Combined.wav.
Optional independent speech in the same folder named ISAC-Holdout.wav.
Run all again after interruption. Completed audio is reused. Use a new -run
name for different training audio. Run only one process per folder.
For longer experiments use search -run long1 -n 100, then final -run long1
and listen -run long1. The time cap (-minutes) is checked between renders.
Keep this folder private. No active voice pack files are modified.
"""
import os,sys
from html import escape
sys.dont_write_bytecode=True
os.environ.update(HF_HUB_OFFLINE="1",TRANSFORMERS_OFFLINE="1",HF_HUB_DISABLE_TELEMETRY="1",
                  DO_NOT_TRACK="1",WANDB_MODE="disabled",OMP_NUM_THREADS="4")
def offline(event,args):
    if event in ("socket.connect","socket.getaddrinfo","socket.sendto"):
        raise PermissionError("Network disabled during voice search")
sys.addaudithook(offline)
import argparse,csv,gc,hashlib,inspect,json,random,re,time
from pathlib import Path
import numpy as np
from scipy import signal
from scipy.io import wavfile
from statistics import median
lab=Path.cwd()/"firmware/.local/voice-lab"
root=lab/"search"
control=lab/"baselines/01-B/B.wav"
expected="20a58c40c909c0354f8bf520a2b3f3a0888a3a8331f051047a8a08d2c9994c56"
text="S H D agent credentials authenticated. Intelligent System Analytic Computer reactivated. All Isaac subsystems nominal."
reference_stem="0005_ISACReactivatedAgentAuthenticated-958"
lines=[text]
original="A synthetic male computer voice with a deep smooth resonant register and neutral American accent. Very precise diction, evenly spaced syllables, minimal pitch movement, clean controlled machine-like delivery. Clean studio voice."
style=["Deep smooth baritone, restrained chest resonance","Clear low baritone, focused and dry","Warm resonant bass, no gravel","Firm mid-low register with crisp consonants"]
pace=["Even syllables, measured pace","Brisk precise diction with short pauses","Deliberate diction with equal spacing"]
end=["Nearly level pitch and clean sentence stops","Small pitch range, slight downward endings","Flat pitch, clipped final syllables"]
defaults=dict(temperature=.9,top_k=50,top_p=1.,repetition_penalty=1.05,subtalker_temperature=.9,subtalker_top_k=50,subtalker_top_p=1.,max_new_tokens=190)
short=dict(temperature=.65,subtalker_temperature=.75,max_new_tokens=190)
header='''<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width">
<style>body{background:#141a21;color:#eef4fa;font:16px/1.55 system-ui;margin:4% auto;padding:0 4%;max-width:850px}
h1,h2,summary{color:#ffb35e}section{padding:14px;background:#202a35;border-radius:10px;margin:12px 0}
audio{width:100%;display:block;margin:8px 0}summary{cursor:pointer}</style>
<script>document.addEventListener('play',e=>document.querySelectorAll('audio').forEach(a=>{if(a!==e.target)a.pause()}),true)</script>'''
def check(ok,msg):
    if not ok: raise ValueError(msg)
def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()
def write(p,data):
    tmp=p.with_suffix(".tmp")
    tmp.write_text(data,encoding="utf8")
    tmp.replace(p)
def table(p,rows):
    tmp=p.with_suffix(".tmp")
    with tmp.open("w",encoding="utf-8-sig",newline="") as f:
        w=csv.DictWriter(f,list(rows[0]))
        w.writeheader()
        w.writerows(rows)
    tmp.replace(p)
def mono(x,sr):
    x=np.asarray(x,dtype=np.float32).squeeze()
    if x.ndim==2: x=x.mean(axis=1)
    check(x.ndim==1 and len(x)>0 and np.isfinite(x).all(),"Bad audio")
    if sr!=24000: x=signal.resample_poly(x,24000,sr)
    return np.ascontiguousarray(x,dtype=np.float32)
def read(p):
    if p.suffix.lower()==".mp3":
        import soundfile
        return mono(*soundfile.read(str(p),dtype="float32"))
    sr,x=wavfile.read(str(p))
    if x.dtype==np.uint8: x=(x.astype(float)-128)/128
    if x.dtype.kind=="i": x=x.astype(float)/(2**(8*x.dtype.itemsize-1))
    return mono(x,sr)
def save(p,x,sr=24000):
    t=p.with_suffix(".part.wav")
    wavfile.write(str(t),sr,np.round(np.clip(x,-1,1)*32767).astype("<i2"))
    t.replace(p)
def player(src):
    return '<audio controls preload="none" src="'+escape(src)+'"></audio>'
def selected(final=False):
    source=root/"ISAC"/"ISAC-Train-Combined.wav"
    p=source.with_name("ISAC-Holdout.wav") if final else source
    if final and not p.exists():
        print("No separate holdout. Blind listening only for new lines.")
        return []
    check(p.is_file(),f"Missing WAV: {p}")
    x=read(p)
    check(len(x)>=24000 and np.max(abs(x))>0.0001,"Need audible speech of at least one second")
    if final: check(not np.array_equal(x,read(source)),"Holdout duplicates training audio")
    print(f"Using {p} ({len(x)/24000:.2f} s, mono at 24 kHz after conversion)",flush=True)
    return [(dict(file=p.name,sha256=digest(p),seconds=len(x)/24000),x)]
def load(which):
    import torch
    from qwen_tts import Qwen3TTSModel
    torch.set_num_threads(4)
    path=(lab/which).resolve()
    check((path/"config.json").is_file(),f"Missing local model in {path}")
    print("Loading",path,flush=True)
    m=Qwen3TTSModel.from_pretrained(str(path),device_map="cpu",dtype=torch.float32,attn_implementation="sdpa",local_files_only=True)
    method=m.generate_voice_design if which=="model" else m.generate_voice_clone
    params=inspect.signature(method).parameters
    source=inspect.getsource(type(m))+inspect.getsource(type(m.model).generate)
    for k in (defaults if which=="model" else short):
        check(k in params or (k in source and any(v.kind==v.VAR_KEYWORD for v in params.values())),f"Check installed Qwen sampling option {k}")
    return m
def embed(m,x,force=False):
    import torch
    key=hashlib.sha256(x.tobytes()).hexdigest()
    p=root/("embedding-"+key+".npy")
    if p.exists() and not force: return np.load(p,allow_pickle=False)
    with torch.inference_mode():
        v=m.model.extract_speaker_embedding(np.ascontiguousarray(x,dtype=np.float32),sr=24000)
    if hasattr(v,"detach"): v=v.detach().float().cpu().numpy()
    v=np.asarray(v,dtype=float).reshape(-1)
    n=np.linalg.norm(v)
    check(np.isfinite(n) and n>0,"Bad speaker embedding")
    v/=n
    tmp=p.with_suffix(".part.npy")
    np.save(tmp,v)
    tmp.replace(p)
    return v
def render(m,trial,p,prompt=None,line=text):
    import torch
    seed=trial["seed"]
    random.seed(seed)
    np.random.seed(seed)
    torch.manual_seed(seed)
    with torch.inference_mode():
        if prompt is None:
            waves,sr=m.generate_voice_design(text=[line],language=["English"],instruct=[trial["description"]],**trial["settings"])
        else:
            waves,sr=m.generate_voice_clone(text=[line],language=["English"],voice_clone_prompt=prompt,**short)
    save(p,mono(waves[0],sr))
def metrics(x,audition=True):
    f=np.lib.stride_tricks.sliding_window_view(np.pad(x,(0,960)),960)[::240]
    rms=np.sqrt(np.mean(f*f,axis=1))
    active=rms>max(.0005,rms.max()*.05)
    z=f[active].astype(float)
    hz=[]
    if len(z):
        z-=z.mean(axis=1,keepdims=True)
        power=abs(np.fft.rfft(z*np.hanning(960),2048))**2
        ac=np.fft.irfft(power)
        lag=ac[:,80:401].argmax(1)+80
        good=ac[np.arange(len(z)),lag]>.32*ac[:,0]
        hz=24000/lag[good]
        spec=power.mean(axis=0)
        balance=10*np.log10((spec[171:683].sum()+1e-12)/(spec[7:171].sum()+1e-12))
    else: balance=None
    flags=[]
    if np.max(abs(x))>=.999: flags.append("peak near clipping")
    if active.mean()<.25 or len(hz)<10: flags.append("silence or weak voicing")
    if (audition and len(x)<.72*len(read(control))) or rms[-2]>.2*rms.max(): flags.append("check truncation")
    if audition and len(x)>1.35*len(read(control)): flags.append("check repetition or slow pace")
    return dict(seconds=len(x)/24000,pitch_Hz=float(median(hz)) if len(hz) else None,
                pitch_IQR_Hz=float(np.ptp(np.percentile(hz,[25,75]))) if len(hz) else None,
                voiced_s=len(hz)*.01,pause_fraction=float(1-active.mean()),high_low_dB=balance,flags=", ".join(flags))
def plan(i,done):
    rng=random.Random(217+i)
    settings=defaults.copy()
    parent=None
    parts=[rng.choice(a) for a in (style,pace,end)]
    if i<=8: parts[0]=style[(i-1)%4]
    elif i%4:
        pool=[]
        for t in sorted(done,key=lambda t:-t["score"]):
            if t["id"]!="B" and t["parts"][0] not in [v["parts"][0] for v in pool]: pool.append(t)
        best=rng.choice(pool[:3])
        parent=best["id"]
        parts=best["parts"].copy()
        j=rng.randrange(3)
        parts[j]=rng.choice((style,pace,end)[j])
        settings.update(temperature=rng.choice([.8,.9,.95]),subtalker_temperature=rng.choice([.8,.9,.95]))
    desc="Synthetic male computer announcement, neutral American accent, clean studio voice. "+". ".join(parts)+"."
    if i==1: desc=original
    return dict(id=f"T{i:04}",seed=rng.randrange(2**31),description=desc,parts=parts,settings=settings,parent=parent,order=i)
def score(m,x,targets):
    return float(median(np.clip(targets@embed(m,x),-1,1)))
SCORING_VERSION=2
_asr=None

def accuracy(x,expected_text):
    global _asr
    if not args.whisper_model: return None
    if _asr is None:
        from faster_whisper import WhisperModel
        path=Path(args.whisper_model).resolve()
        check(path.is_dir(),"Whisper model must be a local directory")
        _asr=WhisperModel(str(path),device="cpu",compute_type="int8",local_files_only=True)
    segments,_=_asr.transcribe(signal.resample_poly(x,2,3),language="en",beam_size=3)
    def words(t):
        t=re.sub(r"\bs\s+h\s+d\b","shd",t.lower())
        return re.findall(r"[a-z0-9]+",t)
    a=words(expected_text); b=words(" ".join(v.text for v in segments))
    row=list(range(len(b)+1))
    for i,w in enumerate(a,1):
        nxt=[i]
        for j,v in enumerate(b,1): nxt.append(min(nxt[-1]+1,row[j]+1,row[j-1]+(w!=v)))
        row=nxt
    return max(0.,1-row[-1]/max(1,len(a)))

def profile(rows):
    # Combined reference statistics; long inter-clip gaps can affect pauses.
    return metrics(np.concatenate([x for _,x in rows]),False)

def composite(m,x,targets,ref,expected_text,asr=None):
    v=metrics(x,False)
    cosine=score(m,x,targets)
    def close(k,scale):
        a,b=v[k],ref[k]
        return 0. if a is None or b is None else float(np.exp(-abs(a-b)/scale))
    parts=[(40,max(0.,cosine)),(15,close("pitch_Hz",35)),(10,close("pitch_IQR_Hz",25)),(10,close("high_low_dB",8)),(10,close("pause_fraction",.25))]
    if asr is not None: parts.append((15,asr))
    penalty=.15*("peak near clipping" in v["flags"])+.25*("silence or weak voicing" in v["flags"])+.08*("check truncation" in v["flags"])
    total=max(0.,sum(w*z for w,z in parts)/sum(w for w,z in parts)-penalty)
    return total,cosine,v

def migrate():
    signature=[SCORING_VERSION,args.whisper_model or ""]
    if state.get("scoring_signature")!=signature:
        for t in state["trials"]: t.pop("score",None)
        for k in ("shortlist","blind_order","final_results","final_ranking"): state.pop(k,None)
        state["scoring_signature"]=signature
        for name in ("leaderboard.csv","final_lines.csv","final_ranking.csv","listen.html"):
            (folder/name).unlink(missing_ok=True)

def board():
    return sorted([t for t in state["trials"] if "score" in t],key=lambda t:-t["score"])
def checkpoint():
    state["elapsed_s"]=state["previous_s"]+time.monotonic()-started
    write(folder/"manifest.json",json.dumps(state,indent=2,allow_nan=False))
    if board():
        table(folder/"leaderboard.csv",[dict(id=t["id"],score=t["score"],train_cosine=t.get("cosine"),speech_accuracy=t.get("speech_accuracy"),**t["metrics"],seed=t["seed"],render_s=t["render_s"],sha256=t["sha256"]) for t in board()])
def evaluate(rows,m=None):
    if m is None: m=load("base")
    ref=profile(rows)
    targets=np.stack([embed(m,x) for r,x in rows])
    for t in state["trials"]:
        p=folder/(t["id"]+".wav")
        if "sha256" not in t or "score" in t: continue
        check(digest(p)==t["sha256"],"WAV changed: "+str(p))
        x=read(p)
        t["speech_accuracy"]=accuracy(x,text)
        t["score"],t["cosine"],t["metrics"]=composite(m,x,targets,ref,text,t["speech_accuracy"])
        duration=len(x)/len(read(control))
        if duration<.72 or duration>1.35: t["score"]=max(0.,t["score"]-.10)
        checkpoint()
        print(t["id"],round(t["score"],5),t["metrics"]["flags"],flush=True)
def search():
    rows=selected()
    state["train_rows"]=[r for r,x in rows]
    trials=state["trials"]
    fingerprint=[hashlib.sha256(x.tobytes()).hexdigest() for r,x in rows]
    check(state.setdefault("training",fingerprint)==fingerprint,"Training audio changed. Choose a new run.")
    if not trials:
        write_bytes=control.read_bytes()
        (folder/"B.wav").write_bytes(write_bytes)
        trials.append(dict(id="B",order=0,description=original,seed=None,sha256=expected,render_s=0))
        checkpoint()
    if args.command=="rescore":
        for t in trials: t.pop("score",None)
    if any("sha256" in t and "score" not in t for t in trials): evaluate(rows)
    if args.command=="rescore": return
    while len(board())<=args.n:
        gc.collect()
        i=len(board())
        if i>8 and args.patience and i-1-board()[0]["order"]>=args.patience:
            print("Stopped after no new best")
            break
        if time.monotonic()>=deadline: break
        m=load("model")
        for j in range(i,min(args.n+1,i+1)):
            if time.monotonic()>=deadline: break
            if len(trials)==j:
                trials.append(plan(j,board()))
                checkpoint()
            t=trials[j]
            p=folder/(t["id"]+".wav")
            print("Rendering",t["id"],flush=True)
            start=time.monotonic()
            if not p.exists(): render(m,t,p)
            t.update(sha256=digest(p),render_s=time.monotonic()-start)
            checkpoint()
            if j==args.stop_after: raise KeyboardInterrupt
        del m
        gc.collect()
        if any("sha256" in t and "score" not in t for t in trials): evaluate(rows)
        elapsed=state["previous_s"]+time.monotonic()-started
        if len(board())>1: print(f"{elapsed:.1f} s total. Estimated 100 trials: {elapsed*100/(len(board())-1)/3600:.2f} hours")
    print("Scored",len(board())-1,"new voices")
def variants(x):
    y=signal.resample_poly(x,2,3)
    yield "Dry",y
    yield "EQ",signal.sosfilt(signal.butter(2,[120,5300],fs=16000,btype="bandpass",output="sos"),y)
    yield "Compression",np.sign(y)*np.where(abs(y)>.14,.14+(abs(y)-.14)/3,abs(y))
    yield "Electronic",y+.11*np.pad(y,(192,0))[:len(y)]
def final():
    clips=root/"ISAC"/"clips"
    matches=[p for p in clips.glob(reference_stem+".*") if p.suffix.lower() in (".wav",".mp3")]
    check(len(matches)==1,f"Expected one WAV or MP3 matching {reference_stem} in {clips}; found {len(matches)}")
    original_clip=matches[0]
    reference_audio=read(original_clip)
    import shutil
    reference_name="original-reference"+original_clip.suffix.lower()
    shutil.copyfile(original_clip,folder/reference_name)
    training=selected()
    check(state["training"]==[hashlib.sha256(x.tobytes()).hexdigest() for r,x in training],"Training audio changed. Choose a new run.")
    m=load("base")
    evaluate(training,m)
    picks=[t for t in board() if t["id"]!="B"][:3]+[state["trials"][0]]
    check(len(picks)==4,"Finish at least three trials first")
    state["shortlist"]=[t["id"] for t in picks]
    hold=selected(True)
    refs=[(dict(file=original_clip.name),reference_audio)]
    targets=np.stack([embed(m,x) for r,x in refs])
    refprofile=profile(refs)
    rows=[]
    for t in picks:
        name=t["id"]
        ref=folder/(name+".wav")
        check(digest(ref)==t["sha256"],"Reference changed")
        prompt=m.create_voice_clone_prompt(ref_audio=str(ref),ref_text=text)
        for j,line in enumerate(lines):
            p=folder/f"{name}-ab-{hashlib.sha256(line.encode()).hexdigest()[:12]}-line{j}.wav"
            if not p.exists(): render(m,dict(seed=217),p,prompt,line)
            x=read(p)
            for effect,y in variants(x):
                fn=f"{p.stem}-{effect}.wav"
                level=np.sqrt(np.mean(y*y))
                gain=min(.10/max(float(level),1e-8),.94/max(float(np.max(abs(y))),1e-8))
                save(folder/fn,y*gain,16000)
                z=read(folder/fn)
                speech=accuracy(z,line)
                total,cos,v=composite(m,z,targets,refprofile,line,speech)
                rows.append(dict(id=name,line=line,effect=effect,score=total,cosine=cos,speech_accuracy=speech,file=fn,**v))
    ranking=[]
    for t in picks:
        for effect in ("Dry","EQ","Compression","Electronic"):
            group=[r for r in rows if r["id"]==t["id"] and r["effect"]==effect]
            ranking.append(dict(id=t["id"],effect=effect,score=float(np.mean([r["score"] for r in group])),worst_line=min(r["score"] for r in group)))
    ranking.sort(key=lambda r:(-r["score"],-r["worst_line"]))
    page=header+"<h1>OpenSHD / Automatic ranking</h1>"
    page+="<p>Final scoring reference: original matching ISAC clip (not necessarily independent). "+("Offline speech accuracy enabled." if args.whisper_model else "Speech accuracy not measured.")+" Scores are heuristic, not calibrated probabilities.</p>"
    page+="<section><h2>Original ISAC reference</h2>"+escape(original_clip.name)+player(reference_name)+"</section>"
    seen=set()
    for r in ranking:
        if r["id"] in seen: continue
        seen.add(r["id"])
        page+=f'<section><h2>#{len(seen)}: {r["id"]} / {r["effect"]} / {r["score"]:.3f}</h2>'
        page+="<strong>Original ISAC</strong>"+player(reference_name)
        for v in rows:
            if v["id"]==r["id"]:
                page+="<strong>Generated: "+escape(v["effect"])+f' ({v["score"]:.3f})</strong>'+player(v["file"])
        page+="</section>"

    table(folder/"final_lines.csv",rows)
    table(folder/"final_ranking.csv",ranking)
    write(folder/"listen.html",page)
    state.update(final_settings=short,final_seed=217,final_results=rows,final_ranking=ranking,holdout=[r for r,x in hold])
    checkpoint()
    print("Automatic winner:",ranking[0],flush=True)
    print(folder/"listen.html")
def listen():
    p=folder/"listen.html"
    check(p.exists(),"Run final first")
    print(p)
    if os.name=="nt": os.startfile(str(p))
def main():
    global args,folder,state,deadline,started
    parser=argparse.ArgumentParser(description=__doc__,formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("command",choices="all preflight pilot resume search rescore final listen".split())
    parser.add_argument("-stop-after",type=int,default=0,help="Simulate Ctrl+C after this trial is saved")
    parser.add_argument("-run",default="combined")
    parser.add_argument("-n",type=int,default=8)
    parser.add_argument("-minutes",type=float,default=0)
    parser.add_argument("-patience",type=int,default=0)
    parser.add_argument("-reference-text",default=text,help="Exact transcript of the original comparison clip")
    parser.add_argument("-whisper-model",default="",help="Optional local faster-whisper model directory")
    args=parser.parse_args()
    lines[:]=[args.reference_text]
    check(re.fullmatch("[A-Za-z0-9][A-Za-z0-9_-]*",args.run),"Invalid run name")
    check(lab.is_dir(),"Run from OpenSHD root")
    root.mkdir(exist_ok=True)
    folder=root/args.run
    if args.command=="listen":
        listen()
        return
    check(digest(control)==expected,"Voice B hash mismatch")
    auto=args.command=="all"
    if auto and (folder/"manifest.json").exists():
        saved=json.loads((folder/"manifest.json").read_text(encoding="utf8"))
        args.command="final" if "shortlist" in saved else "resume"
    if args.command in ("preflight","all"):
        print(sys.version,"Voice B verified",len(read(control))/24000,"s")
        source=selected()[0][1]
        m=load("base")
        x=read(control)
        sim=float(embed(m,x,True)@embed(m,x,True))
        check(abs(sim-1)<.001,"Embedding self-check failed")
        print("Self similarity",sim)
        print("B vs combined cosine",float(embed(m,x)@embed(m,source)))
        del m
        gc.collect()
        load("model")
        print("Preflight passed")
        if not auto: return
        args.command="pilot"
        gc.collect()
    path=folder/"manifest.json"
    if args.command!="search": check(args.n==8,"Use search for larger runs")
    check(args.n>0 and args.minutes>=0 and args.patience>=0,"Invalid limits")
    if not path.exists(): check(args.command in ("pilot","search"),"No saved run found")
    folder.mkdir(exist_ok=True)
    state=json.loads(path.read_text(encoding="utf8")) if path.exists() else dict(trials=[],errors=[],transcript=text,previous_s=0,limit=args.n)
    state["previous_s"]=state.get("elapsed_s",state["previous_s"])
    if args.command=="resume":
        args.n=state["limit"]
        args.patience=args.patience or state.get("patience",0)
    if args.command in ("pilot","search","resume"): state["patience"]=args.patience
    if args.command in ("pilot","search","resume"):
        check(state["limit"]==args.n,"Use a separate run name for another trial count")
        check("shortlist" not in state,"Already evaluated. Start a separate run.")
    if not args.whisper_model: args.whisper_model=state.get("whisper_model","")
    state["whisper_model"]=args.whisper_model
    migrate()
    started=time.monotonic()
    deadline=started+args.minutes*60 if args.minutes else float("inf")
    try:
        if args.command=="final": final()
        else:
            search()
            if auto and len(board())>=4:
                gc.collect()
                final()
        if auto and (folder/"listen.html").exists(): listen()
    except BaseException as e:
        state["errors"].append(dict(at=time.time(),error=repr(e)))
        raise
    finally:
        checkpoint()
if __name__=="__main__":
    try: main()
    except KeyboardInterrupt: print("Interrupted. Repeat your original command to continue.")
