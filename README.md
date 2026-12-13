# alex_types

**Fixed-capacity, zero-allocation containers for C++23.**
Header-only, `constexpr`, exception-free. Everything lives inline: on the stack, inside your structs, or in static storage.

<!-- TODO badges: C++23 · header-only · MIT · CI (ASan + UBSan) -->

```cpp
alex::inline_vector<64, Particle>  particles;   // std::vector,  without the heap
alex::inline_string<32>            name;        // std::string,  without the heap
alex::tagged_union<Move, Attack>   command;     // std::variant, with match() and pointer-returning access
```

---

## 30-second tour

```cpp
#include <alex_types/inline_string.hpp>
#include <alex_types/inline_string_formatter.hpp>
#include <alex_types/inline_vector.hpp>
#include <alex_types/tagged_union.hpp>
#include <print>

struct Move   { int dx, dy; };
struct Attack { alex::inline_string<16> target; };
using Command = alex::tagged_union<Move, Attack>;

int main() {
  // 8 commands, stored inline. No allocator involved, ever.
  auto queue = alex::inline_vector<8, Command>{};

  if (auto *c = queue.emplace()) (void)c->emplace<Move>(1, 0);
  if (auto *c = queue.emplace()) (void)c->emplace<Attack>(alex::inline_string<16>("orc"));

  for (const auto &cmd : queue)
    cmd.match([](const Move &m)   { std::println("move {} {}", m.dx, m.dy); },
              [](const Attack &a) { std::println("attack {}", a.target); });
}
```

The same code runs at compile time:

```cpp
static_assert([] {
  auto queue = alex::inline_vector<8, Command>{};
  if (auto *c = queue.emplace()) (void)c->emplace<Move>(1, 0);
  if (auto *c = queue.emplace()) (void)c->emplace<Attack>(alex::inline_string<16>("orc"));

  auto score = 0;
  for (const auto &cmd : queue)
    score += cmd.match([](const Move &m)   { return m.dx + m.dy; },
                       [](const Attack &a) { return static_cast<int>(a.target.length()); });
  return score;
}() == 4);
```

---

## Guarantees

| Type                  | Heap allocations | `constexpr` | Exceptions | When it can't fit                               | Instead of     |
|-----------------------|------------------|-------------|------------|--------------------------------------------------|----------------|
| `inline_vector<N, T>` | never            | yes         | never      | `put` / `emplace` return `nullptr`               | `std::vector`  |
| `inline_string<N>`    | never            | yes         | never      | `try_set` truncates and returns `false`          | `std::string`  |
| `tagged_union<Ts...>` | never            | yes         | never      | n/a. Visiting an empty union asserts             | `std::variant` |

Capacity is part of the type. Running out of space is an ordinary result you check, not an error path.

---

## Types

### `inline_vector<N, T>`

A vector with storage for `N` elements inside the object. Elements are constructed only when inserted and destroyed when removed or reset, so `T` does not need a default constructor.

```cpp
auto ids = alex::inline_vector<4, int>{};

if (ids.put(10) == nullptr) { /* full */ }
(void)ids.put(20);
(void)ids.emplace_at(0, 5);           // insert at the front: {5, 10, 20}

if (const int *second = ids.peek(1))  // bounds-checked: nullptr when out of range
  use(*second);

ids.pop();                            // {5, 10}
for (int id : ids) use(id);           // contiguous, plain pointers as iterators
```

- `put`, `emplace` and `emplace_at` are `[[nodiscard]]` and return a pointer to the new element, or `nullptr` when full.
- `peek`, `first` and `last` return `nullptr` instead of invoking UB.
- Trivially destructible when `T` is.

### `inline_string<N>`

A null-terminated string in a `char[N]` buffer. It holds up to `N - 1` characters.

**Compile-time strings.** Concatenation computes the result's capacity in the type:

```cpp
inline constexpr auto home     = alex::inline_string("/usr/bob/");
inline constexpr auto projects = home + "projects/";   // inline_string<19>, built at compile time

static_assert(projects == std::string_view("/usr/bob/projects/"));
```

**Fixed-size fields in your structs.** No pointer chasing, and `sizeof(Person)` is known:

```cpp
struct Person {
  alex::inline_string<64> name{"?"};
  int age{0};
};

auto make_person(std::string_view name, int age) -> std::optional<Person> {
  auto person = Person{};
  if (!person.name.try_set(name)) {
    return std::nullopt;               // name did not fit
  }
  person.age = age;
  return person;
}
```

- Literal constructors are `consteval`, so an unterminated literal fails to compile.
- `view()` gives you a `std::string_view`, and `c_str()` gives you a C string for C APIs.
- Works with `std::format` / `std::println` via `<alex_types/inline_string_formatter.hpp>`.

### `tagged_union<Ts...>`

A discriminated union with pointer-based access and pattern matching.

```cpp
struct Building {};
struct Vehicle { int wheels{0}; };
using Object = alex::tagged_union<Building, Vehicle>;

auto object = Object{};                // starts empty
(void)object.emplace<Vehicle>(4);

if (Vehicle *v = object.peek<Vehicle>())   // nullptr if it holds something else
  v->wheels = 6;

const auto description = object.match(
    [](const Vehicle &v) { return std::format("vehicle with {} wheels", v.wheels); },
    [](const Building &) { return std::string("building"); });
```

- `peek<T>()` / `peek<I>()` return `T*`, so there's no `bad_variant_access`.
- `visit` / `match` dispatch through a static jump table. All overloads must return the same type, and this is checked at compile time.
- Every type must be unique, checked at compile time.
- Copy and move are conditionally available, and move is `noexcept` when every `Ts` is.

---

## Design choices

**No exceptions.** Every fallible operation reports failure in its return value (`nullptr` or `false`). That makes the library usable with `-fno-exceptions`, and the failure path is visible at the call site.

**Dangling access is a compile error.** Accessors are deleted on rvalues, so you can't take a pointer into a temporary:

```cpp
auto make_ids() -> alex::inline_vector<4, int>;

auto *p = make_ids().peek(0);   // error: use of deleted function 'peek(index_t) &&'
```

**Asserts are yours to control.** Contract violations, like popping an empty vector or visiting an empty union, go through one macro:

```cmake
# AUTO (default) follows NDEBUG, or force ON / OFF
set(ALEX_TYPES_ASSERTS ON)
```

```cpp
// Route failures into your own logging/crash handler (define before including any alex header)
#define ALEX_TYPES_ASSERT_HANDLER(location, check, msg) my_engine::panic(location, check, msg)
```

The default handler uses only `<cstdio>`, so including a header doesn't pull in `<format>` or `<iostream>`.

---

## Proof

### Memory layout

<!-- TODO: generate this table from a test so it can't go stale -->

| Type                              | `sizeof` (x86-64, GCC 16) |
|-----------------------------------|---------------------------|
| `inline_vector<16, int>`          | 72                        |
| `inline_vector<4, std::uint8_t>`  | 16                        |
| `inline_string<32>`               | 32                        |
| `tagged_union<int, float>`        | 16                        |

### Zero allocations, verified

<!-- TODO: add a test that replaces global operator new/delete with counting versions
     and asserts the count stays 0 across the whole test suite. Link it here. -->

### Benchmarks

<!-- TODO: nanobench / Google Benchmark vs std::vector, std::string, std::variant.
     State the compiler, flags and CPU. One chart is enough. -->

### Tested with sanitizers

The unit tests run under AddressSanitizer and use an instrumented type to check that every construction has a matching destruction. See [`test/unit`](test/unit).

<!-- TODO: Compiler Explorer links per type showing the generated code -->

---

## Install

Header-only. Requires C++23.

**CMake FetchContent**

```cmake
include(FetchContent)
FetchContent_Declare(
  alex_types
  GIT_REPOSITORY https://github.com/thom9258/alex_types
  GIT_TAG        main
)
FetchContent_MakeAvailable(alex_types)

target_link_libraries(your_target PRIVATE alex_types::alex_types)
```

**Or copy** `include/alex_types/` into your project.

---

## Status

| Component                          | Status          |
|------------------------------------|-----------------|
| `inline_vector`                    | usable, tested  |
| `inline_string`                    | usable, tested  |
| `tagged_union`                     | usable, tested  |
| `strong_type`                      | in progress     |
| `inline_lookuptable` (sorted, O(log n) find) | in progress |
| `inline_generational_vector`       | in progress     |

## License

MIT. See [LICENSE.txt](LICENSE.txt).
