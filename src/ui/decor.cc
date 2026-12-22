#include "ui/decor.hh"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "ui/art.hh"

namespace pukey::ui {
namespace {

constexpr float kTurn = 2 * std::numbers::pi_v<float>;
constexpr float kSidebar = 400;  // the panel does not cover the background here

// A constant "random" number from 0 to 1: a particle gets the same one every frame.
float chance(int item, int salt) {
  auto mixed = static_cast<std::uint32_t>(item) * 2654435761U ^ static_cast<std::uint32_t>(salt) * 2246822519U;
  mixed = (mixed ^ (mixed >> 15)) * 3266489917U;
  return static_cast<float>((mixed ^ (mixed >> 16)) >> 8) / 16777216.0F;
}

float fraction(float value) { return value - std::floor(value); }

float eased(float value) {
  const float t = std::clamp(value, 0.0F, 1.0F);
  return t * t * (3 - 2 * t);
}

ImU32 with_alpha(ImU32 tint, float alpha) {
  ImVec4 color = ImGui::ColorConvertU32ToFloat4(tint);
  color.w *= std::clamp(alpha, 0.0F, 1.0F);
  return ImGui::GetColorU32(color);
}

struct Canvas {
  ImDrawList& draw;
  const Skin& skin;
  ImVec2 screen;
  float time;
  float alpha;

