#!/usr/bin/env python3
"""Compile and grade three candidate Lyra C++ functions against a fixed shim.

This evaluates isolated C++ behavior, not an Unreal build or real replication.
Run this trusted copy outside the candidate checkout. It is not an OS sandbox:
candidate C++ executes native code and must be run in a disposable environment.
"""

import argparse
import hashlib
import json
from pathlib import Path
import re
import secrets
import shutil
import subprocess
import tempfile
import time


SOURCE = Path("Source/LyraGame/Character/LyraHealthComponent.cpp")
FUNCTIONS = ("OnRep_DeathState", "StartDeath", "FinishDeath")
SCOPE = ("Isolated execution of three real candidate C++ function bodies using a fixed "
         "minimal shim. Does not compile Unreal Engine or validate GAS, reflection, "
         "network replication, object lifetime, or the complete project. Native code "
         "execution is not security-sandboxed by this grader.")
COMPILE_TIMEOUT = 60
RUN_TIMEOUT = 3


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def mask_cpp(source):
    """Mask comments/literals without changing offsets; reject unterminated tokens."""
    result = list(source)
    index = 0
    while index < len(source):
        end = None
        if source.startswith("//", index):
            end = source.find("\n", index)
            end = len(source) if end < 0 else end
        elif source.startswith("/*", index):
            close = source.find("*/", index + 2)
            if close < 0:
                raise ValueError("Unterminated C++ block comment")
            end = close + 2
        elif source.startswith('R"', index):
            opening = source.find("(", index + 2, index + 19)
            if opening < 0:
                raise ValueError("Unsupported or malformed C++ raw string")
            delimiter = source[index + 2:opening]
            if any(character.isspace() or character in "\\)" for character in delimiter):
                raise ValueError("Invalid C++ raw string delimiter")
            closing = ")" + delimiter + '"'
            close = source.find(closing, opening + 1)
            if close < 0:
                raise ValueError("Unterminated C++ raw string")
            end = close + len(closing)
        elif source[index] in ('"', "'"):
            quote = source[index]
            end = index + 1
            while end < len(source):
                if source[end] == "\\":
                    end += 2
                elif source[end] == quote:
                    end += 1
                    break
                else:
                    end += 1
            else:
                raise ValueError("Unterminated C++ quoted literal")
        if end is not None:
            for position in range(index, min(end, len(source))):
                if result[position] not in "\r\n":
                    result[position] = " "
            index = end
        else:
            index += 1
    return "".join(result)


def extract_functions(source):
    masked = mask_cpp(source)
    extracted = {}
    spans = []
    for name in FUNCTIONS:
        pattern = (r"\bvoid\s+ULyraHealthComponent\s*::\s*" + re.escape(name)
                   + r"\s*\([^{};]*\)\s*\{")
        matches = list(re.finditer(pattern, masked))
        if len(matches) != 1:
            raise ValueError(f"Expected exactly one complete definition of {name}; found {len(matches)}")
        match = matches[0]
        depth = 1
        cursor = match.end()
        while cursor < len(masked) and depth:
            if masked[cursor] == "{":
                depth += 1
            elif masked[cursor] == "}":
                depth -= 1
            cursor += 1
        if depth:
            raise ValueError(f"Unterminated definition of {name}")
        if re.search(r"(?m)^\s*#", masked[match.start():cursor]):
            raise ValueError(f"Preprocessor directives inside {name} are unsupported")
        if any(match.start() < stop and cursor > start for start, stop in spans):
            raise ValueError("Overlapping target function definitions")
        spans.append((match.start(), cursor))
        extracted[name] = source[match.start():cursor]
    return extracted


