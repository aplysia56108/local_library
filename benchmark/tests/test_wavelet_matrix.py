"""Wavelet Matrix uses the same runner/records without a node capacity."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import run as benchmark
from merge_comment_records import merge


class WaveletMatrixBenchmarkTest(unittest.TestCase):
    def test_discovery_and_names(self):
        cases = benchmark.choose_cases("wavelet-matrix")
        expected = {
            f"wavelet-matrix/{prefix}{op}_{width}"
            for prefix in ("", "compressed/")
            for op in ("build", "access", "kth", "freq")
            for width in ("narrow", "wide")
        }
        dynamic = {
            f"wavelet-matrix/dynamic/{op}_{width}/{impl}"
            for op in ("build", "query", "insert", "erase", "set", "mixed")
            for width in ("narrow", "wide")
            for impl in ("normal", "compressed")
        }
        dynamic.update(
            f"wavelet-matrix/dynamic/{case}/normal32"
            for case in ("query_narrow", "query_wide", "insert_narrow",
                         "insert_wide", "mixed_narrow", "set_wide")
        )
        self.assertEqual(
            {benchmark.case_name_flags(source, None)[0] for source in cases},
            expected | dynamic,
        )
        self.assertEqual(
            {benchmark.case_name_flags(source, None)[0]
             for source in benchmark.choose_cases("wavelet-matrix/dynamic")},
            dynamic,
        )
        self.assertEqual(
            {benchmark.case_name_flags(source, None)[0]
             for source in benchmark.choose_cases("wavelet-matrix/compressed")},
            {case for case in expected if "/compressed/" in case},
        )
        for source in cases:
            self.assertEqual(benchmark.case_caps(source, [8, 16, 32, 64]), [None])
            _, flags = benchmark.case_name_flags(source, None)
            self.assertEqual(flags, benchmark.FLAGS)
            self.assertTrue((source.parent / "generator.cpp").is_file())

    def test_comment_record_merge(self):
        current = {"schema": 1, "records": {}}
        candidate = {"schema": 1, "records": {}}
        case = "wavelet-matrix/compressed/kth_wide"
        fingerprint = {
            "cpu": "test", "compiler": "g++", "flags": benchmark.FLAGS,
            "fixture_sha256": "0" * 64,
        }
        sha, url = "a" * 40, "https://github.com/owner/repo/actions/runs/1"
        benchmark.update_best_record(
            candidate, case, fingerprint, 1000, 2000, commit=sha, run_url=url,
        )
        self.assertEqual(merge(current, candidate, sha, url), candidate)
