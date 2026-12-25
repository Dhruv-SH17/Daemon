## Task

Every venue charges fees differently, and a `switch` on the venue's name has to be edited for each new one. Replace it with two small pieces: an interface for a fee model (a **strategy**), and a registry that makes a model from its name in the config file (a **factory**).

```cpp
struct FeeModel {
    virtual ~FeeModel() = default;
    virtual std::int64_t fee(std::int64_t qty, std::int64_t price) const = 0;
};

class FeeRegistry {
public:
    using Maker = std::function<std::unique_ptr<FeeModel>(std::int64_t rate)>;
    bool add(std::string name, Maker maker);
    std::unique_ptr<FeeModel> make(const std::string& name, std::int64_t rate) const;
};

FeeRegistry standard_fees();
```

## Requirements

- `add` returns `true` if the name is new. Otherwise it returns `false`, and keeps the first maker.
- `make` returns a new model each time, or a null pointer if the name is unknown.
- `standard_fees` returns a registry with two models:
  - `"per_share"`: the fee is `qty * rate`.
  - `"basis_points"`: the fee is `qty * price * rate / 10000`, rounded down.
- Quantities, prices and rates are 0 or more, and nothing overflows 64 bits.
- A model that has been made must still work after the registry is destroyed.

## Example

```cpp
FeeRegistry fees = standard_fees();
fees.make("per_share", 3)->fee(100, 5000);     // 300
fees.make("basis_points", 2)->fee(100, 5000);  // 100
```
