#pragma once
#include <imgui.h>

#include <string>
#include <string_view>

#include "ui/graphics.hh"
#include "ui/scenery.hh"
#include "ui/theme.hh"

namespace pukey::ui {

enum class Face { kBody, kHeading };
enum class ButtonLook { kPlain, kPrimary };
enum class Mark { kDone, kMissing, kManual };  // done, not done, "cannot be checked"

// How the menu looks: draws its own buttons, rows and gauges with pictures of the game and shaders.
// Sizes are given for a screen 1080 high and converted with px().
class Skin {
 public:
  struct Look {
    story::Mood mood = story::Mood::kTitle;
    int level = 1;
    float drunk = 0;
    float haze = 0;
    float scale = 1;
    bool motion = true;
  };

  static void load_fonts();
  void begin_frame(Graphics& graphics, const Look& look);
  void stir() { wave_ = 1; }      // a wave runs across the menu
  void grieve() { sorrow_ = 1; }  // the menu fades for a moment

  [[nodiscard]] float px(float units) const { return units * scale_; }
  [[nodiscard]] ImU32 accent(float alpha = 1) const;
  [[nodiscard]] float time() const { return time_; }
  [[nodiscard]] EffectSettings effect(ImVec2 size) const;
  // Smoothly leads a value to its target, a separate one for every id.
  [[nodiscard]] static float animate(ImGuiID id, float target, float speed = 14);

  [[nodiscard]] Picture picture(std::string_view asset) const { return graphics_->picture(asset); }
  // Drawing into a given place. image returns false until the game has given the picture.
  bool image(ImDrawList& draw, std::string_view asset, ImVec2 from, ImVec2 to, ImU32 tint = IM_COL32_WHITE,
             ImVec2 uv_from = {0, 0}, ImVec2 uv_to = {1, 1}) const;
  bool swaying(ImDrawList& draw, std::string_view asset, ImVec2 from, ImVec2 to, ImU32 tint = IM_COL32_WHITE,
               ImVec2 uv_from = {0, 0}, ImVec2 uv_to = {1, 1}) const;
  // Fills a rectangle with a picture, cropping the edges and keeping the proportions.
  bool cover(ImDrawList& draw, std::string_view asset, ImVec2 from, ImVec2 to, ImU32 tint = IM_COL32_WHITE) const;
  void frame(ImDrawList& draw, std::string_view asset, ImVec2 from, ImVec2 to, float source_border, float border,
             bool filled, ImU32 tint = IM_COL32_WHITE) const;
  // A picture turned around its centre. half is half of the height.
  void turned(ImDrawList& draw, std::string_view asset, ImVec2 center, float half, float angle, float alpha) const;
  // The carved frame of a painting. The ornaments stay as drawn, only the smooth rails stretch.
  void picture_frame(ImDrawList& draw, ImVec2 from, ImVec2 to, float border) const;
  void panel(ImDrawList& draw, ImVec2 from, ImVec2 to, float alpha = 1) const;
  void card(ImDrawList& draw, ImVec2 from, ImVec2 to) const;
  void stroke(ImDrawList& draw, std::string_view asset, ImVec2 from, ImVec2 to, float hover, float alpha = 1) const;
  // The same, but in its own colour, not in the colour of the mood.
  void brushed(ImDrawList& draw, std::string_view asset, ImVec2 from, ImVec2 to, const ImVec4& paint, float hover,
               float alpha) const;
  // A glass of the given height; returns its width. fill is how much is poured, pour is whether the stream shows; both 0 to 1.
  float glass(ImDrawList& draw, ImVec2 at, float height, float fill, float pour = 0) const;
  // The flame of a candle on its wick. strength: 1 burns evenly, more is a flare. seed, 0 to 1, is a rhythm of its own.
  void flame(ImDrawList& draw, ImVec2 wick, float height, float strength, float seed, bool cold) const;
  bool logo(ImDrawList& draw, ImVec2 from, ImVec2 to) const;
  void trim(ImDrawList& draw, Trim kind, ImVec2 from, ImVec2 to, float alpha) const;
  // The wet ring of a glass.
  void stain(ImDrawList& draw, ImVec2 center, float radius, float seed, float alpha) const;
  // The cursor of the game itself. ImGui draws one until the picture arrives.
  [[nodiscard]] bool has_cursor() const;
  void cursor(ImDrawList& draw) const;
  // The background of the menu over the whole screen. It hardly shows under the panel and is simplified there.
  void backdrop(ImDrawList& draw, ImVec2 screen, ImVec2 panel_from, ImVec2 panel_to) const;
  // Smoke, ink of the level and fog. Drawn last, above the whole menu.
  void veil(ImDrawList& draw, ImVec2 from, ImVec2 to) const;
  void liquid(ImDrawList& draw, ImVec2 from, ImVec2 to, float fraction, const ImVec4& tint) const;
  void number(ImDrawList& draw, int value, ImVec2 at, float height) const;
  void label(ImDrawList& draw, Face face, float size, ImVec2 at, ImU32 tint, std::string_view line,
             float wrap = 0) const;
  // Text over the colour of the mood.
  void accent_label(ImDrawList& draw, Face face, float size, ImVec2 at, std::string_view line) const;
  // How much of the text fits into the first line of width wrap; breaks between words, as label does.
  [[nodiscard]] std::string_view first_row(Face face, float size, std::string_view text, float wrap) const;
  [[nodiscard]] ImVec2 measure(Face face, float size, std::string_view line, float wrap = 0) const;

