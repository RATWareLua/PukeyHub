#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "i18n/problem.hh"

namespace pukey::engine {

using Address = std::uintptr_t;

struct Name {
  std::uint32_t index = 0;
  std::uint32_t number = 0;
  friend bool operator==(const Name&, const Name&) = default;
};

struct ArrayView {
  Address data = 0;
  std::int32_t count = 0;
  std::int32_t capacity = 0;
};

struct Property {
  std::string name;
  std::string type;  // "IntProperty", "ArrayProperty", ...
  Address address = 0;
  std::int32_t offset = 0;
  std::int32_t size = 0;
};

// Everything below is called from the game thread: the garbage collector cannot run there in the middle of a read.
[[nodiscard]] std::string to_string(Name name);
[[nodiscard]] std::string object_name(Address object);
// "ToiletMirror", without the name of the enumeration; an unknown value gives its number.
[[nodiscard]] std::string enum_name(Address enum_type, std::int64_t value);
[[nodiscard]] std::string class_name(Address object);
[[nodiscard]] Address class_of(Address object);
[[nodiscard]] Address outer_of(Address object);
// A reference to an object that may be kept between ticks: checking it does not read the object.
struct Handle {
  Address object = 0;
  std::uint32_t index = 0;
};
struct WeakPointer {
  std::uint32_t index = 0;
  std::uint32_t serial = 0;
};
[[nodiscard]] Address resolve(WeakPointer pointer);  // 0 if the object is gone
[[nodiscard]] Handle handle_of(Address object);
[[nodiscard]] bool is_alive(Handle handle);
[[nodiscard]] bool is_a(Address object, std::string_view class_name);

[[nodiscard]] bool inherits_from(Address type, Address base);
[[nodiscard]] Address find_class(std::string_view name);
// Live objects of the class and of its descendants, without default objects.
[[nodiscard]] std::vector<Address> find_objects(Address wanted_class);
[[nodiscard]] Address find_first(std::string_view class_name);

[[nodiscard]] const std::vector<Property>& properties_of(Address struct_type);
[[nodiscard]] std::optional<Property> find_property(Address struct_type, std::string_view name);
[[nodiscard]] Property describe_property(Address property);

[[nodiscard]] Address find_function(Address class_type, std::string_view name);
[[nodiscard]] Address default_object(Address class_type);
void process_event(Address object, Address function, void* parameters);

[[nodiscard]] std::string read_string(Address string);
[[nodiscard]] std::string read_text(Address text);

// Returns an empty string on success, otherwise the reason why the hub cannot work.
[[nodiscard]] i18n::Problem attach();

}  // namespace pukey::engine
