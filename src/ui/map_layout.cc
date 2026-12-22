#include "ui/map_layout.hh"

#include <algorithm>

namespace pukey::ui::map_layout {

ImVec2 corner_of(const story::Node& node) {
  return {static_cast<float>(node.column) * kStep.x, static_cast<float>(node.row) * kStep.y};
}

Curve curve_of(const story::Edge& edge) {
  const ImVec2 from = corner_of(*story::find_node(edge.from));
  const ImVec2 to = corner_of(*story::find_node(edge.to));
  const ImVec2 start{from.x + kNode.x, from.y + kNode.y / 2};
  const ImVec2 end{to.x, to.y + kNode.y / 2};
  const float bend = std::max(30.0F, (end.x - start.x) * 0.45F);
  return {start, {start.x + bend, start.y}, {end.x - bend, end.y}, end};
}

ImVec2 point_on(const Curve& curve, float t) {
  const float u = 1 - t;
  const float a = u * u * u;
  const float b = 3 * u * u * t;
  const float c = 3 * u * t * t;
  const float d = t * t * t;
  return {a * curve.start.x + b * curve.start_pull.x + c * curve.end_pull.x + d * curve.end.x,
          a * curve.start.y + b * curve.start_pull.y + c * curve.end_pull.y + d * curve.end.y};
}

ImVec2 caption_of(const story::Edge& edge) {
  constexpr int kHalvings = 16;
  const Curve curve = curve_of(edge);
  const float wanted = curve.start.x + kGap * kCaptionPlace;
  float low = 0;
  float high = 1;
  for (int i = 0; i < kHalvings; ++i) {  // x only grows along an edge
    const float middle = (low + high) / 2;
    (point_on(curve, middle).x < wanted ? low : high) = middle;
  }
  return point_on(curve, high);
}

Rows rows_of(ImFont& font, std::string_view caption, float size) {
  const float width = kCaption.x * size / kCaptionText - 2 * kCaptionPadding.x;
  const char* const last = caption.data() + caption.size();
  Rows rows;
  for (const char* at = caption.data(); at < last && rows.count < rows.text.size(); ++rows.count) {
    const char* stop = font.CalcWordWrapPosition(size, at, last, width);
    if (stop == at) ++stop;
    rows.text[rows.count] = {at, stop};
    for (at = stop; at < last && *at == ' ';) ++at;
  }
  return rows;
}

}  // namespace pukey::ui::map_layout
