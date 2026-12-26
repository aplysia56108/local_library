#!/usr/bin/env python3
"""Generate include_test.cpp from the actual template for clice. Run from ProCon."""

import argparse
import os
import re
from pathlib import Path

HEADER_SUFFIXES = {".h", ".hh", ".hpp", ".hxx"}
EXCLUDED_DIRS = {
    "test", "tests", "verify", "benchmark", "benchmarks",
    "out", "build", "template", "templates", "debug"
}
INCLUDE_PATTERN = re.compile(r'^[ \t]*#[ \t]*include[ \t]*"([^"]+)"', re.MULTILINE)
DEFAULT_ANCHOR = "void solve();"


def collect_headers(root: Path, excludes: set[str]) -> list[str]:
    headers = []
    for directory, dirs, files in os.walk(root):
        dirs[:] = sorted(
            d for d in dirs if not d.startswith(".") and d not in EXCLUDED_DIRS
        )
        for filename in files:
            path = Path(directory) / filename
            if filename.startswith(".") or path.suffix.lower() not in HEADER_SUFFIXES:
                continue
            name = path.relative_to(root).as_posix()
            if name in excludes:
                continue
            if '"' in name or "\n" in name or "\r" in name:
                raise ValueError(f"Unsafe include name: {name!r}")
            headers.append(name)
    return sorted(headers)


def existing_includes(template: str, root: Path) -> set[str]:
    """Keep the template's own includes and its utility/all umbrella."""
    existing = set(INCLUDE_PATTERN.findall(template))
    umbrella = root / "utility/all"
    if "utility/all" in existing and umbrella.is_file():
        existing.update(INCLUDE_PATTERN.findall(umbrella.read_text(encoding="utf-8")))
    return existing


def render(template: str, headers: list[str], root: Path, anchor: str) -> str:
    # Preserve the original template verbatim, including its newline convention.
    lines = template.splitlines(keepends=True)
    positions = [i for i, line in enumerate(lines) if line.strip() == anchor]
    if len(positions) != 1:
        raise ValueError(f"Expected exactly one anchor line {anchor!r}; found {len(positions)}")

    position = positions[0]
    # The actual template has a closing ////////////////// line immediately
    # above void solve(); put generated includes inside that section.
    if position and re.fullmatch(r"/{8,}", lines[position - 1].strip()):
        position -= 1

    existing = existing_includes(template, root)
    remaining = [name for name in headers if name not in existing]
    newline = "\r\n" if "\r\n" in template else "\n"
    block = [
        "// BEGIN GENERATED INCLUDES (generate_include_test.py)",
        *(f'#include "{name}"' for name in remaining),
        "// END GENERATED INCLUDES",
    ]
    lines.insert(position, newline.join(block) + newline)
    return "".join(lines)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--library", type=Path, default=Path("library"))
    parser.add_argument("--output", type=Path, default=Path("include_test.cpp"))
    parser.add_argument(
        "--template", type=Path,
        help="Template source (default: <library>/template/template.cpp).",
    )
    parser.add_argument(
        "--anchor", default=DEFAULT_ANCHOR,
        help="Unique template line before which the includes are inserted.",
    )
    parser.add_argument(
        "--exclude", action="append", default=[], metavar="HEADER",
        help="Skip a header by its exact library-relative path (repeatable).",
    )
    args = parser.parse_args()
    root = args.library.resolve()
    if not root.is_dir():
        parser.error(f"Library directory not found: {root}")

    template_path = (args.template or root / "template/template.cpp").resolve()
    output = args.output
    if output.resolve() == template_path:
        parser.error("Output must not overwrite the template")
    if not template_path.is_file():
        parser.error(f"Template not found: {template_path}")

    try:
        template = template_path.read_bytes().decode("utf-8")
        headers = collect_headers(root, set(args.exclude))
        if not headers:
            parser.error(f"No headers found in {root}")
        content = render(template, headers, root, args.anchor).encode("utf-8")
    except (ValueError, OSError) as exc:
        parser.error(str(exc))

    if output.exists() and output.read_bytes() == content:
        print(f"Unchanged: {output} ({len(headers)} headers)")
        return

    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes(content)
    print(f"Generated: {output} ({len(headers)} headers)")


if __name__ == "__main__":
    main()
