#include "ui/skin.hh"

#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <format>
#include <span>

#include "ui/art.hh"
#include "ui/fonts.hh"
#include "ui/widgets.hh"

namespace pukey::ui {
namespace {

constexpr float kBodySize = 21;
constexpr float kDesignHeight = 1080;
constexpr ImU32 kInk = IM_COL32(16, 11, 16, 255);

// Turns everything drawn after the vertex first around a point.
void tilt(ImDrawList& draw, int first, ImVec2 pivot, float angle) {
  const float sine = std::sin(angle);
  const float cosine = std::cos(angle);
  for (int i = first; i < draw.VtxBuffer.Size; ++i) {
    ImVec2& at = draw.VtxBuffer[i].pos;
    const ImVec2 arm{at.x - pivot.x, at.y - pivot.y};
    at = {pivot.x + arm.x * cosine - arm.y * sine, pivot.y + arm.x * sine + arm.y * cosine};
  }
}

float approach(float from, float to, float speed) {
  return from + (to - from) * (1 - std::exp(-ImGui::GetIO().DeltaTime * speed));
}

ImU32 dimmed(ImU32 tint, float alpha) {
  ImVec4 color = ImGui::ColorConvertU32ToFloat4(tint);
  color.w *= alpha;
  return ImGui::GetColorU32(color);  // counts the transparency of disabled items in
}

// The name to show: everything before "##".
std::string_view visible(std::string_view name) { return name.substr(0, name.find("##")); }

ImGuiID id_of(std::string_view name) { return ImGui::GetID(name.data(), name.data() + name.size()); }

// The name of a control is its id too; everything after ### stays the same in every language.
bool hit(std::string_view name, ImVec2 size) {
  ImGui::PushID(name.data(), name.data() + name.size());
  const bool clicked = ImGui::InvisibleButton("hit", size);
  ImGui::PopID();
  return clicked;
}

void add_font(std::span<const std::uint32_t> data) {
  ImFontConfig config;
  config.FontDataOwnedByAtlas = false;
  // ImGui does not change the font data, but takes them without const.
  ImGui::GetIO().Fonts->AddFontFromMemoryTTF(const_cast<std::uint32_t*>(data.data()),
                                             static_cast<int>(data.size_bytes()), kBodySize, &config);
}

}  // namespace

void Skin::load_fonts() {
  add_font(body_font());
  add_font(heading_font());
}

ImFont* Skin::font(Face face) { return ImGui::GetIO().Fonts->Fonts[face == Face::kBody ? 0 : 1]; }

void Skin::apply_style(float scale) {
  scale_ = scale;
  ImGuiStyle& style = ImGui::GetStyle();
  style = ImGuiStyle();
  ImGui::StyleColorsDark();
  style.WindowPadding = {18, 16};
  style.FramePadding = {12, 8};
  style.ItemSpacing = {10, 8};
  style.CellPadding = {8, 7};
  style.ScrollbarSize = 10;
  style.ScrollbarRounding = 2;
  style.FrameRounding = style.GrabRounding = 3;
  style.PopupRounding = style.ChildRounding = 4;
  style.WindowBorderSize = style.ChildBorderSize = 0;
  style.PopupBorderSize = 1;
  style.DisabledAlpha = 0.38F;
  style.ScaleAllSizes(scale);
  style.MouseCursorScale = scale;  // ScaleAllSizes drops the fraction, and below a scale of 1 the cursor vanished
  style.FontSizeBase = kBodySize;
  style.FontScaleMain = scale;
}

void Skin::apply_colors() const {
  auto& c = ImGui::GetStyle().Colors;
  const ImVec4& a = palette_.accent;
  const auto with = [&](float alpha) { return ImVec4(a.x, a.y, a.z, alpha); };
  c[ImGuiCol_Text] = ImGui::ColorConvertU32ToFloat4(color::kText);
  c[ImGuiCol_WindowBg] = c[ImGuiCol_ChildBg] = {0, 0, 0, 0};
  c[ImGuiCol_PopupBg] = {0.05F, 0.035F, 0.05F, 0.97F};
  c[ImGuiCol_ModalWindowDimBg] = {0, 0, 0, 0.6F};
  c[ImGuiCol_Border] = with(0.55F);
  c[ImGuiCol_Separator] = with(0.35F);
  c[ImGuiCol_FrameBg] = {0, 0, 0, 0.6F};
  c[ImGuiCol_FrameBgHovered] = with(0.18F);
  c[ImGuiCol_FrameBgActive] = c[ImGuiCol_TextSelectedBg] = with(0.35F);
  c[ImGuiCol_Header] = with(0.2F);
  c[ImGuiCol_HeaderHovered] = with(0.32F);
  c[ImGuiCol_HeaderActive] = with(0.5F);
  c[ImGuiCol_ScrollbarBg] = {0, 0, 0, 0.35F};
  c[ImGuiCol_ScrollbarGrab] = with(0.45F);
  c[ImGuiCol_ScrollbarGrabHovered] = with(0.7F);
  c[ImGuiCol_ScrollbarGrabActive] = with(1);
  c[ImGuiCol_TableHeaderBg] = {0, 0, 0, 0};
  c[ImGuiCol_TableRowBg] = {0, 0, 0, 0};
  c[ImGuiCol_TableRowBgAlt] = {0, 0, 0, 0.22F};
  c[ImGuiCol_TableBorderLight] = c[ImGuiCol_TableBorderStrong] = with(0.14F);
  c[ImGuiCol_NavCursor] = {0, 0, 0, 0};
}

void Skin::begin_frame(Graphics& graphics, const Look& look) {
  constexpr float kMoodSpeed = 2.2F;
  constexpr float kFlashTime = 0.45F;
  constexpr float kWaveTime = 1.1F;
  constexpr float kSorrowTime = 3;
  constexpr float kTimeLoop = 3600;  // a float loses smoothness beyond that
  graphics_ = &graphics;
  const float scale = std::max(ImGui::GetIO().DisplaySize.y / kDesignHeight, 0.4F) * look.scale;
  if (scale != scale_) apply_style(scale);
  const float step = ImGui::GetIO().DeltaTime;
  palette_ = blend(palette_, palette_for(look.mood, look.level), 1 - std::exp(-step * kMoodSpeed));
  drunk_ = approach(drunk_, look.drunk, kMoodSpeed);
  haze_ = approach(haze_, look.haze, kMoodSpeed);
  pattern_.step(pattern_for(look.mood, look.level), step);
  const bool changed = mood_ != look.mood || level_ != look.level;
  mood_ = look.mood;
  level_ = look.level;
  flash_ = changed && look.motion ? 1 : std::max(flash_ - step / kFlashTime, 0.0F);
  wave_ = look.motion ? std::max(wave_ - step / kWaveTime, 0.0F) : 0;
  sorrow_ = std::max(sorrow_ - step / kSorrowTime, 0.0F);
  if (look.motion) time_ = std::fmod(time_ + step, kTimeLoop);
  apply_colors();
}

ImU32 Skin::accent(float alpha) const { return dimmed(ImGui::ColorConvertFloat4ToU32(palette_.accent), alpha); }

ImU32 Skin::on_accent() const {
  return dimmed(ImGui::ColorConvertFloat4ToU32(text_on(palette_.accent)), 1);
}

EffectSettings Skin::effect(ImVec2 size) const {
  return {.accent = palette_.accent, .shade = palette_.shade, .size = size, .time = time_, .drunk = drunk_,
          .heat = palette_.heat, .frost = palette_.frost, .mono = palette_.mono, .haze = haze_,
          .style = static_cast<float>(pattern_.current()), .pattern = pattern_.shown(), .flash = flash_,
          .wave = wave_, .sorrow = sorrow_, .unit = scale_};
}

float Skin::animate(ImGuiID id, float target, float speed) {
  float& value = *ImGui::GetStateStorage()->GetFloatRef(id, target);
  value = approach(value, target, speed);
  return value;
}

bool Skin::image(ImDrawList& draw, std::string_view asset, ImVec2 from, ImVec2 to, ImU32 tint, ImVec2 uv_from,
                 ImVec2 uv_to) const {
  const Picture picture = graphics_->picture(asset);
  if (!picture) return false;
  draw.AddImage(picture.texture, from, to, uv_from, uv_to, dimmed(tint, 1));
  return true;
}

bool Skin::swaying(ImDrawList& draw, std::string_view asset, ImVec2 from, ImVec2 to, ImU32 tint, ImVec2 uv_from,
                   ImVec2 uv_to) const {
  if (!graphics_->picture(asset)) return false;
  graphics_->begin_effect(draw, Effect::kSway, effect({to.x - from.x, to.y - from.y}));
  image(draw, asset, from, to, tint, uv_from, uv_to);
  graphics_->end_effect(draw);
  return true;
}

bool Skin::cover(ImDrawList& draw, std::string_view asset, ImVec2 from, ImVec2 to, ImU32 tint) const {
  const Picture picture = graphics_->picture(asset);
  if (!picture) return false;
  const float wanted = (to.x - from.x) / (to.y - from.y);
  const float actual = picture.size.x / picture.size.y;
  const ImVec2 cut{actual > wanted ? (1 - wanted / actual) / 2 : 0, actual < wanted ? (1 - actual / wanted) / 2 : 0};
  draw.AddImage(picture.texture, from, to, cut, {1 - cut.x, 1 - cut.y}, dimmed(tint, 1));
  return true;
}

// A frame that keeps its corners: only the sides and the middle stretch.
void Skin::frame(ImDrawList& draw, std::string_view asset, ImVec2 from, ImVec2 to, float source_border, float border,
                 bool filled, ImU32 tint) const {
  const Picture picture = graphics_->picture(asset);
  if (!picture) return;
  const ImVec2 cut{source_border / picture.size.x, source_border / picture.size.y};
  const std::array<float, 4> x{from.x, from.x + border, to.x - border, to.x};
  const std::array<float, 4> y{from.y, from.y + border, to.y - border, to.y};
  const std::array<float, 4> u{0, cut.x, 1 - cut.x, 1};
  const std::array<float, 4> v{0, cut.y, 1 - cut.y, 1};
  const ImU32 color = dimmed(tint, 1);
  for (std::size_t row = 0; row < 3; ++row) {
    for (std::size_t column = 0; column < 3; ++column) {
      if (!filled && row == 1 && column == 1) continue;
      draw.AddImage(picture.texture, {x[column], y[row]}, {x[column + 1], y[row + 1]}, {u[column], v[row]},
                    {u[column + 1], v[row + 1]}, color);
    }
  }
}

namespace {

// A piece of a frame side: where it is on the screen and where in the picture.
struct FramePiece {
  float from, to;
  float source_from, source_to;
};

// Splits a side into corner, rail, ornament in the middle, rail and corner. No room for the ornament: only the rail stays.
std::array<FramePiece, 5> frame_side(float from, float to, float scale, float corner, float middle, float source_length) {
  const float half = (to - from) / 2;
  const float edge = std::min(corner * scale, half);
  const float center = (from + to) / 2;
  const float ornament = middle * scale / 2 + edge <= half ? middle * scale / 2 : 0;
  const float source_center = source_length / 2;
  const float source_half = ornament > 0 ? middle / 2 : 0;
  const float source_edge = edge / scale;
  return {{{from, from + edge, 0, source_edge},
           {from + edge, center - ornament, corner, ornament > 0 ? source_center - source_half : corner + 1},
           {center - ornament, center + ornament, source_center - source_half, source_center + source_half},
           {center + ornament, to - edge, ornament > 0 ? source_center + source_half : source_length - corner - 1,
            source_length - corner},
           {to - edge, to, source_length - source_edge, source_length}}};
}

}  // namespace

void Skin::picture_frame(ImDrawList& draw, ImVec2 from, ImVec2 to, float border) const {
  // Measured on the 1920x1080 picture: width of the frame, length of the ornament in the corners and in the middle.
  constexpr float kBorder = 150;
  constexpr ImVec2 kCorner{404, 342};
  constexpr ImVec2 kMiddle{576, 260};
  const Picture picture = graphics_->picture(art::kPictureFrame);
  if (!picture) return;
  const float scale = border / kBorder;
  const ImU32 tint = dimmed(IM_COL32_WHITE, 1);
  const auto piece = [&](ImVec2 at, ImVec2 end, ImVec2 source, ImVec2 source_end) {
    draw.AddImage(picture.texture, at, end, {source.x / picture.size.x, source.y / picture.size.y},
                  {source_end.x / picture.size.x, source_end.y / picture.size.y}, tint);
  };
  for (const FramePiece& p : frame_side(from.x, to.x, scale, kCorner.x, kMiddle.x, picture.size.x)) {
    if (p.to <= p.from) continue;
    piece({p.from, from.y}, {p.to, from.y + border}, {p.source_from, 0}, {p.source_to, kBorder});
    piece({p.from, to.y - border}, {p.to, to.y}, {p.source_from, picture.size.y - kBorder}, {p.source_to, picture.size.y});
  }
  // The corners are drawn together with the top and the bottom, the sides take what is between them.
  for (FramePiece p : frame_side(from.y, to.y, scale, kCorner.y, kMiddle.y, picture.size.y)) {
    if (const float covered = from.y + border - p.from; covered > 0) {
      p.from += covered;
      p.source_from += covered / scale;
    }
    if (const float covered = p.to - (to.y - border); covered > 0) {
      p.to -= covered;
      p.source_to -= covered / scale;
    }
    if (p.to <= p.from) continue;
    piece({from.x, p.from}, {from.x + border, p.to}, {0, p.source_from}, {kBorder, p.source_to});
    piece({to.x - border, p.from}, {to.x, p.to}, {picture.size.x - kBorder, p.source_from}, {picture.size.x, p.source_to});
  }
}

void Skin::panel(ImDrawList& draw, ImVec2 from, ImVec2 to, float alpha) const {
  constexpr float kSourceBorder = 90;
  const ImU32 tint = IM_COL32(255, 255, 255, static_cast<int>(alpha * 255));
  if (graphics_->picture(art::kPanel)) {
    frame(draw, art::kPanel, from, to, kSourceBorder, px(kSourceBorder * 0.6F), true, tint);
    return;
  }
  draw.AddRectFilled(from, to, dimmed(kInk, 0.9F * alpha), px(6));
  draw.AddRect(from, to, accent(0.35F), px(6), px(1.5F));
}

bool Skin::dialog(const char* id, float width) const {
  constexpr auto kFlags = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove;
  const ImVec2 center{ImGui::GetIO().DisplaySize.x / 2, ImGui::GetIO().DisplaySize.y / 2};
  ImGui::SetNextWindowPos(center, ImGuiCond_Always, {0.5F, 0.5F});
  // ImGui measures the height in the first, invisible frame. Without a set width the window is nearly zero wide there, the text
  // breaks after every letter, and the next frame comes out as tall as the screen.
  ImGui::SetNextWindowSizeConstraints({px(width), 0}, {px(width), FLT_MAX});
  ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0, 0, 0, 0));
  ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 0);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(52), px(44)));
  const bool open = ImGui::BeginPopupModal(id, nullptr, kFlags);
  ImGui::PopStyleVar(2);
  ImGui::PopStyleColor();
  if (!open) return false;
  const ImVec2 from = ImGui::GetWindowPos();
  const ImVec2 to{from.x + ImGui::GetWindowWidth(), from.y + ImGui::GetWindowHeight()};
  const float inset = px(14);
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  draw.AddRectFilled({from.x + inset, from.y + inset}, {to.x - inset, to.y - inset}, dimmed(kInk, 0.92F));
  panel(draw, from, to);
  return true;
}

