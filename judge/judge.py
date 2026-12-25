#!/usr/bin/env python3
"""Compiles and runs one submission. Reads a JSON request on stdin, writes a JSON result on stdout.

Request: {"problemDir": path, "code": str, "mode": "run" | "submit", "skipPerf": bool (optional),
          "files": {name: text} (optional, headers to put beside the solution)}
A problem with a starter.sql is in SQL and one with only a tests.py is in Python. Any other is in C++.
Runs inside WSL (or native Linux). C++ needs only g++ 13+ and python3. Python needs `npm run setup-python` too.
"""
import ast, io, json, os, re, resource, shutil, signal, subprocess, sys, tempfile, time, tokenize
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
BASE = ["g++", "-std=c++20", "-Wall", "-Wextra", "-pthread", "-fdiagnostics-color=never", "-fmax-errors=8"]
BUILDS = {
    "asan": ["-O1", "-g", "-fno-omit-frame-pointer", "-fsanitize=address,undefined", "-fno-sanitize-recover=all"],
    "tsan": ["-O1", "-g", "-fsanitize=thread"],
    "perf": ["-O2", "-DNDEBUG"],
}
KIND_BUILD = {"sample": "asan", "test": "asan", "thread": "tsan", "perf": "perf"}
KIND_MACRO = {"thread": "THREAD_TEST", "perf": "PERF_TEST"}
TIMEOUT = {"asan": 5, "tsan": 15, "perf": 15}
PYTHON = Path.home() / ".local/share/daemon-python/bin/python"  # made by scripts/setup-python.sh
PYTHON_TIMEOUT = {"sample": 10, "test": 10, "perf": 30}
OUT_LIMIT = 8000
ENV = {
    "PATH": os.environ.get("PATH", "/usr/bin:/bin"), "HOME": "/tmp", "LANG": "C.UTF-8",
    "ASAN_OPTIONS": "exitcode=99:detect_leaks=1:detect_stack_use_after_return=1",
    "TSAN_OPTIONS": "exitcode=66:halt_on_error=1",
    # One thread, so that timings don't depend on what else is running.
    "OPENBLAS_NUM_THREADS": "1", "OMP_NUM_THREADS": "1", "PYTHONDONTWRITEBYTECODE": "1", "PYTHONUTF8": "1", "PYTHONHASHSEED": "0",
}


def limits():
    resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    resource.setrlimit(resource.RLIMIT_FSIZE, (64 << 20, 64 << 20))


def execute(cmd, cwd, timeout):
    """Runs cmd in its own process group with output sent to files. Kills the whole group on timeout."""
    with tempfile.TemporaryFile() as out, tempfile.TemporaryFile() as err:
        start = time.monotonic()
        p = subprocess.Popen(cmd, cwd=cwd, env=ENV, stdin=subprocess.DEVNULL, stdout=out, stderr=err,
                             start_new_session=True, preexec_fn=limits)
        timed_out = False
        try:
            p.wait(timeout)
        except subprocess.TimeoutExpired:
            timed_out = True
        ms = (time.monotonic() - start) * 1000
        try:
            os.killpg(p.pid, signal.SIGKILL)
        except ProcessLookupError:
            pass
        p.wait()

        def read(f):
            """Keeps the start and the end of long output. The harness writes its verdict last."""
            half = 1 << 19
            size = f.seek(0, os.SEEK_END)
            f.seek(0)
            data = f.read(2 * half)
            if size > 2 * half:
                f.seek(size - half)
                data = data[:half] + b"\n... output cut ...\n" + f.read()
            return data.decode("utf-8", "replace")
        return p.returncode, read(out), read(err), ms, timed_out


def strip_code(src):
    """Blanks comments and string/char literals so forbidden patterns only match real code."""
    rx = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|(?<![0-9A-Fa-f])\'(?:\\.|[^\'\\\n])*\'', re.S)
    return rx.sub(lambda m: re.sub(r"[^\n]", " ", m.group()), src)


def strip_python(src):
    """The same for Python."""
    lines = [list(line) for line in src.splitlines()]
    for t in tokenize.generate_tokens(io.StringIO(src).readline):
        if t.type not in (tokenize.COMMENT, tokenize.STRING, tokenize.FSTRING_MIDDLE):
            continue
        for row in range(t.start[0] - 1, t.end[0]):
            first = t.start[1] if row == t.start[0] - 1 else 0
            last = t.end[1] if row == t.end[0] - 1 else len(lines[row])
            lines[row][first:last] = " " * (last - first)
    return "\n".join("".join(line) for line in lines)


