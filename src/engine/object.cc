#include "engine/object.hh"

#include <algorithm>
#include <array>
#include <format>
#include <unordered_map>

#include "engine/layout.hh"
#include "platform/process_memory.hh"
#include "platform/unicode.hh"

namespace pukey::engine {
namespace {

using platform::read_or;

constexpr int kMaxInheritance = 64;
constexpr int kMaxProperties = 1024;
constexpr int kMaxFunctions = 2048;
constexpr std::uint32_t kMaxObjects = 4'000'000;

struct Session {
  Address base = 0;
  std::unordered_map<std::uint32_t, std::string> names;
  std::unordered_map<std::string, Address> classes;
  std::unordered_map<Address, std::vector<Property>> properties;
};

// Touched by the game thread only, hence no locks.
Session& session() {
  static Session instance;
  return instance;
}

std::string load_name(std::uint32_t index) {
  const Address block =
      read_or<Address>(session().base + layout::kNamePoolRva + layout::kNameBlocks + (index >> 16) * 8ULL, 0);
  if (block == 0) return {};
  const Address entry = block + (index & 0xFFFFU) * 2ULL;
  const auto header = read_or<std::uint16_t>(entry, 0);
  const std::size_t length = header >> 6;
  if (length == 0) return {};
  if ((header & 1U) != 0) {
    std::wstring wide(length, L'\0');
    return platform::read_bytes(entry + 2, wide.data(), length * sizeof(wchar_t)) ? platform::to_utf8(wide)
                                                                                  : std::string{};
  }
  std::string narrow(length, '\0');
  return platform::read_bytes(entry + 2, narrow.data(), length) ? narrow : std::string{};
}

template <typename Visitor>
void for_each_object(Visitor&& visit) {
  const Address array = session().base + layout::kObjectArrayRva;
  const Address chunks = read_or<Address>(array, 0);
  const auto count = std::min(read_or<std::uint32_t>(array + layout::kObjectCount, 0), kMaxObjects);
  for (std::uint32_t first = 0; first < count; first += layout::kObjectsPerChunk) {
    const Address chunk_address = read_or<Address>(chunks + first / layout::kObjectsPerChunk * 8ULL, 0);
    const std::uint32_t in_chunk = std::min(layout::kObjectsPerChunk, count - first);
    for (std::uint32_t i = 0; i < in_chunk; ++i) {
      const auto object = read_or<Address>(chunk_address + i * layout::kObjectItemSize + layout::kObjectItemPointer, 0);
      if (object != 0 && !visit(object)) return;
    }
  }
}

// A cell of the object table, or 0 if the index is out of the table.
Address object_item(std::uint32_t index) {
  const Address array = session().base + layout::kObjectArrayRva;
  if (index >= read_or<std::uint32_t>(array + layout::kObjectCount, 0)) return 0;
  const Address chunk = read_or<Address>(read_or<Address>(array, 0) + index / layout::kObjectsPerChunk * 8ULL, 0);
  return chunk == 0 ? 0 : chunk + index % layout::kObjectsPerChunk * layout::kObjectItemSize;
}

bool inherits(Address type, Address wanted) {
  for (int depth = 0; type != 0 && depth < kMaxInheritance; ++depth) {
    if (type == wanted) return true;
    type = read_or<Address>(type + layout::kStructSuper, 0);
  }
  return false;
}

}  // namespace

std::string to_string(Name name) {
  auto& names = session().names;
  auto found = names.find(name.index);
  if (found == names.end()) found = names.emplace(name.index, load_name(name.index)).first;
  return name.number == 0 ? found->second : std::format("{}_{}", found->second, name.number - 1);
}

std::string object_name(Address object) {
  return object == 0 ? std::string{} : to_string(read_or<Name>(object + layout::kObjectName, {}));
}

Address class_of(Address object) { return read_or<Address>(object + layout::kObjectClass, 0); }
Address outer_of(Address object) { return read_or<Address>(object + layout::kObjectOuter, 0); }
Handle handle_of(Address object) { return {object, read_or<std::uint32_t>(object + layout::kObjectIndex, 0)}; }

bool is_alive(Handle handle) {
  return handle.object != 0 && read_or<Address>(object_item(handle.index) + layout::kObjectItemPointer, 0) == handle.object;
}

Address resolve(WeakPointer pointer) {
  if (pointer.serial == 0) return 0;
  const Address item = object_item(pointer.index);
  if (read_or<std::uint32_t>(item + layout::kObjectItemSerial, 0) != pointer.serial) return 0;
  return read_or<Address>(item + layout::kObjectItemPointer, 0);
}

std::string class_name(Address object) { return object_name(class_of(object)); }

std::string enum_name(Address enum_type, std::int64_t value) {
  constexpr std::int32_t kMaxValues = 512;
  struct Names {
    Address names;  // the lowest bit marks a static array
    Address values;
    std::int32_t count;
    std::int32_t unused;
  };
  const auto table = read_or<Names>(enum_type + layout::kEnumNames, {});
  for (std::int32_t i = 0; i < std::min(table.count, kMaxValues); ++i) {
    const auto offset = static_cast<Address>(i) * 8;
    if (read_or<std::int64_t>((table.values & ~Address{1}) + offset, -1) != value) continue;
    const std::string full = to_string(read_or<Name>((table.names & ~Address{1}) + offset, {}));
    const auto colon = full.rfind(':');
    return colon == std::string::npos ? full : full.substr(colon + 1);
  }
  return std::to_string(value);
}

bool is_a(Address object, std::string_view name) {
  const Address wanted = find_class(name);
  return wanted != 0 && object != 0 && inherits(class_of(object), wanted);
}

bool inherits_from(Address type, Address base) { return base != 0 && inherits(type, base); }

Address find_class(std::string_view name) {
  auto& classes = session().classes;
  const std::string key(name);
  if (const auto found = classes.find(key); found != classes.end() && object_name(found->second) == name) {
    return found->second;
  }
  Address result = 0;
  for_each_object([&](Address object) {
    const std::string meta = class_name(object);
    const bool is_type = meta == "Class" || meta == "ScriptStruct" || meta == "BlueprintGeneratedClass" ||
                         meta == "WidgetBlueprintGeneratedClass";
    if (is_type && object_name(object) == name) result = object;
    return result == 0;
  });
  if (result != 0) classes[key] = result;
  return result;
}

std::vector<Address> find_objects(Address wanted_class) {
  constexpr std::uint32_t kClassDefaultObjectFlag = 0x10;
  std::vector<Address> result;
  if (wanted_class == 0) return result;
  std::unordered_map<Address, bool> verdicts;
  for_each_object([&](Address object) {
    const Address type = class_of(object);
    auto verdict = verdicts.find(type);
    if (verdict == verdicts.end()) verdict = verdicts.emplace(type, inherits(type, wanted_class)).first;
    const auto flags = verdict->second ? read_or<std::uint32_t>(object + layout::kObjectFlags, 0) : 0U;
    if (verdict->second && (flags & kClassDefaultObjectFlag) == 0) result.push_back(object);
    return true;
  });
  return result;
}

Address find_first(std::string_view name) {
  const auto objects = find_objects(find_class(name));
  return objects.empty() ? 0 : objects.front();
}

Property describe_property(Address property) {
  const Address field_class = read_or<Address>(property + layout::kPropertyClass, 0);
  return {.name = to_string(read_or<Name>(property + layout::kPropertyName, {})),
          .type = to_string(read_or<Name>(field_class + layout::kFieldClassName, {})),
          .address = property,
          .offset = read_or<std::int32_t>(property + layout::kPropertyOffset, 0),
          .size = read_or<std::int32_t>(property + layout::kPropertyElementSize, 0)};
}

const std::vector<Property>& properties_of(Address struct_type) {
  auto& cache = session().properties;
  if (const auto found = cache.find(struct_type); found != cache.end()) return found->second;
  std::vector<Property> result;
  Address type = struct_type;
  for (int depth = 0; type != 0 && depth < kMaxInheritance; ++depth) {
    Address property = read_or<Address>(type + layout::kStructProperties, 0);
    for (int i = 0; property != 0 && i < kMaxProperties; ++i) {
      result.push_back(describe_property(property));
      property = read_or<Address>(property + layout::kPropertyNext, 0);
    }
    type = read_or<Address>(type + layout::kStructSuper, 0);
  }
  return cache.emplace(struct_type, std::move(result)).first->second;
}

std::optional<Property> find_property(Address struct_type, std::string_view name) {
  const auto& all = properties_of(struct_type);
  const auto found = std::ranges::find(all, name, &Property::name);
  return found == all.end() ? std::nullopt : std::optional(*found);
}

Address find_function(Address class_type, std::string_view name) {
  Address type = class_type;
  for (int depth = 0; type != 0 && depth < kMaxInheritance; ++depth) {
    Address field = read_or<Address>(type + layout::kStructChildren, 0);
    for (int i = 0; field != 0 && i < kMaxFunctions; ++i) {
      if (object_name(field) == name) return field;
      field = read_or<Address>(field + layout::kFieldNext, 0);
    }
    type = read_or<Address>(type + layout::kStructSuper, 0);
  }
  return 0;
}

Address default_object(Address class_type) { return read_or<Address>(class_type + layout::kClassDefaultObject, 0); }

void process_event(Address object, Address function, void* parameters) {
  using ProcessEvent = void (*)(Address, Address, void*);
  reinterpret_cast<ProcessEvent>(session().base + layout::kProcessEventRva)(object, function, parameters);
}

std::string read_string(Address string) {
  constexpr std::int32_t kMaxLength = 16'384;
  const auto view = read_or<ArrayView>(string, {});
  if (view.data == 0 || view.count <= 1 || view.count > kMaxLength) return {};
  std::wstring wide(static_cast<std::size_t>(view.count) - 1, L'\0');
  return platform::read_bytes(view.data, wide.data(), wide.size() * sizeof(wchar_t)) ? platform::to_utf8(wide)
                                                                                     : std::string{};
}

std::string read_text(Address text) {
  struct Parameters {
    std::array<std::byte, 16> text;
    ArrayView result;
  } parameters{};
  static const Address library = find_class("KismetTextLibrary");
  static const Address function = find_function(library, "Conv_TextToString");
  static const auto size = read_or<std::uint16_t>(function + layout::kFunctionParmsSize, 0);
  if (function == 0 || size != sizeof(Parameters)) return {};
  // A copy of FText leaves the reference count alone: the function takes it by value and does not release it.
  if (!platform::read_bytes(text, parameters.text.data(), parameters.text.size())) return {};
  if (read_or<Address>(text, 0) == 0) return {};
  process_event(default_object(library), function, &parameters);
  // The engine keeps the string buffer: about 100 bytes per text, and every text is read once.
  return read_string(reinterpret_cast<Address>(&parameters.result));
}

i18n::Problem attach() {
  const auto module = platform::main_module();
  if (module.image_size != layout::kImageSize || module.timestamp != layout::kTimestamp) {
    return {"problem.build", std::format("{:#x}, {:#x}", module.image_size, module.timestamp)};
  }
  session() = {};
  session().base = module.base;
  if (to_string({0, 0}) != "None") return {"problem.names"};
  if (find_class("BCS_SaveGame") == 0) return {"problem.classes"};
  return {};
}

}  // namespace pukey::engine