void Skin::card(ImDrawList& draw, ImVec2 from, ImVec2 to) const {
  constexpr float kSourceBorder = 34;
  if (graphics_->picture(art::kRow)) {
    frame(draw, art::kRow, from, to, kSourceBorder, px(kSourceBorder * 0.7F), true, IM_COL32(255, 255, 255, 200));
  } else {
    draw.AddRectFilled(from, to, dimmed(kInk, 0.8F), px(5));
  }
}

void Skin::stroke(ImDrawList& draw, std::string_view asset, ImVec2 from, ImVec2 to, float hover, float alpha) const {
  brushed(draw, asset, from, to, palette_.accent, hover, alpha);
}

void Skin::brushed(ImDrawList& draw, std::string_view asset, ImVec2 from, ImVec2 to, const ImVec4& paint, float hover,
                   float alpha) const {
  const ImU32 tint = IM_COL32(255, 255, 255, static_cast<int>(alpha * 255));
  if (!graphics_->picture(asset)) {
    draw.AddRectFilled(from, to, dimmed(ImGui::ColorConvertFloat4ToU32(paint), alpha), px(5));
    return;
  }
  EffectSettings settings = effect({to.x - from.x, to.y - from.y});
  settings.accent = paint;
  settings.amount = hover;
  graphics_->begin_effect(draw, Effect::kBrush, settings);
  image(draw, asset, from, to, tint);
  graphics_->end_effect(draw);
}

