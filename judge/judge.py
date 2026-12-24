#!/usr/bin/env python3
"""Compiles and runs one submission. Reads a JSON request on stdin, writes a JSON result on stdout.

Request: {"problemDir": path, "code": str, "mode": "run" | "submit", "skipPerf": bool (optional),
          "files": {name: text} (optional, headers to put beside the solution)}
Runs inside WSL (or native Linux). Needs only g++ 13+ and python3.
"""
import json, os, re, resource, shutil, signal, subprocess, sys, tempfile, time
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
OUT_LIMIT = 8000
ENV = {
    "PATH": os.environ.get("PATH", "/usr/bin:/bin"), "HOME": "/tmp", "LANG": "C.UTF-8",
    "ASAN_OPTIONS": "exitcode=99:detect_leaks=1:detect_stack_use_after_return=1",
    "TSAN_OPTIONS": "exitcode=66:halt_on_error=1",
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


def explain(rc, err, timed_out, timeout):
    if timed_out:
        return "timeout", f"Timed out after {timeout}s (infinite loop, deadlock, or too slow)"
    m = re.search(r"^@@FAIL (\d+) (.*)$", err, re.M)
    if m:
        return "wrong", m.group(2) + (f"  (tests.cpp:{m.group(1)})" if m.group(1) != "0" else "")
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


def judge(req):
    pdir = Path(req["problemDir"])
    meta = json.loads((pdir / "meta.json").read_text(encoding="utf-8"))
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
            rc, out, err, ms, timed_out = execute(["./" + b, "--run", idx], work, limit)
            status, msg = explain(rc, err, timed_out, limit)
            metrics = [{"name": m.group(3), "value": float(m.group(1)), "unit": m.group(2)}
                       for m in re.finditer(r"^@@METRIC (\S+)\t([^\t]*)\t(.*)$", err, re.M)]
            detail = "\n".join(l for l in err.splitlines() if not l.startswith("@@"))
            return {"name": name, "kind": kind, "status": status, "message": msg, "ms": round(ms, 1),
                    "stdout": out[:OUT_LIMIT], "stderr": detail[:OUT_LIMIT], "metrics": metrics}

        # Functional tests run in parallel. Threaded and timed tests run alone so they don't disturb each other.
        par = [t for t in tests if KIND_BUILD[t[1]] == "asan"]
        seq = [t for t in tests if KIND_BUILD[t[1]] != "asan"]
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
    finally:
        shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    json.dump(judge(json.loads(sys.stdin.buffer.read().decode("utf-8"))), sys.stdout)
