#include "engine/asset.hh"

#include <algorithm>
#include <array>
#include <format>
#include <unordered_set>

#include "engine/call.hh"
#include "engine/layout.hh"
#include "platform/process_memory.hh"
#include "platform/unicode.hh"

namespace pukey::engine {
namespace {

using platform::read_or;

constexpr std::size_t kMaxFields = 60'000;
constexpr std::int32_t kMaxElements = 512;
constexpr int kMaxOuters = 16;

struct Pending {
  std::string path;
  Address data = 0;    // address of the value
  Address type = 0;    // UStruct for a container of fields, otherwise 0
  Address property = 0;
};

struct AssetPath {
  Name package;
  Name asset;
  ArrayView sub_path;
};
static_assert(sizeof(AssetPath) == 32);

std::string soft_reference(Address value) {
  const auto path = read_or<AssetPath>(value, {});
  return path.asset.index == 0 ? std::string{} : to_string(path.package) + "." + to_string(path.asset);
}

std::string scalar(const Property& property, Address value) {
  const std::string& type = property.type;
  const Address extra = read_or<Address>(property.address + layout::kPropertyExtra, 0);
  if (type == "IntProperty") return std::to_string(read_or<std::int32_t>(value, 0));
  if (type == "Int64Property") return std::to_string(read_or<std::int64_t>(value, 0));
  if (type == "FloatProperty") return std::format("{:g}", read_or<float>(value, 0));
  if (type == "DoubleProperty") return std::format("{:g}", read_or<double>(value, 0));
  if (type == "NameProperty") return to_string(read_or<Name>(value, {}));
  if (type == "StrProperty") return read_string(value);
  if (type == "TextProperty") return read_text(value);
  if (type == "SoftObjectProperty" || type == "SoftClassProperty") return soft_reference(value + 8);
  if (type == "BoolProperty") {
    const auto bits = std::array{static_cast<std::uint8_t>(extra >> 8), static_cast<std::uint8_t>(extra >> 16)};
    return (read_or<std::uint8_t>(value + bits[0], 0) & bits[1]) != 0 ? "true" : "false";
  }
  if (type == "ByteProperty") {
    const auto number = read_or<std::uint8_t>(value, 0);
    return extra == 0 ? std::to_string(number) : enum_name(extra, number);
  }
  if (type == "EnumProperty") {
    return enum_name(read_or<Address>(property.address + layout::kPropertyExtraSecond, 0),
                      read_or<std::uint8_t>(value, 0));
  }
  return {};
}

bool belongs_to(Address object, Address root) {
  for (int depth = 0; object != 0 && depth < kMaxOuters; ++depth) {
    if (object == root) return true;
    object = outer_of(object);
  }
  return false;
}

class Flattener {
 public:
  explicit Flattener(Address root) : root_(root) { push_struct({}, root, class_of(root)); }

  std::vector<Field> run() {
    // bound: kMaxFields, every step either yields a field or opens a container once
    for (std::size_t step = 0; step < kMaxFields && !stack_.empty(); ++step) {
      const Pending item = std::move(stack_.back());
      stack_.pop_back();
      expand(item);
    }
    return std::move(fields_);
  }

 private:
  void expand(const Pending& item) {
    const Property property = describe_property(item.property);
    const std::string& type = property.type;
    if (type == "StructProperty") {
      push_struct_value(item, read_or<Address>(item.property + layout::kPropertyExtra, 0));
    } else if (type == "ArrayProperty") {
      push_array(item);
    } else if (type == "MapProperty") {
      push_map(item);
    } else if (type == "ObjectProperty" || type == "ClassProperty") {
      push_object(item);
    } else if (std::string value = scalar(property, item.data); !value.empty()) {
      fields_.push_back({item.path, std::move(value)});
    }
  }

  void push_struct(const std::string& path, Address data, Address type) {
    const auto& properties = properties_of(type);
    // The stack opens from its end, so the fields go in reversed.
    for (auto it = properties.rbegin(); it != properties.rend(); ++it) {
      const std::string child = path.empty() ? it->name : path + "." + it->name;
      stack_.push_back({child, data + static_cast<Address>(it->offset), 0, it->address});
    }
  }

