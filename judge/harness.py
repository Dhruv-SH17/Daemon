"""Minimal test harness for Python problems. tests.py imports this and solution.py.

The judge starts one process per test, so a crash or hang only affects that test.
"""
import os
import sys
import time
import traceback

_tests = []


def _register(kind, name):
    def add(fn):
        _tests.append((kind, name, fn))
        return fn
    return add


def sample(name):
    """Runs on Run and Submit."""
    return _register("sample", name)


def test(name):
    """Runs on Submit only."""
    return _register("test", name)


def perf(name):
    """Runs on Submit only, by itself, once the other tests pass."""
    return _register("perf", name)


def _emit(tag, text):
    os.write(2, f"@@{tag} {' '.join(str(text).split(chr(10)))}\n".encode("utf-8", "replace"))


def _finish(code):
    """Ends the process at once, so that no `except` in the solution can hide a failure."""
    sys.stdout.flush()
    sys.stderr.flush()
    os._exit(code)


def fail(message):
    """Fails the test, and reports the line of tests.py that led here."""
    frame, line = sys._getframe(1), 0
    while frame:
        if os.path.basename(frame.f_code.co_filename) == "tests.py":
            line = frame.f_lineno
            break
        frame = frame.f_back
    _emit("FAIL", f"{line} {message}")
    _finish(42)


def _show(value):
    text = repr(value)
    return text if len(text) <= 600 else text[:600] + "..."


def check(condition, message="expected this to be true"):
    if not condition:
        fail(message)


def check_eq(actual, expected, what="result"):
    """For plain Python values. Use check_array and check_frame for NumPy and pandas."""
    if type(actual).__module__.split(".")[0] in ("numpy", "pandas") and getattr(actual, "ndim", 0):
        fail(f"{what} | expected {_show(expected)}, got a {type(actual).__name__}")
    if not actual == expected:
        fail(f"{what} | expected {_show(expected)}, got {_show(actual)}")


def check_close(actual, expected, tolerance=1e-9, what="result"):
    """For two numbers. The tolerance is relative above 1 and absolute below it. NaN equals NaN."""
    try:
        a, e = float(actual), float(expected)
    except (TypeError, ValueError):
        fail(f"{what} | expected {_show(expected)}, got {_show(actual)}")
    if not (a == e or (a != a and e != e) or abs(a - e) <= tolerance * max(1.0, abs(e))):
        fail(f"{what} | expected {e!r}, got {a!r}")


def check_array(actual, expected, tolerance=1e-9, what="result"):
    """Compares NumPy arrays: type, shape, then values. NaN equals NaN. The dtype isn't checked."""
    import numpy as np
    if not isinstance(actual, np.ndarray):
        fail(f"{what} | expected a NumPy array, got {type(actual).__name__}")
    expected = np.asarray(expected)
    if actual.shape != expected.shape:
        fail(f"{what} | expected shape {expected.shape}, got {actual.shape}")
    if np.issubdtype(expected.dtype, np.number) and np.issubdtype(actual.dtype, np.number):
        same = np.isclose(actual, expected, rtol=tolerance, atol=tolerance, equal_nan=True)
    else:
        same = np.asarray(actual == expected)
    if not same.all():
        at = tuple(int(i) for i in np.argwhere(~same)[0])
        where = at[0] if len(at) == 1 else at
        fail(f"{what}[{where}] | expected {expected[at]!s}, got {actual[at]!s} ({int((~same).sum())} of {same.size} differ)")


def check_frame(actual, expected, tolerance=1e-9, what="result", check_dtype=True):
    """Compares two DataFrames or two Series, including the index and the column order."""
    import pandas as pd
    if type(actual) is not type(expected):
        fail(f"{what} | expected a {type(expected).__name__}, got {type(actual).__name__}")
    compare = pd.testing.assert_frame_equal if isinstance(expected, pd.DataFrame) else pd.testing.assert_series_equal
    try:
        compare(actual, expected, check_dtype=check_dtype, rtol=tolerance, atol=tolerance)
    except AssertionError as e:
        with pd.option_context("display.width", 160, "display.max_columns", 20):
            sys.stderr.write(f"Expected:\n{expected.head(20)}\n\nGot:\n{actual.head(20)}\n")
        fail(f"{what} | " + "; ".join(line.strip() for line in str(e).splitlines() if line.strip()))


def check_raises(kind, fn, *args, **kwargs):
    try:
        fn(*args, **kwargs)
    except kind:
        return
    except Exception as e:
        fail(f"expected {kind.__name__}, got {type(e).__name__}: {e}")
    fail(f"expected {kind.__name__}, but nothing was raised")


def metric(name, value, unit):
    """Reports a number that the site shows beside the test."""
    _emit("METRIC", f"{value}\t{unit}\t{name}")


def best_ms(fn, repeats=3):
    """The fastest of several calls, in milliseconds. The minimum is the least noisy figure."""
    best = float("inf")
    for _ in range(repeats):
        start = time.perf_counter()
        fn()
        best = min(best, time.perf_counter() - start)
    return best * 1000


def _report(error):
    """Prints the traceback without the harness's own frames, and names the last line in the user's code."""
    frames = [f for f in traceback.extract_tb(error.__traceback__) if os.path.basename(f.filename) != "harness.py" and not f.filename.startswith("<frozen")]
    sys.stderr.write("Traceback (most recent call last):\n" + "".join(traceback.format_list(frames)) + "".join(traceback.format_exception_only(error)))
    mine = [f for f in frames if os.path.basename(f.filename) in ("solution.py", "tests.py")]
    solution = [f for f in mine if os.path.basename(f.filename) == "solution.py"]
    at = (solution or mine)[-1:]
    text = f"{type(error).__name__}: {error}" if str(error) else type(error).__name__
    _emit("RAISED", text + (f"  ({os.path.basename(at[0].filename)}:{at[0].lineno})" if at else ""))
    _finish(43)


def main(args):
    try:
        import tests  # noqa: F401  (this registers them)
        if args == ["--list"]:
            for i, (kind, name, _) in enumerate(_tests):
                print(f"{i}\t{kind}\t{name}")
            _finish(0)
        _tests[int(args[1])][2]()
    except BaseException as e:  # including SystemExit, which would otherwise look like a pass
        _report(e)
    _emit("PASS", "")
    _finish(0)
