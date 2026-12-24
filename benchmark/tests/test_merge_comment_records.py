"""Publish only main measurements for cases defined in the trusted checkout."""

from copy import deepcopy
from pathlib import Path
from unittest.mock import patch
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import run as benchmark
from merge_comment_records import merge


SHA = "a" * 40
URL = "https://github.com/owner/repo/actions/runs/1"
FINGERPRINT = {
    "cpu": "Test CPU",
    "compiler": "g++",
    "flags": benchmark.FLAGS,
    "fixture_sha256": "0" * 64,
}


def empty():
    return {"schema": 1, "records": {}}


def record(data, case, ns=1000, rss=2000, sha=SHA, url=URL):
    cap = case.rsplit("/", 1)[-1]
    flags = [*benchmark.FLAGS, f"-DNODE_CAP={cap[3:]}"] if (
        case.startswith("btree/") and cap.startswith("cap")
    ) else benchmark.FLAGS
    benchmark.update_best_record(
        data, case, {**FINGERPRINT, "flags": flags}, ns, rss,
        commit=sha, run_url=url,
    )


class CommentRecordMergeTest(unittest.TestCase):
    def test_all_current_benchmark_cases_can_be_published(self):
        cases = {
            benchmark.case_name_flags(source, cap)[0]
            for source in benchmark.choose_cases("all")
            for cap in benchmark.case_caps(source, benchmark.parse_caps("all"))
        }
        # Regression: the old publisher rejected these valid case families.
        self.assertIn("bit-vector/access_rank/btree", cases)
        self.assertIn("integer-set/multiset/access/patricia", cases)
        self.assertIn("btree/vector/iterate/cap8", cases)
        candidate = empty()
        for case in cases:
            record(candidate, case)
        self.assertEqual(merge(empty(), candidate, SHA, URL), candidate)

    def test_future_benchmark_family_requires_no_publisher_change(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = root / "new-family/operation/implementation/benchmark.cpp"
            source.parent.mkdir(parents=True)
            source.touch()
            candidate = empty()
            record(candidate, "new-family/operation/implementation")
            with patch.object(benchmark, "BENCHMARKS", root):
                self.assertEqual(merge(empty(), candidate, SHA, URL), candidate)

    def test_unknown_cases_and_invalid_capacity_are_rejected(self):
        for case in (
            "bit-vector/nonexistent/impl",
            "unknown-family/operation",
            "btree/vector/iterate/cap128",
            "bit-vector/access_rank/btree/cap8",
            "btree/vector/../iterate/cap8",
        ):
            with self.subTest(case=case):
                candidate = empty()
                record(candidate, case)
                with self.assertRaisesRegex(ValueError, "Invalid case"):
                    merge(empty(), candidate, SHA, URL)

    def test_retired_case_is_preserved_only_if_unchanged(self):
        current = empty()
        case = "retired-family/old-case"
        record(current, case, sha="b" * 40, url="old-run")
        candidate = deepcopy(current)
        self.assertEqual(merge(deepcopy(current), candidate, SHA, URL), current)
        record(candidate, case, ns=900)
        with self.assertRaisesRegex(ValueError, "Invalid case"):
            merge(deepcopy(current), candidate, SHA, URL)

    def test_development_measurement_cannot_publish(self):
        candidate = empty()
        record(candidate, "integer-set/multiset/access/patricia", sha="b" * 40)
        with self.assertRaisesRegex(ValueError, "current main run"):
            merge(empty(), candidate, SHA, URL)

    def test_independent_best_and_provenance_preserved(self):
        case = "bit-vector/access_rank/btree"
        current = empty()
        record(current, case, ns=1000, rss=2000, sha="b" * 40, url="old-run")
        candidate = deepcopy(current)
        record(candidate, case, ns=900, rss=2100)
        result = merge(deepcopy(current), candidate, SHA, URL)
        self.assertEqual(result, candidate)
        entry = next(iter(result["records"][case].values()))
        self.assertEqual(entry["best_ns"], 900)
        self.assertEqual(entry["commit"], SHA)
        self.assertEqual(entry["best_rss_kb"], 2000)
        self.assertEqual(entry["rss_commit"], "b" * 40)


if __name__ == "__main__":
    unittest.main()
