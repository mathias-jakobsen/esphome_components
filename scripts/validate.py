#!/usr/bin/env python3
"""Validate ESPHome external component syntax, hygiene, configuration, and optional firmware builds."""

from __future__ import annotations

import argparse
import pathlib
import py_compile
import re
import shutil
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
COMPONENTS_DIR = ROOT / "components"
TESTS_DIR = ROOT / "tests"
VERSION_PATH = ROOT / "VERSION"

SEMVER_RE = re.compile(r"^\d+\.\d+\.\d+(?:-(?:beta|rc)\d{2})?$")
EMOJI_RE = re.compile(r"[\U0001F300-\U0001FAFF\U00002600-\U000027BF]")
EXCLUDED_DIRS = {".git", ".venv", ".esphome", ".pio", "__pycache__", "build"}
TEXT_SUFFIXES = {".py", ".h", ".hpp", ".c", ".cpp", ".yaml", ".yml", ".json", ".md"}
GITHUB_OWNER_REPO = "mathias-jakobsen/esphome_components"
REQUIRED_README_SECTIONS = [
    "Features",
    "Installation",
    "Quick start",
    "Configuration",
    "Troubleshooting",
    "Development and validation",
    "License",
]
HEADING_PROPER_NOUNS = {
    "Home", "Assistant", "HACS", "GitHub", "ESPHome", "YAML", "UI", "CI", "MIT",
    "RS485", "RTU", "UART", "ESP8266", "ESP32", "Modbus", "Wavin", "AHC9000",
    "Jablotron", "AC-116", "CRC16", "RSSI", "OTA", "DHW",
}


def validate_heading_sentence_case(heading: str) -> None:
    """Verify a Markdown heading uses Sentence case."""
    cleaned = re.sub(r"`[^`]+`", "", heading)
    cleaned = re.sub(r"\[([^\]]+)\]\([^)]+\)", r"\1", cleaned).strip()
    if not cleaned:
        return
    for segment in re.split(r"\s+-\s+|:\s+|\s+/\s+", cleaned):
        words = re.findall(r"[A-Za-z][A-Za-z0-9-]*", segment)
        if not words:
            continue
        for word in words[1:]:
            if word[0].isupper() and not word.isupper() and word not in HEADING_PROPER_NOUNS:
                raise SystemExit(
                    f"ERROR: README.md heading '{heading}' appears to use Title Case "
                    f"(unexpected capitalized word '{word}'); use Sentence case."
                )


def validate_documentation() -> None:
    """Enforce the workspace GitHub documentation standard on README.md and LICENSE."""
    readme_path = ROOT / "README.md"
    license_path = ROOT / "LICENSE"
    if not readme_path.is_file():
        raise SystemExit("ERROR: Missing README.md in repository root.")
    if not license_path.is_file() or "MIT License" not in license_path.read_text(encoding="utf-8"):
        raise SystemExit("ERROR: Missing or non-MIT LICENSE file in repository root.")

    readme = readme_path.read_text(encoding="utf-8")
    required_snippets = [
        (f"img.shields.io/github/v/release/{GITHUB_OWNER_REPO}", "latest release badge"),
        (f"github.com/{GITHUB_OWNER_REPO}/actions/workflows/validate.yaml/badge.svg", "CI validation badge"),
        (f"img.shields.io/github/license/{GITHUB_OWNER_REPO}", "license badge"),
    ]
    for snippet, label in required_snippets:
        if snippet not in readme:
            raise SystemExit(f"ERROR: README.md is missing required {label} ({snippet}).")

    in_code_block = False
    h2_headings: list[str] = []
    for line in readme.splitlines():
        if line.strip().startswith("```"):
            in_code_block = not in_code_block
            continue
        if in_code_block:
            continue
        if line.startswith("## "):
            title = line[3:].strip()
            h2_headings.append(title)
            validate_heading_sentence_case(title)
        elif line.startswith("### "):
            validate_heading_sentence_case(line[4:].strip())

    last_idx = -1
    for required in REQUIRED_README_SECTIONS:
        if required not in h2_headings:
            raise SystemExit(f"ERROR: README.md is missing required section '## {required}'.")
        idx = h2_headings.index(required)
        if idx < last_idx:
            raise SystemExit(
                f"ERROR: README.md section '## {required}' is out of canonical order."
            )
        last_idx = idx


