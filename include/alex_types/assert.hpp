#pragma once
#include <source_location>

#ifndef ALEX_TYPES_ENABLE_ASSERTS
#ifndef NDEBUG
#define ALEX_TYPES_ENABLE_ASSERTS true
#else
#define ALEX_TYPES_ENABLE_ASSERTS false
#endif
#endif

namespace alex::detail {
inline auto assert_triggered_during_constant_evaluation() -> void {}
} // namespace alex::detail

#ifndef ALEX_TYPES_ASSERT_HANDLER
/**
 * assert handler is based on c libs to not pollute every header with std
 * formatter.
 */
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace alex::detail {
[[noreturn]]
inline constexpr auto default_assert_handler(std::source_location location,
                                             const char *check,
                                             const char *msg) {

  std::fprintf(stderr, "%s:%u: (%s) assertion [%s] failed: %s\n",
               location.file_name(),
               static_cast<std::uint32_t>(location.line()),
               location.function_name(), check, msg);
  std::abort();
}
} // namespace alex::detail

#define ALEX_TYPES_ASSERT_HANDLER(LOCATION, CHECK, MSG)                        \
  alex::detail::default_assert_handler(LOCATION, CHECK, MSG)
#endif

#if ALEX_TYPES_ENABLE_ASSERTS
#define ALEX_TYPES_ASSERT(CHECK, MSG)                                          \
  do {                                                                         \
    if (!(CHECK)) {                                                            \
      if consteval {                                                           \
        alex::detail::assert_triggered_during_constant_evaluation();           \
      }                                                                        \
                                                                               \
      ALEX_TYPES_ASSERT_HANDLER(std::source_location::current(), #CHECK, MSG); \
    }                                                                          \
  } while (0)

#else
#define ALEX_TYPES_ASSERT(CHECK, MSG) static_cast<void>(0)
#endif
