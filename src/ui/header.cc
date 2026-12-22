#include "ui/header.hh"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <format>
#include <random>

#include "story/graph.hh"
#include "ui/art.hh"
#include "ui/widgets.hh"

namespace pukey::ui {
namespace {

constexpr float kFrameWidth = 850;
constexpr float kNarrowestFrame = 420;
constexpr float kStatsWidth = 650;  // the numbers and the trinket to the right of the frame
constexpr float kFrameHeight = 126;
constexpr float kGainTime = 2.2F;

struct Verdict {
  i18n::Text brief;
  i18n::Text line;
};
struct Verdicts {
  Verdict skull;
  Verdict fam;
};
constexpr Verdicts kForkVerdicts{{"coin.fork.skull", "coin.fork.skull_line"}, {"coin.fork.femme", "coin.fork.femme_line"}};
constexpr Verdicts kRecallVerdicts{{"coin.recall.skull", "coin.recall.skull_line"},
                                   {"coin.recall.femme", "coin.recall.femme_line"}};
constexpr Verdicts kFinalVerdicts{{"coin.fork.skull", "coin.fork.skull_line"}, {"coin.final.femme", "coin.final.femme_line"}};
constexpr Verdicts kTurnVerdicts{{"coin.turn.skull", "coin.turn.skull_line"}, {"coin.turn.femme", "coin.turn.femme_line"}};
constexpr Verdicts kPlainVerdicts{{"coin.yes", "coin.yes_line"}, {"coin.no", "coin.no_line"}};

// What the coin advises: a way at the forks, courage or care on your turn, otherwise a plain yes or no.
const Verdicts& verdicts_for(const View& view) {
  const story::Node* here = story::current_node(view.state);
  const std::string_view place = here == nullptr ? std::string_view{} : here->id;
  if (place == "fork") return kForkVerdicts;
  if (place == "recall") return kRecallVerdicts;
  if (place == "final") return kFinalVerdicts;
  return story::is_players_turn(view.stage) ? kTurnVerdicts : kPlainVerdicts;
}

const Verdict& verdict_of(const View& view, CoinSide side) {
  const Verdicts& verdicts = verdicts_for(view);
  return side == CoinSide::kSkull ? verdicts.skull : verdicts.fam;
}

CoinSide random_side() {
  std::minstd_rand random(static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()));
  random.discard(3);
  return (random() >> 10 & 1U) != 0 ? CoinSide::kSkull : CoinSide::kFam;
}

void small_glass(const Skin& skin, ImDrawList& draw, ImVec2 center, float height, float fill) {
  constexpr float kAspect = 0.713F;
  skin.glass(draw, {center.x - height * kAspect / 2, center.y - height / 2}, height, fill);
}

void cards(const Skin& skin, ImDrawList& draw, ImVec2 center, float alpha) {
  const float breath = 0.04F * std::sin(skin.time() * 1.6F);
  for (int i = -1; i <= 1; ++i) {
    const float side = static_cast<float>(i);
    skin.turned(draw, art::kCardBack, {center.x + side * skin.px(26), center.y + skin.px(6) * side * side}, skin.px(46),
           side * (0.24F + breath), alpha);
  }
}

// Three glasses swap places in a circle.
void shuffle(const Skin& skin, ImDrawList& draw, ImVec2 center) {
  const float clock = skin.time() * 1.1F;
  const float part = clock - std::floor(clock);
  const float swap = part * part * (3 - 2 * part);
  const int pair = static_cast<int>(clock) % 2;  // which two swap: the left with the middle one or the middle one with the right
  const float gap = skin.px(38);
  const float hop = std::sin(part * 3.14159F) * skin.px(17);
  const float left = center.x + gap * static_cast<float>(pair - 1);
  small_glass(skin, draw, {center.x + gap * static_cast<float>(1 - 2 * pair) , center.y}, skin.px(46), 1);
  small_glass(skin, draw, {left + gap * swap, center.y - hop}, skin.px(46), 1);
  small_glass(skin, draw, {left + gap * (1 - swap), center.y + hop * 0.6F}, skin.px(46), 1);
}

}  // namespace

void Header::Counter::step(int now, bool known, float seconds) {
  constexpr float kRollSpeed = 7;
  constexpr float kGlowTime = 1.4F;
  if (!known) {
    shown = static_cast<float>(now);
  } else if (now != value) {
    glow = 1;
  }
  value = now;
  shown += (static_cast<float>(now) - shown) * (1 - std::exp(-seconds * kRollSpeed));
  if (std::abs(static_cast<float>(now) - shown) < 0.5F) shown = static_cast<float>(now);
  glow = std::max(glow - seconds / kGlowTime, 0.0F);
}

