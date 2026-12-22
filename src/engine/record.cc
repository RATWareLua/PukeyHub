#include "engine/record.hh"

#include <algorithm>
#include <cstring>

#include "engine/layout.hh"
#include "platform/process_memory.hh"

namespace pukey::engine {
namespace {

using platform::read_or;

constexpr std::int32_t kMaxElements = 1024;

template <typename T>
std::vector<T> read_array(Address array) {
  const auto view = read_or<ArrayView>(array, {});
  if (view.data == 0 || view.count <= 0 || view.count > kMaxElements) return {};
  std::vector<T> items(static_cast<std::size_t>(view.count));
  if (!platform::read_bytes(view.data, items.data(), items.size() * sizeof(T))) return {};
  return items;
}

// Removed elements of a TMap stay in the array, the live ones are marked in a bitmap.
class LiveSlots {
 public:
  explicit LiveSlots(Address map) : count_(read_or<std::int32_t>(map + layout::kMapBitCount, 0)) {
    const Address heap = read_or<Address>(map + layout::kMapBitsHeap, 0);
    bits_ = heap != 0 ? heap : map + layout::kMapBitsInline;
  }
  [[nodiscard]] bool contains(std::int32_t slot) const {
    if (slot >= count_) return false;
    const auto word = read_or<std::uint32_t>(bits_ + static_cast<Address>(slot / 32) * 4, 0);
    return ((word >> (slot % 32)) & 1U) != 0;
  }

