Count from the first byte's line to the **last** byte's line. The size alone isn't enough: 8 bytes at address 60 touch two lines, and 64 bytes touch two unless they start on a boundary.

The array function shows why sizes that divide 64 are worth aiming for. With 24-byte elements, a quarter of them straddle two lines. With 32 bytes there are none, as long as the array itself is aligned.

For elements of up to 64 bytes, the pattern of straddlers repeats, so `straddlers` could be computed without a loop. Say so in an interview, but write the loop first.
