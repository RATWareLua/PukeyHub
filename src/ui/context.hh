#pragma once
#include <string_view>

#include "i18n/translator.hh"
#include "story/navigator.hh"
#include "ui/skin.hh"
#include "ui/spoilers.hh"
#include "ui/view.hh"

namespace pukey::ui {

// Everything a page needs to draw itself in this frame.
struct Context {
  const Skin& skin;
  const i18n::Translator& tr;
  const View& view;
  const Send& send;
  Preferences& preferences;
  Spoilers& spoilers;
  const story::Plan& plan;  // the way to the navigator target; without one the target is empty

  [[nodiscard]] bool is_open(const story::Node& node) const {
    // The way to the navigator target is open as a whole: nobody can follow it without the names.
    return plan.target == &node || plan.leads_through(node) || spoilers.is_open(node, view, preferences.reveal_all);
  }
  [[nodiscard]] std::string_view name(const story::Node& node) const { return is_open(node) ? tr(node.title) : "????"; }
  void save_preferences() const { send({.kind = Command::Kind::kPreferences, .preferences = preferences}); }
  void set_target(const story::Node& node) const;
  void clear_target() const;
};

[[nodiscard]] ImU32 kind_tint(story::NodeKind kind);
[[nodiscard]] i18n::Text kind_name(story::NodeKind kind);
void condition_line(const Context& ui, const story::Task& task);
// The "Travel here" button with a confirmation.
void travel_button(const Context& ui, const story::Node& node, float width);

void draw_cheats(const Context& ui);
void draw_battle(const Context& ui);
void draw_saves(const Context& ui, std::string& name);
// choosing_key: the next key pressed becomes the key of the menu.
void draw_settings(const Context& ui, bool& choosing_key, const std::function<void()>& unload);
void draw_hud(const Context& ui);

}  // namespace pukey::ui