  // Items in the flow of the window.
  void title(std::string_view line, ImU32 tint, float size = 34) const;
  void section(std::string_view line) const;
  // news: the page has something new, a flame burns at the item.
  bool navigation(std::string_view name, bool selected, bool news) const;
  bool button(std::string_view name, ImVec2 size = {}, ButtonLook look = ButtonLook::kPlain) const;
  bool toggle(std::string_view name, std::string_view hint, bool& value) const;
  // true: the slider was released and the value is final.
  bool slider(std::string_view name, std::string_view hint, float& value, float lowest, float highest, float step,
              const std::string& shown) const;
  // A row with a value on the right; a click is for changing it.
  bool option(std::string_view name, std::string_view hint, std::string_view shown, bool active) const;
  // A row of a list with a mark.
  void mark(Mark kind, std::string_view line) const;
  bool link(std::string_view name, ImU32 tint) const;
  void input(const char* id, const char* hint, std::string& value, float width) const;
  bool choice(std::string_view name, bool selected, float width) const;
  // A window above the menu, opened with ImGui::OpenPopup. true: close it with ImGui::EndPopup.
  // The window finds its height itself, width is in units of the layout.
  [[nodiscard]] bool dialog(const char* id, float width) const;
  void gauge(std::string_view name, int value, int limit, const ImVec4& tint) const;
  void stat(std::string_view name, const std::string& value, float glow) const;

 private:
  void fill_with(ImDrawList& draw, Effect kind, ImVec2 from, ImVec2 to) const;
  void fill_with(ImDrawList& draw, Effect kind, ImVec2 from, ImVec2 to, const EffectSettings& settings) const;
  [[nodiscard]] ImU32 on_accent() const;
  struct Row {
    ImVec2 from;
    ImVec2 to;
    bool clicked = false;
    float hover = 0;
  };
  [[nodiscard]] Row row(std::string_view id, float height) const;
  void apply_style(float scale);
  void apply_colors() const;
  [[nodiscard]] static ImFont* font(Face face);

  Graphics* graphics_ = nullptr;  // lives longer than a frame, changes together with the device
  Palette palette_ = palette_for(story::Mood::kTitle);
  float scale_ = 0;
  float time_ = 0;
  float drunk_ = 0;
  float haze_ = 0;
  float flash_ = 0;
  float wave_ = 0;
  float sorrow_ = 0;
  story::Mood mood_ = story::Mood::kTitle;
  int level_ = 1;
  Crossfade<Pattern> pattern_;
};

}  // namespace pukey::ui
