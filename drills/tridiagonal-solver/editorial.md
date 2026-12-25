This is ordinary Gaussian elimination, leaving out everything that's known to be 0. It's called the **Thomas algorithm**.

Going down, each equation loses its first unknown, using the one above. Coming back up, each unknown is found from the one below. That's about 8n operations, against 2n³/3 for a full matrix. For n = 1,000, it's 8 thousand against 670 million.

The usual bug is to use the original `diag[i - 1]` or `upper[i - 1]` going down, instead of the updated values.

Tridiagonal systems come from any problem in which each point only affects its neighbours: implicit finite differences for option prices, cubic splines for yield curves, and smoothing.

Don't build the inverse. It's a full matrix even though the original is nearly empty.
