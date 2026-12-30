#!/usr/bin/env python3
"""olcum.csv -> ortalama ± standart sapma tablosu."""
import csv, statistics, sys

satirlar = list(csv.DictReader(open(sys.argv[1])))
olculer = list(satirlar[0])[2:]
for model in dict.fromkeys(s["model"] for s in satirlar):
    grup = [s for s in satirlar if s["model"] == model]
    print(f"\n{model} (n={len(grup)})")
    for o in olculer:
        v = [float(s[o]) for s in grup]
        sapma = statistics.stdev(v) if len(v) > 1 else 0.0
        print(f"  {o:20s} {statistics.mean(v):14.2f} ± {sapma:.2f}")
