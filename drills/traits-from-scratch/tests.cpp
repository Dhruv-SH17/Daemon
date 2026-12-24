#include "solution.hpp"
#include "harness.hpp"
#include <map>
#include <memory>

#define CHECK_TYPE(a, ...) CHECK_MSG((std::is_same_v<a, __VA_ARGS__>), #a " should be " #__VA_ARGS__)

SAMPLE("is_same_v and is_pointer_v") {
    CHECK((my::is_same_v<int, int>));
    CHECK((!my::is_same_v<int, const int>));
    CHECK((!my::is_same_v<int, int&>));
    CHECK(my::is_pointer_v<int*>);
    CHECK(!my::is_pointer_v<int>);
}

SAMPLE("remove_reference_t") {
    CHECK_TYPE(my::remove_reference_t<int>, int);
    CHECK_TYPE(my::remove_reference_t<int&>, int);
    CHECK_TYPE(my::remove_reference_t<int&&>, int);
    CHECK_TYPE(my::remove_reference_t<const int&>, const int);
}

SAMPLE("is_specialisation_of_v") {
    CHECK((my::is_specialisation_of_v<std::vector<int>, std::vector>));
    CHECK((!my::is_specialisation_of_v<std::map<int, int>, std::vector>));
    CHECK((my::is_specialisation_of_v<std::map<int, int>, std::map>));
    CHECK((!my::is_specialisation_of_v<int, std::vector>));
}

TEST("const pointers are pointers") {
    CHECK(my::is_pointer_v<int* const>);
    CHECK(my::is_pointer_v<const int*>);
    CHECK(my::is_pointer_v<int**>);
    CHECK(!my::is_pointer_v<int*&>);
    CHECK(!my::is_pointer_v<int[3]>);
}

TEST("remove_const_t is only top-level") {
    CHECK_TYPE(my::remove_const_t<const int>, int);
    CHECK_TYPE(my::remove_const_t<int>, int);
    CHECK_TYPE(my::remove_const_t<const int*>, const int*);
    CHECK_TYPE(my::remove_const_t<int* const>, int*);
    CHECK_TYPE(my::remove_const_t<const int&>, const int&);
}

TEST("conditional_t") {
    CHECK((std::is_same_v<my::conditional_t<true, int, char>, int>));
    CHECK((std::is_same_v<my::conditional_t<false, int, char>, char>));
}

TEST("specialisations with references, const and several arguments") {
    CHECK((!my::is_specialisation_of_v<std::vector<int>&, std::vector>));
    CHECK((!my::is_specialisation_of_v<const std::vector<int>, std::vector>));
    CHECK((my::is_specialisation_of_v<std::shared_ptr<int>, std::shared_ptr>));
    CHECK((!my::is_specialisation_of_v<std::shared_ptr<int>, std::unique_ptr>));
}