// The shader needs only the coordinates, any picture will do.
void Skin::fill_with(ImDrawList& draw, Effect kind, ImVec2 from, ImVec2 to, const EffectSettings& settings) const {
  graphics_->begin_effect(draw, kind, settings);
  draw.AddImage(ImGui::GetIO().Fonts->TexRef, from, to, {0, 0}, {1, 1}, dimmed(IM_COL32_WHITE, 1));
  graphics_->end_effect(draw);
}

void Skin::fill_with(ImDrawList& draw, Effect kind, ImVec2 from, ImVec2 to) const {
  fill_with(draw, kind, from, to, effect({to.x - from.x, to.y - from.y}));
}

void Skin::trim(ImDrawList& draw, Trim kind, ImVec2 from, ImVec2 to, float alpha) const {
  EffectSettings settings = effect({to.x - from.x, to.y - from.y});
  settings.style = static_cast<float>(kind);
  settings.amount = alpha;
  fill_with(draw, Effect::kDecor, from, to, settings);
}

void Skin::stain(ImDrawList& draw, ImVec2 center, float radius, float seed, float alpha) const {
  constexpr float kStyle = 4;  // the "wet ring" of the decor shader
  EffectSettings settings = effect({2 * radius, 2 * radius});
  settings.style = kStyle;
  settings.amount = alpha;
  settings.shade.w = seed;
  fill_with(draw, Effect::kDecor, {center.x - radius, center.y - radius}, {center.x + radius, center.y + radius}, settings);
}