def strip_sql(src):
    """The same for SQL. Names in double quotes are kept."""
    rx = re.compile(r"--[^\n]*|/\*.*?\*/|'(?:''|[^'])*'", re.S)
    return rx.sub(lambda m: re.sub(r"[^\n]", " ", m.group()), src)


def explain(rc, err, timed_out, timeout, tests="tests.cpp"):
    if timed_out:
        return "timeout", f"Timed out after {timeout}s (infinite loop, deadlock, or too slow)"
    m = re.search(r"^@@FAIL (\d+) (.*)$", err, re.M)
    if m:
        return "wrong", m.group(2) + (f"  ({tests}:{m.group(1)})" if m.group(1) != "0" else "")
    m = re.search(r"^@@RAISED (.*)$", err, re.M)
    if m:
        return "exception", m.group(1)
    m = re.search(r"WARNING: ThreadSanitizer: (.+?) \(pid", err)
    if m:
        return "race", "ThreadSanitizer: " + m.group(1)
    if "LeakSanitizer: detected memory leaks" in err:
        m = re.search(r"SUMMARY: AddressSanitizer: (.+)", err)
        return "leak", "Memory leak: " + (m.group(1) if m else "see details")
    m = re.search(r"ERROR: AddressSanitizer:? (.+?)(?: on | \(|$)", err, re.M)
    if m:
        return "memory", "AddressSanitizer: " + m.group(1)
    m = re.search(r"runtime error: (.+)", err)
    if m:
        return "ub", "Undefined behaviour: " + m.group(1)
    if rc < 0:
        try:
            name = signal.Signals(-rc).name
        except ValueError:
            name = f"signal {-rc}"
        return "crash", f"Killed by {name}"
    if rc != 0:
        return "crash", f"Exited with code {rc}"
    if "@@PASS" not in err:
        return "crash", "The process exited before the test finished"
    return "pass", ""


def test_result(kind, name, run, limit, tests):
    rc, out, err, ms, timed_out = run
    status, msg = explain(rc, err, timed_out, limit, tests)
    metrics = [{"name": m.group(3), "value": float(m.group(1)), "unit": m.group(2)}
               for m in re.finditer(r"^@@METRIC (\S+)\t([^\t]*)\t(.*)$", err, re.M)]
    detail = "\n".join(l for l in err.splitlines() if not l.startswith("@@"))
    return {"name": name, "kind": kind, "status": status, "message": msg, "ms": round(ms, 1),
            "stdout": out[:OUT_LIMIT], "stderr": detail[:OUT_LIMIT], "metrics": metrics}


def run_all(tests, run_one, alone, warnings=""):
    """Functional tests run in parallel. Threaded and timed tests run alone so they don't disturb each other."""
    par = [t for t in tests if not alone(t[1])]
    seq = [t for t in tests if alone(t[1])]
    with ThreadPoolExecutor(max_workers=6) as ex:
        results = list(ex.map(run_one, par))
    # They only run once the functional tests pass, since broken code tends to hang in them.
    if all(r["status"] == "pass" for r in results):
        results += [run_one(t) for t in seq]
    else:
        results += [{"name": name, "kind": kind, "status": "skipped", "ms": 0, "stdout": "", "stderr": "", "metrics": [],
                     "message": "Not run: fix the failing tests first"} for _, kind, name in seq]
    ok = bool(results) and all(r["status"] == "pass" for r in results)
    return {"status": "accepted" if ok else "failed", "warnings": warnings, "tests": results}


