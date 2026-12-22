#pragma once
#include <imgui.h>

#include <array>
#include <cstddef>
#include <string_view>

#include "story/graph.hh"

// Geometry of the story map in map units: zoom 1, the node of column 0 and row 0 at the origin.
namespace pukey::ui::map_layout {

inline constexpr ImVec2 kNode{226, 64};
inline constexpr ImVec2 kStep{400, 100};
inline constexpr float kGap = kStep.x - kNode.x;
// Captions stand past the middle of the gap: the choices of a fork leave it together and part on the way.
inline constexpr float kCaptionPlace = 0.6F;
// Room for one caption between the node ahead and the caption of the next choice.
inline constexpr ImVec2 kCaption{2 * kGap * (1 - kCaptionPlace) - 8, 46};
inline constexpr ImVec2 kCaptionPadding{7, 2};
inline constexpr float kCaptionText = 17;

struct Curve {
  ImVec2 start;
  ImVec2 start_pull;
  ImVec2 end_pull;
  ImVec2 end;
};

[[nodiscard]] ImVec2 corner_of(const story::Node& node);
[[nodiscard]] Curve curve_of(const story::Edge& edge);
[[nodiscard]] ImVec2 point_on(const Curve& curve, float t);
// Center of the caption: a point of the edge itself, in the gap right after the node it leaves.
[[nodiscard]] ImVec2 caption_of(const story::Edge& edge);

struct Rows {
  std::array<std::string_view, 3> text;
  std::size_t count = 0;
};
// Breaks a caption between words so that it is not wider than kCaption. size is kCaptionText with the zoom applied.
[[nodiscard]] Rows rows_of(ImFont& font, std::string_view caption, float size);

}  // namespace pukey::ui::map_layout