def resolve_esphome_executable() -> str | None:
    """Locate the esphome binary inside the repository .venv or on PATH."""
    venv_esphome = ROOT / ".venv" / "bin" / "esphome"
    if venv_esphome.is_file():
        return str(venv_esphome)
    return shutil.which("esphome")


def validate_version() -> str:
    """Validate the repository VERSION file against SemVer."""
    if not VERSION_PATH.is_file():
        raise SystemExit("ERROR: Missing VERSION file in repository root.")
    version = VERSION_PATH.read_text(encoding="utf-8").strip()
    if not SEMVER_RE.match(version):
        raise SystemExit(f"ERROR: Invalid SemVer version in VERSION: '{version}'.")
    return version


def validate_python_syntax() -> list[pathlib.Path]:
    """Compile-check all Python files under components/ and scripts/."""
    py_files: list[pathlib.Path] = []
    for base_dir in (COMPONENTS_DIR, ROOT / "scripts"):
        if not base_dir.is_dir():
            continue
        for py_file in sorted(base_dir.rglob("*.py")):
            if any(part in EXCLUDED_DIRS for part in py_file.parts):
                continue
            py_compile.compile(str(py_file), doraise=True)
            py_files.append(py_file)
    if not py_files:
        raise SystemExit("ERROR: No Python files found under components/ or scripts/.")
    return py_files


def validate_no_emojis() -> int:
    """Verify zero emojis exist across all repository text files."""
    checked_count = 0
    for text_file in sorted(ROOT.rglob("*")):
        if any(part in EXCLUDED_DIRS for part in text_file.parts) or not text_file.is_file():
            continue
        if text_file.suffix not in TEXT_SUFFIXES:
            continue
        content = text_file.read_text(encoding="utf-8")
        if EMOJI_RE.search(content):
            raise SystemExit(f"ERROR: Emoji detected in {text_file.relative_to(ROOT)}.")
        checked_count += 1
    return checked_count


def run_esphome_checks(esphome_bin: str, should_compile: bool) -> list[pathlib.Path]:
    """Run esphome config (and optionally esphome compile) on all YAML fixtures in tests/."""
    if not TESTS_DIR.is_dir():
        raise SystemExit("ERROR: Missing tests/ directory.")
    fixtures = sorted(TESTS_DIR.glob("*.yaml"))
    if not fixtures:
        raise SystemExit("ERROR: No test YAML fixtures found in tests/.")

    subcommand = "compile" if should_compile else "config"
    for fixture in fixtures:
        relative_fixture = fixture.relative_to(ROOT)
        print(f"Running 'esphome {subcommand} {relative_fixture}'...")
        result = subprocess.run(
            [esphome_bin, subcommand, str(fixture)],
            cwd=str(ROOT),
        )
        if result.returncode != 0:
            raise SystemExit(f"ERROR: esphome {subcommand} failed for {relative_fixture}.")
    return fixtures


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Validate ESPHome component syntax, repo hygiene, config schemas, and firmware builds."
    )
    parser.add_argument(
        "--compile",
        action="store_true",
        help="Run full 'esphome compile' in addition to syntax and schema checks.",
    )
    parser.add_argument(
        "--skip-esphome",
        action="store_true",
        help="Skip running esphome config/compile checks.",
    )
    args = parser.parse_args()

    version = validate_version()
    py_files = validate_python_syntax()
    validate_documentation()
    checked_files = validate_no_emojis()

    fixture_summary = "skipped"
    if not args.skip_esphome:
        esphome_bin = resolve_esphome_executable()
        if not esphome_bin:
            raise SystemExit(
                "ERROR: 'esphome' executable not found in .venv/bin/ or PATH. "
                "Install it with: uv venv .venv && uv pip install --python .venv/bin/python esphome"
            )
        fixtures = run_esphome_checks(esphome_bin, should_compile=args.compile)
        mode = "compiled" if args.compile else "config-checked"
        fixture_summary = f"{len(fixtures)} fixture(s) {mode}"

    print(
        f"Validation passed for esphome_components v{version} "
        f"({len(py_files)} Python files, {checked_files} text files checked, {fixture_summary})."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
