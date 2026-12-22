// ix_check.hpp: deterministic fail-fast checks for C++17/20/23.
// Compilers: MSVC (cl), Clang and clang-cl. MSVC: build with /utf-8 (the comments are UTF-8).
//
// Copy it into a project only if the project has no CHECK/ASSERT of its own
// (absl CHECK, Chromium CHECK, LLVM assert/report_fatal_error and the like).
// Rename the IX_ prefix for the project.
//
//   IX_CHECK(cond)            checked ALWAYS (in release too). For invariants whose violation
//                               corrupts data or memory.
//   IX_CHECK_MSG(cond, msg)   the same with an explanation (a string literal / const char*).
//   IX_CHECK_EQ/NE/LT/LE/GT/GE(a, b)  prints both values on failure (integers, enum, bool,
//                               pointers, strings; other types as "<?>").
//   IX_DCHECK(cond)           only in debug (NDEBUG is not defined), but the expression is
//                               always compiled, so it does not rot.
//   IX_UNREACHABLE()          an unreachable branch: aborts, and is NOT undefined behaviour.
//   ix::checked_add/sub/mul   arithmetic without overflow: std::optional<T>, constexpr.
//
// What happens on failure:
//   1) one line "file:line: func: CHECK failed: ..." is put together in a buffer on the stack,
//      without printf, iostream or allocations (the heap may be corrupted already);
//   2) the line is written with ONE low-level call to descriptor 2 (_write / write), past the
//      FILE lock of stderr, so a thread that holds stderr/stdout cannot delay the crash.
//      Buffered stdout output is not flushed;
//   3) immediate termination: __fastfail on Windows (MSVC, clang-cl), without SEH handlers and
//      dialogs, exit code 0xC0000409; std::abort() elsewhere (Linux and others: SIGABRT and a
//      core dump as the system is set up). On Android the stderr of an application usually leads
//      nowhere, so the same text also goes to android_set_abort_message: it ends up in logcat
//      and in the tombstone (a libc function, no heap and no liblog).
// The only thing that can delay step 2 is a blocked stderr channel itself (say, a pipe that nobody
// reads). If termination has to be unconditional, define IX_CHECK_NO_MESSAGE=1: no message is
// written, the place of the crash is taken from the dump.
#ifndef IX_CHECK_HPP_
#define IX_CHECK_HPP_

#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <optional>
#include <string_view>
#include <system_error>
#include <type_traits>
#if defined(_WIN32)
#include <io.h>  // _write: low-level CRT output without the FILE lock
#else
#include <unistd.h>  // write; ix-lint: allow osapi — one write() on the way to termination
#endif
#if defined(_WIN32) && defined(_MSC_VER)
#include <intrin.h>  // __fastfail
#endif
#if defined(__ANDROID__)
#include <android/api-level.h>  // ix-lint: allow osapi — the API level for the check below
#if __ANDROID_API__ >= 21
#include <android/set_abort_message.h>  // ix-lint: allow osapi — text of the crash for logcat and the tombstone
#define IX_INTERNAL_ANDROID_ABORT_MESSAGE 1
#endif
#endif
#ifndef IX_INTERNAL_ANDROID_ABORT_MESSAGE
#define IX_INTERNAL_ANDROID_ABORT_MESSAGE 0
#endif

#ifndef IX_CHECK_NO_MESSAGE
#define IX_CHECK_NO_MESSAGE 0
#endif

// clang-cl defines both __clang__ and _MSC_VER: it takes the Clang branch.
#if defined(__clang__) || defined(__GNUC__)
#define IX_INTERNAL_COLD __attribute__((cold, noinline))
#define IX_INTERNAL_LIKELY(x) __builtin_expect(!!(x), 1)
#define IX_INTERNAL_FUNC __PRETTY_FUNCTION__
#elif defined(_MSC_VER)
#define IX_INTERNAL_COLD __declspec(noinline)
#define IX_INTERNAL_LIKELY(x) (x)
#define IX_INTERNAL_FUNC __FUNCSIG__
#else
#define IX_INTERNAL_COLD
#define IX_INTERNAL_LIKELY(x) (x)
#define IX_INTERNAL_FUNC __func__
#endif

// Clang has built-in overflow checks; MSVC gets a portable implementation.
// IX_FORCE_PORTABLE forces the portable branch (for tests with Clang).
#if (defined(__clang__) || defined(__GNUC__)) && !defined(IX_FORCE_PORTABLE)
#define IX_INTERNAL_HAS_OVERFLOW_BUILTINS 1
#endif

namespace ix {

#ifdef NDEBUG
inline constexpr bool kDcheckEnabled = false;
#else
inline constexpr bool kDcheckEnabled = true;
#endif

namespace internal {

// Message buffer on the stack: fixed size, cut off when full.
class MessageBuffer {
 public:
  void Put(std::string_view text) noexcept {
    for (const char c : text) {  // bound: length of text
      if (size_ >= kCapacity) return;
      data_[size_++] = c;
    }
  }

