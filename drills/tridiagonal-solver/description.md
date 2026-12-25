## Task

In a **tridiagonal** system, equation `i` only involves unknowns `i - 1`, `i` and `i + 1`:

```
lower[i-1] * x[i-1]  +  diag[i] * x[i]  +  upper[i] * x[i+1]  =  rhs[i]
```

```python
def solve_tridiagonal(lower: list[float], diag: list[float], upper: list[float], rhs: list[float]) -> list[float]:
```

## Requirements

- `diag` and `rhs` have `n` numbers, from 1 to 200,000. `lower` and `upper` have `n - 1`.
- Return the `n` unknowns, in O(n) time and memory.
- Don't change the inputs.
- Each `diag[i]` is larger in size than its neighbours in the same equation put together, so you never divide by 0 and don't need to reorder the equations.

## Example

`lower = [1, 1]`, `diag = [4, 4, 4]`, `upper = [1, 1]` and `rhs = [6, 12, 14]` give `[1, 2, 3]`.
