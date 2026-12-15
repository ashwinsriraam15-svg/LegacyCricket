"""Local comparison with Cricsheet IPL JSON (ODC-By). No reference input goes to gameplay."""
import csv
import json
from collections import Counter, defaultdict
from pathlib import Path
from statistics import mean, pstdev
from zipfile import ZipFile

base = Path(__file__).resolve().parents[1] / "Saved/FullMatch"


def reference():
    with ZipFile(base / "ipl_json.zip") as z:
        for name in sorted(z.namelist()):
            if not name.endswith(".json"):
                continue
            data = json.loads(z.read(name))
            info, innings = data["info"], data["innings"]
            year = int(info["dates"][0][:4])
            if year < 2023 or len(innings) != 2 or info["overs"] != 20:
                continue
            if "method" in info["outcome"] or "winner" not in info["outcome"]:
                continue
            if innings[1].get("target", {}).get("overs") != 20:
                continue
            if any(i.get("penalty_runs") or i.get("super_over") for i in innings):
                continue
            for side, inn in enumerate(innings):
                for over in inn["overs"]:
                    for d in over["deliveries"]:
                        e, r = d.get("extras", {}), d["runs"]
                        yield dict(seed=name, split="IPL train" if year<=2024 else "IPL holdout",
                                   innings=side+1, phase=0 if over["over"]<6 else 1 if over["over"]<15 else 2,
                                   legal=int("wides" not in e and "noballs" not in e),
                                   bat=r["batter"], extra=r["extras"], boundary=int(r["batter"] in (4, 6)
                                   and not r.get("non_boundary")), wicket=int(any(w["kind"]!="retired hurt"
                                   for w in d.get("wickets", []))))


def describe(rows):
    totals, wickets, extras = Counter(), Counter(), Counter()
    balls, runs, shots = Counter(), Counter(), Counter()
    boundaries = dots = 0
    for r in rows:
        k = r["seed"], int(r["innings"])
        p = int(r["phase"])
        bat, extra = int(r["bat"]), int(r["extra"])
        totals[k] += bat + extra
        extras[k] += extra
        wickets[k] += bool(int(r["wicket"]))
        balls[p] += int(r["legal"])
        runs[p] += bat + extra
        boundaries += int(r["boundary"])
        dots += bat + extra == 0
        shots[bat] += 1
    first = [s for (_, i), s in totals.items() if i == 1]
    outcomes = Counter("chase" if totals[m,2]>v else "defence" if totals[m,2]<v else "tie"
                       for (m,i),v in totals.items() if i==1)
    return dict(matches=len(first), attempts=len(rows), average=mean(totals.values()), sd=pstdev(totals.values()),
                first=mean(first), first_sd=pstdev(first), wickets=mean(wickets.values()), extras=mean(extras.values()),
                dots=100*dots/len(rows), boundaries=100*boundaries/len(rows),
                phase_rpo=[round(6*runs[p]/balls[p],2) if balls[p] else None for p in range(3)],
                off_bat=shots, outcomes=outcomes)


groups = defaultdict(list)
for row in reference():
    groups[row["split"]].append(row)
if (base/"Events.csv").exists():
    with (base/"Events.csv").open(encoding="utf-8-sig") as f:
        for row in csv.DictReader(f):
            groups["Physical development" if int(row["seed"])<=50 else "Physical holdout"].append(row)
    with (base/"Contacts.csv").open("w", newline="") as f:
        out = csv.writer(f)
        out.writerow(["group","value","balls","attempts","contacts","rate","shots"])
        for key in ("ability","batter","type","phase"):
            by = defaultdict(list)
            for label, group in groups.items():
                if label.startswith("Physical"):
                    for r in group:
                        by[r[key]].append(r)
            for value, balls in sorted(by.items()):
                shots = Counter(r["shot"] for r in balls)
                attempts = len(balls)-shots["3"]
                hits = sum(int(r["hit"]) for r in balls)
                out.writerow([key,value,len(balls),attempts,hits,round(100*hits/attempts,2) if attempts else "",dict(shots)])
report = {"source":"Cricsheet https://cricsheet.org/matches/ IPL 2023-26 ODC-By https://opendatacommons.org/licenses/by/1-0/",
          **{label:describe(rows) for label,rows in groups.items()}}
(base/"Comparison.json").write_text(json.dumps(report,indent=2),encoding="utf-8")
for name, stats in report.items():
    print(name, stats)