bool Skin::logo(ImDrawList& draw, ImVec2 from, ImVec2 to) const {
  if (!graphics_->picture(art::kLogo)) return false;
  graphics_->begin_effect(draw, Effect::kLogo, effect({to.x - from.x, to.y - from.y}));
  image(draw, art::kLogo, from, to);
  graphics_->end_effect(draw);
  return true;
}

// The flame takes a narrow strip of the 700x700 sprite, the rest is room for the glow and the flare.
void Skin::flame(ImDrawList& draw, ImVec2 wick, float height, float strength, float seed, bool cold) const {
  constexpr float kSide = 700;
  constexpr ImVec2 kFrom{170, 20};
  constexpr ImVec2 kTo{530, 700};
  constexpr ImVec2 kWick{350, 672};
  constexpr float kFlameHeight = 297;
  constexpr ImVec4 kColdFire{0.35F, 0.68F, 1, 1};
  if (!graphics_->picture(art::kFlame)) return;
  const float scale = height / kFlameHeight;
  const ImVec2 from{wick.x + (kFrom.x - kWick.x) * scale, wick.y + (kFrom.y - kWick.y) * scale};
  const ImVec2 to{wick.x + (kTo.x - kWick.x) * scale, wick.y + (kTo.y - kWick.y) * scale};
  EffectSettings settings = effect({to.x - from.x, to.y - from.y});
  if (cold) settings.accent = kColdFire;
  settings.amount = strength;
  graphics_->begin_effect(draw, Effect::kFlame, settings);
  image(draw, art::kFlame, from, to, IM_COL32(static_cast<int>(seed * 255), 255, 255, 255), {kFrom.x / kSide, kFrom.y / kSide},
        {kTo.x / kSide, kTo.y / kSide});
  graphics_->end_effect(draw);
}

bool Skin::has_cursor() const { return graphics_->picture(art::kCursorArrow) && graphics_->picture(art::kCursorHand); }

void Skin::cursor(ImDrawList& draw) const {
  if (!has_cursor()) return;
  constexpr float kScale = 1.25F;
  const bool hand = ImGui::IsAnyItemHovered();
  const Picture picture = graphics_->picture(hand ? art::kCursorHand : art::kCursorArrow);
  const ImVec2 tip = hand ? ImVec2{px(8 * kScale), px(2)} : ImVec2{px(2), px(2)};  // the point it points with
  const ImVec2 from{ImGui::GetIO().MousePos.x - tip.x, ImGui::GetIO().MousePos.y - tip.y};
  draw.AddImage(picture.texture, from, {from.x + px(picture.size.x * kScale), from.y + px(picture.size.y * kScale)});
}