void Header::step(const View& view, float seconds) {
  const game::State& s = view.state;
  level_.step(s.level, known_, seconds);
  wins_.step(s.level_wins, known_, seconds);
  lives_.step(s.lives, known_, seconds);
  limit_.step(s.alcohol_max, known_, seconds);
  coins_.step(s.coins, known_, seconds);
  known_ = s.loaded;
  stage_.step(view.stage, seconds);
  coin_.rest_on(story::is_players_turn(view.stage) ? CoinSide::kSkull : CoinSide::kFam);
  coin_.step(seconds);
  gain_age_ += seconds;
  for (const story::Event& event : reader_.fresh(view.events)) {
    if (event.what != story::Happening::kCoins) continue;
    coin_.spin();
    gain_ = gain_age_ < 0.5F ? gain_ + event.amount : event.amount;
    gain_age_ = 0;
  }
}

i18n::Text Header::take_saying(const View& view) {
  const auto side = coin_.take_result();
  return side ? verdict_of(view, *side).line : i18n::Text{};
}

void Header::draw_coin(const Context& ui, ImVec2 at) {
  constexpr float kSide = 56;
  constexpr float kFlight = 34;    // how high a tossed coin flies
  constexpr float kInPicture = 1.98F;  // in the toss frames the coin takes half of the picture
  const Skin& skin = ui.skin;
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  const float side = skin.px(kSide);
  ImGui::SetCursorScreenPos(at);
  if (ImGui::InvisibleButton("coin", {side, side})) coin_.toss(random_side());
  const bool hovered = ImGui::IsItemHovered();
  const float hover = Skin::animate(ImGui::GetItemID(), hovered ? 1.0F : 0.0F);
  const float height = coin_.height();
  const float middle = at.x + side / 2;
  const float half = side / 2 * kInPicture * (1 + 0.45F * height + 0.08F * hover);
  skin.turned(draw, art::coin_frame(coin_.frame()), {middle, at.y + side / 2 - skin.px(kFlight) * height}, half,
              0.09F * std::sin(skin.time() * 1.1F), 1);

  const auto below = [&](std::string_view line, float size, ImU32 tint, float alpha, float shift) {
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);
    const ImVec2 box = skin.measure(Face::kHeading, skin.px(size), line);
    skin.label(draw, Face::kHeading, skin.px(size), {middle - box.x / 2, at.y + side + skin.px(shift)}, tint, line);
    ImGui::PopStyleVar();
  };
  const float age = gain_age_ / kGainTime;
  if (coin_.shows_result()) {
    below(ui.tr(verdict_of(ui.view, coin_.side()).brief), 19, skin.accent(), 1, 2);
  } else if (age < 1 && gain_ != 0) {
    below(std::format("{:+}", gain_), 24, gain_ > 0 ? color::kGold : color::kBad, std::min((1 - age) * 3, 1.0F), 14 * age - 2);
  } else if (hover > 0.05F && height == 0) {
    below(ui.tr("coin.toss"), 17, color::kMuted, hover, 2);
  }
}

void Header::draw_stats(const Context& ui, ImVec2 at) {
  const Skin& skin = ui.skin;
  const game::State& s = ui.view.state;
  ImGui::SetCursorScreenPos(at);
  ImGui::BeginGroup();
  const auto stat = [&](i18n::Text name, const std::string& value, float glow) {
    skin.stat(ui.tr(name), value, glow);
    ImGui::SameLine(0, skin.px(24));
  };
  const auto rolled = [](const Counter& counter) { return static_cast<int>(std::lround(counter.shown)); };
  stat("stat.level", std::format("{}", rolled(level_)), level_.glow);
  stat("stat.wins", std::format("{}", rolled(wins_)), wins_.glow);
  stat("stat.lives", std::format("{}/{}", rolled(lives_), s.max_lives), lives_.glow);
  stat("stat.limit", std::format("{}", rolled(limit_)), limit_.glow);
  stat("stat.coins", std::format("{}", rolled(coins_)), coins_.glow);
  const ImVec2 coin = ImGui::GetCursorScreenPos();
  ImGui::EndGroup();
  draw_coin(ui, coin);
}

