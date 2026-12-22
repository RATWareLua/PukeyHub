#include "ui/companion.hh"

#include <algorithm>
#include <cmath>
#include <span>

#include "ui/widgets.hh"

namespace pukey::ui {
namespace {

using story::Happening;

constexpr float kLineTime = 6.5F;
constexpr float kPlace = 190;    // room for the thing; square ones and bottles stand in its middle
constexpr float kTallest = 236;

std::span<const i18n::Text> lines_about(const story::Event& event) {
  static constexpr i18n::Text kDrank[] = {"talk.drank1", "talk.drank2", "talk.drank3"};
  static constexpr i18n::Text kEarned[] = {"talk.earned1", "talk.earned2"};
  static constexpr i18n::Text kSpent[] = {"talk.spent1", "talk.spent2"};
  static constexpr i18n::Text kLifeLost[] = {"talk.life_lost1", "talk.life_lost2"};
  static constexpr i18n::Text kLifeBack[] = {"talk.life_back"};
  static constexpr i18n::Text kWon[] = {"talk.won1", "talk.won2", "talk.won3"};
  static constexpr i18n::Text kLost[] = {"talk.lost1", "talk.lost2"};
  static constexpr i18n::Text kLevel[] = {"talk.level"};
  static constexpr i18n::Text kFound[] = {"talk.found1", "talk.found2"};
  static constexpr i18n::Text kEnding[] = {"talk.ending"};
  static constexpr i18n::Text kTrick[] = {"talk.femme_trick"};
  switch (event.what) {
    case Happening::kDrank: return kDrank;
    case Happening::kFamDrank: return {};
    case Happening::kCoins: return event.amount > 0 ? std::span<const i18n::Text>(kEarned) : kSpent;
    case Happening::kLifeLost: return kLifeLost;
    case Happening::kLifeBack: return kLifeBack;
    case Happening::kRoundWon: return kWon;
    case Happening::kRoundLost: return kLost;
    case Happening::kLevelUp: return kLevel;
    case Happening::kFound: return kFound;
    case Happening::kEndingReached: return kEnding;
    case Happening::kFamTrick: return kTrick;
  }
  return {};
}

// The first count letters of a line. A letter may take several bytes and must not be cut in the middle.
std::string_view first_letters(std::string_view line, int count) {
  std::size_t end = 0;
  while (end < line.size() && count > 0) {  // bound: every pass moves end by at least a byte
    ++end;
    while (end < line.size() && (static_cast<unsigned char>(line[end]) & 0xC0U) == 0x80U) ++end;  // bound: length of the line
    --count;
  }
  return line.substr(0, end);
}

}  // namespace

void Companion::say(i18n::Text line) {
  line_ = line;
  line_age_ = 0;
  silence_ = 0;
}

void Companion::say_next() {
  if (scene_ == nullptr) return;
  const auto count = std::ranges::count_if(scene_->lines, [](i18n::Text line) { return !line.empty(); });
  if (count > 0) say(scene_->lines[static_cast<std::size_t>(next_line_++ % count)]);
}

void Companion::react(const story::Event& event) {
  constexpr float kPause = 2.5F;  // news does not interrupt what has just been said
  hop(event.what == Happening::kRoundWon || event.what == Happening::kLevelUp ? 3.4F : 1.8F);
  const auto lines = lines_about(event);
  if (!lines.empty() && (line_age_ > kLineTime || silence_ > kPause)) {
    say(lines[static_cast<std::size_t>(event.number) % lines.size()]);
  }
}

void Companion::step(const Scene& scene, const View& view, bool talks, float seconds) {
  constexpr float kStiffness = 240;
  constexpr float kFriction = 7.5F;
  constexpr float kLongestSilence = 45;
  constexpr float kFirstWords = 1.6F;  // after a change of place: appear first, talk later
  talks_ = talks;
  const bool in_battle = story::in_battle(view.stage);
  if (&scene != scene_ || in_battle != in_battle_) {
    if (&scene != scene_) {
      next_line_ = 0;
      silence_ = kLongestSilence - kFirstWords;
    }
    scene_ = &scene;
    in_battle_ = in_battle;
  }
  const Mascot wanted = mascot_of(scene, in_battle);
  shown_item_.step(wanted.asset, seconds);
  if (shown_item_.current() == wanted.asset) mascot_ = wanted;
  line_age_ += seconds;
  silence_ += seconds;
  for (const story::Event& event : reader_.fresh(view.events)) react(event);
  if (silence_ > kLongestSilence) say_next();
  speed_ += (-height_ * kStiffness - speed_ * kFriction) * std::min(seconds, 0.03F);
  height_ = std::clamp(height_ + speed_ * std::min(seconds, 0.03F), -0.3F, 0.12F);
}

// Rows are split by the finished line: otherwise a half-typed word would first fit in a row and then jump to the next.
void Companion::draw_typed(const Skin& skin, std::string_view line, ImVec2 at, float size, float room) const {
  constexpr float kLettersPerSecond = 34;
  const char* const typed_end = line.data() + first_letters(line, static_cast<int>(line_age_ * kLettersPerSecond)).size();
  std::string_view rest = line;
  while (!rest.empty() && rest.data() < typed_end) {  // bound: every row takes at least a letter
    const std::string_view row = skin.first_row(Face::kBody, size, rest, room);
    if (row.empty()) return;
    const auto typed = std::min(row.size(), static_cast<std::size_t>(typed_end - row.data()));
    skin.label(*ImGui::GetWindowDrawList(), Face::kBody, size, at, color::kText, row.substr(0, typed));
    at.y += size;
    rest.remove_prefix(row.size());
    rest.remove_prefix(std::min(rest.find_first_not_of(' '), rest.size()));
  }
}

void Companion::draw_bubble(const Skin& skin, std::string_view line, ImVec2 bottom_left) const {
  constexpr float kTextSize = 20;
  const float alpha = std::clamp(std::min(line_age_ * 5, (kLineTime - line_age_) * 2.5F), 0.0F, 1.0F);
  if (alpha <= 0 || line.empty() || !talks_) return;
  const float room = skin.px(138);
  const ImVec2 box = skin.measure(Face::kBody, skin.px(kTextSize), line, room);
  const ImVec2 inset{skin.px(15), skin.px(12)};
  const ImVec2 to{bottom_left.x + skin.px(196) + room + 2 * inset.x, bottom_left.y - skin.px(72) + skin.px(8) * (1 - alpha)};
  const ImVec2 from{to.x - box.x - 2 * inset.x, to.y - box.y - 2 * inset.y};
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);
  const float tail = from.y + (to.y - from.y) * 0.62F;
  draw.AddTriangleFilled({from.x - skin.px(11), tail + skin.px(8)}, {from.x + skin.px(4), tail - skin.px(7)},
                         {from.x + skin.px(4), tail + skin.px(9)}, skin.accent(0.9F));
  draw.AddRectFilled(from, to, skin.accent(0.9F), skin.px(9));
  draw.AddRectFilled({from.x + skin.px(1.5F), from.y + skin.px(1.5F)}, {to.x - skin.px(1.5F), to.y - skin.px(1.5F)},
                     ImGui::GetColorU32(ImVec4(0.07F, 0.04F, 0.07F, 0.96F)), skin.px(8));
  draw_typed(skin, line, {from.x + inset.x, from.y + inset.y}, skin.px(kTextSize), room);
  ImGui::PopStyleVar();
}

