"""Summarize the local automation and optional live timing exports."""
import csv
import json
from collections import Counter
from math import ceil
from pathlib import Path
from statistics import mean

saved = Path(__file__).resolve().parents[1] / "Saved"
live = saved / "LiveBall"


def read(path):
    with path.open(encoding="utf-8-sig") as source:
        return list(csv.DictReader(source))


tests = json.loads((saved / "LiveBallReport/index.json").read_text(encoding="utf-8-sig"))["tests"]
print("Automation", Counter(t["state"] for t in tests))
rows = read(live / "Batch.csv")
posted = [r for r in rows if r["review"] == "0"]
print("Prepared", len(rows), "posted", len(posted))
for key in ("review", "edge", "shot", "attempts", "drops", "missed", "throws", "overthrows",
            "keeper", "pickups", "direct", "stumpAttempt"):
    print(key, sorted(Counter(r[key] for r in rows).items()))
for key in ("call", "credit", "wicket"):
    print(key, Counter(r[key] for r in posted))
print("Boundaries and running", Counter((r["boundary"], r["runs"]) for r in posted))
print("Reviews", [(r["seed"], r["ball"]) for r in rows if r['review'] != '0'])
for key in ("shot", "batter", "medium", "preset"):
    for label in sorted(set(r[key] for r in rows)):
        selected = [int(r["hit"]) for r in rows if r[key] == label and r["shot"] != "3"]
        if selected:
            print(key, label, sum(selected), len(selected), round(100 * mean(selected), 1))
batch = read(saved / "Scorebook/Batch.csv")
print("Statistical", len(set(r["seed"] for r in batch)), len(batch), sum(int(r["attempts"]) for r in batch))
if (live / "Times.csv").exists():
    ms = sorted(float(r["ms"]) for r in read(live / "Times.csv"))
    print("Frames", len(ms), "seconds", sum(ms) / 1000,
          "FPS", 1000 / mean(ms), "low", 1000 / mean(ms[-ceil(len(ms)*.01):]))
    print("ms mean/median/p95/p99/max", mean(ms), *(ms[ceil(len(ms)*p)-1] for p in (.5, .95, .99, 1)))
    print("Frames over budget", [(t, sum(m > t for m in ms)) for t in (1000/60, 33.33, 50, 100)])
if len(tests) < 17 or any(t["state"] != "Success" for t in tests):
    raise SystemExit("Inspect automation report")
