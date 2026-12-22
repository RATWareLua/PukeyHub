#include "engine/call.hh"

#include "engine/layout.hh"
#include "platform/process_memory.hh"
#include "platform/unicode.hh"

namespace pukey::engine {

Call::Call(Address object, std::string_view function)
    : object_(object), function_(object == 0 ? 0 : find_function(class_of(object), function)) {
  constexpr std::size_t kMaxTexts = 8;
  texts_.reserve(kMaxTexts);  // the parameters hold addresses of the strings, so these must not move
  if (function_ == 0) return;
  parameters_.resize(platform::read_or<std::uint16_t>(function_ + layout::kFunctionParmsSize, 0));
  valid_ = true;
}

Call Call::on_library(std::string_view class_name, std::string_view function) {
  const Address type = find_class(class_name);
  return {type == 0 ? 0 : default_object(type), function};
}

void Call::write(std::string_view parameter, const void* value, std::size_t size) {
  if (!valid_) return;
  const auto property = find_property(function_, parameter);
  const auto offset = property ? static_cast<std::size_t>(property->offset) : 0;
  if (!property || size > static_cast<std::size_t>(property->size) || offset + size > parameters_.size()) {
    valid_ = false;
    return;
  }
  std::memcpy(parameters_.data() + offset, value, size);
}

void Call::read(std::string_view parameter, void* value, std::size_t size) const {
  if (!valid_) return;
  const auto property = find_property(function_, parameter);
  if (!property || static_cast<std::size_t>(property->offset) + size > parameters_.size()) return;
  std::memcpy(value, parameters_.data() + property->offset, size);
}

Call& Call::with_text(std::string_view parameter, std::string_view text) {
  const std::wstring& stored = texts_.emplace_back(platform::to_wide(text));
  const auto length = static_cast<std::int32_t>(stored.size() + 1);
  return with(parameter, ArrayView{reinterpret_cast<Address>(stored.data()), length, length});
}

bool Call::run() {
  if (valid_) process_event(object_, function_, parameters_.data());
  return valid_;
}

Name make_name(std::string_view text) {
  Call call = Call::on_library("KismetStringLibrary", "Conv_StringToName");
  call.with_text("InString", text).run();
  return call.result<Name>();
}

}  // namespace pukey::engine
