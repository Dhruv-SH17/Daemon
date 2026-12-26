We have a test rig that puts a load on a system and tells us whether the system broke. Each try takes most of an hour, so we don't want many.

Tell me the lowest load that breaks it.

```cpp
using Probe = std::function<bool(std::uint64_t load)>;  // true if the system broke

std::optional<std::uint64_t> breaking_point(const Probe& probe, std::uint64_t max_load);
```

`max_load` is as far as the rig goes. I've left a few things out, so ask if something matters to you.

```cpp
// A system that breaks at 700 and above:
breaking_point(probe, 1000);   // 700
```
