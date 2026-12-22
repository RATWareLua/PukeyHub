#pragma once
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "engine/object.hh"

namespace pukey::engine {

// Fields of an object or a structure by name. A field that is missing or has another type reads as
// an empty value.
class Record {
 public:
  Record(Address data, Address type) : data_(data), type_(type) {}
  [[nodiscard]] static Record of(Address object) { return {object, object == 0 ? 0 : class_of(object)}; }

  [[nodiscard]] bool valid() const noexcept { return data_ != 0 && type_ != 0; }
  [[nodiscard]] Address address() const noexcept { return data_; }
  [[nodiscard]] Address address_of(std::string_view field) const;

  [[nodiscard]] int integer(std::string_view field) const;
  [[nodiscard]] bool boolean(std::string_view field) const;
  [[nodiscard]] std::string text(std::string_view field) const;
  [[nodiscard]] Address object(std::string_view field) const;
  [[nodiscard]] Address weak_object(std::string_view field) const;
  [[nodiscard]] std::vector<Address> objects(std::string_view field) const;
  [[nodiscard]] std::vector<int> integers(std::string_view field) const;
  [[nodiscard]] std::vector<std::string> names(std::string_view field) const;
  [[nodiscard]] std::map<int, int> integer_map(std::string_view field) const;
  [[nodiscard]] std::map<std::string, int> name_map(std::string_view field) const;
  // A map from an enumeration to names.
  [[nodiscard]] std::vector<std::pair<std::string, Name>> enum_map(std::string_view field) const;
  [[nodiscard]] Record structure(std::string_view field) const;
  [[nodiscard]] Record instanced(std::string_view field) const;  // what an FInstancedStruct holds
  [[nodiscard]] std::string soft_name(std::string_view field) const;  // name of the asset in a soft reference

  // The address of an array whose elements are exactly these two names, one right after the other; 0: it is not such.
  [[nodiscard]] Address name_pairs(std::string_view field, std::string_view first, std::string_view second) const;

  // Writing. false: no such field or it has another type, and nothing changed.
  [[nodiscard]] bool set_integer(std::string_view field, int value) const;
  [[nodiscard]] bool set_boolean(std::string_view field, bool value) const;
  [[nodiscard]] bool set_object(std::string_view field, Address value) const;
  [[nodiscard]] bool set_class(std::string_view field, Address type) const;

 private:
  Address data_;
  Address type_;
};

}  // namespace pukey::engine
