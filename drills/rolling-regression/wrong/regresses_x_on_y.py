import math
from collections import deque


class RollingRegression:
    """The least squares line of y on x over the latest `window` points."""

    def __init__(self, window: int) -> None:
        self._window = window
        self._points: deque[tuple[float, float]] = deque()
        self._mean_x = self._mean_y = 0.0
        self._sxx = self._sxy = 0.0  # sums of products of distances from the means

    def update(self, x: float, y: float) -> tuple[float, float]:
        """Adds a point, and returns (slope, intercept)."""
        if len(self._points) == self._window:
            self._remove(*self._points.popleft())
        self._add(x, y)
        self._points.append((x, y))
        if len(self._points) < 2:
            return math.nan, math.nan
        slope = self._sxy / self._sxx
        return slope, self._mean_y - slope * self._mean_x

    def _add(self, x: float, y: float) -> None:
        n = len(self._points)
        dx, dy = x - self._mean_x, y - self._mean_y
        self._sxx += dy * dy * n / (n + 1)
        self._sxy += dx * dy * n / (n + 1)
        self._mean_x += dx / (n + 1)
        self._mean_y += dy / (n + 1)

    def _remove(self, x: float, y: float) -> None:
        n = len(self._points)  # how many are left, at least 1
        dx, dy = x - self._mean_x, y - self._mean_y
        self._mean_x -= dx / n
        self._mean_y -= dy / n
        self._sxx -= dy * dy * (n + 1) / n
        self._sxy -= dx * dy * (n + 1) / n