void Companion::draw(const Skin& skin, const i18n::Translator& tr, ImVec2 bottom_left, float room) {
  constexpr float kSmallest = 110;
  if (room < skin.px(kSmallest)) return;
  const Picture picture = skin.picture(mascot_.asset);
  if (!picture) return;
  const ImVec2 cut{(mascot_.to_x - mascot_.from_x) * picture.size.x, (mascot_.to_y - mascot_.from_y) * picture.size.y};
  const float scale = std::min(skin.px(kPlace) / cut.x, std::min(skin.px(kTallest), room) / cut.y);
  // It squats and stretches: the volume stays the same.
  const float stretch = 1 - height_ * 0.55F;
  const ImVec2 size{cut.x * scale / std::sqrt(stretch), cut.y * scale * stretch};
  const float lift = std::min(height_, 0.0F) * cut.y * scale;
  const ImVec2 from{bottom_left.x + (skin.px(kPlace) - size.x) / 2, bottom_left.y - size.y + lift};
  ImGui::SetCursorScreenPos({from.x, from.y - lift});
  if (ImGui::InvisibleButton("companion", size)) {
    hop(2.6F);
    say_next();
  }
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  const float shade = 1 + height_ * 1.6F;
  draw.AddEllipseFilled({bottom_left.x + skin.px(kPlace / 2), bottom_left.y - skin.px(4)},
                        {size.x * 0.42F * shade, skin.px(8) * shade}, IM_COL32(0, 0, 0, 120));
  skin.swaying(draw, mascot_.asset, from, {from.x + size.x, from.y + size.y},
               IM_COL32(255, 255, 255, static_cast<int>(shown_item_.shown() * 255)), {mascot_.from_x, mascot_.from_y},
               {mascot_.to_x, mascot_.to_y});
  draw_bubble(skin, tr(line_), bottom_left);
}

}  // namespace pukey::ui
