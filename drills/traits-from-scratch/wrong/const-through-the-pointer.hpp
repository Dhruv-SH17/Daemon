#pragma once

namespace my {

template <class A, class B> inline constexpr bool is_same_v = false;
template <class A>          inline constexpr bool is_same_v<A, A> = true;

template <class T> inline constexpr bool is_pointer_v = false;
template <class T> inline constexpr bool is_pointer_v<T*> = true;
template <class T> inline constexpr bool is_pointer_v<T* const> = true;

template <class T, template <class...> class Template>
inline constexpr bool is_specialisation_of_v = false;
template <template <class...> class Template, class... Args>
inline constexpr bool is_specialisation_of_v<Template<Args...>, Template> = true;

// An alias can't be specialised, so the work is done in a struct.
template <class T> struct remove_reference      { using type = T; };
template <class T> struct remove_reference<T&>  { using type = T; };
template <class T> struct remove_reference<T&&> { using type = T; };
template <class T> using remove_reference_t = typename remove_reference<T>::type;

template <class T> struct remove_const          { using type = T; };
template <class T> struct remove_const<const T> { using type = T; };
template <class T> struct remove_const<const T*> { using type = T*; };
template <class T> using remove_const_t = typename remove_const<T>::type;

template <bool C, class A, class B> struct conditional              { using type = A; };
template <class A, class B>         struct conditional<false, A, B> { using type = B; };
template <bool C, class A, class B> using conditional_t = typename conditional<C, A, B>::type;

}  // namespace my