def judge_python(req, pdir, meta, sql=False):
    """Judges Python, and SQL too: its tests are in Python, and run solution.sql in SQLite."""
    if not PYTHON.exists():
        sys.exit("NumPy and pandas aren't set up yet. Run: npm run setup-python")
    code, submit, skip_perf = req["code"], req["mode"] == "submit", req.get("skipPerf", False)
    try:
        if not sql:
            ast.parse(code)
        clean = strip_sql(code) if sql else strip_python(code)
    except (SyntaxError, ValueError) as e:  # ValueError: a null byte
        line, column = getattr(e, "lineno", None) or 1, getattr(e, "offset", None) or 1
        return {"status": "compile_error", "tests": [], "compiler": f"solution.py:{line}:{column}: error: {getattr(e, 'msg', e)}\n{getattr(e, 'text', '') or ''}"}
    broken = [f["message"] for f in meta.get("forbidden", []) if re.search(f["pattern"], clean)]
    if broken:
        return {"status": "rejected", "messages": broken, "tests": []}

    work = Path(tempfile.mkdtemp(prefix="judge-"))
    try:
        (work / ("solution.sql" if sql else "solution.py")).write_text(code, encoding="utf-8")
        shutil.copy(pdir / "tests.py", work)
        shutil.copy(HERE / "harness.py", work)

        def start(args, limit):
            return execute([str(PYTHON), "-c", "import sys, harness; harness.main(sys.argv[1:])", *args], work, limit)
        rc, listing, err, _, timed_out = start(["--list"], 30)
        if rc != 0:
            detail = "\n".join(l for l in err.splitlines() if not l.startswith("@@"))
            why = "solution.py took too long to import." if timed_out else "The tests couldn't be started, because importing them failed:"
            return {"status": "compile_error", "tests": [], "compiler": f"{why}\n{detail[:OUT_LIMIT]}"}
        # Only lines from the harness, in case the solution prints something when it's imported.
        tests = [line.split("\t") for line in listing.splitlines() if re.match(r"\d+\t(sample|test|perf)\t", line)]
        tests = [t for t in tests if (submit or t[1] == "sample") and not (skip_perf and t[1] == "perf")]

        def run_one(t):
            idx, kind, name = t
            limit = meta.get("timeoutSec", PYTHON_TIMEOUT[kind])
            return test_result(kind, name, start(["--run", idx], limit), limit, "tests.py")
        return run_all(tests, run_one, lambda kind: kind == "perf")
    finally:
        shutil.rmtree(work, ignore_errors=True)


def judge(req):
    pdir = Path(req["problemDir"])
    meta = json.loads((pdir / "meta.json").read_text(encoding="utf-8"))
    if (pdir / "tests.py").exists():
        sql = (pdir / "starter.sql").exists()
        return {**judge_python(req, pdir, meta, sql), "language": "sql" if sql else "python"}
    tests_src = (pdir / "tests.cpp").read_text(encoding="utf-8")
    submit = req["mode"] == "submit"

    clean = strip_code(req["code"])
    broken = [f["message"] for f in meta.get("forbidden", []) if re.search(f["pattern"], clean)]
    if broken:
        return {"status": "rejected", "messages": broken, "tests": []}

    skip_perf = req.get("skipPerf", False)
    builds = ["asan"]
    if submit:
        builds += [KIND_BUILD[k] for k, macro in KIND_MACRO.items() if re.search(rf"^\s*{macro}\(", tests_src, re.M) and not (skip_perf and k == "perf")]

    work = Path(tempfile.mkdtemp(prefix="judge-"))
    try:
        (work / "solution.hpp").write_text(req["code"], encoding="utf-8")
        (work / "tests.cpp").write_text(tests_src, encoding="utf-8")
        for name, text in req.get("files", {}).items():
            if not re.fullmatch(r"[a-z_]+\.hpp", name) or name in ("solution.hpp", "harness.hpp"):
                raise ValueError(f"bad file name: {name}")
            (work / name).write_text(text, encoding="utf-8")
        shutil.copy(HERE / "harness.hpp", work)

        def compile_one(b):
            cmd = BASE + BUILDS[b] + meta.get("flags", []) + ["tests.cpp", "-o", b]
            return b, execute(cmd, work, 90)
        with ThreadPoolExecutor() as ex:
            compiled = dict(ex.map(compile_one, builds))
        for b in builds:
            rc, _, err, _, timed_out = compiled[b]
            if rc != 0 or timed_out:
                note = "The compile timed out.\n" if timed_out else ""
                return {"status": "compile_error", "compiler": note + err[:20000], "tests": []}
        warnings = compiled["asan"][2][:OUT_LIMIT]

        rc, listing, err, _, _ = execute(["./asan", "--list"], work, 10)
        if rc != 0:
            return {"status": "compile_error", "tests": [],
                    "compiler": "The test program could not start:\n" + err[:OUT_LIMIT]}
        tests = [line.split("\t", 2) for line in listing.splitlines()]
        tests = [t for t in tests if (submit or t[1] == "sample") and not (skip_perf and t[1] == "perf")]

        def run_one(t):
            idx, kind, name = t
            b = KIND_BUILD[kind]
            limit = meta.get("timeoutSec", TIMEOUT[b])
            return test_result(kind, name, execute(["./" + b, "--run", idx], work, limit), limit, "tests.cpp")
        return run_all(tests, run_one, lambda kind: KIND_BUILD[kind] != "asan", warnings)
    finally:
        shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    json.dump(judge(json.loads(sys.stdin.buffer.read().decode("utf-8"))), sys.stdout)