  void push_struct_value(const Pending& item, Address type) {
    const std::string name = object_name(type);
    if (name == "InstancedStruct") {
      const Address inner = read_or<Address>(item.data, 0);
      if (inner == 0) return;
      fields_.push_back({item.path, object_name(inner)});
      push_struct(item.path, read_or<Address>(item.data + 8, 0), inner);
    } else if (name == "SoftObjectPath") {
      fields_.push_back({item.path, soft_reference(item.data)});
    } else {
      push_struct(item.path, item.data, type);
    }
  }

  void push_array(const Pending& item) {
    const auto view = read_or<ArrayView>(item.data, {});
    const Address inner = read_or<Address>(item.property + layout::kPropertyExtraSecond, 0);
    const auto stride = static_cast<Address>(describe_property(inner).size);
    const std::int32_t count = std::clamp(view.count, 0, kMaxElements);
    for (std::int32_t i = count - 1; i >= 0; --i) {
      stack_.push_back({std::format("{}[{}]", item.path, i), view.data + static_cast<Address>(i) * stride, 0, inner});
    }
  }

  void push_map(const Pending& item) {
    const auto view = read_or<ArrayView>(item.data, {});
    const Address key = read_or<Address>(item.property + layout::kPropertyExtra, 0);
    const Address value = read_or<Address>(item.property + layout::kPropertyExtraSecond, 0);
    const auto value_offset = read_or<std::uint32_t>(item.property + layout::kMapValueOffset, 0);
    const auto stride = read_or<std::uint32_t>(item.property + layout::kMapStride, 0);
    const std::int32_t count = std::clamp(view.count, 0, kMaxElements);
    const Property key_property = describe_property(key);
    for (std::int32_t i = count - 1; i >= 0; --i) {
      const Address entry = view.data + static_cast<Address>(i) * stride;
      std::string label = scalar(key_property, entry);
      if (label.empty()) label = object_name(read_or<Address>(entry, 0));
      stack_.push_back({std::format("{}[{}]", item.path, label), entry + value_offset, 0, value});
    }
  }

  void push_object(const Pending& item) {
    const Address object = read_or<Address>(item.data, 0);
    if (object == 0) return;
    const bool nested = object != root_ && belongs_to(object, root_) && visited_.insert(object).second;
    fields_.push_back({item.path, nested ? class_name(object) : object_name(object)});
    if (nested) push_struct(item.path, object, class_of(object));
  }

  Address root_;
  std::vector<Pending> stack_;
  std::vector<Field> fields_;
  std::unordered_set<Address> visited_;
};

}  // namespace

Address load_asset(std::string_view path) {
  struct MakePath {
    ArrayView text;
    AssetPath result;
  };
  struct Load {
    std::int64_t weak_pointer = 0;
    AssetPath path;
    Address result = 0;
  };
  const Address library = find_class("KismetSystemLibrary");
  const Address make = find_function(library, "MakeSoftObjectPath");
  const Address load = find_function(library, "LoadAsset_Blocking");
  if (make == 0 || load == 0) return 0;

  std::wstring wide = platform::to_wide(path);
  const auto length = static_cast<std::int32_t>(wide.size() + 1);
  MakePath made{.text = {reinterpret_cast<Address>(wide.data()), length, length}, .result = {}};
  process_event(default_object(library), make, &made);
  Load request{.path = made.result};
  process_event(default_object(library), load, &request);
  return request.result;
}

Address load_picture_file(std::string_view path) {
  Call folder = Call::on_library("BlueprintPathsLibrary", "ProjectContentDir");
  if (!folder.run()) return 0;
  const auto text = folder.result<ArrayView>();
  const std::string content = read_string(reinterpret_cast<Address>(&text));
  if (content.empty()) return 0;
  Call import = Call::on_library("KismetRenderingLibrary", "ImportFileAsTexture2D");
  return import.with_text("Filename", content + std::string(path)).run() ? import.result<Address>() : 0;
}

std::vector<Field> flatten(Address object) {
  if (object == 0) return {};
  return Flattener(object).run();
}

}  // namespace pukey::engine