void Skin::backdrop(ImDrawList& draw, ImVec2 screen, ImVec2 panel_from, ImVec2 panel_to) const {
  constexpr float kTornEdge = 60;  // the background shows as it is at the torn edge of the panel
  const ImVec2 from{std::floor(panel_from.x + px(kTornEdge)), std::floor(panel_from.y + px(kTornEdge))};
  const ImVec2 to{std::floor(panel_to.x - px(kTornEdge)), std::floor(panel_to.y - px(kTornEdge))};
  const auto part = [&](ImVec2 at, ImVec2 end) {
    draw.AddImage(ImGui::GetIO().Fonts->TexRef, at, end, {at.x / screen.x, at.y / screen.y}, {end.x / screen.x, end.y / screen.y});
  };
  EffectSettings settings = effect(screen);
  graphics_->begin_effect(draw, Effect::kBackdrop, settings);
  part({0, 0}, {screen.x, from.y});
  part({0, to.y}, screen);
  part({0, from.y}, {from.x, to.y});
  part({to.x, from.y}, {screen.x, to.y});
  graphics_->end_effect(draw);
  settings.amount = 1;
  graphics_->begin_effect(draw, Effect::kBackdrop, settings);
  part(from, to);
  graphics_->end_effect(draw);
}

void Skin::turned(ImDrawList& draw, std::string_view asset, ImVec2 center, float half, float angle, float alpha) const {
  const Picture picture = graphics_->picture(asset);
  if (!picture) return;
  const float wide = half * picture.size.x / picture.size.y;
  const float sine = std::sin(angle);
  const float cosine = std::cos(angle);
  const auto at = [&](float x, float y) { return ImVec2{center.x + x * cosine - y * sine, center.y + x * sine + y * cosine}; };
  draw.AddImageQuad(picture.texture, at(-wide, -half), at(wide, -half), at(wide, half), at(-wide, half), {0, 0}, {1, 0}, {1, 1},
                    {0, 1}, dimmed(IM_COL32_WHITE, alpha));
}

void Skin::veil(ImDrawList& draw, ImVec2 from, ImVec2 to) const {
  constexpr float kVisible = 0.01F;
  const bool inked = pattern_.current() == Pattern::kSmoke || pattern_.current() == Pattern::kInk;
  if (haze_ > kVisible || (inked && pattern_.shown() > kVisible)) fill_with(draw, Effect::kVeil, from, to);
}

void Skin::liquid(ImDrawList& draw, ImVec2 from, ImVec2 to, float fraction, const ImVec4& tint) const {
  EffectSettings settings = effect({to.x - from.x, to.y - from.y});
  settings.accent = tint;
  settings.amount = std::clamp(fraction, 0.0F, 1.0F);
  graphics_->begin_effect(draw, Effect::kLiquid, settings);
  draw.AddImage(ImGui::GetIO().Fonts->TexRef, from, to, {0, 0}, {1, 1}, dimmed(IM_COL32_WHITE, 1));
  graphics_->end_effect(draw);
}

void Skin::number(ImDrawList& draw, int value, ImVec2 at, float height) const {
  const std::string digits = std::to_string(value);
  float x = at.x;
  for (const char digit : digits) {
    const Picture picture = graphics_->picture(art::digit(digit - '0'));
    if (!picture) {
      label(draw, Face::kHeading, height * 0.8F, at, color::kText, digits);
      return;
    }
    const float width = height * picture.size.x / picture.size.y;
    draw.AddImage(picture.texture, {x, at.y}, {x + width, at.y + height}, {0, 0}, {1, 1}, dimmed(IM_COL32_WHITE, 1));
    x += width * 0.86F;
  }
}

void Skin::label(ImDrawList& draw, Face face, float size, ImVec2 at, ImU32 tint, std::string_view line,
                 float wrap) const {
  draw.AddText(font(face), size, at, dimmed(tint, 1), line.data(), line.data() + line.size(), wrap);
}

// The paint under the text moves, so light letters get a shadow: a gleam does not eat them.
void Skin::accent_label(ImDrawList& draw, Face face, float size, ImVec2 at, std::string_view line) const {
  const ImU32 tint = on_accent();
  const bool light = text_on(palette_.accent).x > 0.5F;
  if (light) label(draw, face, size, {at.x + px(1.5F), at.y + px(1.5F)}, IM_COL32(0, 0, 0, 150), line);
  label(draw, face, size, at, tint, line);
}

std::string_view Skin::first_row(Face face, float size, std::string_view text, float wrap) const {
  const char* const end = text.data() + text.size();
  return {text.data(), font(face)->CalcWordWrapPosition(size, text.data(), end, wrap)};
}

ImVec2 Skin::measure(Face face, float size, std::string_view line, float wrap) const {
  return font(face)->CalcTextSizeA(size, FLT_MAX, wrap, line.data(), line.data() + line.size());
}

void Skin::title(std::string_view line, ImU32 tint, float size) const {
  ImGui::PushFont(font(Face::kHeading), size);
  wrapped(line, tint);
  ImGui::PopFont();
}

void Skin::section(std::string_view line) const {
  constexpr float kSize = 23;
  ImGui::Dummy({0, px(2)});
  const ImVec2 at = ImGui::GetCursorScreenPos();
  const ImVec2 box = measure(Face::kHeading, px(kSize), line);
  const ImVec2 corner{at.x + box.x + px(64), at.y + px(40)};
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  stroke(draw, art::kObi, at, corner, 0);
  accent_label(draw, Face::kHeading, px(kSize), {at.x + px(30), (at.y + corner.y - box.y) / 2}, line);
  ImGui::Dummy({corner.x - at.x, corner.y - at.y});
  ImGui::Dummy({0, px(2)});
}

