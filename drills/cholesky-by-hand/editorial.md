Multiply out `L @ L.T` and each entry of `A` depends only on entries of `L` above it or to its left. So filling `L` row by row, there's always exactly one unknown.

The number under the square root is the variance of asset `i` that the earlier assets **don't** explain. If it's 0, the asset is a mix of the others. If it's negative, the matrix contradicts itself, and no set of returns could have it.

The cost is about n³/3 operations, half that of a general LU factorisation.

To simulate correlated returns, take independent normals `z` with variance 1. Then `L @ z` has covariance `A`, because `E[L z zᵀ Lᵀ] = L Lᵀ`.

**Say it aloud:** "Cholesky is a square root of the covariance matrix. It's how I'd correlate random numbers, and trying it is a quick test for positive definiteness."
