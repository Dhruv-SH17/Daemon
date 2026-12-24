import math
from collections import deque


class RollingRegression:
    """The least squares line of y on x over the latest `window` points."""

    def __init__(self, window: int) -> None:
        raise NotImplementedError  # TODO

    def update(self, x: float, y: float) -> tuple[float, float]:
        """Adds a point, and returns (slope, intercept)."""
        raise NotImplementedError  # TODO
