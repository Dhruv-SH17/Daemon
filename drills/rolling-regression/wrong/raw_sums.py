import math
from collections import deque


class RollingRegression:
    """The least squares line of y on x over the latest `window` points."""

    def __init__(self, window: int) -> None:
        self._window = window
        self._points: deque[tuple[float, float]] = deque()
        self._x = self._y = self._xx = self._xy = 0.0

    def update(self, x: float, y: float) -> tuple[float, float]:
        """Adds a point, and returns (slope, intercept)."""
        self._points.append((x, y))
        self._change(x, y, 1)
        if len(self._points) > self._window:
            self._change(*self._points.popleft(), -1)
        n = len(self._points)
        if n < 2:
            return math.nan, math.nan
        slope = (n * self._xy - self._x * self._y) / (n * self._xx - self._x * self._x)
        return slope, (self._y - slope * self._x) / n

    def _change(self, x: float, y: float, sign: int) -> None:
        self._x += sign * x
        self._y += sign * y
        self._xx += sign * x * x
        self._xy += sign * x * y
