#include "ui/window.hh"

#include <imgui.h>

#include <algorithm>

#include "story/graph.hh"
#include "story/mood.hh"
#include "ui/art.hh"
#include "ui/scenes.hh"
#include "ui/widgets.hh"

namespace pukey::ui {
namespace {

// The layout is for a 1920x1080 screen.
constexpr float kSidebarWidth = 400;
constexpr float kHeaderHeight = 132;
constexpr float kMargin = 30;

}  // namespace

void Window::setup() {
  ImGuiIO& io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.LogFilename = nullptr;
  Skin::load_fonts();
}

void Window::prepare(Graphics& graphics, const View& view, bool menu_open) {
  constexpr float kOpenTime = 0.55F;
  constexpr float kCloseTime = 0.28F;
  constexpr float kThawTime = 0.07F;
  const float step = ImGui::GetIO().DeltaTime;
  thaw_ = menu_open ? kThawTime : std::max(thaw_ - step, 0.0F);
  const bool waits_for_scene = !menu_open && scene_held_ && thaw_ > 0;
  if (!waits_for_scene) shown_ = std::clamp(shown_ + (menu_open ? step / kOpenTime : -step / kCloseTime), 0.0F, 1.0F);
  covers_game_ = menu_open && shown_ >= 1 && preferences_.freeze;
  scene_held_ = covers_game_ || (scene_held_ && shown_ > 0 && (!menu_open || preferences_.freeze));
  graphics.hold_scene(scene_held_);
  if (view.status_number != status_number_) {
    status_number_ = view.status_number;
    status_age_ = 0;
  }
  status_age_ += step;
  const story::Mood mood = preferences_.mood ? story::mood_of(view.state) : story::Mood::kBar;
  const int level = preferences_.mood ? view.state.level : 1;
  skin_.begin_frame(graphics, {.mood = mood,
                               .level = level,
                               .drunk = preferences_.drunk ? story::drunkenness(view.state) : 0,
                               .haze = preferences_.drunk ? story::haze(view.state) : 0,
                               .scale = preferences_.scale,
                               .motion = preferences_.motion});
  watch(view, step);
  EffectSettings layer = skin_.effect(ImGui::GetIO().DisplaySize);
  layer.amount = shown_ > 0 ? shown_ : 1;  // hints over the game are fully visible
  if (shown_ == 0) layer.drunk = layer.flash = layer.wave = layer.sorrow = 0;
  graphics.set_layer(layer);
}

// How the menu responds to what has happened in the game.
void Window::watch(const View& view, float seconds) {
  const Scene& scene = preferences_.mood ? scene_for(view.state) : scene_of({});
  header_.step(view, seconds);
  if (const i18n::Text saying = header_.take_saying(view); !saying.empty()) companion_.answer(saying);
  companion_.step(scene, view, preferences_.details, seconds);
  decor_.step(scene, view, skin_, seconds);
  for (const story::Event& event : events_.fresh(view.events)) {
    if (event.what == story::Happening::kDrank && preferences_.drunk) skin_.stir();
    if (event.what == story::Happening::kRoundLost) skin_.grieve();
    news(Page::kCollection) |= event.what == story::Happening::kFound || event.what == story::Happening::kEndingReached;
  }
  news(Page::kBattle) = story::is_players_turn(view.stage);
}

// The next step to the target has changed: the navigator has something to show.
void Window::watch_route(const story::Plan& plan) {
  const std::string_view next = plan.steps.empty() ? std::string_view{} : plan.steps.front().node->id;
  if (next == next_step_) return;
  news(Page::kNavigator) |= !next_step_.empty() && !next.empty();
  next_step_ = next;
}

void Window::press(int key) {
  constexpr int kEscape = 0x1B;
  const bool fits = find_menu_key(key) != nullptr;
  if (!choosing_key_ || (!fits && key != kEscape)) return;
  choosing_key_ = false;
  if (!fits) return;
  preferences_.menu_key = key;
  send_({.kind = Command::Kind::kPreferences, .preferences = preferences_});
}

int Window::menu_key() const {
  const MenuKey* key = find_menu_key(preferences_.menu_key);
  if (key == nullptr || choosing_key_ || (key->types && ImGui::GetIO().WantTextInput)) return 0;
  return key->code;
}

void Window::draw(Graphics& graphics, const View& view, bool menu_open) {
  choosing_key_ &= menu_open && page_ == Page::kSettings;
  loading_.step(graphics, view, ImGui::GetIO().DeltaTime);
  prepare(graphics, view, menu_open && loading_.done());
  if (menu_open) ImGui::GetIO().MouseDrawCursor = !skin_.has_cursor();
  const story::Node* target = story::find_node(preferences_.target);
  const story::Plan plan = target == nullptr ? story::Plan{} : story::make_plan(*target, view.state);
  watch_route(plan);
  const i18n::Translator tr(preferences_.language);
  const Context ui{skin_, tr, view, send_, preferences_, spoilers_, plan};
  if (!loading_.done()) {
    if (menu_open) loading_.draw(skin_, tr);
  } else if (shown_ > 0) {
    draw_menu(ui);
  } else {
    draw_hud(ui);
  }
  if (menu_open) skin_.cursor(*ImGui::GetForegroundDrawList());
}

void Window::draw_menu(const Context& ui) {
  constexpr auto kFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                          ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoBringToFrontOnFocus |
                          ImGuiWindowFlags_NoScrollWithMouse;
  const ImVec2 screen = ImGui::GetIO().DisplaySize;
  ImGui::SetNextWindowPos({0, 0});
  ImGui::SetNextWindowSize(screen);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
  const bool visible = ImGui::Begin("hub", nullptr, kFlags);
  ImGui::PopStyleVar();
  if (visible) {
    ImDrawList& draw = *ImGui::GetWindowDrawList();
    const float margin = skin_.px(kMargin);
    const ImVec2 panel_from{skin_.px(kSidebarWidth), skin_.px(kHeaderHeight + kMargin / 2)};
    const ImVec2 panel_to{screen.x - margin, screen.y - margin};
    skin_.backdrop(draw, screen, panel_from, panel_to);
    if (preferences_.details) decor_.behind(draw, skin_, screen);
    skin_.panel(draw, panel_from, panel_to, 0.94F);
    if (preferences_.details) decor_.on_panel(draw, skin_, panel_from, panel_to);
    draw_sidebar(ui);
    header_.draw(ui, {skin_.px(kSidebarWidth), skin_.px(14)});
    draw_page(ui, panel_from, panel_to);
    draw_status(ui);
    skin_.veil(*ImGui::GetForegroundDrawList(), {0, 0}, screen);
  }
  ImGui::End();
}

void Window::draw_sidebar(const Context& ui) {
  constexpr struct {
    i18n::Text label;
    Page page;
  } kPages[] = {{"page.cheats", Page::kCheats},   {"page.battle", Page::kBattle},
                {"page.navigator", Page::kNavigator}, {"page.map", Page::kMap},
                {"page.collection", Page::kCollection}, {"page.saves", Page::kSaves},
                {"page.settings", Page::kSettings}};
  const float screen_height = ImGui::GetIO().DisplaySize.y;
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  const ImVec2 logo{skin_.px(4), skin_.px(8)};
  const ImVec2 logo_size{skin_.px(392), skin_.px(221)};
  if (skin_.logo(draw, logo, {logo.x + logo_size.x, logo.y + logo_size.y})) {
    decor_.candles(draw, skin_, logo, logo_size);
  } else {
    skin_.label(draw, Face::kHeading, skin_.px(40), {skin_.px(40), skin_.px(80)}, skin_.accent(), "PUKEY HUB");
  }
  ImGui::SetCursorScreenPos({skin_.px(kMargin), skin_.px(236)});
  ImGui::BeginGroup();
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, skin_.px(7)));
  for (const auto& entry : kPages) {
    if (skin_.navigation(ui.tr(entry.label), page_ == entry.page, page_ != entry.page && news(entry.page))) page_ = entry.page;
  }
  ImGui::PopStyleVar();
  ImGui::EndGroup();
  const float menu_end = ImGui::GetItemRectMax().y;
  news(page_) = false;  // the player sees the open page anyway
  const ImVec2 corner{skin_.px(24), screen_height - skin_.px(14)};
  if (preferences_.details) companion_.draw(skin_, ui.tr, corner, corner.y - menu_end - skin_.px(6));
  const ImVec2 hint{skin_.px(222), screen_height - skin_.px(72)};
  if (hint.y > menu_end) skin_.label(draw, Face::kBody, skin_.px(17), hint, color::kMuted, ui.tr("menu.hide", menu_key_name(preferences_.menu_key)));
}

