"""Exercise the logged build checks' failure guards with cheap stand-ins."""
import json
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "build_check/broader_audit_20261104"
OUTPUT.mkdir(parents=True, exist_ok=True)


def guarded_producers(body):
    lines = body.splitlines()
    for index, line in enumerate(lines[:-1]):
        if not line.startswith(('python ', '"out\\checks\\')):
            continue
        report = re.search(r'> build_check\\([^ >]+)', line)
        if report is None:
            continue
        guard = lines[index + 1]
        assert guard.startswith(('if errorlevel 1 ', 'if not "%errorlevel%"=="0" ')), line
        end = lines.index(")", index + 2) + 1 if guard.endswith("(") else index + 2
        yield report.group(1), lines[index + 1:end]


def check_flow(name, body):
    producers = list(guarded_producers(body))
    assert producers, name
    commands = ['@echo off', 'setlocal', 'set "fail=%~1"']
    for index, (_, guards) in enumerate(producers, 1):
        commands.extend((f"call :producer {index}", *guards))
    commands.extend((
        "exit /b 0",
        ":producer",
        "echo PRODUCER %~1",
        'if "%~1"=="%fail%" exit /b 1',
        "exit /b 0",
    ))
    fixture = OUTPUT / f"{name}_guard_fixture.bat"
    fixture.write_text("\n".join(commands) + "\n", encoding="utf-8")
    cases = []
    for failure in (0, 1, len(producers) // 2, len(producers)):
        result = subprocess.run(
            ["cmd.exe", "/d", "/c", "call", str(fixture), str(failure)],
            cwd=ROOT, capture_output=True, text=True, timeout=30,
        )
        observed = [int(value) for value in re.findall(r"^PRODUCER (\d+)\s*$", result.stdout, re.M)]
        expected = list(range(1, (failure or len(producers)) + 1))
        cases.append(dict(
            failed_producer=failure, expected_visits=len(expected), actual_visits=len(observed),
            exit_code=result.returncode, passed=observed == expected and result.returncode == int(failure != 0),
        ))
    return dict(producers=[report for report, _ in producers], cases=cases)


default = (ROOT / "build.bat").read_text(encoding="utf-8-sig")
start = default.index("echo Checking routes avoid unintended map transitions...")
end = default.index("echo Build OK:", start)
native = (ROOT / "tools/native_evidence_checks.bat").read_text(encoding="utf-8-sig")
reports = {"build": check_flow("build", default[start:end]), "native_evidence": check_flow("native_evidence", native)}
(OUTPUT / "build_guard_flow_report.json").write_text(json.dumps(reports, indent=2) + "\n", encoding="utf-8")
errors = sum(not case["passed"] for report in reports.values() for case in report["cases"])
print(f'Build guards: {len(reports["build"]["producers"])} build and {len(reports["native_evidence"]["producers"])} native evidence producers, {errors} failures.')
raise SystemExit(bool(errors))