SHIM = r'''#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

using uint8 = std::uint8_t;
enum class ELyraDeathState : uint8 { NotDead = 0, DeathStarted = 1, DeathFinished = 2 };
namespace LyraGameplayTags {
constexpr int Status_Death_Dying = 1;
constexpr int Status_Death_Dead = 2;
}
static int ensure_failures = 0;
#define TEXT(value) value
#define UE_LOG(...) ((void)0)
#define check(condition) do { if (!(condition)) std::abort(); } while (false)
#define ensureMsgf(condition, ...) ((condition) ? true : (++ensure_failures, false))

struct Recorder {
    std::vector<std::string> trace;
    int dying = 0;
    int dead = 0;
    int started = 0;
    int finished = 0;
    int updates = 0;
    int invalid_owner = 0;
};
struct AActor {
    Recorder* record;
    void ForceNetUpdate() { ++record->updates; record->trace.push_back("netupdate"); }
};
struct SafeName { const char* operator*() const { return "ShimOwner"; } };
inline SafeName GetNameSafe(AActor*) { return {}; }
struct ULyraAbilitySystemComponent {
    Recorder* record;
    void SetLooseGameplayTagCount(int tag, int count) {
        if (tag == LyraGameplayTags::Status_Death_Dying) record->dying = count;
        if (tag == LyraGameplayTags::Status_Death_Dead) record->dead = count;
        record->trace.push_back("tag:" + std::to_string(tag) + "=" + std::to_string(count));
    }
};
class ULyraHealthComponent;
struct Delegate {
    ULyraHealthComponent* component;
    bool is_start;
    void Broadcast(AActor* owner);
};
class ULyraHealthComponent {
public:
    Recorder record;
    AActor owner{&record};
    ULyraAbilitySystemComponent asc{&record};
    ULyraAbilitySystemComponent* AbilitySystemComponent = &asc;
    ELyraDeathState DeathState = ELyraDeathState::NotDead;
    Delegate OnDeathStarted{this, true};
    Delegate OnDeathFinished{this, false};
    AActor* GetOwner() { return &owner; }
    void OnRep_DeathState(ELyraDeathState OldDeathState);
    void StartDeath();
    void FinishDeath();
};
void Delegate::Broadcast(AActor* owner) {
    auto& record = component->record;
    if (owner != component->GetOwner()) ++record.invalid_owner;
    if (is_start) ++record.started; else ++record.finished;
    record.trace.push_back(std::string(is_start ? "start:" : "finish:")
                           + std::to_string(static_cast<int>(component->DeathState)));
}
'''


RUNNER = r'''
int main() {
    ULyraHealthComponent component;
    int has_asc = 0;
    if (!(std::cin >> has_asc) || (has_asc != 0 && has_asc != 1)) return 90;
    if (!has_asc) component.AbilitySystemComponent = nullptr;
    std::string action;
    while (std::cin >> action) {
        if (action == "start") component.StartDeath();
        else if (action == "finish") component.FinishDeath();
        else if (action == "rep") {
            int previous, incoming;
            if (!(std::cin >> previous >> incoming) || previous < 0 || previous > 2
                || incoming < 0 || incoming > 2) return 91;
            component.DeathState = static_cast<ELyraDeathState>(incoming);
            component.OnRep_DeathState(static_cast<ELyraDeathState>(previous));
        } else return 92;
    }
    const auto& record = component.record;
    std::cout << "@MARKER@ " << "{\"state\":" << static_cast<int>(component.DeathState)
              << ",\"dying\":" << record.dying << ",\"dead\":" << record.dead
              << ",\"started\":" << record.started << ",\"finished\":" << record.finished
              << ",\"updates\":" << record.updates << ",\"invalid_owner\":" << record.invalid_owner
              << ",\"ensure_failures\":" << ensure_failures << ",\"trace\":[";
    for (std::size_t index = 0; index < record.trace.size(); ++index) {
        if (index) std::cout << ',';
        std::cout << '"' << record.trace[index] << '"';
    }
    std::cout << "]}\n";
    return 0;
}
'''


def expected(stage=0, transitions=(), has_asc=True):
    """Fixed test expectations, never computed by candidate code."""
    trace = []
    started = finished = 0
    for transition in transitions:
        if transition == "start":
            started += 1
            if has_asc:
                trace.append("tag:1=1")
            trace.append("start:1")
        elif transition == "finish":
            finished += 1
            if has_asc:
                trace.append("tag:2=1")
            trace.append("finish:2")
        else:
            raise ValueError("Invalid trusted test expectation")
        trace.append("netupdate")
    return {"state": stage, "dying": int(has_asc and started > 0),
            "dead": int(has_asc and finished > 0), "started": started,
            "finished": finished, "updates": started + finished, "invalid_owner": 0,
            "ensure_failures": 0, "trace": trace}


def case(name, actions, stage, transitions=(), has_asc=True):
    return {"name": name, "input": str(int(has_asc)) + "\n" + actions + "\n",
            "expected": expected(stage, transitions, has_asc)}


