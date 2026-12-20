#!/usr/bin/env python3
"""Validate Trinity preset JSON and detect near duplicates.

Near-duplicate metric:
- Each parameter is normalized to its declared legal range.
- Distance is RMS Euclidean distance over the union of non-default parameter keys.
- Presets are flagged when RMS distance < 0.075 (7.5% of full legal-range scale).
- This is a conservative structural heuristic, not an audio render comparison.
- Values that differ only in labels/descriptions do not count as distinct.
"""
import json, csv, math, argparse
from pathlib import Path

DEFAULTS = {'osc1Wave': 1, 'osc1Level': 0.8, 'osc2Wave': 1, 'osc2Level': 0.5, 'osc2Semi': 0, 'osc2Detune': 8, 'transpose': 0, 'tune': 0, 'vibDepth': 0, 'vibRate': 5, 'fType': 0, 'cutoff': 9000, 'reso': 0.8, 'fEnvAmt': 0.3, 'fAtk': 0.005, 'fDec': 0.4, 'fSus': 0.4, 'fRel': 0.3, 'aAtk': 0.005, 'aDec': 0.3, 'aSus': 0.8, 'aRel': 0.25, 'velocity': 0.7, 'level': 0.7, 'pan': 0, 'chorusMix': 0, 'chorusRate': 0.8, 'delayMix': 0, 'delayTime': 0.35, 'delayFb': 0.35, 'reverbMix': 0.15, 'reverbSize': 0.6, 'eqLow': 0, 'eqHigh': 0}
RANGES = {'osc1Wave': (0, 5), 'osc2Wave': (0, 5), 'osc1Level': (0, 1), 'osc2Level': (0, 1), 'osc2Semi': (-24, 24), 'osc2Detune': (-100, 100), 'transpose': (-24, 24), 'tune': (-100, 100), 'vibDepth': (0, 1), 'vibRate': (0.1, 12), 'fType': (0, 2), 'cutoff': (20, 20000), 'reso': (0.2, 12), 'fEnvAmt': (-1, 1), 'fAtk': (0.001, 5), 'fDec': (0.001, 5), 'fSus': (0, 1), 'fRel': (0.001, 5), 'aAtk': (0.001, 5), 'aDec': (0.001, 5), 'aSus': (0, 1), 'aRel': (0.001, 5), 'velocity': (0, 1), 'level': (0, 1), 'pan': (-1, 1), 'chorusMix': (0, 1), 'chorusRate': (0.1, 5), 'delayMix': (0, 1), 'delayTime': (0.02, 1), 'delayFb': (0, 0.9), 'reverbMix': (0, 1), 'reverbSize': (0, 1), 'eqLow': (-12, 12), 'eqHigh': (-12, 12)}

def normalized_distance(a, b):
    keys = set(a) | set(b)
    if not keys: return 0.0
    diffs = []
    for k in keys:
        lo, hi = RANGES[k]
        av = a.get(k, DEFAULTS[k])
        bv = b.get(k, DEFAULTS[k])
        diffs.append((float(av)-float(bv))/(hi-lo))
    return math.sqrt(sum(x*x for x in diffs)/len(diffs))

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", default=str(Path(__file__).parent))
    parser.add_argument("--threshold", type=float, default=0.075)
    args = parser.parse_args()
    root = Path(args.root)
    all_items, errors, counts = [], [], {}
    for path in sorted((root/"presets").glob("*.json")):
        try: data = json.loads(path.read_text(encoding="utf-8"))
        except Exception as exc:
            errors.append(f"{path.name}: invalid JSON: {exc}"); continue
        if not isinstance(data, list):
            errors.append(f"{path.name}: expected a JSON array"); continue
        counts[path.name] = len(data)
        for n, item in enumerate(data, 1):
            label = f"{path.name}[{n}] {item.get('id','?')}"
            for required in ("id","category","name","description","tags","behavior","params"):
                if required not in item: errors.append(f"{label}: missing {required}")
            if item.get("behavior") not in ("playable","pad","drone","one-shot","evolving"):
                errors.append(f"{label}: invalid behavior {item.get('behavior')!r}")
            if not isinstance(item.get("params"), dict):
                errors.append(f"{label}: params must be an object"); continue
            for key, value in item["params"].items():
                if key not in DEFAULTS:
                    errors.append(f"{label}: unknown parameter {key}"); continue
                lo, hi = RANGES[key]
                if not isinstance(value, (int,float)) or isinstance(value,bool) or not (lo <= value <= hi):
                    errors.append(f"{label}: {key}={value!r} outside {lo}..{hi}")
                if value == DEFAULTS[key]:
                    errors.append(f"{label}: default-valued parameter {key} should be omitted")
            all_items.append((label,item))
    near = []
    for i in range(len(all_items)):
        la, a = all_items[i]
        for j in range(i+1,len(all_items)):
            lb, b = all_items[j]
            d = normalized_distance(a["params"], b["params"])
            if d < args.threshold:
                near.append((d,la,lb))
    print("TRINITY VALIDATION REPORT")
    print("=========================")
    print(f"Preset files: {len(counts)}")
    print(f"Total presets: {sum(counts.values())}")
    for name,count in counts.items(): print(f"  {name}: {count}")
    print(f"Parameter/structure errors: {len(errors)}")
    for e in errors[:100]: print("ERROR:",e)
    print(f"Near-duplicate pairs (threshold {args.threshold:.3f}): {len(near)}")
    for d,a,b in near[:100]: print(f"NEAR {d:.4f}: {a} <> {b}")
    print("Note: parameter distance is a structural screening heuristic; listen-test in the target VST3 engine before release.")
    if errors or near: raise SystemExit(1)
    print("STATUS: PASS")
if __name__ == "__main__": main()
