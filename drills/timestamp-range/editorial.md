Write one helper, "the first index whose value is at least x", and call it twice. Half-open ranges make the second call the same as the first.

The loop keeps one promise: the answer is in `[lo, hi]`. If `ts[mid]` qualifies, it could be the answer, so keep it with `hi = mid`. If not, exclude it with `lo = mid + 1`. The range shrinks every time, because `mid` is always less than `hi`.

`hi` starts at `ts.size()`, not `size() - 1`, because "none" is a possible answer.

**Say it aloud:** "I'm not looking for a value. I'm looking for the point where the condition changes from false to true."