  template <typename T>
  void PutValue(const T& value) noexcept {
    using D = std::remove_cv_t<std::remove_reference_t<T>>;
    if constexpr (std::is_same_v<D, bool>) {
      Put(value ? "true" : "false");
    } else if constexpr (std::is_enum_v<D>) {
      PutNumber(static_cast<std::underlying_type_t<D>>(value));
    } else if constexpr (std::is_integral_v<D>) {
      PutNumber(value);
    } else if constexpr (std::is_floating_point_v<D>) {
#if defined(__cpp_lib_to_chars) && __cpp_lib_to_chars >= 201611L
      PutNumber(value);
#else
      Put("<float>");
#endif
    } else if constexpr (std::is_null_pointer_v<D>) {
      Put("nullptr");
    } else if constexpr (std::is_same_v<D, const char*> || std::is_same_v<D, char*>) {
      if (value == nullptr) {
        Put("nullptr");
      } else {
        Put("\"");
        Put(std::string_view(value));
        Put("\"");
      }
    } else if constexpr (std::is_array_v<D> || std::is_convertible_v<const D&, std::string_view>) {
      if constexpr (std::is_convertible_v<const D&, std::string_view>) {
        Put("\"");
        Put(std::string_view(value));
        Put("\"");
      } else {
        Put("<array>");
      }
    } else if constexpr (std::is_pointer_v<D> && !std::is_function_v<std::remove_pointer_t<D>>) {
      Put("0x");
      PutNumber(reinterpret_cast<std::uintptr_t>(static_cast<const volatile void*>(value)), 16);
    } else {
      Put("<?>");
    }
  }

  template <typename N>
  void PutNumber(N number, int base = 10) noexcept {
    char digits[64];
    std::to_chars_result result{};
    if constexpr (std::is_floating_point_v<N>) {
      (void)base;
      result = std::to_chars(digits, digits + sizeof(digits), number);
    } else {
      result = std::to_chars(digits, digits + sizeof(digits), number, base);
    }
    if (result.ec == std::errc{}) Put(std::string_view(digits, static_cast<std::size_t>(result.ptr - digits)));
  }

  // The line always ends with '\n', even if the text is cut off.
  void Finish() noexcept { data_[size_++] = '\n'; }
  // After Finish: the same text without '\n' as a C string (for android_set_abort_message).
  const char* CStringWithoutNewline() noexcept {
    data_[size_ - 1] = '\0';
    return data_;
  }
  const char* data() const noexcept { return data_; }
  std::size_t size() const noexcept { return size_; }

