## Task

A sampling profiler interrupts a program many times a second and writes down the call stack. Each sample is one string, with the outermost function first and the running function last, separated by semicolons. Count what each function cost.

```cpp
struct Cost {
    int self = 0;    // samples where this function was running
    int total = 0;   // samples where this function was anywhere on the stack
};

std::map<std::string, Cost> costs(const std::vector<std::string>& samples);
```

## Requirements

- `self` counts samples in which the function was last on the stack.
- `total` counts samples that contain the function. A sample counts **once**, even if the function calls itself and appears several times.
- Every function that appears in a sample is in the result, and nothing else is.
- A sample is never empty, and neither is a function name.

## Example

```cpp
costs({"main;parse", "main;parse", "main;send;copy"});
// main:  self 0, total 3
// parse: self 2, total 2
// send:  self 0, total 1
// copy:  self 1, total 1
```