 private:
  std::int32_t count_;
  Address bits_ = 0;
};

// Calls visit(address of the key, address of the value) for every live element.
template <typename Visit>
void visit_map(Address data, const std::optional<Property>& property, Visit visit) {
  if (!property || property->type != "MapProperty") return;
  const Address map = data + static_cast<Address>(property->offset);
  const auto view = read_or<ArrayView>(map, {});
  const auto value_offset = read_or<std::uint32_t>(property->address + layout::kMapValueOffset, 0);
  const auto stride = read_or<std::uint32_t>(property->address + layout::kMapStride, 0);
  if (view.data == 0 || stride == 0) return;
  const LiveSlots live(map);
  const std::int32_t count = std::clamp(view.count, 0, kMaxElements);
  for (std::int32_t i = 0; i < count; ++i) {
    if (!live.contains(i)) continue;
    const Address entry = view.data + static_cast<Address>(i) * stride;
    visit(entry, entry + value_offset);
  }
}

template <typename Key, typename Convert>
auto read_map(Address data, const std::optional<Property>& property, Convert convert) {
  std::map<decltype(convert(Key{})), int> result;
  visit_map(data, property, [&](Address key, Address value) {
    result[convert(read_or<Key>(key, {}))] = read_or<std::int32_t>(value, 0);
  });
  return result;
}

// The address of a field, only if its type in the game is the expected one: any other type gives an empty value.
Address typed(Address data, Address type, std::string_view field, std::string_view expected) {
  if (data == 0 || type == 0) return 0;
  const auto property = find_property(type, field);
  return property && property->type == expected ? data + static_cast<Address>(property->offset) : 0;
}

Address typed_array(Address data, Address type, std::string_view field, std::string_view expected) {
  if (data == 0 || type == 0) return 0;
  const auto property = find_property(type, field);
  if (!property || property->type != "ArrayProperty") return 0;
  const Address inner = read_or<Address>(property->address + layout::kPropertyExtraSecond, 0);
  return describe_property(inner).type == expected ? data + static_cast<Address>(property->offset) : 0;
}

struct BitField {
  Address byte = 0;
  std::uint8_t mask = 0;
};

BitField typed_bit(Address data, Address type, std::string_view field) {
  if (data == 0 || type == 0) return {};
  const auto property = find_property(type, field);
  if (!property || property->type != "BoolProperty") return {};
  const auto extra = read_or<std::uint32_t>(property->address + layout::kPropertyExtra, 0);
  return {data + static_cast<Address>(property->offset) + ((extra >> 8) & 0xFFU),
          static_cast<std::uint8_t>((extra >> 16) & 0xFFU)};
}

template <typename T>
bool store(Address address, const T& value) {
  if (address == 0) return false;
  std::memcpy(reinterpret_cast<void*>(address), &value, sizeof(T));
  return true;
}

}  // namespace

Address Record::address_of(std::string_view field) const {
  if (!valid()) return 0;
  const auto property = find_property(type_, field);
  return property ? data_ + static_cast<Address>(property->offset) : 0;
}

int Record::integer(std::string_view field) const {
  return read_or<std::int32_t>(typed(data_, type_, field, "IntProperty"), 0);
}

bool Record::boolean(std::string_view field) const {
  const BitField bit = typed_bit(data_, type_, field);
  return (read_or<std::uint8_t>(bit.byte, 0) & bit.mask) != 0;
}

std::string Record::text(std::string_view field) const {
  const Address address = typed(data_, type_, field, "TextProperty");
  return address == 0 ? std::string{} : read_text(address);
}

Address Record::object(std::string_view field) const {
  return read_or<Address>(typed(data_, type_, field, "ObjectProperty"), 0);
}

Address Record::weak_object(std::string_view field) const {
  return resolve(read_or<WeakPointer>(typed(data_, type_, field, "WeakObjectProperty"), {}));
}

std::vector<Address> Record::objects(std::string_view field) const {
  return read_array<Address>(typed_array(data_, type_, field, "ObjectProperty"));
}

std::vector<int> Record::integers(std::string_view field) const {
  return read_array<int>(typed_array(data_, type_, field, "IntProperty"));
}

std::vector<std::string> Record::names(std::string_view field) const {
  std::vector<std::string> result;
  for (const Name name : read_array<Name>(typed_array(data_, type_, field, "NameProperty"))) result.push_back(to_string(name));
  return result;
}

std::map<int, int> Record::integer_map(std::string_view field) const {
  if (!valid()) return {};
  return read_map<std::int32_t>(data_, find_property(type_, field), [](std::int32_t key) { return key; });
}

std::map<std::string, int> Record::name_map(std::string_view field) const {
  if (!valid()) return {};
  return read_map<Name>(data_, find_property(type_, field), [](Name key) { return to_string(key); });
}

std::vector<std::pair<std::string, Name>> Record::enum_map(std::string_view field) const {
  if (!valid()) return {};
  const auto property = find_property(type_, field);
  if (!property || property->type != "MapProperty") return {};
  const Address key = read_or<Address>(property->address + layout::kPropertyExtra, 0);
  const Address value = read_or<Address>(property->address + layout::kPropertyExtraSecond, 0);
  if (describe_property(key).type != "EnumProperty" || describe_property(value).type != "NameProperty") return {};
  const Address type = read_or<Address>(key + layout::kPropertyExtraSecond, 0);
  std::vector<std::pair<std::string, Name>> result;
  visit_map(data_, property, [&](Address number, Address name) {
    result.emplace_back(enum_name(type, read_or<std::uint8_t>(number, 0)), read_or<Name>(name, {}));
  });
  return result;
}

Address Record::name_pairs(std::string_view field, std::string_view first, std::string_view second) const {
  const Address array = typed_array(data_, type_, field, "StructProperty");
  if (array == 0) return 0;
  const Address element = read_or<Address>(find_property(type_, field)->address + layout::kPropertyExtraSecond, 0);
  const Address pair = read_or<Address>(element + layout::kPropertyExtra, 0);
  const auto is_name_at = [&](std::string_view name, std::int32_t offset) {
    const auto property = find_property(pair, name);
    return property && property->type == "NameProperty" && property->offset == offset;
  };
  constexpr auto kNameSize = static_cast<std::int32_t>(sizeof(Name));
  const bool fits = describe_property(element).size == 2 * kNameSize && is_name_at(first, 0) && is_name_at(second, kNameSize);
  return fits ? array : 0;
}

Record Record::structure(std::string_view field) const {
  const Address address = typed(data_, type_, field, "StructProperty");
  if (address == 0) return {0, 0};
  return {address, read_or<Address>(find_property(type_, field)->address + layout::kPropertyExtra, 0)};
}

Record Record::instanced(std::string_view field) const {
  struct Contents {
    Address type = 0;
    Address memory = 0;
  };
  const auto contents = read_or<Contents>(typed(data_, type_, field, "StructProperty"), {});
  return {contents.memory, contents.type};
}

std::string Record::soft_name(std::string_view field) const {
  constexpr std::size_t kWeakPointerSize = 8;  // TSoftObjectPtr: a weak reference, then a path
  struct Path {
    Name package;
    Name asset;
  };
  const Address reference = typed(data_, type_, field, "SoftObjectProperty");
  const Address path = reference != 0 ? reference + kWeakPointerSize : typed(data_, type_, field, "StructProperty");
  return path == 0 ? std::string{} : to_string(read_or<Path>(path, {}).asset);
}

bool Record::set_integer(std::string_view field, int value) const {
  return store<std::int32_t>(typed(data_, type_, field, "IntProperty"), value);
}

bool Record::set_boolean(std::string_view field, bool value) const {
  const BitField bit = typed_bit(data_, type_, field);
  const auto rest = static_cast<std::uint8_t>(read_or<std::uint8_t>(bit.byte, 0) & ~bit.mask);
  return store<std::uint8_t>(bit.byte, value ? static_cast<std::uint8_t>(rest | bit.mask) : rest);
}

bool Record::set_object(std::string_view field, Address value) const {
  return store<Address>(typed(data_, type_, field, "ObjectProperty"), value);
}

bool Record::set_class(std::string_view field, Address type) const {
  return store<Address>(typed(data_, type_, field, "ClassProperty"), type);
}

}  // namespace pukey::engine
