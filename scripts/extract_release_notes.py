#!/usr/bin/env python3
"""Extract release notes for a specific tag from CHANGELOG.md for GitHub Releases."""

from __future__ import annotations

import argparse
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
DEFAULT_CHANGELOG_PATH = ROOT / "CHANGELOG.md"

SECTION_HEADER_RE = re.compile(r"^##\s+\[([^\]]+)\](?:\s*-\s*.*)?$", re.MULTILINE)


def normalize_tag(raw_tag: str) -> str:
    """Normalize a tag string to always include a leading 'v'."""
    cleaned = str(raw_tag or "").strip()
    if not cleaned:
        return ""
    return cleaned if cleaned.startswith("v") else f"v{cleaned}"


def extract_section(changelog_text: str, target_tag: str) -> tuple[str | None, str | None]:
    """Return (section_body, previous_tag) for target_tag, or (None, None) if not found."""
    normalized_target = normalize_tag(target_tag)
    matches = list(SECTION_HEADER_RE.finditer(changelog_text))
    for index, match in enumerate(matches):
        heading_tag = normalize_tag(match.group(1))
        if heading_tag != normalized_target:
            continue
        body_start = match.end()
        body_end = matches[index + 1].start() if index + 1 < len(matches) else len(changelog_text)
        body = changelog_text[body_start:body_end].strip()
        previous_tag = (
            normalize_tag(matches[index + 1].group(1)) if index + 1 < len(matches) else None
        )
        return body, previous_tag
    return None, None


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Extract release notes for a given version tag from CHANGELOG.md."
    )
    parser.add_argument("tag", help="Target version or tag (e.g. v1.0.0-beta01 or 1.0.0).")
    parser.add_argument(
        "--changelog",
        default=str(DEFAULT_CHANGELOG_PATH),
        help="Path to CHANGELOG.md (defaults to repository root).",
    )
    parser.add_argument(
        "--repo",
        default="",
        help="Optional GitHub repository slug (owner/name) to append a Full changelog compare link.",
    )
    parser.add_argument(
        "--output",
        default="",
        help="Optional output file path. Prints to stdout when omitted.",
    )
    args = parser.parse_args()

    changelog_path = pathlib.Path(args.changelog)
    if not changelog_path.exists():
        print(f"ERROR: Changelog not found at {changelog_path}", file=sys.stderr)
        return 1

    normalized_tag = normalize_tag(args.tag)
    body, previous_tag = extract_section(changelog_path.read_text(encoding="utf-8"), normalized_tag)
    if not body:
        print(
            f"ERROR: No non-empty section found for [{normalized_tag}] in {changelog_path.name}.",
            file=sys.stderr,
        )
        return 1

    output_text = body
    repo_slug = args.repo.strip()
    if repo_slug and previous_tag:
        output_text = (
            f"{output_text}\n\n"
            f"**Full changelog:** https://github.com/{repo_slug}/compare/{previous_tag}...{normalized_tag}"
        )

    if args.output:
        pathlib.Path(args.output).write_text(output_text + "\n", encoding="utf-8")
    else:
        print(output_text)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
