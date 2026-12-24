"""Merge only validated, current-run main measurements into existing records."""
import hashlib
import json
import math
import os
from pathlib import Path
import re

from run import (
    case_caps, case_name_flags, choose_cases, parse_caps, update_best_record,
)


def merge(current, candidate, sha, url):
    if current.get("schema") != 1 or candidate.get("schema") != 1:
        raise ValueError("Unsupported schema")
    if not isinstance(candidate["records"], dict):
        raise ValueError("Invalid records")
    # The publish job checks out the trusted main revision. Derive valid names
    # from the same benchmark discovery and naming functions as the runner,
    # rather than maintaining a separate list of benchmark families.
    caps = parse_caps("all")
    valid_cases = {
        case_name_flags(source, cap)[0]
        for source in choose_cases("all")
        for cap in case_caps(source, caps)
    }
    for case, entries in candidate["records"].items():
        old_entries = current["records"].get(case, {})
        for key, entry in entries.items():
            if key in old_entries and entry == old_entries[key]:
                # Already-published records may refer to retired benchmarks.
                continue
            if case not in valid_cases:
                raise ValueError(f"Invalid case: {case}")
            fp = entry["fingerprint"]
            if set(fp) != {"cpu", "compiler", "flags", "fixture_sha256"}:
                raise ValueError("Invalid fingerprint fields")
            if not all(isinstance(fp[k], str) and 0 < len(fp[k]) <= 512 for k in ("cpu", "compiler")):
                raise ValueError("Invalid metadata")
            if not isinstance(fp["flags"], list) or not all(isinstance(x, str) and len(x) <= 512 for x in fp["flags"]):
                raise ValueError("Invalid flags")
            if not re.fullmatch(r"[0-9a-f]{64}", fp["fixture_sha256"]):
                raise ValueError("Invalid fixture hash")
            if hashlib.sha256(json.dumps(fp, sort_keys=True).encode()).hexdigest()[:16] != key:
                raise ValueError("Invalid fingerprint hash")
            old = current["records"].get(case, {}).get(key, {})
            values = []
            for metric, commit_key, url_key in (("best_ns", "commit", "run_url"), ("best_rss_kb", "rss_commit", "rss_run_url")):
                value = entry[metric]
                if type(value) not in (int, float) or not math.isfinite(value) or value <= 0:
                    raise ValueError("Invalid measurement")
                previous = old.get(metric)
                if previous is None or value < previous:
                    if entry.get(commit_key) != sha or entry.get(url_key) != url:
                        raise ValueError("Improvement is not from current main run")
                    values.append(value)
                else:
                    values.append(previous)
            update_best_record(current, case, fp, *values, commit=sha, run_url=url)
    return current


if __name__ == "__main__":
    path = Path(os.environ["CANDIDATE"])
    if path.stat().st_size > 20_000_000:
        raise ValueError("Candidate too large")
    root = Path("out/benchmark")
    current = json.loads((root / "best.json").read_text())
    candidate = json.loads(path.read_text())
    url = f"https://github.com/{os.environ['GITHUB_REPOSITORY']}/actions/runs/{os.environ['GITHUB_RUN_ID']}"
    result = merge(current, candidate, os.environ["GITHUB_SHA"], url)
    (root / "best-updated.json").write_text(json.dumps(result, indent=2, ensure_ascii=False, sort_keys=True) + "\n")