Skin::Row Skin::row(std::string_view id, float height) const {
  const ImVec2 size{std::max(ImGui::GetContentRegionAvail().x, px(80)), px(height)};
  const ImVec2 at = ImGui::GetCursorScreenPos();
  Row result{.from = at, .to = {at.x + size.x, at.y + size.y}};
  result.clicked = hit(id, size);
  result.hover = animate(ImGui::GetItemID(), ImGui::IsItemHovered() ? 1.0F : 0.0F);
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  if (!image(draw, art::kRow, result.from, result.to, IM_COL32(255, 255, 255, 170))) {
    draw.AddRectFilled(result.from, result.to, dimmed(kInk, 0.8F), px(5));
  }
  if (result.hover > 0.01F && graphics_->picture(art::kRowHover)) {
    stroke(draw, art::kRowHover, result.from, result.to, 0, result.hover);
  }
  return result;
}

bool Skin::navigation(std::string_view name, bool selected, bool news) const {
  constexpr float kWidth = 330;
  constexpr float kHeight = 74;
  const ImVec2 size{px(kWidth), px(kHeight)};
  const ImVec2 at = ImGui::GetCursorScreenPos();
  const bool clicked = hit(name, size);
  const float hover = animate(ImGui::GetItemID(), ImGui::IsItemHovered() || selected ? 1.0F : 0.0F);
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  const ImVec2 from{at.x + px(14) * hover, at.y};
  const ImVec2 to{from.x + size.x, from.y + size.y};
  if (!image(draw, art::kStrokeDark, from, to, IM_COL32(255, 255, 255, 225))) {
    draw.AddRectFilled(from, to, dimmed(kInk, 0.85F), px(5));
  }
  if (hover > 0.01F) stroke(draw, art::kStrokeBright, from, to, hover, selected ? 1.0F : hover * 0.75F);
  const std::string_view line = visible(name);
  const float text_size = px(27);
  const ImVec2 box = measure(Face::kHeading, text_size, line);
  const ImVec2 place{from.x + px(42), (from.y + to.y - box.y) / 2};
  const int first = draw.VtxBuffer.Size;
  if (selected || hover > 0.5F) {
    accent_label(draw, Face::kHeading, text_size, place, line);
  } else {
    label(draw, Face::kHeading, text_size, place, color::kText, line);
  }
  // The stroke is drawn slanted in the game: 17.5 points over a sprite 228 wide and 992 long.
  constexpr float kSpriteSlope = -0.0768F * 992 / 228;
  tilt(draw, first, {(from.x + to.x) / 2, (from.y + to.y) / 2}, std::atan(kSpriteSlope * size.y / size.x));
  ImGui::PushID("news");
  const float lit = animate(id_of(name), news ? 1.0F : 0.0F, 5);
  ImGui::PopID();
  if (lit > 0.02F) flame(draw, {to.x - px(46), to.y - px(24)}, px(42), lit, 0.6F, false);
  return clicked;
}

bool Skin::button(std::string_view name, ImVec2 size, ButtonLook look) const {
  constexpr float kTextSize = 21;
  const std::string_view line = visible(name);
  const ImVec2 box = measure(Face::kBody, px(kTextSize), line);
  if (size.x < 0) size.x = ImGui::GetContentRegionAvail().x;
  if (size.x == 0) size.x = box.x + px(52);
  if (size.y == 0) size.y = px(48);
  const ImVec2 from = ImGui::GetCursorScreenPos();
  const ImVec2 to{from.x + size.x, from.y + size.y};
  const bool clicked = hit(name, size);
  const float hover = animate(ImGui::GetItemID(), ImGui::IsItemHovered() ? 1.0F : 0.0F);
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  const bool enabled = ImGui::GetStyle().Alpha > 0.5F;  // ImGui makes a disabled item transparent
  const bool primary = look == ButtonLook::kPrimary && enabled;
  const float inset = px(3);
  draw.AddRectFilled({from.x + inset, from.y + inset}, {to.x - inset, to.y - inset}, dimmed(kInk, 0.7F), px(8));
  image(draw, art::kButtonOutline, from, to, IM_COL32(255, 255, 255, 150));
  const float fill = primary ? 0.82F + 0.18F * hover : hover;
  if (fill > 0.01F) stroke(draw, art::kButton, from, to, hover, fill);
  const float press = ImGui::IsItemActive() ? px(2) : 0;
  const ImVec2 place{(from.x + to.x - box.x) / 2, (from.y + to.y - box.y) / 2 + press};
  if (primary || hover > 0.5F) {
    accent_label(draw, Face::kBody, px(kTextSize), place, line);
  } else {
    label(draw, Face::kBody, px(kTextSize), place, color::kText, line);
  }
  return clicked;
}

bool Skin::choice(std::string_view name, bool selected, float width) const {
  return button(name, {width, px(44)}, selected ? ButtonLook::kPrimary : ButtonLook::kPlain) && !selected;
}

