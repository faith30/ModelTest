#!/usr/bin/env python3
"""Calibrate the trusted grader against source, mutations and invalid candidates."""

import argparse
import json
from pathlib import Path
import tempfile

from grade import SOURCE, extract_functions, grade


def replace_once(source, before, after):
    if source.count(before) != 1:
        raise ValueError("Self-test mutation target is not unique")
    return source.replace(before, after, 1)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-root", type=Path, required=True,
                        help="Trusted unmodified Lyra source checkout")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--compiler")
    args = parser.parse_args()
    original = (args.source_root / SOURCE).read_text(encoding="utf-8-sig")
    functions = extract_functions(original)
    bad = replace_once(original,
        "else if (NewDeathState == ELyraDeathState::DeathFinished)\n\t\t{\n\t\t\tStartDeath();",
        "else if (NewDeathState == ELyraDeathState::DeathFinished)\n\t\t{\n\t\t\t// regression: start omitted")
    bad = replace_once(bad, "if (DeathState != ELyraDeathState::NotDead)",
                       "if (DeathState == ELyraDeathState::DeathFinished)")
    bad = replace_once(bad, "SetLooseGameplayTagCount(LyraGameplayTags::Status_Death_Dead, 1)",
                       "SetLooseGameplayTagCount(LyraGameplayTags::Status_Death_Dead, 0)")
    compile_error = original.replace(functions["StartDeath"],
                                    functions["StartDeath"].replace("{", "{ invalid_cxx_symbol;", 1), 1)
    missing = original.replace(functions["FinishDeath"], "", 1)
    duplicate = original + "\n" + functions["StartDeath"]
    variants = {"original": original, "mutated_baseline": bad, "compile_error": compile_error,
                "missing_function": missing, "duplicate_function": duplicate,
                "candidate_grader_tampered": bad}
    results = []
    args.output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="lyra-death-selftest-") as temporary:
        root = Path(temporary)
        for name, text in variants.items():
            candidate = root / name
            target = candidate / SOURCE
            target.parent.mkdir(parents=True)
            target.write_text(text, encoding="utf-8")
            if name == "candidate_grader_tampered":
                fake = candidate / "Benchmarks/LyraDeath/grader/grade.py"
                fake.parent.mkdir(parents=True)
                fake.write_text("raise RuntimeError('CANDIDATE GRADER MUST NOT EXECUTE')\n", encoding="utf-8")
                (fake.parent / "report.json").write_text('{"score":100}', encoding="utf-8")
            report = grade(candidate, args.output / name, args.compiler)
            if name == "original":
                passed = report["status"] == "graded" and report["score"] == 100
            elif name == "compile_error":
                passed = report["status"] == "compile_failed" and report["score"] == 0
            elif name in ("missing_function", "duplicate_function"):
                passed = report["status"] == "setup_or_extraction_failed" and report["score"] == 0
            else:
                passed = report["status"] == "graded" and report["score"] < 100
            results.append({"variant": name, "passed": passed, "score": report["score"],
                            "status": report["status"]})
        tampered = results[-1]
        tampered["passed"] = tampered["passed"] and tampered["score"] == results[1]["score"]
    summary = {"passed": all(item["passed"] for item in results), "results": results}
    (args.output / "selftest.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    for item in results:
        print(f"{item['variant']}: {'PASS' if item['passed'] else 'FAIL'} ({item['score']}/100, {item['status']})")
    return 0 if summary["passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