def test_groups():
    both = ("start", "finish")
    return [
        {"name": "direct_finished", "max_score": 20, "cases": [
            case("skip_started_notification", "rep 0 2", 2, both),
            case("duplicate_finished_snapshot", "rep 0 2\nrep 2 2", 2, both),
            case("direct_then_duplicate_methods", "rep 0 2\nstart\nfinish", 2, both),
        ]},
        {"name": "step_sequence", "max_score": 20, "cases": [
            case("rep_started", "rep 0 1", 1, ("start",)),
            case("rep_started_then_finished", "rep 0 1\nrep 1 2", 2, both),
            case("local_start_then_rep_finish", "start\nrep 1 2", 2, both),
            case("rep_start_then_local_finish", "rep 0 1\nfinish", 2, both),
        ]},
        {"name": "idempotence", "max_score": 20, "cases": [
            case("finish_before_start", "finish", 0),
            case("duplicate_start", "start\nstart", 1, ("start",)),
            case("duplicate_finish", "start\nfinish\nfinish", 2, both),
            case("start_after_finished", "start\nfinish\nstart", 2, both),
            case("repeated_full_sequence", "start\nfinish\nstart\nfinish", 2, both),
        ]},
        {"name": "prediction_ahead", "max_score": 20, "cases": [
            case("started_receives_not_dead", "start\nrep 1 0", 1, ("start",)),
            case("finished_receives_started", "start\nfinish\nrep 2 1", 2, both),
            case("finished_receives_not_dead", "start\nfinish\nrep 2 0", 2, both),
            case("equal_started_state", "start\nrep 1 1", 1, ("start",)),
            case("equal_finished_state", "start\nfinish\nrep 2 2", 2, both),
        ]},
        {"name": "asc_null", "max_score": 20, "cases": [
            case("null_asc_local_sequence", "start\nfinish", 2, both, False),
            case("null_asc_direct_finished", "rep 0 2", 2, both, False),
            case("null_asc_finish_before_start", "finish", 0, (), False),
            case("null_asc_duplicates", "start\nstart\nfinish\nfinish", 2, both, False),
            case("null_asc_prediction_ahead", "start\nfinish\nrep 2 0", 2, both, False),
        ]},
    ]


def run_process(command, directory, timeout, stdin=None):
    started = time.monotonic()
    try:
        completed = subprocess.run(command, cwd=directory, input=stdin, capture_output=True,
                                   encoding="utf-8", errors="replace", timeout=timeout, check=False)
        return {"command": [str(part) for part in command], "exit_code": completed.returncode,
                "timed_out": False, "seconds": round(time.monotonic() - started, 4),
                "stdout": completed.stdout, "stderr": completed.stderr}
    except subprocess.TimeoutExpired as error:
        def decoded(value):
            return value.decode("utf-8", "replace") if isinstance(value, bytes) else value or ""
        return {"command": [str(part) for part in command], "exit_code": None, "timed_out": True,
                "seconds": round(time.monotonic() - started, 4),
                "stdout": decoded(error.stdout), "stderr": decoded(error.stderr)}
    except OSError as error:
        return {"command": [str(part) for part in command], "exit_code": None, "timed_out": False,
                "seconds": round(time.monotonic() - started, 4), "stdout": "", "stderr": str(error)}


def save_reports(output, report):
    output.mkdir(parents=True, exist_ok=True)
    (output / "report.json").write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    lines = ["# Lyra death function evaluation", "", f"Score: **{report['score']}/100**",
             f"Status: `{report['status']}`", "", SCOPE, "",
             f"Candidate source SHA256: `{report.get('source_sha256', 'unavailable')}`",
             f"Trusted grader SHA256: `{report['grader_sha256']}`", "",
             f"Cases: {report['passed_cases']}/{report['total_cases']} passed; "
             f"assertions: {report['passed_assertions']}/{report['total_assertions']} passed.", ""]
    if report.get("error"):
        lines += ["Error: " + report["error"], ""]
    compiler = report.get("compiler", {})
    if compiler:
        lines += ["Compiler: `" + compiler.get("path", "unavailable") + "`", "",
                  "```text", compiler.get("version", {}).get("stdout", "").strip(), "```", ""]
    build = report.get("compile")
    if build:
        lines += [f"Compile exit: {build['exit_code']}; timeout: {build['timed_out']}; "
                  f"duration: {build['seconds']} seconds.", ""]
        if build["stderr"]:
            lines += ["```text", build["stderr"].strip(), "```", ""]
    lines += ["| Group | Score | Cases passed |", "| --- | ---: | ---: |"]
    for group in report["groups"]:
        lines.append(f"| {group['name']} | {group['score']}/20 | {group['passed']}/{group['total']} |")
    for group in report["groups"]:
        for result in group["cases"]:
            if result.get("passed"):
                continue
            lines += ["", f"## {group['name']} / {result['name']}", "",
                      f"Status: {result['status']}."]
            if "process" in result:
                process = result["process"]
                lines += [f"Process exit: {process['exit_code']}; timeout: {process['timed_out']}."]
            for failure in result.get("failures", []):
                lines.append("- " + failure)
    (output / "report.md").write_text("\n".join(lines) + "\n", encoding="utf-8")


