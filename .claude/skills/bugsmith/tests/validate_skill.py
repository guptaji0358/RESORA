#!/usr/bin/env python3
"""Automated structural, link, schema, and safety validator for bugsmith."""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

REQUIRED_DIRS = [
    "core",
    "agents",
    "detection",
    "repair",
    "verification",
    "integration",
    "integration/agent-adapters",
    "protocols",
    "workflows",
    "templates",
    "safety",
    "tests",
]

REQUIRED_SECTIONS = [
    "## Purpose",
    "## Responsibilities",
    "## Inputs",
    "## Outputs",
    "## Dependencies",
    "## Execution Conditions",
    "## Required Procedures",
    "## Failure Handling",
    "## Completion Criteria",
]

SKIP_SECTION_CHECK = {"SKILL.md", "VALIDATION_REPORT.md"}

REQUIRED_FINDING_FIELDS = [
    "finding_id", "title", "category", "severity", "confidence_category",
    "confidence_score", "verification_status", "file_path", "line_range",
    "affected_component", "root_cause", "technical_explanation", "evidence",
    "reproduction_steps", "expected_behavior", "actual_behavior", "impact",
    "dependencies", "recommended_repair", "related_findings",
    "detection_method", "timestamp", "lifecycle_status",
]

CANONICAL_STAGES = [
    "discovery", "detection", "classification", "reporting",
    "repair_planning", "repair_execution", "verification", "finalization",
]

REQUIRED_STATUSES = ["REPAIR_COMPLETE", "PROJECT_HEALTHY", "INCOMPLETE"]

LINK_RE = re.compile(r"\[[^\]]+\]\(([^)#]+)(?:#[^)]*)?\)")


def run_validation() -> tuple[list[str], list[str], dict[str, int]]:
    errors: list[str] = []
    warnings: list[str] = []

    # 1. Directories
    for d in REQUIRED_DIRS:
        if not (ROOT / d).is_dir():
            errors.append(f"Missing required directory: {d}")

    if not (ROOT / "SKILL.md").is_file():
        errors.append("Missing required entry file: SKILL.md")

    md_files = sorted(ROOT.rglob("*.md"))
    stats = {
        "total_md_files": len(md_files),
        "operational_modules_checked": 0,
        "links_checked": 0,
        "links_broken": 0,
    }

    # 2. Non-empty, sections, and relative links
    for f in md_files:
        rel = f.relative_to(ROOT).as_posix()
        text = f.read_text(encoding="utf-8")
        if len(text.strip()) < 200:
            errors.append(f"File too short / potentially empty: {rel} ({len(text.strip())} chars)")

        if rel not in SKIP_SECTION_CHECK and not rel.startswith("templates/"):
            stats["operational_modules_checked"] += 1
            for sec in REQUIRED_SECTIONS:
                if sec not in text:
                    errors.append(f"Missing section '{sec}' in {rel}")

        for match in LINK_RE.finditer(text):
            target = match.group(1).strip()
            if target.startswith(("http://", "https://", "mailto:")):
                continue
            stats["links_checked"] += 1
            resolved = (f.parent / target).resolve()
            if not resolved.exists():
                stats["links_broken"] += 1
                errors.append(f"Broken relative link in {rel}: {target}")

    # 3. Finding schema fields
    fs_path = ROOT / "protocols/finding-schema.md"
    if fs_path.is_file():
        fs_text = fs_path.read_text(encoding="utf-8")
        for field in REQUIRED_FINDING_FIELDS:
            if f"`{field}`" not in fs_text:
                errors.append(f"Missing finding schema field `{field}` in protocols/finding-schema.md")

    # 4. Canonical stages agreement
    for stage_file in ["core/workflow-controller.md", "protocols/progress-schema.md"]:
        p = ROOT / stage_file
        if p.is_file():
            txt = p.read_text(encoding="utf-8")
            for st in CANONICAL_STAGES:
                if f"`{st}`" not in txt:
                    errors.append(f"Missing canonical stage `{st}` in {stage_file}")

    # 5. Strict statuses agreement
    for st_file in ["SKILL.md", "verification/completion-criteria.md", "templates/final-report.md"]:
        p = ROOT / st_file
        if p.is_file():
            txt = p.read_text(encoding="utf-8")
            for s in REQUIRED_STATUSES:
                if s not in txt:
                    errors.append(f"Missing completion status '{s}' in {st_file}")

    # 6. Privacy boundary check for /progcheck
    pc_path = ROOT / "integration/progcheck-handoff.md"
    if pc_path.is_file():
        pc_text = pc_path.read_text(encoding="utf-8").lower()
        if "black-box" not in pc_text or "never" not in pc_text:
            errors.append("integration/progcheck-handoff.md missing explicit black-box privacy guard")

    # 7. Destructive command safety audit
    for f in md_files:
        rel = f.relative_to(ROOT).as_posix()
        for idx, line in enumerate(f.read_text(encoding="utf-8").splitlines(), start=1):
            if "git reset --hard" in line or "git clean -fd" in line:
                low = line.lower()
                if not any(w in low for w in ("never", "prohibit", "prohibited", "only inside", "safety", "do **not**", "forbidden")):
                    errors.append(f"Unqualified destructive command mention in {rel}:{idx}: {line.strip()}")

    return errors, warnings, stats


def main() -> int:
    errors, warnings, stats = run_validation()
    print(f"Root: {ROOT}")
    print(f"Markdown files scanned: {stats['total_md_files']}")
    print(f"Operational modules checked (9-section rule): {stats['operational_modules_checked']}")
    print(f"Relative links checked: {stats['links_checked']} (broken: {stats['links_broken']})")
    print(f"Errors: {len(errors)} | Warnings: {len(warnings)}")
    for w in warnings:
        print(f"WARN: {w}")
    for e in errors:
        print(f"FAIL: {e}")
    if not errors:
        print("VALIDATION RESULT: PASS")
        return 0
    print("VALIDATION RESULT: FAIL")
    return 1


if __name__ == "__main__":
    sys.exit(main())
