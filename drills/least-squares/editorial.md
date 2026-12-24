Add a column of ones, factorise once with QR, and everything follows from `R`:

- The coefficients solve `R b = Q'y`.
- `X'X = R'R`, so the inverse that the standard errors need is `R⁻¹ R⁻¹'`. Its diagonal is the sum of squares along each row of `R⁻¹`.

**Why not `inv(X.T @ X)`?** Multiplying `X` by its own transpose squares its condition number. Two columns that differ by 1 part in 10 million have a condition number of about 10⁷. Squared, it's about 10¹⁴, and doubles carry only 16 digits. The coefficients lose most of theirs. QR works on `X` itself, and keeps about 9.

`np.linalg.lstsq` is just as good for the coefficients, and is what to use in real code. It doesn't give you the standard errors.

The cost is O(nk²) either way.

**Follow-ups**

- **Why `n - k - 1`?** The fit used up `k + 1` degrees of freedom, so the residuals are a little too small. Dividing by `n` would understate the errors.
- **What if a column is an exact copy of another?** `R` has a zero on its diagonal, up to rounding, and the coefficients aren't unique. The predictions still are.

**Say it aloud:** "I'd solve it with QR rather than invert X'X, because forming X'X squares the condition number."