// The trinket on the right shows the stage of the battle or the place.
void Header::draw_stage(const Skin& skin, const View& view, ImVec2 center) const {
  using story::Stage;
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  const float alpha = stage_.shown();
  const float time = skin.time();
  ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);
  switch (stage_.current()) {
    case Stage::kTitle:
    case Stage::kScene:
    case Stage::kEnding: break;
    case Stage::kSearchWon: {  // as many flames as places left to search
      const int left = std::clamp(view.state.searches_left, 0, 5);
      for (int i = 0; i < left; ++i) {
        const float shift = (static_cast<float>(i) - static_cast<float>(left - 1) / 2) * skin.px(24);
        skin.flame(draw, {center.x + shift, center.y + skin.px(30)}, skin.px(54), alpha, 0.15F * static_cast<float>(i + 1), false);
      }
      break;
    }
    case Stage::kSearchLost: skin.turned(draw, art::bottle(30), {center.x, center.y - skin.px(14)}, skin.px(74), std::sin(time) * 0.06F, alpha); break;
    case Stage::kDeal:
    case Stage::kTricks: cards(skin, draw, center, alpha); break;
    case Stage::kCoin: {
      const float reach = skin.px(100);
      const float toss = std::abs(std::sin(time * 3)) * skin.px(12);
      skin.image(draw, art::coin_frame(static_cast<int>(time * 22)), {center.x - reach, center.y - reach - toss},
                 {center.x + reach, center.y + reach - toss});
      break;
    }
    case Stage::kRules: skin.turned(draw, art::kSpiral, center, skin.px(56), -time * 1.5F, alpha); break;
    case Stage::kShuffle: shuffle(skin, draw, center); break;
    case Stage::kPickGlass: small_glass(skin, draw, {center.x, center.y + std::sin(time * 3) * skin.px(4)}, skin.px(96), 1); break;
    case Stage::kFamPicks: {
      const float lean = std::floor(std::sin(time * 1.7F) * 1.5F + 0.5F) * skin.px(38);
      for (int i = -1; i <= 1; ++i) small_glass(skin, draw, {center.x + static_cast<float>(i) * skin.px(38), center.y + skin.px(12)}, skin.px(46), 1);
      const ImVec2 tip{center.x + lean, center.y - skin.px(18) + std::sin(time * 6) * skin.px(3)};
      draw.AddTriangleFilled({tip.x - skin.px(9), tip.y - skin.px(13)}, {tip.x + skin.px(9), tip.y - skin.px(13)}, tip, skin.accent());
      break;
    }
    case Stage::kCheers: {
      const float knock = std::pow(std::abs(std::sin(time * 2.4F)), 3.0F) * skin.px(10);
      small_glass(skin, draw, {center.x - skin.px(34) + knock, center.y}, skin.px(66), 0.8F);
      small_glass(skin, draw, {center.x + skin.px(34) - knock, center.y}, skin.px(66), 0.8F);
      break;
    }
    case Stage::kFamDown: skin.turned(draw, art::soul(art::Soul::kBlue), center, skin.px(66), std::sin(time * 2) * 0.12F, alpha); break;
    case Stage::kPlayerDown:
    case Stage::kBothDown: skin.turned(draw, art::kSkullCoin, center, skin.px(100), std::sin(time * 1.4F) * 0.2F, alpha); break;
  }
  ImGui::PopStyleVar();
}

namespace {

// When the menu is larger than the screen, the frame gives way to the numbers: its middle gets shorter, the
// scrolls at the ends stay whole.
void title_frame(const Skin& skin, ImDrawList& draw, ImVec2 from, ImVec2 to) {
  constexpr float kEnd = 150;          // a scroll with the corner of the frame
  constexpr float kPictureEnd = 0.58F;  // there is only a shadow below in the picture
  constexpr float kEndShare = kEnd / kFrameWidth;
  const float end = skin.px(kEnd);
  const float middle_share = (to.x - from.x - 2 * end) / skin.px(kFrameWidth) / 2;
  skin.image(draw, art::kHeadingFrame, from, {from.x + end, to.y}, IM_COL32_WHITE, {0, 0}, {kEndShare, kPictureEnd});
  skin.image(draw, art::kHeadingFrame, {from.x + end, from.y}, {to.x - end, to.y}, IM_COL32_WHITE, {0.5F - middle_share, 0},
             {0.5F + middle_share, kPictureEnd});
  skin.image(draw, art::kHeadingFrame, {to.x - end, from.y}, to, IM_COL32_WHITE, {1 - kEndShare, 0}, {1, kPictureEnd});
}

}  // namespace

void Header::draw(const Context& ui, ImVec2 from) {
  const Skin& skin = ui.skin;
  const game::State& s = ui.view.state;
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  const float free = ImGui::GetIO().DisplaySize.x - from.x - skin.px(kStatsWidth);
  const ImVec2 to{from.x + std::clamp(free, skin.px(kNarrowestFrame), skin.px(kFrameWidth)), from.y + skin.px(kFrameHeight)};
  title_frame(skin, draw, from, to);
  const story::Node* here = story::current_node(s);
  const std::string_view title = ui.tr(here == nullptr ? i18n::Text("header.main_menu") : here->title);
  std::string place = s.loaded ? describe_place(s, ui.tr) : std::string(ui.tr("header.start"));
  if (const i18n::Text hint = story::stage_hint(ui.view.stage); !hint.empty()) place.append("  ·  ").append(ui.tr(hint));
  const ImVec2 title_box = skin.measure(Face::kHeading, skin.px(30), title);
  const ImVec2 place_box = skin.measure(Face::kBody, skin.px(18), place);
  const float center = (from.x + to.x) / 2;
  skin.label(draw, Face::kHeading, skin.px(30), {center - title_box.x / 2, from.y + skin.px(32)}, skin.accent(), title);
  skin.label(draw, Face::kBody, skin.px(18), {center - place_box.x / 2, from.y + skin.px(74)},
             story::is_players_turn(ui.view.stage) ? color::kText : color::kMuted, place);
  if (!s.loaded) return;
  draw_stats(ui, {to.x + skin.px(26), from.y + skin.px(32)});
  if (ui.preferences.details) draw_stage(skin, ui.view, {to.x + skin.px(576), from.y + skin.px(62)});
}

}  // namespace pukey::ui
