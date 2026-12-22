#pragma once
#include <cstddef>
#include <cstring>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include "engine/object.hh"

namespace pukey::engine {

// A call of a game function: parameters are placed at offsets from reflection, not at guessed ones.
//   Call(subsystem, "SetCoin").with("NewCoin", 50).run();
class Call {
 public:
  Call(Address object, std::string_view function);
  [[nodiscard]] static Call on_library(std::string_view class_name, std::string_view function);

  template <typename T>
  Call& with(std::string_view parameter, const T& value) {
    static_assert(std::is_trivially_copyable_v<T>);
    write(parameter, &value, sizeof(T));
    return *this;
  }
  Call& with_text(std::string_view parameter, std::string_view text);

  // false: this build of the game lacks the function or one of the parameters, and nothing was called.
  bool run();

  template <typename T>
  [[nodiscard]] T result(std::string_view parameter = "ReturnValue") const {
    T value{};
    read(parameter, &value, sizeof(T));
    return value;
  }

 private:
  void write(std::string_view parameter, const void* value, std::size_t size);
  void read(std::string_view parameter, void* value, std::size_t size) const;

  Address object_;
  Address function_;
  std::vector<std::byte> parameters_;
  std::vector<std::wstring> texts_;
  bool valid_ = false;
};

[[nodiscard]] Name make_name(std::string_view text);

}  // namespace pukey::engine
