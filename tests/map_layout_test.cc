#include <algorithm>
#include <cfloat>
#include <cmath>

#include "check.hh"
#include "i18n/translator.hh"
#include "ui/map_layout.hh"
#include "ui/skin.hh"

using namespace pukey;
using namespace pukey::ui::map_layout;

namespace {

float distance(ImVec2 point, const Curve& curve) {
  constexpr int kSteps = 1000;
  float nearest = FLT_MAX;
  for (int i = 0; i <= kSteps; ++i) {
    const ImVec2 at = point_on(curve, static_cast<float>(i) / kSteps);
    nearest = std::min(nearest, std::hypot(at.x - point.x, at.y - point.y));
  }
  return nearest;
}

bool overlap(ImVec2 center, ImVec2 size, ImVec2 other_center, ImVec2 other_size) {
  return std::abs(center.x - other_center.x) < (size.x + other_size.x) / 2 &&
         std::abs(center.y - other_center.y) < (size.y + other_size.y) / 2;
}

void caption_belongs_to_its_edge() {
  constexpr float kOwn = 2;
  constexpr float kOther = 25;
  for (const story::Edge& edge : story::edges()) {
    const ImVec2 caption = caption_of(edge);
    CHECK(distance(caption, curve_of(edge)) < kOwn);
    for (const story::Edge& other : story::edges()) {
      if (other.to == edge.to) continue;  // arrows into one node meet at it, and the outcome is the same
      const bool clear = distance(caption, curve_of(other)) > kOther;
      if (!clear) std::printf("%s-%s reads as %s-%s\n", edge.from.data(), edge.to.data(), other.from.data(), other.to.data());
      CHECK(clear);
    }
  }
}

void captions_never_overlap() {
  const auto edges = story::edges();
  for (std::size_t i = 0; i < edges.size(); ++i) {
    for (std::size_t j = i + 1; j < edges.size(); ++j) {
      const bool clash = overlap(caption_of(edges[i]), kCaption, caption_of(edges[j]), kCaption);
      if (clash) std::printf("%s-%s over %s-%s\n", edges[i].from.data(), edges[i].to.data(), edges[j].from.data(), edges[j].to.data());
      CHECK(!clash);
    }
    for (const story::Node& node : story::nodes()) {
      const ImVec2 corner = corner_of(node);
      CHECK(!overlap(caption_of(edges[i]), kCaption, {corner.x + kNode.x / 2, corner.y + kNode.y / 2}, kNode));
    }
  }
}

// An arrow behind a node would look as if it went through it.
void edges_keep_clear_of_other_nodes() {
  constexpr int kSteps = 200;
  constexpr float kMargin = 6;
  for (const story::Edge& edge : story::edges()) {
    const Curve curve = curve_of(edge);
    for (const story::Node& node : story::nodes()) {
      if (node.id == edge.from || node.id == edge.to) continue;
      const ImVec2 corner = corner_of(node);
      const ImVec2 center{corner.x + kNode.x / 2, corner.y + kNode.y / 2};
      bool clear = true;
      for (int i = 0; i <= kSteps; ++i) {
        clear = clear && !overlap(point_on(curve, static_cast<float>(i) / kSteps), {kMargin, kMargin}, center, kNode);
      }
      if (!clear) std::printf("%s-%s runs behind %s\n", edge.from.data(), edge.to.data(), node.id.data());
      CHECK(clear);
    }
  }
}

// A longer translation must neither spill over the next caption nor be cut in the middle of a word.
void captions_fit_in_every_language() {
  ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;  // letters are then measured on demand
  io.IniFilename = nullptr;
  io.DisplaySize = {1920, 1080};
  ui::Skin::load_fonts();
  ImGui::NewFrame();
  ImFont& font = *ImGui::GetFont();  // the first one loaded, the one the map uses
  for (const i18n::LanguageInfo& info : i18n::kLanguageList) {
    const i18n::Translator tr(info.language);
    for (const story::Edge& edge : story::edges()) {
      const std::string_view caption = tr(edge.label);
      const Rows rows = rows_of(font, caption, kCaptionText);
      std::size_t shown = 0;
      bool whole = true;
      for (std::size_t i = 0; i < rows.count; ++i) {
        shown += rows.text[i].size();
        whole = whole && (i + 1 == rows.count || rows.text[i].data()[rows.text[i].size()] == ' ');
      }
      const float height = static_cast<float>(rows.count) * kCaptionText + 2 * kCaptionPadding.y;
      const bool fits = whole && height <= kCaption.y && shown + rows.count >= caption.size() + (rows.count > 0 ? 1 : 0);
      if (!fits) std::printf("caption does not fit: %s\n", caption.data());
      CHECK(fits);
    }
  }
  ImGui::EndFrame();
  ImGui::DestroyContext();
}

}  // namespace

void test_map_layout() {
  caption_belongs_to_its_edge();
  captions_never_overlap();
  edges_keep_clear_of_other_nodes();
  captions_fit_in_every_language();
}