void Window::draw_page(const Context& ui, ImVec2 from, ImVec2 to) {
  const float inset = skin_.px(26);
  ImGui::SetCursorScreenPos({from.x + inset, from.y + inset});
  ImGui::PushID(static_cast<int>(page_));  // every page scrolls on its own
  if (ImGui::BeginChild("page", {to.x - from.x - 2 * inset, to.y - from.y - 2 * inset})) {
    switch (page_) {
      case Page::kCheats: draw_cheats(ui); break;
      case Page::kBattle: draw_battle(ui); break;
      case Page::kNavigator: navigator_.draw(ui); break;
      case Page::kMap: story_.draw(ui); break;
      case Page::kCollection: collection_.draw(ui); break;
      case Page::kSaves: draw_saves(ui, slot_name_); break;
      case Page::kSettings: draw_settings(ui, choosing_key_, unload_); break;
    }
  }
  ImGui::EndChild();
  ImGui::PopID();
}

// A message of the hub pops up at the bottom and fades; it stays while the game is being moved.
void Window::draw_status(const Context& ui) {
  constexpr float kVisible = 6;
  constexpr float kFade = 0.6F;
  const std::string& line = ui.view.status;
  const float alpha = ui.view.busy ? 1.0F : std::clamp((kVisible - status_age_) / kFade, 0.0F, 1.0F);
  if (line.empty() || alpha <= 0) return;
  const ImVec2 screen = ImGui::GetIO().DisplaySize;
  const ImVec2 box = skin_.measure(Face::kBody, skin_.px(22), line);
  const float center = (skin_.px(kSidebarWidth) + screen.x - skin_.px(kMargin)) / 2;
  const ImVec2 from{center - box.x / 2 - skin_.px(60), screen.y - skin_.px(112)};
  const ImVec2 to{center + box.x / 2 + skin_.px(60), from.y + skin_.px(56)};
  ImDrawList& draw = *ImGui::GetForegroundDrawList();
  ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);
  skin_.stroke(draw, art::kObi, from, to, 1);
  skin_.accent_label(draw, Face::kBody, skin_.px(22), {center - box.x / 2, (from.y + to.y - box.y) / 2}, line);
  ImGui::PopStyleVar();
}

}  // namespace pukey::ui
