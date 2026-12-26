That works, but nobody can tell us a sensible `max_load`. People put in the biggest number that the rig accepts. Then we spend sixty tries on a small system that falls over at 50.

**A system that breaks early should need only a few tries**, whatever `max_load` says. The function looks the same as before:

```cpp
std::optional<std::uint64_t> breaking_point(const Probe& probe, std::uint64_t max_load);
```

So the number of tries you get now depends on the answer. Ask me how many.