 private:
  static constexpr std::size_t kCapacity = 1023;  // + 1 byte for '\n'
  char data_[kCapacity + 1] = {};
  std::size_t size_ = 0;
};

inline void WriteToStderr(const char* data, std::size_t size) noexcept {
#if defined(_WIN32)
  (void)_write(2, data, static_cast<unsigned>(size));
#else
  for (int attempt = 0; attempt < 8 && size > 0; ++attempt) {  // bound: at most 8 partial writes
    const ssize_t written = ::write(2, data, size);
    if (written <= 0) return;
    data += written;
    size -= static_cast<std::size_t>(written);
  }
#endif
}

[[noreturn]] inline void Terminate() noexcept {
#if defined(_WIN32) && defined(_MSC_VER)
  __fastfail(7);  // FAST_FAIL_FATAL_APP_EXIT: past the SEH handlers; exit code 0xC0000409
#endif
  std::abort();
}

[[noreturn]] IX_INTERNAL_COLD inline void CheckFailed(const char* file, int line,
                                                      const char* func,
                                                      const char* what,
                                                      const char* detail) noexcept {
#if !IX_CHECK_NO_MESSAGE
  MessageBuffer message;
  message.Put(file != nullptr ? file : "?");
  message.Put(":");
  message.PutNumber(line);
  message.Put(": ");
  message.Put(func != nullptr ? func : "?");
  message.Put(": CHECK failed: ");
  message.Put(what != nullptr ? what : "?");
  if (detail != nullptr && detail[0] != '\0') {
    message.Put(" - ");
    message.Put(detail);
  }
  message.Finish();
  WriteToStderr(message.data(), message.size());
#if IX_INTERNAL_ANDROID_ABORT_MESSAGE
  android_set_abort_message(message.CStringWithoutNewline());
#endif
#else
  (void)file, (void)line, (void)func, (void)what, (void)detail;
#endif
  Terminate();
}

template <typename A, typename B>
[[noreturn]] IX_INTERNAL_COLD void CheckOpFailed(const char* file, int line, const char* func,
                                                 const char* what, const A& a,
                                                 const B& b) noexcept {
#if !IX_CHECK_NO_MESSAGE
  MessageBuffer detail;
  detail.Put("(");
  detail.PutValue(a);
  detail.Put(" vs ");
  detail.PutValue(b);
  detail.Put(")");
  // CheckFailed expects a C string: MessageBuffer is zeroed when created, '\0' follows the text.
  CheckFailed(file, line, func, what, detail.data());
#else
  (void)a, (void)b;
  CheckFailed(file, line, func, what, "");
#endif
}

template <typename T>
constexpr void RequireCheckedInteger() noexcept {
  static_assert(std::is_integral_v<T> && !std::is_same_v<T, bool>,
                "ix::checked_* works with integer types only");
}

}  // namespace internal

// Overflow gives std::nullopt. Both operands are of the same integer type.
template <typename T>
[[nodiscard]] constexpr std::optional<T> checked_add(T a, T b) noexcept {
  internal::RequireCheckedInteger<T>();
#ifdef IX_INTERNAL_HAS_OVERFLOW_BUILTINS
  T result{};
  if (__builtin_add_overflow(a, b, &result)) return std::nullopt;
  return result;
#else
  using L = std::numeric_limits<T>;
  if constexpr (std::is_signed_v<T>) {
    if ((b > 0 && a > L::max() - b) || (b < 0 && a < L::min() - b)) return std::nullopt;
  } else {
    if (a > L::max() - b) return std::nullopt;
  }
  return static_cast<T>(a + b);
#endif
}

template <typename T>
[[nodiscard]] constexpr std::optional<T> checked_sub(T a, T b) noexcept {
  internal::RequireCheckedInteger<T>();
#ifdef IX_INTERNAL_HAS_OVERFLOW_BUILTINS
  T result{};
  if (__builtin_sub_overflow(a, b, &result)) return std::nullopt;
  return result;
#else
  using L = std::numeric_limits<T>;
  if constexpr (std::is_signed_v<T>) {
    if ((b < 0 && a > L::max() + b) || (b > 0 && a < L::min() + b)) return std::nullopt;
  } else {
    if (a < b) return std::nullopt;
  }
  return static_cast<T>(a - b);
#endif
}

template <typename T>
[[nodiscard]] constexpr std::optional<T> checked_mul(T a, T b) noexcept {
  internal::RequireCheckedInteger<T>();
#ifdef IX_INTERNAL_HAS_OVERFLOW_BUILTINS
  T result{};
  if (__builtin_mul_overflow(a, b, &result)) return std::nullopt;
  return result;
#else
  using L = std::numeric_limits<T>;
  if constexpr (std::is_signed_v<T>) {
    // CERT INT32-C: a check by signs without a wider type.
    if (a > 0) {
      if (b > 0) {
        if (a > L::max() / b) return std::nullopt;
      } else if (b < L::min() / a) {
        return std::nullopt;
      }
    } else if (a < 0) {
      if (b > 0) {
        if (a < L::min() / b) return std::nullopt;
      } else if (b < 0 && a < L::max() / b) {
        return std::nullopt;
      }
    }
  } else {
    if (a != 0 && b > L::max() / a) return std::nullopt;
  }
  return static_cast<T>(a * b);
#endif
}

}  // namespace ix

#define IX_CHECK(cond)                                                              \
  do {                                                                              \
    if (!IX_INTERNAL_LIKELY(cond))                                                  \
      ::ix::internal::CheckFailed(__FILE__, __LINE__, IX_INTERNAL_FUNC, #cond, ""); \
  } while (false)

#define IX_CHECK_MSG(cond, msg)                                                        \
  do {                                                                                 \
    if (!IX_INTERNAL_LIKELY(cond))                                                     \
      ::ix::internal::CheckFailed(__FILE__, __LINE__, IX_INTERNAL_FUNC, #cond, (msg)); \
  } while (false)

#define IX_INTERNAL_CHECK_OP(a, b, op)                                                \
  do {                                                                                \
    const auto& ix_internal_a = (a);                                                  \
    const auto& ix_internal_b = (b);                                                  \
    if (!IX_INTERNAL_LIKELY(ix_internal_a op ix_internal_b))                          \
      ::ix::internal::CheckOpFailed(__FILE__, __LINE__, IX_INTERNAL_FUNC,             \
                                    #a " " #op " " #b, ix_internal_a, ix_internal_b); \
  } while (false)

#define IX_CHECK_EQ(a, b) IX_INTERNAL_CHECK_OP(a, b, ==)
#define IX_CHECK_NE(a, b) IX_INTERNAL_CHECK_OP(a, b, !=)
#define IX_CHECK_LT(a, b) IX_INTERNAL_CHECK_OP(a, b, <)
#define IX_CHECK_LE(a, b) IX_INTERNAL_CHECK_OP(a, b, <=)
#define IX_CHECK_GT(a, b) IX_INTERNAL_CHECK_OP(a, b, >)
#define IX_CHECK_GE(a, b) IX_INTERNAL_CHECK_OP(a, b, >=)

#define IX_DCHECK(cond)                                                             \
  do {                                                                              \
    if (::ix::kDcheckEnabled && !(cond))                                            \
      ::ix::internal::CheckFailed(__FILE__, __LINE__, IX_INTERNAL_FUNC, #cond, ""); \
  } while (false)

#define IX_UNREACHABLE() \
  ::ix::internal::CheckFailed(__FILE__, __LINE__, IX_INTERNAL_FUNC, "unreachable", "")

#endif  // IX_CHECK_HPP_
