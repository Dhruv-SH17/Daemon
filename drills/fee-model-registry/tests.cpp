#include "solution.hpp"
#include "harness.hpp"

// A model that the solution doesn't know about, as a new venue would add.
struct Flat : FeeModel {
    std::int64_t amount;
    explicit Flat(std::int64_t a) : amount(a) {}
    std::int64_t fee(std::int64_t, std::int64_t) const override { return amount; }
};
auto make_flat = [](std::int64_t rate) { return std::make_unique<Flat>(rate); };

SAMPLE("the example") {
    FeeRegistry fees = standard_fees();
    auto a = fees.make("per_share", 3), b = fees.make("basis_points", 2);
    CHECK(a && b);
    CHECK_EQ(a->fee(100, 5000), 300);
    CHECK_EQ(b->fee(100, 5000), 100);
}

SAMPLE("an unknown name gives null") {
    CHECK(!standard_fees().make("flat", 1));
    CHECK(!FeeRegistry().make("per_share", 1));
}

TEST("a new model needs no change to the registry") {
    FeeRegistry fees = standard_fees();
    CHECK_EQ(fees.add("flat", make_flat), true);
    auto model = fees.make("flat", 25);
    CHECK(model != nullptr);
    CHECK_EQ(model->fee(1, 1), 25);
}

TEST("a name that's taken is refused, and the first stays") {
    FeeRegistry fees = standard_fees();
    CHECK_EQ(fees.add("per_share", make_flat), false);
    auto model = fees.make("per_share", 2);
    CHECK(model != nullptr);
    CHECK_EQ(model->fee(10, 1), 20);
}

TEST("each model has its own rate, and outlives the registry") {
    std::unique_ptr<FeeModel> a, b;
    {
        FeeRegistry fees = standard_fees();
        a = fees.make("per_share", 1);
        b = fees.make("per_share", 5);
    }
    CHECK(a && b);
    CHECK_EQ(a->fee(10, 1), 10);
    CHECK_EQ(b->fee(10, 1), 50);
}

TEST("basis points round down once, at the end") {
    auto model = standard_fees().make("basis_points", 3);
    CHECK(model != nullptr);
    CHECK_EQ(model->fee(1, 3333), 0);
    CHECK_EQ(model->fee(1, 3334), 1);
    CHECK_EQ(model->fee(7, 9999), 20);
    CHECK_EQ(model->fee(0, 5000), 0);
}
