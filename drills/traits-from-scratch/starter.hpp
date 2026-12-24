#pragma once

namespace my {

// TODO: these are only the general cases. Add the specialisations.
template <class A, class B> inline constexpr bool is_same_v = false;
template <class T> inline constexpr bool is_pointer_v = false;
template <class T, template <class...> class Template>
inline constexpr bool is_specialisation_of_v = false;

template <class T> struct remove_reference { using type = T; };
template <class T> using remove_reference_t = typename remove_reference<T>::type;

template <class T> struct remove_const { using type = T; };
template <class T> using remove_const_t = typename remove_const<T>::type;

template <bool C, class A, class B> struct conditional { using type = A; };
template <bool C, class A, class B> using conditional_t = typename conditional<C, A, B>::type;

}  // namespace my
