This is the longest path in a directed acyclic graph. Because dependencies only point backwards, program order is already a topological order, so one pass is enough. It takes time proportional to the instructions plus the dependencies.

The two limits answer the first question to ask about any hot loop: is it **latency-bound** (a long dependency chain) or **throughput-bound** (too many instructions for the width)? Breaking the chain helps the first. Only doing less work, or using SIMD, helps the second.

Real cores have more limits, such as the number of multipliers or load ports. The true time is at least the largest of them all.