  // The panel covers most of the screen, so three particles out of five live in the free column on the left.
  [[nodiscard]] float column(int item) const {
    return chance(item, 1) * (item % 5 < 3 ? skin.px(kSidebar) : screen.x);
  }
  [[nodiscard]] ImU32 tint(ImU32 color, float strength) const { return with_alpha(color, alpha * strength); }
};

constexpr ImU32 kSnow = IM_COL32(214, 236, 255, 255);
constexpr ImU32 kEmber = IM_COL32(255, 150, 60, 255);
constexpr ImU32 kAsh = IM_COL32(176, 166, 172, 255);
constexpr ImU32 kPetal = IM_COL32(255, 238, 240, 255);

void star(const Canvas& c, ImVec2 at, float reach, ImU32 tint) {
  const float waist = reach * 0.12F;
  c.draw.AddQuadFilled({at.x, at.y - reach}, {at.x + waist, at.y}, {at.x, at.y + reach}, {at.x - waist, at.y}, tint);
  c.draw.AddQuadFilled({at.x - reach, at.y}, {at.x, at.y - waist}, {at.x + reach, at.y}, {at.x, at.y + waist}, tint);
}

void dust(const Canvas& c) {
  for (int i = 0; i < 46; ++i) {
    const float y = c.screen.y * (1 - fraction(c.time * (0.006F + 0.012F * chance(i, 2)) + chance(i, 3)));
    const float x = c.column(i) + std::sin(c.time * 0.3F + chance(i, 4) * kTurn) * c.skin.px(18);
    const float twinkle = 0.18F + 0.32F * (0.5F + 0.5F * std::sin(c.time * 1.3F + chance(i, 5) * kTurn));
    c.draw.AddCircleFilled({x, y}, c.skin.px(0.9F + 1.5F * chance(i, 6)), c.tint(IM_COL32(255, 226, 214, 255), twinkle), 8);
  }
}

void bubbles(const Canvas& c) {
  for (int i = 0; i < 34; ++i) {
    const float way = fraction(c.time * (0.035F + 0.05F * chance(i, 2)) + chance(i, 3));
    const float radius = c.skin.px(2.5F + 7 * chance(i, 4) * chance(i, 6)) * (0.7F + 0.3F * way);
    const ImVec2 at{c.column(i) + std::sin(c.time * 1.6F + chance(i, 5) * kTurn) * c.skin.px(7),
                    c.screen.y + c.skin.px(20) - way * (c.screen.y + c.skin.px(60))};
    const float strength = 0.55F * eased(way * 8) * eased((1 - way) * 5);
    c.draw.AddCircle(at, radius, c.tint(c.skin.accent(), strength), 0, c.skin.px(1.3F));
    c.draw.AddCircleFilled({at.x - radius * 0.35F, at.y - radius * 0.35F}, radius * 0.24F, c.tint(IM_COL32_WHITE, strength), 8);
  }
}

void drops(const Canvas& c) {
  const float ground = c.screen.y - c.skin.px(8);
  for (int i = 0; i < 24; ++i) {
    const float way = fraction(c.time * (0.28F + 0.22F * chance(i, 2)) + chance(i, 3)) * 1.25F;
    const float x = c.column(i);
    if (way < 1) {
      const float y = way * way * ground;
      const float length = c.skin.px(6 + 22 * way);
      c.draw.AddLine({x, y - length}, {x, y}, c.tint(c.skin.accent(), 0.34F), c.skin.px(1.6F));
      c.draw.AddCircleFilled({x, y}, c.skin.px(2), c.tint(c.skin.accent(), 0.6F), 8);
    } else {
      const float spread = (way - 1) * 4;
      c.draw.AddEllipse({x, ground}, {c.skin.px(16) * spread, c.skin.px(4) * spread}, c.tint(c.skin.accent(), 0.5F * (1 - spread)),
                        0, 0, c.skin.px(1.4F));
    }
  }
}

void snow(const Canvas& c, float from_x, float to_x, int count) {
  for (int i = 0; i < count; ++i) {
    const float x = c.column(i) + std::sin(c.time * 0.6F + chance(i, 5) * kTurn) * c.skin.px(16);
    if (x < from_x || x > to_x) continue;
    const float way = fraction(c.time * (0.03F + 0.05F * chance(i, 2)) + chance(i, 3));
    c.draw.AddCircleFilled({x, way * c.screen.y}, c.skin.px(1.2F + 2.6F * chance(i, 6)),
                           c.tint(kSnow, 0.25F + 0.5F * chance(i, 7)), 10);
  }
}

void embers(const Canvas& c, float from_x, float to_x, int count) {
  for (int i = 0; i < count; ++i) {
    const float way = fraction(c.time * (0.07F + 0.1F * chance(i, 2)) + chance(i, 3));
    const float x = c.column(i) + std::sin(way * 9 + chance(i, 5) * kTurn) * c.skin.px(18);
    if (x < from_x || x > to_x) continue;
    const float strength = eased((1 - way) * 1.6F) * (0.65F + 0.35F * std::sin(c.time * 9 + chance(i, 6) * kTurn));
    const ImVec2 at{x, c.screen.y * (1 - way * 0.95F)};
    c.draw.AddCircleFilled(at, c.skin.px(4.6F), c.tint(kEmber, 0.13F * strength), 10);
    c.draw.AddCircleFilled(at, c.skin.px(1 + 1.4F * chance(i, 7)), c.tint(kEmber, 0.9F * strength), 8);
  }
}

void ash(const Canvas& c) {
  for (int i = 0; i < 38; ++i) {
    const float way = fraction(c.time * (0.018F + 0.03F * chance(i, 2)) + chance(i, 3));
    const float turn = c.time * (0.5F + chance(i, 4)) + chance(i, 5) * kTurn;
    const ImVec2 at{c.column(i) + std::sin(turn) * c.skin.px(20), way * c.screen.y};
    const float size = c.skin.px(1.6F + 3 * chance(i, 6));
    const ImVec2 a{std::cos(turn) * size, std::sin(turn) * size};
    const ImVec2 b{-a.y * 0.45F, a.x * 0.45F};
    const bool glowing = i % 7 == 0;
    c.draw.AddQuadFilled({at.x - a.x, at.y - a.y}, {at.x - b.x, at.y - b.y}, {at.x + a.x, at.y + a.y}, {at.x + b.x, at.y + b.y},
                         glowing ? c.tint(c.skin.accent(), 0.8F * (0.5F + 0.5F * std::sin(c.time * 3 + turn))) : c.tint(kAsh, 0.42F));
  }
}

void hearts(const Canvas& c) {
  constexpr int kPoints = 18;
  for (int i = 0; i < 17; ++i) {
    const float way = fraction(c.time * (0.03F + 0.035F * chance(i, 2)) + chance(i, 3));
    const float beat = 1 + 0.13F * std::pow(std::max(std::sin(c.time * 4.2F + chance(i, 5) * kTurn), 0.0F), 4.0F);
    const float size = c.skin.px(0.35F + 0.55F * chance(i, 4)) * beat;
    const float lean = std::sin(c.time * 0.9F + chance(i, 6) * kTurn) * 0.3F;
    const ImVec2 at{c.column(i) + lean * c.skin.px(50), c.screen.y * (1.05F - way * 1.1F)};
    for (int k = 0; k < kPoints; ++k) {
      const float t = static_cast<float>(k) / kPoints * kTurn;
      const float x = 16 * std::pow(std::sin(t), 3.0F) * size;
      const float y = -(13 * std::cos(t) - 5 * std::cos(2 * t) - 2 * std::cos(3 * t) - std::cos(4 * t)) * size;
      c.draw.PathLineTo({at.x + x * std::cos(lean) - y * std::sin(lean), at.y + x * std::sin(lean) + y * std::cos(lean)});
    }
    c.draw.PathFillConcave(c.tint(c.skin.accent(), 0.42F * eased(way * 6) * eased((1 - way) * 4)));
  }
}

void petals(const Canvas& c) {
  constexpr int kPoints = 12;
  for (int i = 0; i < 22; ++i) {
    const float way = fraction(c.time * (0.03F + 0.03F * chance(i, 2)) + chance(i, 3));
    const float turn = c.time * (0.6F + 0.8F * chance(i, 4)) + chance(i, 5) * kTurn;
    const float flip = 0.35F + 0.65F * std::abs(std::sin(turn * 0.8F));  // a petal turns over as it flies
    const float size = c.skin.px(6 + 6 * chance(i, 6));
    const ImVec2 at{c.column(i) + std::sin(turn * 0.7F) * c.skin.px(34), c.screen.y * (way * 1.1F - 0.05F)};
    for (int k = 0; k < kPoints; ++k) {
      const float t = static_cast<float>(k) / kPoints * kTurn;
      const float x = std::cos(t) * size;
      const float y = std::sin(t) * size * 0.62F * flip * (1 - 0.35F * std::cos(t));  // one end is narrower than the other
      c.draw.PathLineTo({at.x + x * std::cos(turn) - y * std::sin(turn), at.y + x * std::sin(turn) + y * std::cos(turn)});
    }
    c.draw.PathFillConvex(c.tint(kPetal, 0.3F + 0.4F * flip));
  }
}

// The stars stand still, some of them are joined into a constellation.
void stars(const Canvas& c) {
  constexpr ImVec2 kSign[] = {{52, 250}, {140, 214}, {232, 262}, {330, 232}, {372, 330}, {300, 402}};
  const auto place = [&](int i) { return ImVec2{c.column(i), chance(i, 2) * c.screen.y}; };
  for (int i = 0; i < 64; ++i) {
    const float twinkle = 0.25F + 0.6F * std::pow(0.5F + 0.5F * std::sin(c.time * (0.6F + chance(i, 4)) + chance(i, 5) * kTurn), 3.0F);
    if (i % 6 == 0) {
      star(c, place(i), c.skin.px(4 + 8 * twinkle), c.tint(IM_COL32_WHITE, twinkle));
    } else {
      c.draw.AddCircleFilled(place(i), c.skin.px(0.9F + 0.9F * chance(i, 6)), c.tint(IM_COL32_WHITE, twinkle), 8);
    }
  }
  const float lift = c.skin.px(560);
  ImVec2 last{};
  for (const ImVec2& point : kSign) {
    const ImVec2 at{c.skin.px(point.x), c.skin.px(point.y) + lift};
    if (last.x > 0) c.draw.AddLine(last, at, c.tint(IM_COL32_WHITE, 0.22F), c.skin.px(1));
    star(c, at, c.skin.px(8 + 3 * std::sin(c.time * 1.7F + point.x)), c.tint(IM_COL32_WHITE, 0.85F));
    last = at;
  }
}

void coins(const Canvas& c) {
  for (int i = 0; i < 12; ++i) {
    const float way = fraction(c.time * (0.05F + 0.06F * chance(i, 2)) + chance(i, 3));
    const float side = c.skin.px(54 + 44 * chance(i, 4));
    const ImVec2 at{c.column(i), way * (c.screen.y + 2 * side) - side};
    const int frame = static_cast<int>(c.time * (12 + 8 * chance(i, 5)) + chance(i, 6) * art::kCoinFrames);
    c.skin.image(c.draw, art::coin_frame(frame), {at.x - side / 2, at.y - side / 2}, {at.x + side / 2, at.y + side / 2},
                 c.tint(IM_COL32_WHITE, 0.6F));
  }
}

void glints(const Canvas& c) {
  constexpr float kEvery = 4.5F;
  for (int i = 0; i < 20; ++i) {
    const float clock = c.time / kEvery + chance(i, 3);
    const float shine = std::sin(std::clamp(fraction(clock) * 4, 0.0F, 1.0F) * std::numbers::pi_v<float>);
    if (shine <= 0.01F) continue;
    const int life = i + 97 * static_cast<int>(clock);  // a new place every time
    star(c, {c.column(life - life % 5 + i % 5), chance(life, 2) * c.screen.y}, c.skin.px(6 + 13 * chance(life, 4)) * shine,
         c.tint(chance(life, 6) > 0.5F ? c.skin.accent() : IM_COL32_WHITE, 0.9F * shine));
  }
}

void drift(const Canvas& c, Drift kind) {
  const float all = c.screen.x;
  const float half = c.skin.px(kSidebar + 420);
  switch (kind) {
    case Drift::kNone: break;
    case Drift::kDust: dust(c); break;
    case Drift::kBubbles: bubbles(c); break;
    case Drift::kDrops: drops(c); break;
    case Drift::kSnow: snow(c, 0, all, 90); break;
    case Drift::kHearts: hearts(c); break;
    case Drift::kPetals: petals(c); break;
    case Drift::kStars: stars(c); break;
    case Drift::kAsh: ash(c); break;
    case Drift::kCoins: coins(c); break;
    case Drift::kGlints: glints(c); break;
    case Drift::kEmbers: embers(c, 0, all, 60); break;
    case Drift::kCrossroads:  // the door and the cold on the left, hell on the right
      snow(c, 0, half, 90);
      embers(c, half, all, 170);
      break;
  }
}

void spiral(const Canvas& c) {
  const float turn = c.time * 0.12F;
  const float reach = c.skin.px(300) * (1 + 0.04F * std::sin(c.time * 0.8F));
  const ImVec2 center{c.skin.px(196), c.screen.y * 0.56F};
  const auto corner = [&](float angle) {
    return ImVec2{center.x + std::cos(turn + angle) * reach, center.y + std::sin(turn + angle) * reach};
  };
  const Picture picture = c.skin.picture(art::kSpiral);
  if (!picture) return;
  c.draw.AddImageQuad(picture.texture, corner(-2.356F), corner(-0.785F), corner(0.785F), corner(2.356F), {0, 0}, {1, 0}, {1, 1},
                      {0, 1}, c.tint(IM_COL32_WHITE, 0.2F));
}

// The eyes follow the cursor, blink and vanish.
void eye(const Canvas& c, ImVec2 at, ImVec2 gaze, float width, float open) {
  const float away = std::hypot(gaze.x - at.x, gaze.y - at.y) + width;  // up close the pupil slides to the middle and does not jump over it
  const ImVec2 look{(gaze.x - at.x) / away, (gaze.y - at.y) / away};
  const float height = width * 0.62F * open;
  const auto lid = [&](float grow, ImU32 tint) {
    const float half = width / 2 * grow;
    c.draw.PathLineTo({at.x - half, at.y});
    c.draw.PathBezierQuadraticCurveTo({at.x, at.y - height * grow}, {at.x + half, at.y});
    c.draw.PathBezierQuadraticCurveTo({at.x, at.y + height * 0.8F * grow}, {at.x - half, at.y});
    c.draw.PathFillConvex(tint);
  };
  lid(1.55F, c.tint(c.skin.accent(), 0.14F));
  lid(1, c.tint(c.skin.accent(), 0.95F));
  const ImVec2 pupil{at.x + look.x * width * 0.17F, at.y + look.y * height * 0.12F};
  c.draw.AddEllipseFilled(pupil, {width * 0.09F, height * 0.42F}, c.tint(IM_COL32(10, 4, 10, 255), 1));
}

void watchers(const Canvas& c, ImVec2 gaze, int pairs) {
  constexpr ImVec2 kPlaces[] = {{306, 900}, {380, 560}, {1340, 129}, {380, 318}, {640, 1066}, {1560, 129}, {1180, 1066}, {382, 722}};
  const bool crowd = pairs > 1;
  const float every = crowd ? 11.0F : pairs == 1 ? 26.0F : 80.0F;  // where eyes are not expected, they flash rarely
  const float stay = crowd ? 8.0F : 6.0F;
  for (int i = 0; i < std::clamp(pairs, 1, static_cast<int>(std::size(kPlaces))); ++i) {
    const float clock = fraction((c.time + 1) / every + chance(i, 41) * (crowd ? 1.0F : 0.4F)) * every;
    if (clock > stay) continue;
    const float blink = std::abs(std::sin(clock * 1.35F + chance(i, 42) * 3));
    const float open = eased(clock * 3) * eased((stay - clock) * 3) * eased(blink * 9);
    if (open <= 0.02F) continue;
    const float width = c.skin.px(i == 0 ? 40.0F : 19.0F);
    const ImVec2 at{c.skin.px(kPlaces[i].x), kPlaces[i].y > 540 ? c.screen.y - c.skin.px(1080 - kPlaces[i].y) : c.skin.px(kPlaces[i].y)};
    eye(c, {at.x - width * 0.72F, at.y}, gaze, width, open);
    eye(c, {at.x + width * 0.72F, at.y}, gaze, width, open);
  }
}

// Where a soul is on its way, 0 to 1; above one it waits for the next flight.
float soul_way(const Skin& skin, std::size_t i) {
  constexpr float kEvery = 30;
  constexpr float kFlight = 17;
  return fraction((skin.time() + 6 + 14.0F * static_cast<float>(i)) / kEvery) * kEvery / kFlight;
}

// Souls float up along the left edge. This is the path that ignores the cursor.
ImVec2 soul_home(const Skin& skin, std::size_t i, float way) {
  return {skin.px(i == 0 ? 296.0F : 110.0F) + std::sin(way * 11) * skin.px(44),
          ImGui::GetIO().DisplaySize.y * (1.02F - way * 0.92F)};
}

void souls(const Canvas& c, const Scene& scene, const std::array<Shy, kSouls>& lights) {
  for (std::size_t i = 0; i < kSouls; ++i) {
    const std::string asset = art::soul(scene.souls[i]);
    const float way = soul_way(c.skin, i);
    if (asset.empty() || way >= 1) continue;
    const float half = c.skin.px(75 - 17.0F * static_cast<float>(i));
    const ImVec2 home = soul_home(c.skin, i, way);
    const ImVec2 at{home.x + lights[i].offset().x, home.y + lights[i].offset().y};
    const float shown = 0.85F * std::sin(way * std::numbers::pi_v<float>);
    c.skin.swaying(c.draw, asset, {at.x - half, at.y - half}, {at.x + half, at.y + half},
                   IM_COL32(255, 255, 255, static_cast<int>(255 * shown * c.alpha)));
  }
}

// How many of the three candles burn: the same share as the lives left.
int burning(const game::State& state) {
  if (!state.loaded || state.max_lives <= 0) return 3;
  if (state.lives <= 0) return 0;
  return std::clamp((3 * state.lives + state.max_lives - 1) / state.max_lives, 1, 3);
}

}  // namespace

void Decor::step_candles(const game::State& state, float seconds) {
  constexpr float kSmokeTime = 2.4F;
  constexpr float kSpeed = 2.2F;
  constexpr std::array<int, kCandles> kLastToDie{0, 1, 2};  // the middle one lasts the longest
  const int lit = burning(state);
  for (std::size_t i = 0; i < candles_.size(); ++i) {
    Candle& candle = candles_[i];
    const bool burns = kLastToDie[i] < lit;
    if (!burns && candle.strength >= 1) candle.smoke = kSmokeTime;
    candle.strength = std::clamp(candle.strength + (burns ? seconds : -seconds) * kSpeed, 0.0F, 1.0F);
    candle.smoke = std::max(candle.smoke - seconds, 0.0F);
  }
}

void Decor::step_stains(const View& view, float seconds) {
  constexpr std::size_t kMost = 7;
  constexpr float kFadeTime = 0.8F;
  const bool new_battle = story::in_battle(view.stage) && !story::in_battle(stage_);
  stage_ = view.stage;
  for (const story::Event& event : reader_.fresh(view.events)) {
    if (event.what == story::Happening::kDrank && stains_.size() < kMost) stains_.push_back({.seed = event.number});
    if (event.what == story::Happening::kRoundWon || event.what == story::Happening::kLevelUp) triumph_ = 1;
  }
  for (Stain& stain : stains_) {
    stain.drying |= new_battle;
    stain.shown = std::clamp(stain.shown + (stain.drying ? -seconds : seconds) / kFadeTime, 0.0F, 1.0F);
  }
  std::erase_if(stains_, [](const Stain& stain) { return stain.drying && stain.shown <= 0; });
}

void Decor::step_cursor(const Skin& skin, float seconds) {
  constexpr float kReach = 190;
  constexpr float kGazeSpeed = 7;
  if (!ImGui::IsMousePosValid()) return;
  const ImVec2 cursor = ImGui::GetIO().MousePos;
  const float share = 1 - std::exp(-seconds * kGazeSpeed);
  gaze_ = {gaze_.x + (cursor.x - gaze_.x) * share, gaze_.y + (cursor.y - gaze_.y) * share};
  for (std::size_t i = 0; i < souls_.size(); ++i) {
    souls_[i].step(soul_home(skin, i, std::min(soul_way(skin, i), 1.0F)), cursor, skin.px(kReach), seconds);
  }
}

void Decor::step(const Scene& scene, const View& view, const Skin& skin, float seconds) {
  constexpr float kTriumphTime = 2.6F;
  scene_.step(&scene, seconds);
  triumph_ = std::max(triumph_ - seconds / kTriumphTime, 0.0F);
  step_candles(view.state, seconds);
  step_stains(view, seconds);
  step_cursor(skin, seconds);
}

void Decor::behind(ImDrawList& draw, const Skin& skin, ImVec2 screen) const {
  constexpr float kTrimShift = 45;  // otherwise one of the drops puts out a candle on the logo
  if (scene_.current() == nullptr) return;
  const Scene& scene = *scene_.current();
  const Canvas canvas{draw, skin, screen, skin.time(), scene_.shown()};
  if (scene.spiral) spiral(canvas);
  drift(canvas, scene.drift);
  watchers(canvas, gaze_, scene.eyes);
  souls(canvas, scene, souls_);
  if (scene.trim == Trim::kDrips || scene.trim == Trim::kIcicles) {
    skin.trim(draw, scene.trim, {-skin.px(kTrimShift), 0}, {screen.x, skin.px(130)}, scene_.shown());
  }
}

void Decor::on_panel(ImDrawList& draw, const Skin& skin, ImVec2 from, ImVec2 to) const {
  if (scene_.current() != nullptr && scene_.current()->trim == Trim::kCracks) {
    const float inset = skin.px(12);
    skin.trim(draw, Trim::kCracks, {to.x - skin.px(760), to.y - skin.px(620)}, {to.x - inset, to.y - inset}, scene_.shown());
  }
  for (const Stain& stain : stains_) {
    const float radius = skin.px(46 + 26 * chance(stain.seed, 53));
    const ImVec2 at{from.x + (to.x - from.x) * (0.08F + 0.84F * chance(stain.seed, 51)),
                    from.y + (to.y - from.y) * (0.14F + 0.74F * chance(stain.seed, 52))};
    skin.stain(draw, at, radius, chance(stain.seed, 54), 0.5F * eased(stain.shown));
  }
}

void Decor::candles(ImDrawList& draw, const Skin& skin, ImVec2 logo, ImVec2 logo_size) const {
  constexpr std::array<ImVec2, kCandles> kWicks{{{0.4989F, 0.1259F}, {0.468F, 0.1742F}, {0.533F, 0.1515F}}};
  constexpr std::array<float, kCandles> kHeights{40, 31, 31};
  const bool cold = scene_.current() != nullptr && scene_.current()->cold_fire;
  for (std::size_t i = 0; i < candles_.size(); ++i) {
    const Candle& candle = candles_[i];
    const ImVec2 wick{logo.x + logo_size.x * kWicks[i].x, logo.y + logo_size.y * kWicks[i].y};
    const float strength = eased(candle.strength) * (1 + 0.9F * eased(triumph_ * 1.5F));
    const auto seed = 0.2F + 0.3F * static_cast<float>(i);
    if (strength > 0.02F) skin.flame(draw, wick, skin.px(kHeights[i]), strength, seed, cold);
    for (int k = 0; k < 7 && candle.smoke > 0; ++k) {
      const float age = 2.4F - candle.smoke - 0.16F * static_cast<float>(k);
      if (age <= 0 || age > 1.4F) continue;
      const ImVec2 puff{wick.x + std::sin(age * 5 + static_cast<float>(i)) * skin.px(5) * age, wick.y - skin.px(4 + 30 * age)};
      draw.AddCircleFilled(puff, skin.px(2 + 5 * age), with_alpha(kAsh, 0.3F * (1 - age / 1.4F)), 12);
    }
  }
  // After a win sparks fly off the flames.
  const float since = (1 - triumph_) * 2.6F;
  for (int i = 0; i < 40 && triumph_ > 0; ++i) {
    const float age = since - 0.9F * chance(i, 61);
    if (age <= 0 || age > 1.5F) continue;
    const ImVec2& wick = kWicks[static_cast<std::size_t>(i) % kWicks.size()];
    const ImVec2 speed{(chance(i, 62) - 0.5F) * 260, -60 - 110 * chance(i, 63)};
    const ImVec2 at{logo.x + logo_size.x * wick.x + skin.px(speed.x * age),
                    logo.y + logo_size.y * wick.y - skin.px(16) + skin.px(speed.y * age + 170 * age * age)};
    draw.AddCircleFilled(at, skin.px(1.2F + 1.4F * chance(i, 64)), skin.accent(1 - age / 1.5F), 8);
  }
}

}  // namespace pukey::ui
