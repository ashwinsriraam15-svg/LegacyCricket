"""Compare posted events against the separate Unreal-rendered run and verify the clip container."""
import csv
from collections import Counter, defaultdict
import json
import re
import struct
from pathlib import Path
from math import ceil
from statistics import mean

saved = Path(__file__).resolve().parents[1] / "Saved"
root = saved / "FullMatch"


def read(name):
    with (root/name).open(encoding="utf-8-sig") as f:
        return list(csv.DictReader(f))


report = json.loads((saved/"FullReport/index.json").read_text(encoding="utf-8-sig"))
assert len(report["tests"]) >= 21 and all(t["state"] == "Success" for t in report["tests"])
matches = read("Summary.csv")
assert len(matches) == 100 and all(r["review"]=="0" and int(r["result"])>=2 for r in matches)
# Independent fold from the CSV. Ignore unrecorded crossing after a run-out.
innings = defaultdict(list)
for row in read("Events.csv"):
    innings[int(row["seed"]), int(row["innings"])].append(row)
assert len(innings) == 200
for summary in matches:
    sequence = 0
    for side in (1,2):
        count = Counter()
        previous, current, ends = None, None, None
        runs = balls = wickets = 0
        free = False
        for event in innings[int(summary["seed"]),side]:
            sequence += 1
            assert int(event["event"]) == sequence
            pair = event["striker"], event["partner"]
            assert pair[0] != pair[1] and (ends is None or pair == ends)
            assert free == bool(int(event["free"]))
            legal = int(event["legal"])
            bowler = event["bowler"]
            if current is None:
                assert bowler != previous
                current = bowler
            assert current == bowler and legal == (event["call"]=="0")
            count[bowler] += legal
            assert count[bowler] <= 24
            extra = sum(int(event[k]) for k in ("wd","nb","b","lb"))
            assert extra == int(event["extra"])
            award = int(event["bat"])+extra
            runs += award
            balls += legal
            wicket = int(event["wicket"])
            if free or event["call"]=="2":
                assert wicket in (0,5,6)
            if wicket:
                wickets += 1
                assert event["out"] == pair[int(wicket==6)]
            if event["overthrow"]=="1":
                assert award == 4+int(event["completed"])+int(event["crossed"])+1-legal
            assert (runs,balls,wickets) == tuple(int(event[k]) for k in ("total","balls","wickets"))
            free = event["call"]=="2" or (free and not legal)
            change = legal and balls%6==0
            if change:
                previous,current = current,None
            ends = None if wicket else pair[::-1] if ((award+legal-1)%2 != change) else pair
        assert (runs,wickets,balls) == tuple(int(summary[k+str(side)]) for k in ("score","w","balls"))
        if side==1 or runs<=int(summary["score1"]):
            assert balls == 120 or wickets == 10
    assert sequence == int(summary["events"])
    margin = int(summary["score2"])-int(summary["score1"])
    assert int(summary["result"]) == (3 if margin>0 else 2 if margin<0 else 4)
print("Reconciled 200 innings and 100 results")
actual, expected = read("Rendered.csv"), read("Match01.csv")
assert len(actual) == len(expected) == int(matches[0]["events"])
for event, source in zip(actual,expected):
    source["runs"] = str(int(source["bat"])+int(source["extra"])-int(source["call"]!="0"))
    assert all(event[k]==source[k] for k in event), (event,source)
print(len(actual), "rendered events reconciled")
clip = (root/"FullMatch.mp4").read_bytes()
scale, duration = struct.unpack_from(">II",clip,clip.index(b"mvhd")+16)
frames = struct.unpack_from(">I",clip,clip.index(b"stsz")+12)[0]
size = struct.unpack_from(">HH",clip,clip.index(b"avc1",clip.index(b"stsd"))+28)
log = (saved/"Logs/FullFilm.log").read_text(errors="replace")
assert frames == int(re.findall(r"LIVE_FILM frames=(\d+)",log)[-1])
assert abs(duration/scale-frames/24)<.01
print("Film", frames, size, duration/scale)
ms = sorted(float(row["ms"]) for row in read("Times.csv"))
print("Frames",len(ms),"seconds",sum(ms)/1000,"FPS",1000/mean(ms),"low",1000/mean(ms[-ceil(len(ms)*.01):]))
print("mean median p95 p99 max",mean(ms),*(ms[ceil(len(ms)*p)-1] for p in (.5,.95,.99,1)))
print("hitches",[(t,sum(x>t for x in ms)) for t in (1000/60,33.33,50,100)])