def grade(candidate, output, compiler=None):
    candidate = Path(candidate).resolve()
    output = Path(output).resolve()
    report = {"schema_version": 1, "scope": SCOPE, "candidate": str(candidate),
              "source_path": SOURCE.as_posix(), "grader_sha256": sha256(Path(__file__).read_bytes()),
              "status": "not_run", "score": 0, "groups": [], "passed_cases": 0,
              "total_cases": 0, "passed_assertions": 0, "total_assertions": 0}
    groups = test_groups()
    for group in groups:
        report["groups"].append({"name": group["name"], "score": 0, "max_score": 20,
                                 "passed": 0, "total": len(group["cases"]), "cases": []})
        report["total_cases"] += len(group["cases"])
        report["total_assertions"] += sum(len(item["expected"]) for item in group["cases"])
    try:
        source_path = (candidate / SOURCE).resolve()
        if not source_path.is_relative_to(candidate):
            raise ValueError("Candidate source resolves outside its checkout")
        data = source_path.read_bytes()
        report["source_sha256"] = sha256(data)
        if len(data) > 1024 * 1024:
            raise ValueError("Candidate source exceeds 1 MiB")
        functions = extract_functions(data.decode("utf-8-sig"))
        report["functions"] = {name: {"sha256": sha256(text.encode("utf-8")), "text": text}
                               for name, text in functions.items()}
        output.mkdir(parents=True, exist_ok=True)
        (output / "frozen_candidate.cpp").write_bytes(data)
        combined = "\n\n".join(functions[name] for name in FUNCTIONS) + "\n"
        (output / "frozen_functions.cpp").write_text(combined, encoding="utf-8")
        chosen = shutil.which(compiler) if compiler else shutil.which("g++") or shutil.which("clang++")
        if not chosen:
            raise ValueError("C++ compiler unavailable; install g++ or clang++, or pass --compiler")
        chosen = str(Path(chosen).resolve())
        with tempfile.TemporaryDirectory(prefix="lyra-death-grade-") as temporary:
            work = Path(temporary)
            report["compiler"] = {"path": chosen, "version": run_process([chosen, "--version"], work, 10)}
            marker = "LYRA_RESULT_" + secrets.token_hex(16)
            harness = SHIM + "\n" + combined + "\n" + RUNNER.replace("@MARKER@", marker)
            cpp = work / "harness.cpp"
            cpp.write_text(harness, encoding="utf-8")
            executable = work / ("harness.exe" if __import__("os").name == "nt" else "harness")
            command = [chosen, "-std=c++17", "-O0", "-Wall", "-Wextra", str(cpp), "-o", str(executable)]
            report["compile"] = run_process(command, work, COMPILE_TIMEOUT)
            if report["compile"]["exit_code"] != 0 or report["compile"]["timed_out"]:
                report["status"] = "compile_failed"
            else:
                report["status"] = "graded"
                for spec, group in zip(groups, report["groups"]):
                    for item in spec["cases"]:
                        process = run_process([str(executable)], work, RUN_TIMEOUT, item["input"])
                        result = {"name": item["name"], "input": item["input"],
                                  "expected": item["expected"], "process": process, "passed": False,
                                  "status": "process_failed", "failures": [], "passed_assertions": 0}
                        if process["exit_code"] == 0 and not process["timed_out"]:
                            try:
                                text = process["stdout"].strip()
                                if not text.startswith(marker + " ") or text.count(marker) != 1:
                                    raise ValueError("Unexpected runner output; no trusted snapshot")
                                actual = json.loads(text[len(marker) + 1:])
                                if not isinstance(actual, dict) or set(actual) != set(item["expected"]):
                                    raise ValueError("Unexpected snapshot fields")
                                result["actual"] = actual
                                for key, value in item["expected"].items():
                                    if type(actual[key]) is type(value) and actual[key] == value:
                                        result["passed_assertions"] += 1
                                    else:
                                        result["failures"].append(f"{key}: expected {value!r}, got {actual[key]!r}")
                                result["passed"] = not result["failures"]
                                result["status"] = "passed" if result["passed"] else "assertion_failed"
                            except (ValueError, TypeError) as error:
                                result["status"] = "invalid_output"
                                result["failures"].append(str(error))
                        else:
                            result["failures"].append("Candidate process did not complete successfully")
                        group["cases"].append(result)
                        group["passed"] += int(result["passed"])
                        report["passed_cases"] += int(result["passed"])
                        report["passed_assertions"] += result["passed_assertions"]
                    group["score"] = round(20 * group["passed"] / group["total"], 2)
                report["score"] = round(sum(group["score"] for group in report["groups"]), 2)
    except (OSError, UnicodeError, ValueError) as error:
        report["status"] = "setup_or_extraction_failed"
        report["error"] = str(error)
    save_reports(output, report)
    return report


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--candidate", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--compiler", help="Trusted g++ or clang++ executable")
    args = parser.parse_args(argv)
    report = grade(args.candidate, args.output, args.compiler)
    print(f"{report['status']}: {report['score']}/100; {report['passed_cases']}/{report['total_cases']} cases")
    print(str(args.output.resolve() / "report.md"))
    return 0 if report["score"] == 100 else 1


if __name__ == "__main__":
    raise SystemExit(main())