// A glass instead of a tick: a turned on one fills and splashes, a turned off one drains.
bool Skin::toggle(std::string_view name, std::string_view hint, bool& value) const {
  constexpr float kPourTime = 1.25F;
  constexpr float kDrainTime = 0.85F;
  constexpr float kGlassHeight = 70;
  const Row line = row(name, 88);
  if (line.clicked) value = !value;
  ImGui::PushID("mark");
  float& poured = *ImGui::GetStateStorage()->GetFloatRef(id_of(name), value ? 1.0F : 0.0F);
  ImGui::PopID();
  const float step = ImGui::GetIO().DeltaTime;
  poured = std::clamp(poured + (value ? step / kPourTime : -step / kDrainTime), 0.0F, 1.0F);
  const float on = poured * poured * (3 - 2 * poured);  // speeds up and slows down instead of breaking off
  const float stream = value ? std::min({poured * 9, (1 - poured) * 6, 1.0F}) : 0;
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  if (on > 0.01F) {
    const float inset = px(7);
    const ImU32 near = accent(0.26F * on);
    const ImU32 far = accent(0);
    draw.AddRectFilledMultiColor({line.from.x + inset, line.from.y + inset}, {line.to.x - inset, line.to.y - inset}, near,
                                 far, far, near);
  }
  const float width = glass(draw, {line.from.x + px(22), (line.from.y + line.to.y - px(kGlassHeight)) / 2}, px(kGlassHeight), on,
                            stream);
  const float left = line.from.x + px(22) + width + px(20);
  label(draw, Face::kBody, px(24), {left, line.from.y + px(15)}, value ? accent() : color::kText, visible(name));
  label(draw, Face::kBody, px(18), {left, line.from.y + px(48)}, color::kMuted, hint);
  return line.clicked;
}

bool Skin::option(std::string_view name, std::string_view hint, std::string_view shown, bool active) const {
  const Row line = row(name, 88);
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  const float left = line.from.x + px(24);
  label(draw, Face::kBody, px(24), {left, line.from.y + px(15)}, active ? accent() : color::kText, visible(name));
  label(draw, Face::kBody, px(18), {left, line.from.y + px(48)}, active ? color::kText : color::kMuted, hint);
  const ImVec2 box = measure(Face::kHeading, px(26), shown);
  label(draw, Face::kHeading, px(26), {line.to.x - px(24) - box.x, (line.from.y + line.to.y - box.y) / 2}, accent(), shown);
  return line.clicked;
}

// The glass is cut out of a 1200x1200 frame; the room above it shows the falling stream.
float Skin::glass(ImDrawList& draw, ImVec2 at, float height, float fill, float pour) const {
  constexpr float kSide = 1200;
  constexpr ImVec2 kFrom{398, 468};
  constexpr ImVec2 kTo{800, 1032};
  constexpr float kStreamFrom = 240;
  const float scale = height / (kTo.y - kFrom.y);
  const float width = (kTo.x - kFrom.x) * scale;
  const ImVec2 to{at.x + width, at.y + height};
  if (!graphics_->picture(art::kGlass)) {
    const float slant = width * 0.14F;
    draw.AddQuadFilled(at, {to.x, at.y}, {to.x - slant, to.y}, {at.x + slant, to.y}, accent(0.15F + 0.75F * fill));
    return width;
  }
  EffectSettings settings = effect({width, height});
  settings.amount = std::clamp(fill, 0.0F, 1.0F);
  settings.pattern = std::clamp(pour, 0.0F, 1.0F);
  graphics_->begin_effect(draw, Effect::kGlass, settings);
  image(draw, art::kGlass, {at.x, at.y - (kFrom.y - kStreamFrom) * scale}, to, IM_COL32_WHITE,
        {kFrom.x / kSide, kStreamFrom / kSide}, {kTo.x / kSide, kTo.y / kSide});
  graphics_->end_effect(draw);
  return width;
}

void Skin::mark(Mark kind, std::string_view line) const {
  struct Look {
    std::string_view asset;
    ImVec2 size;  // in fractions of the line height
    ImU32 tint;
  };
  const float height = ImGui::GetTextLineHeight();
  const Look look = kind == Mark::kDone      ? Look{art::kCheckMark, {1.25F, 0.94F}, color::kGood}
                    : kind == Mark::kManual ? Look{art::kArrow, {0.55F, 0.77F}, color::kWarn}
                                            : Look{{}, {}, color::kBad};
  const ImVec2 at = ImGui::GetCursorScreenPos();
  const ImVec2 center{at.x + height * 0.6F, at.y + height * 0.52F};
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  if (kind == Mark::kMissing) {
    glass(draw, {center.x - height * 0.4F, center.y - height * 0.56F}, height * 1.12F, 0);
  } else {
    const ImVec2 half{height * look.size.x / 2, height * look.size.y / 2};
    brushed(draw, look.asset, {center.x - half.x, center.y - half.y}, {center.x + half.x, center.y + half.y},
            ImGui::ColorConvertU32ToFloat4(look.tint), 0, 1);
  }
  ImGui::Dummy({height * 1.2F, height});
  ImGui::SameLine();
  wrapped(line, kind == Mark::kDone ? color::kMuted : color::kText);
}

bool Skin::link(std::string_view name, ImU32 tint) const {
  constexpr float kTextSize = 21;
  const std::string_view line = visible(name);
  const ImVec2 box = measure(Face::kBody, px(kTextSize), line);
  const ImVec2 at = ImGui::GetCursorScreenPos();
  const ImVec2 to{at.x + box.x + px(44), at.y + px(34)};
  const bool clicked = hit(name, {to.x - at.x, to.y - at.y});
  const float hover = animate(ImGui::GetItemID(), ImGui::IsItemHovered() ? 1.0F : 0.0F);
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  if (hover > 0.01F) stroke(draw, art::kObi, at, to, hover, hover);
  const ImVec2 place{at.x + px(20) * hover, (at.y + to.y - box.y) / 2};
  if (hover > 0.5F) {
    accent_label(draw, Face::kBody, px(kTextSize), place, line);
  } else {
    label(draw, Face::kBody, px(kTextSize), place, tint, line);
  }
  return clicked;
}

