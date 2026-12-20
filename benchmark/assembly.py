#!/usr/bin/env python3
"""Compare compiler output using the same sources and flags as A/B benchmarks."""
import argparse
import difflib
import json
import os
from pathlib import Path
import subprocess

import run as benchmark


def capture(command, root, output):
    with output.open("w") as stream:
        subprocess.run(command, cwd=root, stdout=stream, stderr=subprocess.STDOUT,
                       check=True, timeout=180)


def symbols(path):
    result = {}
    for line in path.read_text().splitlines():
        fields = line.split(maxsplit=3)
        if len(fields) == 4 and fields[2] in ("t", "T", "w", "W"):
            result[fields[3]] = int(fields[1], 16)
    return result


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--base-root", type=Path, required=True)
    parser.add_argument("--dev-root", type=Path, required=True)
    parser.add_argument("--target", required=True)
    parser.add_argument("--cap", required=True)
    args = parser.parse_args()
    sources = benchmark.choose_cases(args.target)
    if len(sources) != 1 or sources[0].parent.relative_to(benchmark.BENCHMARKS).as_posix() != args.target:
        parser.error("Select exactly one benchmark operation")
    source = sources[0].resolve()
    output = (benchmark.BUILD / "assembly").resolve()
    output.mkdir(parents=True, exist_ok=True)
    roots = {"base": args.base_root.resolve(), "dev": args.dev_root.resolve()}
    metadata = {"compiler": subprocess.check_output(["g++", "--version"], text=True),
                "source_sha": subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=benchmark.ROOT, text=True).strip(),
                "refs": {k: subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=v, text=True).strip() for k, v in roots.items()}}
    summary = ["## Assembly comparison", "", metadata["compiler"].splitlines()[0], "",
               f"Benchmark source: {metadata['source_sha']}",
               f"Base: {metadata['refs']['base']}", f"Dev: {metadata['refs']['dev']}", ""]
    for cap in benchmark.case_caps(source, benchmark.parse_caps(args.cap)):
        case, flags = benchmark.case_name_flags(source, cap)
        directory = output / case.replace("/", "_")
        directory.mkdir(exist_ok=True)
        (directory / "flags.json").write_text(json.dumps(flags, indent=2))
        for variant, root in roots.items():
            dest = directory / variant
            dest.mkdir(exist_ok=True)
            asm = dest / "benchmark.s"
            exe = dest / "benchmark.exe"
            capture(["g++", *flags, "-S", "-masm=intel", "-fverbose-asm",
                     "-fopt-info-inline=" + str(dest / "inline.txt"),
                     "-fdump-ipa-inline-details=" + str(dest / "ipa-inline.txt"),
                     "-fdump-tree-optimized=" + str(dest / "optimized.txt"),
                     str(source), "-o", str(asm)], root, dest / "assembly-build.log")
            capture(["g++", *flags, str(source), "-o", str(exe)], root, dest / "build.log")
            capture(["nm", "-S", "--size-sort", "-C", str(exe)], root, dest / "symbols.txt")
            capture(["objdump", "-d", "-C", "-Mintel", str(exe)], root, dest / "disassembly.txt")
            exe.unlink()
        for filename in ("benchmark.s", "inline.txt", "symbols.txt", "disassembly.txt"):
            a, b = (directory / variant / filename for variant in ("base", "dev"))
            if a.exists() and b.exists():
                with (directory / (filename + ".diff")).open("w") as stream:
                    stream.writelines(difflib.unified_diff(
                        a.read_text(errors="replace").splitlines(keepends=True),
                        b.read_text(errors="replace").splitlines(keepends=True),
                        fromfile="base/" + filename, tofile="dev/" + filename))
        a, b = (symbols(directory / variant / "symbols.txt") for variant in ("base", "dev"))
        changes = sorted(set(a) | set(b), key=lambda name: abs(b.get(name, 0)-a.get(name, 0)), reverse=True)
        summary += ["", "### " + case, "", f"Text symbol bytes (sum): {sum(a.values())} → {sum(b.values())}", "",
                    "| Symbol | Base bytes | Dev bytes | Delta |", "| --- | ---: | ---: | ---: |"]
        for name in changes[:15]:
            delta = b.get(name, 0) - a.get(name, 0)
            if delta:
                label = name.replace("|", "&#124;").replace("<", "&lt;").replace(">", "&gt;")
                summary.append(f"| {label} | {a.get(name, 0)} | {b.get(name, 0)} | {delta:+d} |")
    (output / "metadata.json").write_text(json.dumps(metadata, indent=2))
    summary += ["", "Symbol sizes are diagnostic only; aliases may overlap and inlined functions have no independent symbol. Raw diffs include label and path changes."]
    report = "\n".join(summary) + "\n"
    (output / "summary.md").write_text(report)
    print(report)
    if os.getenv("GITHUB_STEP_SUMMARY"):
        with open(os.environ["GITHUB_STEP_SUMMARY"], "a") as stream:
            stream.write(report)


if __name__ == "__main__":
    main()
