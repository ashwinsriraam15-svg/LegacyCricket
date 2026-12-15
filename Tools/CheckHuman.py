"""Read-only comparison of human-mode exports with the preserved physical baseline."""
import csv
import sys
import re
import struct
from pathlib import Path
from statistics import mean, median
from math import ceil
from collections import defaultdict

saved=Path(__file__).resolve().parents[1]/"Saved"
base=saved/"Human"

def read(path):
    with path.open(encoding="utf-8-sig") as f:
        return list(csv.DictReader(f))

def stats(a):
    a=sorted(a)
    return [round(t,4) for t in (mean(a),median(a),a[ceil(.95*len(a))-1],a[ceil(.99*len(a))-1],max(a))]

for name in sys.argv[1:]:
    path=base/name
    print(name)
    if (path/"Times.csv").exists():
        ms=sorted(float(r["ms"]) for r in read(path/"Times.csv"))
        print(len(ms),sum(ms)/1000,"fps",1000/mean(ms),1000/mean(ms[-ceil(.01*len(ms)):]))
        print("mean median p95 p99 peak",stats(ms),"hitches",[sum(x>v for x in ms) for v in (1000/60,33.33,50,100)])
        if (path/"Profile.csv").exists():
            with (path/"Profile.csv").open() as f:
                cols=next(csv.reader(f))
                # Unreal appends counters mid-capture and repeats the expanded header at the end.
                rows=[]
                for row in csv.reader(f):
                    if row[0]=="EVENTS":
                        assert row[:len(cols)]==cols
                        break
                    rows.append(row)
                rows=rows[300:3600]
                for key in ("GameThreadTime","RenderThreadTime","RHIThreadTime","GPUTime","GPUMem/LocalUsedMB"):
                    print(key,stats([float(r[cols.index(key)]) for r in rows if len(r)>=len(cols)]))
        continue
    events=read(path/"Rendered.csv")
    assert events and all(int(r["event"])==i+1 for i,r in enumerate(events))
    print(len(events),events[-1])
    if len(events)==202:
        assert events==read(base/"Baseline/FullMatch/Rendered.csv")
        print("Exact baseline ledger match")
    if name=="HumanReel":
        raw=(path/"HumanPlayer.mp4").read_bytes()
        scale,duration=struct.unpack_from(">II",raw,raw.index(b"mvhd")+16)
        count=struct.unpack_from(">I",raw,raw.index(b"stsz")+12)[0]
        size=struct.unpack_from(">HH",raw,raw.index(b"avc1",raw.index(b"stsd"))+28)
        log=(saved/"Logs/HumanReel.log").read_text(errors="replace")
        assert count==int(re.findall(r"LIVE_FILM frames=(\d+)",log)[-1])
        assert abs(duration/scale-count/24)<.01 and size==(1440,810)
        assert len(events)==202
        print("H.264",size,count,duration/scale)
    groups=defaultdict(list)
    for row in read(path/"Sync.csv"):
        groups[row["checkpoint"]].append((float(row["error_cm"]),abs(float(row["offset_ms"]))))
    if name in ("T20Final","ShortFinal","HumanMatch","HumanThree"):
        count=len(events)
        assert count==(202 if name in ("T20Final","HumanMatch") else 36)
        assert len(groups["plant"])==len(groups["release"])==count
        assert len(groups["grip"])==2*count
        assert len(groups["contact"])+len(groups["miss"])==count
        for key in ("plant","release","grip","contact","miss","ground"):
            assert all(d<1 and dt<8.34 for d,dt in groups[key]), key
    for key,rows in groups.items():
        print(key,len(rows),"cm",stats([x for x,y in rows]),"ms",stats([y for x,y in rows]))

