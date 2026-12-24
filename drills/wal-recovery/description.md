## Task

A **write-ahead log** is a file that only grows. Each change is added to it before it takes effect. After a crash, the end of the file can be cut short or hold garbage. Write the function that adds a record, and the one that finds the good records again.

```cpp
std::uint32_t checksum(std::string_view bytes);   // given in the starter

void append_record(std::string& log, std::string_view payload);

struct Recovered {
    std::vector<std::string> records;   // the payloads, in order
    std::size_t valid_bytes = 0;        // where the last good record ends
};
Recovered recover(std::string_view log);
```

The format of a record is:

```
| length: 4 bytes | checksum: 4 bytes | payload: length bytes |
```

Both numbers are little-endian. The checksum covers the 4 length bytes followed by the payload.

## Requirements

- `append_record` adds one record at the end of `log`. A payload can be empty, and can hold any bytes.
- `recover` reads records from the start and stops at the first one that's incomplete or fails its checksum. It ignores **everything** after that.
- It never reads outside `log` and never throws, whatever the bytes are. A damaged length can be any 32-bit number.

## Example

```cpp
std::string log;
append_record(log, "put a 1");    // 15 bytes
append_record(log, "put b 2");    // 15 more
recover(log);                     // {"put a 1", "put b 2"}, 30
log.pop_back();
recover(log);                     // {"put a 1"}, 15
```