void Skin::input(const char* id, const char* hint, std::string& value, float width) const {
  std::array<char, 128> buffer{};
  value.copy(buffer.data(), buffer.size() - 1);
  const ImVec2 at = ImGui::GetCursorScreenPos();
  card(*ImGui::GetWindowDrawList(), at, {at.x + width, at.y + px(48)});
  ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(px(20), (px(48) - ImGui::GetTextLineHeight()) / 2));
  for (const ImGuiCol part : {ImGuiCol_FrameBg, ImGuiCol_FrameBgHovered, ImGuiCol_FrameBgActive}) {
    ImGui::PushStyleColor(part, ImVec4(0, 0, 0, 0));
  }
  ImGui::SetNextItemWidth(width);
  if (ImGui::InputTextWithHint(id, hint, buffer.data(), buffer.size())) value = buffer.data();
  ImGui::PopStyleColor(3);
  ImGui::PopStyleVar();
}

bool Skin::slider(std::string_view name, std::string_view hint, float& value, float lowest, float highest, float step,
                  const std::string& shown) const {
  const Row line = row(name, 118);
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  const float left = line.from.x + px(24);
  const float right = line.to.x - px(24);
  if (ImGui::IsItemActive()) {
    const float place = std::clamp((ImGui::GetIO().MousePos.x - left) / (right - left), 0.0F, 1.0F);
    value = std::clamp(lowest + std::round(place * (highest - lowest) / step) * step, lowest, highest);
  }
  const bool finished = ImGui::IsItemDeactivated();
  const float fraction = (value - lowest) / (highest - lowest);
  label(draw, Face::kBody, px(24), {left, line.from.y + px(10)}, color::kText, visible(name));
  label(draw, Face::kBody, px(18), {left, line.from.y + px(42)}, color::kMuted, hint);
  const ImVec2 box = measure(Face::kHeading, px(26), shown);
  label(draw, Face::kHeading, px(26), {right - box.x, line.from.y + px(10)}, accent(), shown);
  const float top = line.to.y - px(40);
  liquid(draw, {left, top}, {right, top + px(20)}, fraction, palette_.accent);
  const ImVec2 knob{left + (right - left) * fraction, top + px(10)};
  const float radius = px(17 + 3 * line.hover);
  // The coin rolls along the track. The usual value, one, lies Fam up, a changed one lies skull up.
  constexpr float kInPicture = 1.98F;
  ImGui::PushID("side");
  const float changed = animate(id_of(name), std::abs(value - 1) > 0.01F ? 1.0F : 0.0F, 5);
  ImGui::PopID();
  const std::string& coin = art::coin_frame(static_cast<int>(std::lround((1 - changed) * art::kCoinFrames / 2)));
  if (graphics_->picture(coin)) {
    turned(draw, coin, knob, radius * kInPicture, (right - left) * (fraction - (1 - lowest) / (highest - lowest)) / px(17), 1);
  } else {
    draw.AddCircleFilled(knob, radius * 0.7F, accent());
  }
  return finished;
}

void Skin::gauge(std::string_view name, int value, int limit, const ImVec4& tint) const {
  constexpr float kHeight = 50;
  const ImVec2 from = ImGui::GetCursorScreenPos();
  const ImVec2 to{from.x + ImGui::GetContentRegionAvail().x, from.y + px(kHeight)};
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  const float fraction = limit > 0 ? static_cast<float>(value) / static_cast<float>(limit) : 1.0F;
  liquid(draw, from, to, fraction, tint);
  const std::string amount = std::format("{} / {}", value, limit);
  const ImVec2 box = measure(Face::kHeading, px(25), amount);
  const float top = (from.y + to.y - box.y) / 2;
  const ImU32 shadow = IM_COL32(0, 0, 0, 170);
  label(draw, Face::kHeading, px(25), {from.x + px(24) + px(2), top + px(2)}, shadow, name);
  label(draw, Face::kHeading, px(25), {from.x + px(24), top}, IM_COL32_WHITE, name);
  label(draw, Face::kHeading, px(25), {to.x - px(24) - box.x + px(2), top + px(2)}, shadow, amount);
  label(draw, Face::kHeading, px(25), {to.x - px(24) - box.x, top}, IM_COL32_WHITE, amount);
  ImGui::Dummy({to.x - from.x, to.y - from.y});
}

void Skin::stat(std::string_view name, const std::string& value, float glow) const {
  const ImVec2 at = ImGui::GetCursorScreenPos();
  const ImVec2 small = measure(Face::kBody, px(18), name);
  const ImVec2 large = measure(Face::kHeading, px(30), value);
  const float width = std::max({small.x, large.x, px(58)});
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  label(draw, Face::kBody, px(18), {at.x + (width - small.x) / 2, at.y - px(2)}, color::kMuted, name);
  const ImVec2 place{at.x + (width - large.x) / 2, at.y + px(20)};
  label(draw, Face::kHeading, px(30), place, color::kText, value);
  if (glow > 0) label(draw, Face::kHeading, px(30), place, accent(glow), value);
  ImGui::Dummy({width, px(62)});
}

}  // namespace pukey::ui
